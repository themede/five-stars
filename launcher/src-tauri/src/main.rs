// No console window behind the launcher.
#![cfg_attr(not(debug_assertions), windows_subsystem = "windows")]

mod error;
mod game_settings;
mod install;
mod servers;
mod settings;
mod system;

use error::{err, Result};
use install::Progress;
use serde::Serialize;
use game_settings::GameSettings;
use servers::Server;
use settings::{Settings, Start};
use std::path::{Path, PathBuf};
use std::process::{Child, Command};
use std::sync::atomic::{AtomicBool, Ordering};
use std::sync::Mutex;
use std::time::Instant;
use tauri::{ipc::Channel, AppHandle, Emitter, Manager, State};

struct App {
    root: PathBuf,
    settings: Mutex<Settings>,
    /// One long job at a time: an install, a check or a removal.
    busy: AtomicBool,
    cancel: AtomicBool,
    running: AtomicBool,
}

impl App {
    fn settings(&self) -> Settings { self.settings.lock().unwrap().clone() }
    fn settings_file(&self) -> PathBuf { self.root.join("settings.json") }
    /// Saves and screenshots: the game writes into its working folder, and
    /// this one is not replaced by an update.
    fn user_dir(&self) -> PathBuf { self.root.join("player") }
    fn downloads(&self) -> PathBuf { self.root.join("downloads") }
    fn game_dir(&self) -> PathBuf {
        let s = self.settings();
        if s.install_dir.is_empty() { self.root.join("game") } else { PathBuf::from(s.install_dir).join("Five Stars") }
    }
    /// The game's own settings, in its working folder.
    fn game_file(&self) -> PathBuf { self.user_dir().join("settings.txt") }

    fn begin(&self) -> Result<Busy<'_>> {
        if self.running.load(Ordering::SeqCst) { return err("game_running", ""); }
        if self.busy.swap(true, Ordering::SeqCst) { return err("busy", ""); }
        self.cancel.store(false, Ordering::SeqCst);
        Ok(Busy(self))
    }
}
struct Busy<'a>(&'a App);
impl Drop for Busy<'_> {
    fn drop(&mut self) { self.0.busy.store(false, Ordering::SeqCst); }
}

#[derive(Serialize)]
#[serde(rename_all = "camelCase")]
struct Release { version: String, date: String, notes: Vec<String>, download: u64, unpacked: u64 }
impl From<install::Manifest> for Release {
    fn from(m: install::Manifest) -> Self {
        Release { unpacked: m.unpacked(), download: m.archive.size, version: m.version, date: m.date, notes: m.notes }
    }
}

#[derive(Serialize)]
#[serde(rename_all = "camelCase")]
struct Snapshot {
    settings: Settings,
    installed: Option<Release>,
    custom_ok: bool,
    running: bool,
    game: GameSettings,
    address: String,
    game_dir: String,
    user_dir: String,
    resolutions: Vec<(u32, u32)>,
    ray_tracing: bool,
    launcher: &'static str,
}

#[tauri::command]
fn snapshot(app: State<App>) -> Snapshot {
    let settings = app.settings();
    Snapshot {
        installed: install::installed(&app.game_dir()).map(Into::into),
        custom_ok: is_program(Path::new(&settings.custom_exe)),
        running: app.running.load(Ordering::SeqCst),
        game: GameSettings::load(&app.game_file()),
        address: servers::my_address(),
        game_dir: app.game_dir().display().to_string(),
        user_dir: app.user_dir().display().to_string(),
        resolutions: system::resolutions(),
        ray_tracing: system::ray_tracing(),
        launcher: env!("CARGO_PKG_VERSION"),
        settings,
    }
}

fn is_program(p: &Path) -> bool {
    p.is_file() && p.extension().is_some_and(|e| e.eq_ignore_ascii_case("exe"))
}

