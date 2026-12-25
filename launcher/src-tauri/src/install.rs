//! Getting the game onto the disk, and knowing that it is all there.
//!
//! The manifest names one archive and every file inside it with its hash. The
//! archive is downloaded into a `.part` file that survives a cancel or a lost
//! connection, checked as a whole, unpacked beside the current game with every
//! file checked again, and only then swapped in. Whatever goes wrong before
//! the swap, the game that was installed still starts.
use crate::error::{err, Error, Result};
use futures_util::StreamExt;
use serde::{Deserialize, Serialize};
use sha2::{Digest, Sha256};
use std::collections::HashMap;
use std::fs::{self, File};
use std::io::{Read, Write};
use std::path::{Component, Path, PathBuf};
use std::sync::atomic::{AtomicBool, Ordering};
use std::time::{Duration, Instant};
use tokio::io::AsyncWriteExt;

const MARKER: &str = "install.json";

#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct Archive {
    pub url: String,
    pub size: u64,
    pub sha256: String,
}
#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct FileEntry {
    pub path: String,
    pub size: u64,
    pub sha256: String,
}
#[derive(Debug, Clone, Serialize, Deserialize)]
pub struct Manifest {
    pub schema: u32,
    pub version: String,
    #[serde(default)]
    pub date: String,
    #[serde(default)]
    pub notes: Vec<String>,
    pub exe: String,
    pub archive: Archive,
    pub files: Vec<FileEntry>,
}

/// A path from the manifest or the archive, only if it stays inside.
fn inner(path: &str) -> Option<PathBuf> {
    let p = PathBuf::from(path.replace('\\', "/"));
    let ok = !path.is_empty() && !path.contains(':') && p.components().all(|c| matches!(c, Component::Normal(_)));
    ok.then_some(p)
}

impl Manifest {
    pub fn parse(bytes: &[u8]) -> Result<Manifest> {
        let m: Manifest = serde_json::from_slice(bytes).or_else(|e| err("bad_manifest", e))?;
        if m.schema != 1 {
            return err("newer_manifest", format!("schema {}", m.schema));
        }
        if inner(&m.exe).is_none() || !m.files.iter().any(|f| f.path == m.exe) {
            return err("bad_manifest", format!("exe {}", m.exe));
        }
        if let Some(f) = m.files.iter().find(|f| inner(&f.path).is_none()) {
            return err("bad_manifest", format!("path {}", f.path));
        }
        // The hash becomes a file name.
        if m.archive.sha256.len() != 64 || !m.archive.sha256.chars().all(|c| c.is_ascii_hexdigit()) {
            return err("bad_manifest", "archive hash");
        }
        Ok(m)
    }
    pub fn unpacked(&self) -> u64 {
        self.files.iter().map(|f| f.size).sum()
    }
}

// ---- where things come from ------------------------------------------------
pub enum Source {
    Web(reqwest::Url),
    Local(PathBuf),
}

/// Plain http is for a server on this very machine; from anywhere else the
/// manifest and the program in the archive have to come over https.
fn checked(url: reqwest::Url) -> Result<reqwest::Url> {
    let here = matches!(url.host_str(), Some("localhost") | Some("127.0.0.1"));
    match url.scheme() {
        "https" => Ok(url),
        "http" if here => Ok(url),
        s => err("insecure", s),
    }
}

pub fn source(s: &str) -> Result<Source> {
    if s.contains("://") {
        let url = reqwest::Url::parse(s).or_else(|e| err("bad_source", e))?;
        return Ok(Source::Web(checked(url)?));
    }
    Ok(Source::Local(PathBuf::from(s)))
}

/// The archive's address is relative to the manifest's.
fn archive_source(at: &Source, m: &Manifest) -> Result<Source> {
    match at {
        Source::Web(base) => Ok(Source::Web(checked(base.join(&m.archive.url).or_else(|e| err("bad_manifest", e))?)?)),
        Source::Local(file) => match inner(&m.archive.url) {
            Some(p) => Ok(Source::Local(file.parent().unwrap_or(Path::new(".")).join(p))),
            None => err("bad_manifest", &m.archive.url),
        },
    }
}

