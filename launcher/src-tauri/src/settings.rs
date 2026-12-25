//! What the player chose, and the command line it turns into.
use serde::{Deserialize, Serialize};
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
    pub quality: String,
    /// Ray tracing: off, low or high.
    pub rays: String,
    pub msaa: u32,
    pub vsync: bool,
    pub volume: u32,

    pub nick: String,
    pub character: String,
    pub district: String,
    pub time: String,
    pub weather: String,
    pub resume: bool,

    pub online: String,
    pub address: String,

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
            quality: "high".into(),
            rays: "off".into(),
            msaa: 4,
            vsync: true,
            volume: 100,
            nick: String::new(),
            character: "man".into(),
            district: "times".into(),
            time: "day".into(),
            weather: "auto".into(),
            resume: false,
            online: "solo".into(),
            address: String::new(),
            minimize: true,
            source: DEFAULT_SOURCE.into(),
            install_dir: String::new(),
            custom_exe: String::new(),
        }
    }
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
        one_of(&mut self.quality, &["high", "low", "medium", "ultra"]);
        one_of(&mut self.rays, &["off", "low", "high"]);
        one_of(&mut self.character, &["man", "woman"]);
        one_of(&mut self.district, &["times", "village"]);
        one_of(&mut self.time, &["day", "night"]);
        one_of(
            &mut self.weather,
            &["auto", "clear", "cloudy", "overcast", "fog", "rain", "storm", "snow", "blizzard"],
        );
        one_of(&mut self.online, &["solo", "host", "lan", "join"]);
        if ![1, 2, 4].contains(&self.msaa) {
            self.msaa = 4;
        }
        self.width = self.width.clamp(640, 16384);
        self.height = self.height.clamp(360, 16384);
        self.volume = self.volume.min(100);
        // The game keeps fifteen characters of a name and splits on spaces.
        self.nick = self.nick.chars().filter(|c| c.is_ascii_alphanumeric() || *c == '_').take(15).collect();
        self.address = self.address.trim().to_string();
        self.source = self.source.trim().to_string();
        if self.source.is_empty() {
            self.source = DEFAULT_SOURCE.into();
        }
        self
    }

    pub fn args(&self, has_save: bool) -> Vec<String> {
        let mut a: Vec<String> = Vec::new();
        let mut push = |parts: &[&str]| a.extend(parts.iter().map(|s| s.to_string()));

        if self.fullscreen {
            push(&["-fullscreen"]);
        } else {
            push(&["-res", &format!("{}x{}", self.width, self.height)]);
        }
        push(&["-quality", &self.quality, "-msaa", &self.msaa.to_string()]);
        // No picture preset turns rays on, so off needs no saying.
        if self.rays != "off" {
            push(&["-rt", &self.rays]);
        }
        push(&["-volume", &self.volume.to_string()]);
        // The game asks Windows by itself, and its own menu outranks this.
        if !self.language.is_empty() {
            push(&["-lang", &self.language]);
        }
        if !self.vsync {
            push(&["-novsync"]);
        }
        if !self.nick.is_empty() {
            push(&["-name", &self.nick]);
        }
        // A save brings its own place, hour, weather and character with it.
        if self.resume && has_save {
            push(&["-load"]);
        } else {
            push(&[if self.character == "woman" { "-woman" } else { "-man" }]);
            push(&[if self.district == "village" { "-village" } else { "-times" }]);
            if self.time == "night" {
                push(&["-night"]);
            }
            if self.weather != "auto" {
                push(&[&format!("-{}", self.weather)]);
            }
        }
        match self.online.as_str() {
            "host" => push(&["-host"]),
            "lan" => push(&["-lan"]),
            "join" if valid_address(&self.address) => push(&["-join", &self.address]),
            _ => {}
        }
        a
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
            weather: "rain -shot 1".into(),
            online: "join".into(),
            address: "-host".into(),
            msaa: 64,
            ..Default::default()
        }
        .sanitized();
        assert_eq!(s.language, "");
        assert_eq!(s.nick, "shot1_7");
        assert_eq!(s.weather, "auto");
        assert_eq!(s.msaa, 4);
        let a = s.args(false);
        assert!(!a.iter().any(|x| x == "-join" || x == "-host" || x == "-shot"), "{a:?}");
    }

    #[test]
    fn rays_are_asked_for_only_when_chosen() {
        let line = |rays: &str| Settings { rays: rays.into(), ..Default::default() }.sanitized().args(false).join(" ");
        assert!(!line("off").contains("-rt"));
        assert!(line("low").contains("-rt low"));
        assert!(line("high").contains("-rt high"));
        assert!(!line("high -shot 1").contains("-rt"));
        // Settings written before the switch existed.
        let old: Settings = serde_json::from_str(r#"{"quality":"low"}"#).unwrap();
        assert_eq!(old.rays, "off");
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
    fn a_save_replaces_the_starting_place() {
        let s = Settings { resume: true, time: "night".into(), ..Default::default() };
        assert!(s.args(true).contains(&"-load".to_string()));
        assert!(!s.args(true).contains(&"-night".to_string()));
        assert!(s.args(false).contains(&"-night".to_string()));
    }

    #[test]
    fn the_game_speaks_the_launchers_language() {
        assert!(!Settings::default().args(false).contains(&"-lang".to_string()));
        let a = Settings { language: "en".into(), ..Default::default() }.sanitized().args(false);
        assert!(a.windows(2).any(|w| w == ["-lang", "en"]), "{a:?}");
    }

    #[test]
    fn a_broken_file_gives_the_defaults() {
        let d = tempfile::tempdir().unwrap();
        let p = d.path().join("s.json");
        std::fs::write(&p, "{ half").unwrap();
        assert_eq!(Settings::load(&p), Settings::default());
        let s = Settings { volume: 40, ..Default::default() };
        s.save(&p).unwrap();
        assert_eq!(Settings::load(&p), s);
    }
}