#[tauri::command]
fn save_settings(app: State<App>, settings: Settings) -> Result<Settings> {
    let new = settings.sanitized();
    let old = app.settings();
    // Pointing somewhere else would lose the installed game, not move it.
    if new.install_dir != old.install_dir {
        if app.busy.load(Ordering::SeqCst) { return err("busy", ""); }
        if install::installed(&app.game_dir()).is_some() { return err("installed_elsewhere", ""); }
        if !new.install_dir.is_empty() && !Path::new(&new.install_dir).is_absolute() {
            return err("io", &new.install_dir);
        }
    }
    new.save(&app.settings_file())?;
    *app.settings.lock().unwrap() = new.clone();
    Ok(new)
}

/// The game writes the same file when the player changes something in its menu,
/// so while it runs the file is the game's.
#[tauri::command]
fn save_game_settings(app: State<App>, game: GameSettings) -> Result<GameSettings> {
    if app.running.load(Ordering::SeqCst) { return err("game_running", ""); }
    game.save(&app.game_file())?;
    Ok(GameSettings::load(&app.game_file()))
}

#[tauri::command]
async fn find_servers(app: State<'_, App>) -> Result<Vec<Server>> {
    let recent: Vec<String> = app.settings().recent.into_iter().map(|r| r.address).collect();
    tauri::async_runtime::spawn_blocking(move || servers::scan(&recent)).await.or_else(|e| err("io", e))
}

#[tauri::command]
async fn check_release(app: State<'_, App>) -> Result<Release> {
    let src = app.settings().source;
    install::fetch_manifest(&src).await.map(Into::into)
}

#[tauri::command]
async fn install_game(app: State<'_, App>, progress: Channel<Progress>) -> Result<Release> {
    let _busy = app.begin()?;
    let tell = move |p: Progress| { let _ = progress.send(p); };
    install::install(&app.settings().source, &app.game_dir(), &app.downloads(), system::free_space, &app.cancel, &tell)
        .await
        .map(Into::into)
}

#[tauri::command]
async fn verify_game(app: State<'_, App>, progress: Channel<Progress>) -> Result<Vec<String>> {
    let _busy = app.begin()?;
    let tell = move |p: Progress| { let _ = progress.send(p); };
    install::verify(&app.game_dir(), &app.cancel, &tell)
}

#[tauri::command]
fn cancel(app: State<App>) { app.cancel.store(true, Ordering::SeqCst); }

#[tauri::command]
async fn uninstall_game(app: State<'_, App>) -> Result<()> {
    let _busy = app.begin()?;
    install::uninstall(&app.game_dir())
}

/// What the game returns when it wants to be started again: with the start
/// screen, or from a save. The words are in restart.txt.
const AGAIN: i32 = 75;

/// The game's program and the version to call it by; one's own build has none.
fn program(app: &App) -> Result<(PathBuf, String)> {
    let s = app.settings();
    let (exe, build) = if !s.custom_exe.is_empty() {
        (PathBuf::from(&s.custom_exe), String::new())
    } else {
        match install::installed(&app.game_dir()) {
            Some(m) => (app.game_dir().join(m.exe), m.version),
            None => return err("not_installed", ""),
        }
    };
    if !is_program(&exe) { return err("no_program", exe.display()); }
    Ok((exe, build))
}

fn spawn(app: &App, start: &Start) -> Result<Child> {
    let (exe, build) = program(app)?;
    std::fs::create_dir_all(app.user_dir())?;
    let _ = std::fs::remove_file(app.user_dir().join("restart.txt"));
    Command::new(&exe)
        .args(app.settings().args(start, &build))
        .current_dir(app.user_dir())
        .spawn()
        .or_else(|e| err("no_program", format!("{}: {e}", exe.display())))
}