fn client() -> Result<reqwest::Client> {
    Ok(reqwest::Client::builder()
        .user_agent(concat!("five-stars-launcher/", env!("CARGO_PKG_VERSION")))
        .connect_timeout(Duration::from_secs(10))
        .read_timeout(Duration::from_secs(30))
        .build()?)
}

pub async fn fetch_manifest(src: &str) -> Result<Manifest> {
    match source(src)? {
        Source::Local(p) => match fs::read(&p) {
            Ok(b) => Manifest::parse(&b),
            Err(e) if e.kind() == std::io::ErrorKind::NotFound => err("not_published", p.display()),
            Err(e) => Err(e.into()),
        },
        Source::Web(url) => {
            let r = client()?.get(url).send().await?;
            if r.status() == reqwest::StatusCode::NOT_FOUND {
                return err("not_published", r.url());
            }
            Manifest::parse(&r.error_for_status()?.bytes().await?)
        }
    }
}

// ---- progress ----------------------------------------------------------------
#[derive(Debug, Clone, Serialize)]
#[serde(rename_all = "camelCase")]
pub struct Progress {
    pub stage: &'static str,
    pub done: u64,
    pub total: u64,
    pub per_second: f64,
}

/// Tells the window about ten times a second, not once per chunk.
struct Meter<'a> {
    stage: &'static str,
    total: u64,
    start: Instant,
    start_at: u64,
    last: Option<Instant>,
    tell: &'a (dyn Fn(Progress) + Sync),
}
impl<'a> Meter<'a> {
    fn new(stage: &'static str, at: u64, total: u64, tell: &'a (dyn Fn(Progress) + Sync)) -> Self {
        let mut m = Meter { stage, total, start: Instant::now(), start_at: at, last: None, tell };
        m.at(at);
        m
    }
    fn at(&mut self, done: u64) {
        let now = Instant::now();
        if done < self.total && self.last.is_some_and(|l| now - l < Duration::from_millis(100)) {
            return;
        }
        self.last = Some(now);
        let secs = (now - self.start).as_secs_f64();
        let per_second = if secs > 0.2 { (done - self.start_at) as f64 / secs } else { 0.0 };
        (self.tell)(Progress { stage: self.stage, done, total: self.total, per_second });
    }
}

fn stop(cancel: &AtomicBool) -> Result<()> {
    if cancel.load(Ordering::Relaxed) { err("cancelled", "") } else { Ok(()) }
}

fn hex(h: Sha256) -> String {
    h.finalize().iter().map(|b| format!("{b:02x}")).collect()
}

fn hash_file(path: &Path, cancel: &AtomicBool, mut seen: impl FnMut(u64)) -> Result<String> {
    let mut f = File::open(path)?;
    let mut h = Sha256::new();
    let mut buf = vec![0u8; 1 << 20];
    loop {
        stop(cancel)?;
        let n = f.read(&mut buf)?;
        if n == 0 {
            return Ok(hex(h));
        }
        h.update(&buf[..n]);
        seen(n as u64);
    }
}

// ---- download ------------------------------------------------------------------
async fn download(from: &Source, a: &Archive, part: &Path, cancel: &AtomicBool,
                  tell: &(dyn Fn(Progress) + Sync)) -> Result<()> {
    let mut have = fs::metadata(part).map(|m| m.len()).unwrap_or(0);
    if have > a.size {
        fs::remove_file(part)?;
        have = 0;
    }
    if have == a.size {
        return Ok(());
    }
    match from {
        Source::Local(p) => {
            // Copied rather than read in place, so that a USB stick pulled out
            // half way through leaves the same `.part` a lost connection does.
            let mut src = File::open(p).or_else(|e| err("not_published", format!("{}: {e}", p.display())))?;
            let mut out = File::create(part)?;
            let mut meter = Meter::new("download", 0, a.size, tell);
            let mut buf = vec![0u8; 1 << 20];
            let mut done = 0;
            loop {
                stop(cancel)?;
                let n = src.read(&mut buf)?;
                if n == 0 { break; }
                out.write_all(&buf[..n])?;
                done += n as u64;
                if done > a.size { return err("corrupt", "archive is larger than the manifest says"); }
                meter.at(done);
            }
            Ok(())
        }
        Source::Web(url) => {
            let mut req = client()?.get(url.clone());
            if have > 0 {
                req = req.header("Range", format!("bytes={have}-"));
            }
            let r = req.send().await?;
            if r.status() == reqwest::StatusCode::NOT_FOUND {
                return err("not_published", r.url());
            }
            let r = r.error_for_status()?;
            // A server that ignores the range sends everything from the start.
            let resumed = r.status() == reqwest::StatusCode::PARTIAL_CONTENT;
            if !resumed { have = 0; }
            let mut out = tokio::fs::OpenOptions::new()
                .create(true).write(true).append(resumed).truncate(!resumed)
                .open(part).await?;
            let mut meter = Meter::new("download", have, a.size, tell);
            let mut body = r.bytes_stream();
            let mut done = have;
            let mut end = Ok(());
            while let Some(chunk) = body.next().await {
                let step = async {
                    stop(cancel)?;
                    let chunk = chunk?;
                    done += chunk.len() as u64;
                    if done > a.size { return err("corrupt", "archive is larger than the manifest says"); }
                    out.write_all(&chunk).await?;
                    Ok(())
                };
                end = step.await;
                if end.is_err() { break; }
                meter.at(done);
            }
            // What did arrive is kept for next time, whatever ended the loop.
            out.flush().await?;
            end?;
            if done < a.size { return err("network", format!("connection closed at {done} of {}", a.size)); }
            Ok(())
        }
    }
}

