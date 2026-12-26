//! What the player chose, and the command line it turns into.
use serde::{Deserialize, Serialize};
use std::net::SocketAddrV4;
use std::path::Path;

pub const DEFAULT_SOURCE: &str =
    "https://github.com/themede/five-stars/releases/latest/download/manifest.json";

#[derive(Debug, Clone, PartialEq, Serialize, Deserialize)]
#[serde(default, rename_all = "camelCase")]
pub struct Settings {
    /// "en", "ru", or empty while nobody has chosen: Windows decides then.
    pub language: String,
    pub fullscreen: bool,
    pub width: u32,
    pub height: u32,
    /// Ray tracing: off, low or high.
    pub rays: String,
    pub nick: String,

    /// The server the player opens: what it is called and where it is.
    pub server_title: String,
    pub server_district: String,
    /// Servers visited, the latest first.
    pub recent: Vec<Recent>,

    pub minimize: bool,
    /// Where the manifest is: an https address or a file on this machine.
    pub source: String,
    /// Folder that holds the game; empty means the launcher's own.
    pub install_dir: String,
    /// A build of one's own to start instead of the installed game.
    pub custom_exe: String,
}

impl Default for Settings {
    fn default() -> Self {
        Settings {
            language: String::new(),
            fullscreen: true,
            width: 1920,
            height: 1080,
            rays: "off".into(),
            nick: String::new(),
            server_title: String::new(),
            server_district: "newyork".into(),
            recent: Vec::new(),
            minimize: true,
            source: DEFAULT_SOURCE.into(),
            install_dir: String::new(),
            custom_exe: String::new(),
        }
    }
}

pub const DISTRICTS: [&str; 3] = ["newyork", "times", "village"];
const RECENT: usize = 5;

#[derive(Debug, Clone, Default, PartialEq, Serialize, Deserialize)]
#[serde(default, rename_all = "camelCase")]
pub struct Recent {
    pub address: String,
    pub title: String,
}

/// How the game begins.
#[derive(Debug, Clone, PartialEq)]
pub enum Start {
    Menu,
    Slot(u32),
    Host,
    Join { address: SocketAddrV4, district: String },
}

impl Start {
    /// What the game left behind when it asked to be started again.
    pub fn again(words: &str) -> Option<Start> {
        let mut w = words.split_whitespace();
        match (w.next()?, w.next(), w.next()) {
            ("-menu", None, None) => Some(Start::Menu),
            ("-slot", Some(n), None) => n.parse().ok().map(Start::Slot),
            _ => None,
        }
    }
}

/// A server's title goes onto the command line in quotes and into 63 bytes of a
/// packet: no quotes, no word that could be read as a flag, no half letters.
pub fn title(s: &str) -> String {
    let clean: String = s.chars().filter(|c| !c.is_control() && *c != '"' && *c != '\\').collect();
    let mut out = String::new();
    for word in clean.split_whitespace().map(|w| w.trim_start_matches('-')).filter(|w| !w.is_empty()) {
        if !out.is_empty() { out.push(' '); }
        out.push_str(word);
    }
    while out.len() > 63 { out.pop(); }
    out.trim_end().to_string()
}

fn one_of(value: &mut String, allowed: &[&str]) {
    if !allowed.contains(&value.as_str()) {
        *value = allowed[0].to_string();
    }
}

/// `host` or `host:port`, and nothing the game could read as another flag.
pub fn valid_address(s: &str) -> bool {
    let (host, port) = match s.split_once(':') {
        Some((h, p)) => (h, Some(p)),
        None => (s, None),
    };
    let host_ok = !host.is_empty()
        && host.len() <= 100
        && !host.starts_with(['-', '.'])
        && host.chars().all(|c| c.is_ascii_alphanumeric() || c == '.' || c == '-');
    host_ok && port.map_or(true, |p| p.parse::<u16>().is_ok_and(|n| n > 0))
}

