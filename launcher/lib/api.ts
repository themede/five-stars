import { Channel, invoke, isTauri } from "@tauri-apps/api/core";
import { listen } from "@tauri-apps/api/event";
import { getCurrentWindow } from "@tauri-apps/api/window";
import { open } from "@tauri-apps/plugin-dialog";

export type District = "newyork" | "times" | "village";
/** Kept in the game's own file: its menu and this window change the same thing. */
export type GameSettings = { quality: "low" | "medium" | "high" | "ultra" | "custom"; vsync: boolean; volume: number };
/** A city open on the local network. No district or title: an older game. */
export type Server = {
  address: string; title: string; host: string; players: number; most: number;
  district: District | ""; build: string; ping: number; here: boolean;
};
export type Settings = {
  language: "" | "en" | "ru";
  fullscreen: boolean; width: number; height: number;
  rays: "off" | "low" | "high";
  nick: string;
  serverTitle: string; serverDistrict: District; recent: { address: string; title: string }[];
  minimize: boolean; source: string; installDir: string; customExe: string;
};
export type Release = { version: string; date: string; notes: string[]; download: number; unpacked: number };
export type Snapshot = {
  settings: Settings; installed: Release | null; customOk: boolean; running: boolean; game: GameSettings; address: string;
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
  saveGame(g: GameSettings): Promise<GameSettings>;
  servers(): Promise<Server[]>;
  host(): Promise<void>;
  join(address: string): Promise<Settings>;
  check(): Promise<Release>;
  install(tell: (p: Progress) => void): Promise<Release>;
  verify(tell: (p: Progress) => void): Promise<string[]>;
  cancel(): Promise<void>;
  uninstall(): Promise<void>;
  play(): Promise<void>;
  openFolder(which: "game" | "player"): Promise<void>;
  onExit(f: (code: number, seconds: number) => void): () => void;
  /** The game started itself again, alone: whatever server it had is shut. */
  onAgain(f: () => void): () => void;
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
  saveGame: (game) => invoke("save_game_settings", { game }),
  servers: () => invoke("find_servers"),
  host: () => invoke("host_server"),
  join: (address) => invoke("join_server", { address }),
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
  onAgain: (f) => {
    const off = listen("game-again", f);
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