// ---- unpack ----------------------------------------------------------------------
fn unpack(archive: &Path, m: &Manifest, into: &Path, cancel: &AtomicBool,
          tell: &(dyn Fn(Progress) + Sync)) -> Result<()> {
    let mut want: HashMap<PathBuf, &FileEntry> =
        m.files.iter().filter_map(|f| inner(&f.path).map(|p| (p, f))).collect();
    let mut zip = zip::ZipArchive::new(File::open(archive)?)?;
    let mut meter = Meter::new("unpack", 0, m.unpacked(), tell);
    let mut done = 0u64;
    let mut buf = vec![0u8; 1 << 20];
    for i in 0..zip.len() {
        let mut e = zip.by_index(i)?;
        if e.is_dir() { continue; }
        // Only what the manifest lists is written, at the size it lists: that
        // is also what keeps a crafted archive from reaching other folders or
        // filling the disk.
        let Some((path, f)) = inner(e.name()).and_then(|p| want.remove_entry(&p)) else {
            return err("corrupt", format!("unexpected {}", e.name()));
        };
        let to = into.join(&path);
        fs::create_dir_all(to.parent().unwrap_or(into))?;
        let mut out = File::create(&to)?;
        let mut h = Sha256::new();
        let mut size = 0u64;
        loop {
            stop(cancel)?;
            let n = e.read(&mut buf)?;
            if n == 0 { break; }
            size += n as u64;
            if size > f.size { return err("corrupt", &f.path); }
            h.update(&buf[..n]);
            out.write_all(&buf[..n])?;
            done += n as u64;
            meter.at(done);
        }
        if size != f.size || !hex(h).eq_ignore_ascii_case(&f.sha256) {
            return err("corrupt", &f.path);
        }
    }
    if let Some(f) = want.values().next() {
        return err("corrupt", format!("missing {}", f.path));
    }
    Ok(())
}

// ---- the installed game --------------------------------------------------------------
pub fn installed(game: &Path) -> Option<Manifest> {
    Manifest::parse(&fs::read(game.join(MARKER)).ok()?).ok()
}

/// Deletes a folder this launcher made, and nothing else: one without the
/// marker - or the name of a half-finished unpack - is left alone.
fn remove_ours(dir: &Path, unfinished: bool) -> Result<()> {
    if !dir.exists() { return Ok(()); }
    if !unfinished && !dir.join(MARKER).is_file() {
        return err("not_ours", dir.display());
    }
    fs::remove_dir_all(dir)?;
    Ok(())
}

pub fn uninstall(game: &Path) -> Result<()> {
    remove_ours(game, false)
}

fn beside(game: &Path, ending: &str) -> PathBuf {
    let mut name = game.file_name().unwrap_or_default().to_os_string();
    name.push(ending);
    game.with_file_name(name)
}

/// An update that lost power between its two renames left the game under
/// `.old`. Put it back before anyone looks.
pub fn recover(game: &Path) {
    let old = beside(game, ".old");
    if !game.exists() && old.join(MARKER).is_file() {
        let _ = fs::rename(&old, game);
    }
}

