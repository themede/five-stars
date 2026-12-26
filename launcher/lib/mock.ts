// Stands in for the Rust side while the page is open in a browser.
// ?state=new | none | update | ready (default), and &servers=0 for an empty network
import type { Api, GameSettings, Release, Server, Settings } from "./api";

const wait = (ms: number) => new Promise((r) => setTimeout(r, ms));

export function mock(): Api {
  const state = new URLSearchParams(location.search).get("state") ?? "ready";
  const release: Release = {
    version: "0.2.0", date: "2026-12-24", download: 268_000_000, unpacked: 301_000_000,
    notes: ["A sample note | Пример списка изменений", "The second one | Вторая строка примера", "The third is long enough to need a second line in the card on the first page of the window | Третья строка длинная, чтобы в карточке на первой странице окна ей понадобилась вторая строка", "The fourth is only in the full list | Четвёртая видна только в полном списке"],
  };
  let installed: Release | null = state === "ready" ? release : state === "update" ? { ...release, version: "0.1.0" } : null;
  let settings: Settings = {
    language: "",
    fullscreen: true, width: 1920, height: 1080, rays: "off", nick: "",
    serverTitle: "", serverDistrict: "newyork", recent: [{ address: "192.168.1.31:27015", title: "Ночной город" }, { address: "192.168.1.8:27015", title: "Marta" }],
    minimize: true, source: "https://example.com/manifest.json", installDir: "", customExe: "",
  };
  let game: GameSettings = { quality: "high", vsync: true, volume: 100 };
  const empty = new URLSearchParams(location.search).get("servers") === "0";
  const others: Server[] = empty ? [] : [
    { address: "192.168.1.31:27015", title: "Ночной город", host: "Marta", players: 3, most: 8, district: "newyork", build: "0.2.0", ping: 4, here: false },
    { address: "192.168.1.44:27015", title: "", host: "Oleg", players: 8, most: 8, district: "times", build: "0.2.0", ping: 6, here: false },
    { address: "192.168.1.50:27015", title: "Beach only", host: "Kim", players: 1, most: 8, district: "village", build: "0.1.0", ping: 11, here: false },
  ];
  let open = false;
  let stopped = false;
  let exit: (code: number, seconds: number) => void = () => {};
  return {
    snapshot: async () => ({
      settings, installed, customOk: settings.customExe !== "", running: false, game, address: "192.168.1.5:27015",
      gameDir: "C:\\Games\\Five Stars", userDir: "C:\\Games\\player",
      resolutions: [[2560, 1440], [1920, 1080], [1600, 900], [1280, 720]], rayTracing: state !== "none", launcher: "dev",
    }),
    save: async (s) => (settings = s),
    saveGame: async (g) => (game = g),
    servers: async () => {
      await wait(500);
      return open ? [...others, { address: "192.168.1.5:27015", title: settings.serverTitle, host: "Boris", players: 1, most: 8, district: settings.serverDistrict, build: "0.2.0", ping: 0, here: true }] : others;
    },
    host: async () => { open = true; setTimeout(() => { open = false; exit(0, 9); }, 9000); },
    join: async (address) => {
      await wait(600);
      if (!others.some((s) => s.address === address || s.address === address + ":27015")) throw { code: "no_answer", detail: address };
      setTimeout(() => exit(0, 3), 3000);
      return (settings = { ...settings, recent: [{ address, title: others.find((s) => s.address.startsWith(address))?.title || address }, ...settings.recent.filter((r) => r.address !== address)] });
    },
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
    onAgain: () => () => {},
    onExit: (f) => { exit = f; return () => {}; },
    pickProgram: async () => "C:\\projects\\person\\build\\person.exe",
    pickFolder: async () => "D:\\Games",
    pickManifest: async () => "D:\\release\\manifest.json",
    minimize: () => {}, close: () => {},
  };
}