fn launch(handle: AppHandle, app: &App, start: Start) -> Result<()> {
    // Taken and given back: starting while files are being replaced, and
    // replacing files while the game starts, are the same mistake.
    let _busy = app.begin()?;
    let mut child = spawn(app, &start)?;
    app.running.store(true, Ordering::SeqCst);

    let minimize = app.settings().minimize;
    if minimize {
        if let Some(w) = handle.get_webview_window("main") { let _ = w.minimize(); }
    }
    std::thread::spawn(move || {
        let app = handle.state::<App>();
        let begun = Instant::now();
        let code = loop {
            let code = child.wait().ok().and_then(|s| s.code()).unwrap_or(-1);
            if code != AGAIN { break code; }
            let words = std::fs::read_to_string(app.user_dir().join("restart.txt")).unwrap_or_default();
            match Start::again(&words).map(|s| spawn(&app, &s)) {
                // Back on the start screen or in a save: no longer the server it was.
                Some(Ok(next)) => { child = next; let _ = handle.emit("game-again", ()); }
                _ => break code,
            }
        };
        app.running.store(false, Ordering::SeqCst);
        let _ = handle.emit("game-exit", (code, begun.elapsed().as_secs()));
        if minimize {
            if let Some(w) = handle.get_webview_window("main") { let _ = w.unminimize(); let _ = w.set_focus(); }
        }
    });
    Ok(())
}

#[tauri::command]
fn play(handle: AppHandle, app: State<App>) -> Result<()> { launch(handle, &app, Start::Menu) }

#[tauri::command]
fn host_server(handle: AppHandle, app: State<App>) -> Result<()> { launch(handle, &app, Start::Host) }

/// Asks the server first: the district has to be the host's, and a city that is
/// full or shut is better heard of here than after a minute of loading.
#[tauri::command]
async fn join_server(handle: AppHandle, app: State<'_, App>, address: String) -> Result<Settings> {
    let address = address.trim().to_string();
    if !settings::valid_address(&address) { return err("bad_address", address); }
    program(&app)?;
    let asked = address.clone();
    let server = tauri::async_runtime::spawn_blocking(move || servers::probe(&asked)).await.or_else(|e| err("io", e))??;
    let at = server.address.parse().or_else(|_| err("bad_address", &server.address))?;
    launch(handle, &app, Start::Join { address: at, district: server.district.clone() })?;
    let mut s = app.settings.lock().unwrap();
    s.visited(&address, if server.title.is_empty() { &server.host } else { &server.title });
    s.save(&app.settings_file())?;
    Ok(s.clone())
}

/// Opens one of the launcher's own folders. A name, not a path: the window has
/// no business opening anything else.
#[tauri::command]
fn open_folder(app: State<App>, which: String) -> Result<()> {
    let dir = match which.as_str() {
        "game" => app.game_dir(),
        "player" => { std::fs::create_dir_all(app.user_dir())?; app.user_dir() }
        _ => return err("io", which),
    };
    if !dir.is_dir() { return err("not_installed", ""); }
    Command::new("explorer").arg(dir).spawn()?;
    Ok(())
}

fn main() {
    tauri::Builder::default()
        .plugin(tauri_plugin_single_instance::init(|app, _, _| {
            if let Some(w) = app.get_webview_window("main") { let _ = w.unminimize(); let _ = w.set_focus(); }
        }))
        .plugin(tauri_plugin_dialog::init())
        .setup(|app| {
            // FIVE_STARS_HOME keeps a test away from a real installation.
            let root = match std::env::var_os("FIVE_STARS_HOME") {
                Some(p) => PathBuf::from(p),
                None => app.path().app_local_data_dir()?,
            };
            let state = App {
                settings: Mutex::new(Settings::load(&root.join("settings.json"))),
                root,
                busy: AtomicBool::new(false),
                cancel: AtomicBool::new(false),
                running: AtomicBool::new(false),
            };
            install::recover(&state.game_dir());
            GameSettings::adopt(&state.game_file(), &state.settings_file());
            app.manage(state);
            Ok(())
        })
        .invoke_handler(tauri::generate_handler![
            snapshot, save_settings, check_release, install_game, verify_game, cancel, uninstall_game, play, open_folder,
            save_game_settings, find_servers, host_server, join_server
        ])
        .run(tauri::generate_context!())
        .expect("the launcher could not start");
}
