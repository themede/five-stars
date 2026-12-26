//! The settings the launcher and the game share.
//!
//! The game keeps them in `settings.txt` in its working folder, a word and a
//! number a line (src/game/Settings.h). That file is the only copy: the
//! launcher reads it, changes the lines it knows and leaves every other one -
//! keys, minimap, whatever a newer game adds - exactly as it was.
use serde::{Deserialize, Serialize};
use std::path::Path;

const HEADER: &str = "person-settings 1";
const QUALITY: [&str; 4] = ["low", "medium", "high", "ultra"];

/// What the game's own presets make of each option, and what an option is when
/// the file does not say. A test holds this against src/game/Settings.cpp.
const PRESETS: [(&str, [f64; 4], f64); 9] = [
    ("aa", [1.0, 1.0, 1.0, 1.0], 1.0),
    ("msaa", [0.0, 0.0, 1.0, 2.0], 2.0),
    ("shadows", [50.0, 80.0, 110.0, 140.0], 140.0),
    ("lampshadows", [0.0, 0.0, 1.0, 1.0], 1.0),
    ("ao", [0.0, 1.0, 2.0, 2.0], 2.0),
    ("reflections", [0.0, 0.0, 1.0, 1.0], 1.0),
    ("dof", [0.0, 1.0, 1.0, 1.0], 1.0),
    ("motionblur", [0.0, 40.0, 60.0, 60.0], 60.0),
    ("bloom", [1.0, 1.0, 1.0, 1.0], 1.0),
];

#[derive(Debug, Clone, PartialEq, Serialize, Deserialize)]
#[serde(rename_all = "camelCase")]
pub struct GameSettings {
    /// A preset, or "custom" once the player changed a part of it in the game.
    pub quality: String,
    pub vsync: bool,
    pub volume: u32,
}

fn value(text: &str, key: &str) -> Option<f64> {
    text.lines().rev().find_map(|l| {
        let (k, v) = l.trim().split_once(' ')?;
        if k != key { return None; }
        v.trim().parse::<f64>().ok().filter(|v| v.is_finite())
    })
}

fn put(text: &mut String, key: &str, v: f64) {
    let line = format!("{key} {v}");
    let mut found = false;
    let mut lines: Vec<String> = text.lines().map(|l| {
        if l.trim().split(' ').next() == Some(key) { found = true; line.clone() } else { l.to_string() }
    }).collect();
    if !found { lines.push(line); }
    *text = lines.join("\n") + "\n";
}

fn read(path: &Path) -> Option<String> {
    let text = String::from_utf8_lossy(&std::fs::read(path).ok()?).into_owned();
    text.lines().any(|l| l.trim_start().starts_with("person-settings ")).then_some(text)
}

fn write(path: &Path, text: &str) -> std::io::Result<()> {
    if let Some(dir) = path.parent() { std::fs::create_dir_all(dir)?; }
    let tmp = path.with_extension("launcher.tmp");
    std::fs::write(&tmp, text)?;
    std::fs::rename(&tmp, path)
}

impl GameSettings {
    fn of(text: &str) -> Self {
        let level = (0..4).find(|&q| PRESETS.iter().all(|(k, p, def)| value(text, k).unwrap_or(*def) == p[q]));
        GameSettings {
            quality: level.map_or("custom", |q| QUALITY[q]).into(),
            vsync: value(text, "vsync").unwrap_or(1.0) > 0.5,
            volume: value(text, "volume").unwrap_or(100.0).clamp(0.0, 100.0) as u32,
        }
    }

    pub fn load(path: &Path) -> Self { Self::of(&read(path).unwrap_or_default()) }

    pub fn save(&self, path: &Path) -> std::io::Result<()> {
        let mut text = read(path).unwrap_or_else(|| format!("{HEADER}\n"));
        // "custom" names no values: the ones in the file stay.
        if let Some(q) = QUALITY.iter().position(|q| *q == self.quality) {
            if Self::of(&text).quality != self.quality {
                for (k, p, _) in PRESETS { put(&mut text, k, p[q]); }
            }
        }
        put(&mut text, "vsync", self.vsync as u32 as f64);
        put(&mut text, "volume", self.volume.min(100) as f64);
        write(path, &text)
    }

    /// The first start with a launcher that shares the file: what the player had
    /// chosen in the older one is carried over, and never again after that.
    pub fn adopt(path: &Path, launcher_settings: &Path) {
        if path.exists() { return; }
        let old: serde_json::Value = std::fs::read(launcher_settings).ok()
            .and_then(|b| serde_json::from_slice(&b).ok()).unwrap_or_default();
        let quality = old["quality"].as_str().filter(|q| QUALITY.contains(q)).unwrap_or("high");
        let _ = GameSettings {
            quality: quality.into(),
            vsync: old["vsync"].as_bool().unwrap_or(true),
            volume: old["volume"].as_u64().unwrap_or(100).min(100) as u32,
        }.save(path);
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn the_presets_are_the_games_own() {
        let source = include_str!("../../../src/game/Settings.cpp");
        let graded: Vec<&str> = source.lines().filter(|l| l.contains(").presets(")).collect();
        assert_eq!(graded.len(), PRESETS.len(), "the game grades other options now");
        for (key, preset, _) in PRESETS {
            let line = graded.iter().find(|l| l.contains(&format!("\"{key}\""))).unwrap_or_else(|| panic!("{key}"));
            let list = line.split(").presets(").nth(1).unwrap().split(')').next().unwrap();
            let game: Vec<f64> = list.split(',').map(|v| v.trim().parse().unwrap()).collect();
            assert_eq!(game, preset, "{key}");
        }
        // With no file the game stands on its top preset.
        assert_eq!(GameSettings::of("").quality, "ultra");
    }

    #[test]
    fn everything_else_in_the_file_stays() {
        let d = tempfile::tempdir().unwrap();
        let p = d.path().join("player/settings.txt");
        GameSettings { quality: "low".into(), vsync: false, volume: 35 }.save(&p).unwrap();
        assert_eq!(GameSettings::load(&p), GameSettings { quality: "low".into(), vsync: false, volume: 35 });

        std::fs::write(&p, "person-settings 1\nfov 62\nvolume 80\nshadows 90\nkey jump 70\n").unwrap();
        let mut s = GameSettings::load(&p);
        assert_eq!((s.quality.as_str(), s.volume), ("custom", 80));
        s.volume = 20;
        s.save(&p).unwrap();
        let text = std::fs::read_to_string(&p).unwrap();
        assert!(text.contains("fov 62\nvolume 20\nshadows 90\nkey jump 70\n"), "{text}");
        assert!(!text.contains("msaa"), "a custom picture is not touched: {text}");
        s.quality = "medium".into();
        s.save(&p).unwrap();
        assert_eq!(GameSettings::load(&p).quality, "medium");
        assert!(std::fs::read_to_string(&p).unwrap().contains("key jump 70"));
    }

    #[test]
    fn an_older_launchers_choice_is_adopted_once() {
        let d = tempfile::tempdir().unwrap();
        let (p, old) = (d.path().join("settings.txt"), d.path().join("settings.json"));
        std::fs::write(&old, r#"{"quality":"medium","volume":40,"vsync":false}"#).unwrap();
        GameSettings::adopt(&p, &old);
        assert_eq!(GameSettings::load(&p), GameSettings { quality: "medium".into(), vsync: false, volume: 40 });
        std::fs::write(&old, r#"{"quality":"low"}"#).unwrap();
        GameSettings::adopt(&p, &old);
        assert_eq!(GameSettings::load(&p).quality, "medium");
    }
}