impl Settings {
    /// Puts every field back inside what the game accepts. The file can be
    /// edited by hand and the values end up on a command line.
    pub fn sanitized(mut self) -> Self {
        one_of(&mut self.language, &["", "en", "ru"]);
        one_of(&mut self.rays, &["off", "low", "high"]);
        one_of(&mut self.server_district, &DISTRICTS);
        self.server_title = title(&self.server_title);
        self.recent.retain(|r| valid_address(&r.address));
        self.recent.truncate(RECENT);
        for r in &mut self.recent { r.title = title(&r.title); }
        self.width = self.width.clamp(640, 16384);
        self.height = self.height.clamp(360, 16384);
        // The game keeps fifteen characters of a name and splits on spaces.
        self.nick = self.nick.chars().filter(|c| c.is_ascii_alphanumeric() || *c == '_').take(15).collect();
        self.source = self.source.trim().to_string();
        if self.source.is_empty() {
            self.source = DEFAULT_SOURCE.into();
        }
        self
    }

    /// The words the game is started with. What the two share is in the game's own
    /// file (game_settings.rs); here is only what it cannot know by itself.
    pub fn args(&self, start: &Start, build: &str) -> Vec<String> {
        let mut a: Vec<String> = Vec::new();
        let mut push = |parts: &[&str]| a.extend(parts.iter().map(|s| s.to_string()));

        if self.fullscreen {
            push(&["-fullscreen"]);
        } else {
            push(&["-res", &format!("{}x{}", self.width, self.height)]);
        }
        // No picture preset turns rays on, so off needs no saying.
        if self.rays != "off" {
            push(&["-rt", &self.rays]);
        }
        // The game asks Windows by itself, and its own menu outranks this.
        if !self.language.is_empty() {
            push(&["-lang", &self.language]);
        }
        if !self.nick.is_empty() {
            push(&["-name", &self.nick]);
        }
        let build: String = build.chars().filter(|c| c.is_ascii_alphanumeric() || *c == '.').take(15).collect();
        if !build.is_empty() {
            push(&["-build", &build]);
        }
        push(&["-launched"]);
        match start {
            Start::Menu => push(&["-menu"]),
            Start::Slot(n) => push(&["-slot", &n.to_string()]),
            Start::Host => {
                push(&["-menu", "-host", &format!("-{}", self.server_district)]);
                if !self.server_title.is_empty() {
                    push(&["-server", &self.server_title]);
                }
            }
            Start::Join { address, district } => {
                // A game too old to name its district opened the usual one.
                let d = if DISTRICTS.contains(&district.as_str()) { district } else { DISTRICTS[0] };
                push(&["-menu", "-join", &address.to_string(), &format!("-{d}")]);
            }
        }
        a
    }

    /// Puts a server at the head of the visited ones.
    pub fn visited(&mut self, address: &str, name: &str) {
        self.recent.retain(|r| r.address != address);
        self.recent.insert(0, Recent { address: address.into(), title: title(name) });
        self.recent.truncate(RECENT);
    }

    /// A missing or broken file is not an error: the player gets the defaults.
    pub fn load(path: &Path) -> Self {
        std::fs::read(path)
            .ok()
            .and_then(|b| serde_json::from_slice::<Settings>(&b).ok())
            .unwrap_or_default()
            .sanitized()
    }

