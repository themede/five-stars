// Stands in for the Rust side while the page is open in a browser.
// ?state=new | none | update | ready (default)
import type { Api, Release, Settings } from "./api";

const wait = (ms: number) => new Promise((r) => setTimeout(r, ms));

export function mock(): Api {
  const state = new URLSearchParams(location.search).get("state") ?? "ready";
  const release: Release = {
    version: "0.2.0", date: "2026-12-24", download: 268_000_000, unpacked: 301_000_000,
    notes: ["A sample note | Пример списка изменений", "The second one | Вторая строка примера"],
  };
  let installed: Release | null = state === "ready" ? release : state === "update" ? { ...release, version: "0.1.0" } : null;
  let settings: Settings = {
    language: "",
    fullscreen: true, width: 1920, height: 1080, quality: "high", rays: "off", msaa: 4, vsync: true, volume: 100, nick: "",
    character: "man", district: "times", time: "day", weather: "auto", resume: false, online: "solo", address: "",
    minimize: true, source: "https://example.com/manifest.json", installDir: "", customExe: "",
  };
  let stopped = false;
  let exit: (code: number, seconds: number) => void = () => {};
  return {
    snapshot: async () => ({
      settings, installed, customOk: settings.customExe !== "", running: false, hasSave: state !== "none",
      gameDir: "C:\\Games\\Five Stars", userDir: "C:\\Games\\player",
      resolutions: [[2560, 1440], [1920, 1080], [1600, 900], [1280, 720]], rayTracing: state !== "none", launcher: "dev",
    }),
    save: async (s) => (settings = s),
    check: async () => {
      await wait(400);
      if (state === "none") throw { code: "not_published", detail: "404" };
      return release;
    },
    install: async (tell) => {
      stopped = false;
      for (let i = 0; i <= 100; i++) {
        if (stopped) throw { code: "cancelled", detail: "" };
        tell({ stage: "download", done: release.download * i / 100, total: release.download, perSecond: 21_000_000 });
        await wait(90);
      }
      return (installed = release);
    },
    verify: async (tell) => {
      for (let i = 0; i <= 20; i++) { tell({ stage: "check", done: i, total: 20, perSecond: 0 }); await wait(40); }
      return [];
    },
    cancel: async () => { stopped = true; },
    uninstall: async () => { installed = null; },
    play: async () => { setTimeout(() => exit(0, 3), 3000); },
    openFolder: async () => {},
    onExit: (f) => { exit = f; return () => {}; },
    pickProgram: async () => "C:\\projects\\person\\build\\person.exe",
    pickFolder: async () => "D:\\Games",
    pickManifest: async () => "D:\\release\\manifest.json",
    minimize: () => {}, close: () => {},
  };
}