fn swap_in(fresh: &Path, game: &Path) -> Result<()> {
    let old = beside(game, ".old");
    remove_ours(&old, false)?;
    let had = game.exists();
    if had {
        if !game.join(MARKER).is_file() { return err("not_ours", game.display()); }
        fs::rename(game, &old)?;
    }
    if let Err(e) = fs::rename(fresh, game) {
        if had { let _ = fs::rename(&old, game); }
        return Err(e.into());
    }
    // The new game is in place; an old folder that will not go is only space,
    // and the next update tries again.
    let _ = remove_ours(&old, false);
    Ok(())
}

pub async fn install(src: &str, game: &Path, downloads: &Path, free: impl Fn(&Path) -> Option<u64>,
                     cancel: &AtomicBool, tell: &(dyn Fn(Progress) + Sync)) -> Result<Manifest> {
    let at = source(src)?;
    let m = fetch_manifest(src).await?;
    let from = archive_source(&at, &m)?;
    let root = game.parent().ok_or(Error { code: "io", detail: "no folder".into() })?;
    fs::create_dir_all(root)?;
    fs::create_dir_all(downloads)?;

    let part = downloads.join(format!("{}.part", m.archive.sha256.to_lowercase()));
    let have = fs::metadata(&part).map(|x| x.len()).unwrap_or(0);
    // Downloads and the game can be on different disks; asking each for the
    // whole sum when they share one would be the only way to be fooled.
    let left = m.archive.size.saturating_sub(have);
    if free(root).is_some_and(|f| f < m.unpacked() + left) || free(downloads).is_some_and(|f| f < left) {
        return err("disk_full", (m.unpacked() + left).to_string());
    }

    download(&from, &m.archive, &part, cancel, tell).await?;

    let fresh = beside(game, ".new");
    let work = || -> Result<()> {
        let mut meter = Meter::new("verify", 0, m.archive.size, tell);
        let mut done = 0;
        let got = hash_file(&part, cancel, |n| { done += n; meter.at(done); })?;
        if !got.eq_ignore_ascii_case(&m.archive.sha256) {
            fs::remove_file(&part)?;          // resuming would only repeat it
            return err("corrupt", "archive hash");
        }
        remove_ours(&fresh, true)?;
        fs::create_dir_all(&fresh)?;
        unpack(&part, &m, &fresh, cancel, tell)?;
        fs::write(fresh.join(MARKER), serde_json::to_vec(&m).expect("manifest is plain data"))?;
        swap_in(&fresh, game)
    };
    let end = work();
    if end.is_err() { let _ = remove_ours(&fresh, true); }
    end?;
    // Archives of this and of abandoned versions.
    for e in fs::read_dir(downloads)?.flatten() {
        if e.path().extension().is_some_and(|x| x == "part") { let _ = fs::remove_file(e.path()); }
    }
    Ok(m)
}