    /// Written beside and renamed over, so a crash cannot leave half a file.
    pub fn save(&self, path: &Path) -> std::io::Result<()> {
        if let Some(dir) = path.parent() {
            std::fs::create_dir_all(dir)?;
        }
        let tmp = path.with_extension("tmp");
        std::fs::write(&tmp, serde_json::to_vec_pretty(self).expect("settings are plain data"))?;
        std::fs::rename(&tmp, path)
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn nothing_typed_by_hand_becomes_a_flag() {
        let s = Settings {
            language: "ru -shot 1".into(),
            nick: "-shot 1 Аня_7".into(),
            server_title: "-shot \"1\" двор - -host\\".into(),
            server_district: "times -shot 1".into(),
            ..Default::default()
        }
        .sanitized();
        assert_eq!(s.language, "");
        assert_eq!(s.nick, "shot1_7");
        assert_eq!(s.server_title, "shot 1 двор host");
        assert_eq!(s.server_district, "newyork");
        let a = s.args(&Start::Host, "0.2.0 -shot 1");
        assert_eq!(a.iter().filter(|x| x.starts_with("-shot")).count(), 0, "{a:?}");
        assert!(title(&"ж".repeat(90)).len() <= 63);
    }

    #[test]
    fn rays_are_asked_for_only_when_chosen() {
        let line = |rays: &str| Settings { rays: rays.into(), ..Default::default() }.sanitized().args(&Start::Menu, "").join(" ");
        assert!(!line("off").contains("-rt"));
        assert!(line("low").contains("-rt low"));
        assert!(line("high").contains("-rt high"));
        assert!(!line("high -shot 1").contains("-rt"));
        // Settings written by an older launcher, with fields that are gone.
        let old: Settings = serde_json::from_str(r#"{"quality":"low","character":"woman","msaa":2}"#).unwrap();
        assert_eq!(old, Settings::default());
    }

    #[test]
    fn addresses() {
        for ok in ["127.0.0.1", "192.168.1.5:27015", "my-pc.local"] {
            assert!(valid_address(ok), "{ok}");
        }
        for bad in ["", "a b", "host:0", "host:99999", "-lan", "h:1:2", "h/x"] {
            assert!(!valid_address(bad), "{bad}");
        }
    }

    #[test]
    fn every_way_to_begin() {
        let s = Settings { server_title: "Двор Бориса".into(), server_district: "times".into(), ..Default::default() }.sanitized();
        let line = |w: Start| s.args(&w, "0.2.0").join(" ");
        assert_eq!(line(Start::Menu), "-fullscreen -build 0.2.0 -launched -menu");
        assert!(line(Start::Host).ends_with("-menu -host -times -server Двор Бориса"));
        let join = |d: &str| line(Start::Join { address: "192.168.1.5:27015".parse().unwrap(), district: d.into() });
        assert!(join("village").ends_with("-menu -join 192.168.1.5:27015 -village"));
        assert!(join("").ends_with("-newyork"));
        assert_eq!(Start::again("-menu"), Some(Start::Menu));
        assert_eq!(Start::again("-slot 3"), Some(Start::Slot(3)));
        assert_eq!(Start::again("-slot 3 -shot 1"), None);
        assert_eq!(Start::again(""), None);
    }

    #[test]
    fn visited_servers_are_few_and_not_repeated() {
        let mut s = Settings::default();
        for i in 1..9 { s.visited(&format!("10.0.0.{i}:27015"), "x"); }
        s.visited("10.0.0.6:27015", "снова");
        assert_eq!(s.recent.len(), 5);
        assert_eq!(s.recent[0].title, "снова");
        assert_eq!(s.recent.iter().filter(|r| r.address == "10.0.0.6:27015").count(), 1);
    }

    #[test]
    fn the_game_speaks_the_launchers_language() {
        assert!(!Settings::default().args(&Start::Menu, "").contains(&"-lang".to_string()));
        let a = Settings { language: "en".into(), ..Default::default() }.sanitized().args(&Start::Menu, "");
        assert!(a.windows(2).any(|w| w == ["-lang", "en"]), "{a:?}");
    }

    #[test]
    fn a_broken_file_gives_the_defaults() {
        let d = tempfile::tempdir().unwrap();
        let p = d.path().join("s.json");
        std::fs::write(&p, "{ half").unwrap();
        assert_eq!(Settings::load(&p), Settings::default());
        let s = Settings { nick: "Boris".into(), ..Default::default() };
        s.save(&p).unwrap();
        assert_eq!(Settings::load(&p), s);
    }
}
