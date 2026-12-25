import { Channel, invoke, isTauri } from "@tauri-apps/api/core";
import { listen } from "@tauri-apps/api/event";
import { getCurrentWindow } from "@tauri-apps/api/window";
import { open } from "@tauri-apps/plugin-dialog";

export type Settings = {
  language: "" | "en" | "ru";
  fullscreen: boolean; width: number; height: number;
  quality: "low" | "medium" | "high" | "ultra";
  rays: "off" | "low" | "high";
  msaa: number; vsync: boolean; volume: number;
  nick: string; character: "man" | "woman"; district: "times" | "village";
  time: "day" | "night"; weather: string; resume: boolean;
  online: "solo" | "host" | "lan" | "join"; address: string;
  minimize: boolean; source: string; installDir: string; customExe: string;
};
export type Release = { version: string; date: string; notes: string[]; download: number; unpacked: number };
export type Snapshot = {
  settings: Settings; installed: Release | null; customOk: boolean; running: boolean; hasSave: boolean;
  gameDir: string; userDir: string; resolutions: [number, number][]; rayTracing: boolean; launcher: string;
};
export type Progress = { stage: "download" | "verify" | "unpack" | "check"; done: number; total: number; perSecond: number };
export type Failure = { code: string; detail: string };

export function asFailure(e: unknown): Failure {
  if (e && typeof e === "object" && "code" in e) return e as Failure;
  return { code: "unknown", detail: String(e) };
}

export interface Api {
  snapshot(): Promise<Snapshot>;
  save(s: Settings): Promise<Settings>;
  check(): Promise<Release>;
  install(tell: (p: Progress) => void): Promise<Release>;
  verify(tell: (p: Progress) => void): Promise<string[]>;
  cancel(): Promise<void>;
  uninstall(): Promise<void>;
  play(): Promise<void>;
  openFolder(which: "game" | "player"): Promise<void>;
  onExit(f: (code: number, seconds: number) => void): () => void;
  pickProgram(): Promise<string | null>;
  pickFolder(): Promise<string | null>;
  pickManifest(): Promise<string | null>;
  minimize(): void;
  close(): void;
}

const withProgress = <T,>(command: string, tell: (p: Progress) => void) => {
  const progress = new Channel<Progress>();
  progress.onmessage = tell;
  return invoke<T>(command, { progress });
};

const real: Api = {
  snapshot: () => invoke("snapshot"),
  save: (settings) => invoke("save_settings", { settings }),
  check: () => invoke("check_release"),
  install: (tell) => withProgress("install_game", tell),
  verify: (tell) => withProgress("verify_game", tell),
  cancel: () => invoke("cancel"),
  uninstall: () => invoke("uninstall_game"),
  play: () => invoke("play"),
  openFolder: (which) => invoke("open_folder", { which }),
  onExit: (f) => {
    const off = listen<[number, number]>("game-exit", (e) => f(e.payload[0], e.payload[1]));
    return () => void off.then((stop) => stop());
  },
  pickProgram: () => open({ multiple: false, filters: [{ name: "person.exe", extensions: ["exe"] }] }),
  pickFolder: () => open({ directory: true }),
  pickManifest: () => open({ multiple: false, filters: [{ name: "manifest.json", extensions: ["json"] }] }),
  minimize: () => void getCurrentWindow().minimize(),
  close: () => void getCurrentWindow().close(),
};

export async function loadApi(): Promise<Api> {
  if (isTauri()) return real;
  // `npm run dev` in an ordinary browser: the same window over made-up data.
  if (process.env.NODE_ENV === "development") return (await import("./mock")).mock();
  throw new Error("The launcher runs inside its own window");
}