/// Every file that is missing or not what was installed.
pub fn verify(game: &Path, cancel: &AtomicBool, tell: &(dyn Fn(Progress) + Sync)) -> Result<Vec<String>> {
    let Some(m) = installed(game) else { return err("not_installed", ""); };
    let mut meter = Meter::new("check", 0, m.unpacked(), tell);
    let mut done = 0u64;
    let mut bad = Vec::new();
    for f in &m.files {
        let Some(p) = inner(&f.path) else { continue };
        let before = done;
        let same = match hash_file(&game.join(p), cancel, |n| { done += n; meter.at(done.min(before + f.size)); }) {
            Ok(h) => h.eq_ignore_ascii_case(&f.sha256),
            Err(e) if e.code == "cancelled" => return Err(e),
            Err(_) => false,
        };
        if !same { bad.push(f.path.clone()); }
        done = before + f.size;
        meter.at(done);
    }
    Ok(bad)
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::io::{BufRead, BufReader};
    use std::sync::{Arc, Mutex};
    use zip::write::SimpleFileOptions;

    const QUIET: &(dyn Fn(Progress) + Sync) = &|_| {};
    fn sha(b: &[u8]) -> String { let mut h = Sha256::new(); h.update(b); hex(h) }

    /// Writes manifest.json and game.zip into `dir`.
    fn publish(dir: &Path, version: &str, files: &[(&str, &[u8])], tweak: impl Fn(&mut Manifest)) -> String {
        let mut z = zip::ZipWriter::new(std::io::Cursor::new(Vec::new()));
        for (n, b) in files {
            z.start_file(*n, SimpleFileOptions::default()).unwrap();
            z.write_all(b).unwrap();
        }
        let zip = z.finish().unwrap().into_inner();
        let mut m = Manifest {
            schema: 1, version: version.into(), date: String::new(), notes: vec![], exe: "person.exe".into(),
            archive: Archive { url: "game.zip".into(), size: zip.len() as u64, sha256: sha(&zip) },
            files: files.iter().map(|(n, b)| FileEntry { path: n.to_string(), size: b.len() as u64, sha256: sha(b) }).collect(),
        };
        tweak(&mut m);
        fs::write(dir.join("game.zip"), &zip).unwrap();
        let p = dir.join("manifest.json");
        fs::write(&p, serde_json::to_vec(&m).unwrap()).unwrap();
        p.display().to_string()
    }
    fn run(src: &str, root: &Path) -> Result<Manifest> {
        tauri::async_runtime::block_on(install(src, &root.join("game"), &root.join("dl"), |_| None,
                                               &AtomicBool::new(false), QUIET))
    }

    #[test]
    fn installs_updates_verifies_and_removes() {
        let (pubd, home) = (tempfile::tempdir().unwrap(), tempfile::tempdir().unwrap());
        let game = home.path().join("game");
        let v1 = publish(pubd.path(), "1", &[("person.exe", b"one"), ("assets/old.bin", b"x")], |_| {});
        assert_eq!(run(&v1, home.path()).unwrap().version, "1");
        assert_eq!(installed(&game).unwrap().version, "1");

        let v2 = publish(pubd.path(), "2", &[("person.exe", b"two"), ("shaders/spv/a.spv", b"yy")], |_| {});
        run(&v2, home.path()).unwrap();
        assert_eq!(fs::read(game.join("person.exe")).unwrap(), b"two");
        assert!(!game.join("assets/old.bin").exists(), "files of the old version are gone");
        assert!(!home.path().join("game.old").exists() && !home.path().join("game.new").exists());
        assert_eq!(fs::read_dir(home.path().join("dl")).unwrap().count(), 0);

        let no = AtomicBool::new(false);
        assert!(verify(&game, &no, QUIET).unwrap().is_empty());
        fs::write(game.join("person.exe"), b"twO").unwrap();
        fs::remove_file(game.join("shaders/spv/a.spv")).unwrap();
        assert_eq!(verify(&game, &no, QUIET).unwrap(), ["person.exe", "shaders/spv/a.spv"]);

        uninstall(&game).unwrap();
        assert!(!game.exists());
    }

    #[test]
    fn a_bad_archive_leaves_the_old_game_alone() {
        let (pubd, home) = (tempfile::tempdir().unwrap(), tempfile::tempdir().unwrap());
        run(&publish(pubd.path(), "1", &[("person.exe", b"one")], |_| {}), home.path()).unwrap();
        let bad: [&dyn Fn(&mut Manifest); 3] = [
            &|m| m.archive.sha256 = "0".repeat(64),                 // not this archive
            &|m| m.files[0].sha256 = "0".repeat(64),                // not this file
            &|m| m.files.push(FileEntry { path: "more.bin".into(), size: 1, sha256: "0".repeat(64) }),
        ];
        for b in bad {
            let src = publish(pubd.path(), "2", &[("person.exe", b"two")], b);
            assert_eq!(run(&src, home.path()).unwrap_err().code, "corrupt");
            assert_eq!(fs::read(home.path().join("game/person.exe")).unwrap(), b"one");
            assert!(!home.path().join("game.new").exists());
        }
    }

    #[test]
    fn nothing_is_written_outside_the_game() {
        for p in ["../x", "/x", "C:/x", "a/../../x", "..\\x", ""] {
            assert!(inner(p).is_none(), "{p}");
        }
        let (pubd, home) = (tempfile::tempdir().unwrap(), tempfile::tempdir().unwrap());
        // The manifest is clean and the archive is not.
        let src = publish(pubd.path(), "1", &[("person.exe", b"one"), ("../evil.txt", b"e")], |m| { m.files.pop(); });
        assert_eq!(run(&src, home.path()).unwrap_err().code, "corrupt");
        assert!(!home.path().join("evil.txt").exists());
    }

    #[test]
    fn a_folder_that_is_not_ours_is_not_touched() {
        let (pubd, home) = (tempfile::tempdir().unwrap(), tempfile::tempdir().unwrap());
        let game = home.path().join("game");
        fs::create_dir(&game).unwrap();
        fs::write(game.join("photos.zip"), b"mine").unwrap();
        assert_eq!(uninstall(&game).unwrap_err().code, "not_ours");
        let src = publish(pubd.path(), "1", &[("person.exe", b"one")], |_| {});
        assert_eq!(run(&src, home.path()).unwrap_err().code, "not_ours");
        assert!(game.join("photos.zip").exists());
    }

    #[test]
    fn an_update_cut_between_its_renames_is_put_back() {
        let (pubd, home) = (tempfile::tempdir().unwrap(), tempfile::tempdir().unwrap());
        run(&publish(pubd.path(), "1", &[("person.exe", b"one")], |_| {}), home.path()).unwrap();
        let game = home.path().join("game");
        fs::rename(&game, home.path().join("game.old")).unwrap();
        recover(&game);
        assert_eq!(installed(&game).unwrap().version, "1");
    }

    #[test]
    fn only_https_or_this_machine() {
        assert!(source("https://example.com/m.json").is_ok());
        assert!(source("http://127.0.0.1:8000/m.json").is_ok());
        assert_eq!(source("http://example.com/m.json").err().unwrap().code, "insecure");
        assert_eq!(source("ftp://example.com/m.json").err().unwrap().code, "insecure");
    }

    /// A server that drops the first archive request half way and honours Range.
    #[test]
    fn a_dropped_download_goes_on_from_where_it_stopped() {
        let (pubd, home) = (tempfile::tempdir().unwrap(), tempfile::tempdir().unwrap());
        // Something that does not compress, so the archive has a middle.
        let mut seed = 7u32;
        let blob: Vec<u8> = (0..400_000).map(|_| { seed = seed.wrapping_mul(1664525).wrapping_add(1013904223); (seed >> 24) as u8 }).collect();
        publish(pubd.path(), "1", &[("person.exe", &blob)], |_| {});
        let dir = pubd.path().to_path_buf();
        let ranges = Arc::new(Mutex::new(Vec::<u64>::new()));
        let log = ranges.clone();
        let server = std::net::TcpListener::bind("127.0.0.1:0").unwrap();
        let port = server.local_addr().unwrap().port();
        std::thread::spawn(move || for s in server.incoming().flatten() {
            let mut r = BufReader::new(s.try_clone().unwrap());
            let (mut line, mut path, mut from) = (String::new(), String::new(), 0u64);
            while r.read_line(&mut line).unwrap_or(0) > 2 {
                if let Some(p) = line.strip_prefix("GET /") { path = p.split(' ').next().unwrap().into(); }
                if let Some(v) = line.to_lowercase().strip_prefix("range: bytes=") { from = v.trim().trim_end_matches('-').parse().unwrap(); }
                line.clear();
            }
            let body = fs::read(dir.join(&path)).unwrap();
            let rest = &body[from as usize..];
            let first = path == "game.zip" && { let mut l = log.lock().unwrap(); l.push(from); l.len() == 1 };
            let mut s = s;
            let _ = write!(s, "HTTP/1.1 {}\r\nContent-Length: {}\r\nConnection: close\r\n\r\n",
                           if from > 0 { "206 Partial Content" } else { "200 OK" }, rest.len());
            let _ = s.write_all(if first { &rest[..rest.len() / 2] } else { rest });
        });
        let src = format!("http://127.0.0.1:{port}/manifest.json");
        assert_eq!(run(&src, home.path()).unwrap_err().code, "network");
        run(&src, home.path()).unwrap();
        assert_eq!(fs::read(home.path().join("game/person.exe")).unwrap(), blob);
        let r = ranges.lock().unwrap();
        assert!(r.len() == 2 && r[0] == 0 && r[1] > 0, "second request resumes: {r:?}");
    }
}
