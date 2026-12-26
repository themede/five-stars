"use client";
import { ChevronRight, FolderOpen, Minus, Play, X } from "lucide-react";
import { useCallback, useEffect, useRef, useState } from "react";
import { asFailure, loadApi, type Api, type Failure, type Progress, type GameSettings, type Release, type Server, type Settings, type Snapshot } from "@/lib/api";
import { bytes, day, explain, left, stages } from "@/lib/text";
import { note, t, useLanguage } from "@/lib/lang";
import { Backdrop } from "./backdrop";
import { Choice, Row, Stars, Switch } from "./controls";
import { Servers } from "./servers";

type View = "play" | "servers" | "settings" | "files";
type Notice = { text: string; bad: boolean; detail?: string };

/** How often the network is asked who is there, while anybody is looking. */
const LOOK = 4000;

export default function Launcher() {
  const [api, setApi] = useState<Api | null>(null);
  const [snap, setSnap] = useState<Snapshot | null>(null);
  const [settings, setSettings] = useState<Settings | null>(null);
  const [release, setRelease] = useState<Release | null>(null);
  const [checkFailed, setCheckFailed] = useState<Failure | null>(null);
  const [checking, setChecking] = useState(true);
  const [view, setView] = useState<View>("play");
  const [developer, setDeveloper] = useState(false);
  const [job, setJob] = useState<Progress | null>(null);
  const [running, setRunning] = useState(false);
  const [game, setGame] = useState<GameSettings | null>(null);
  const [servers, setServers] = useState<Server[] | null>(null);
  const [hosting, setHosting] = useState(false);
  const [joining, setJoining] = useState("");
  const [notice, setNotice] = useState<Notice | null>(null);

  const fail = useCallback((e: unknown) => {
    const f = asFailure(e);
    if (f.code !== "cancelled") setNotice({ text: explain(f), bad: true, detail: f.detail });
  }, []);

  const refresh = useCallback(async (a: Api) => {
    const s = await a.snapshot();
    setSnap(s);
    setGame(s.game);
    return s;
  }, []);

  const check = useCallback(async (a: Api) => {
    setChecking(true);
    try { setRelease(await a.check()); setCheckFailed(null); }
    catch (e) { setRelease(null); setCheckFailed(asFailure(e)); }
    finally { setChecking(false); }
  }, []);

  useEffect(() => {
    let off = () => {}, offAgain = () => {};
    loadApi().then(async (a) => {
      setApi(a);
      // Asked once: later on, an answer on its way could be older than the next start.
      const first = await refresh(a);
      setSettings(first.settings);
      setRunning(first.running);
      offAgain = a.onAgain(() => setHosting(false));
      off = a.onExit((code) => {
        setRunning(false);
        setHosting(false);
        if (code !== 0) setNotice({ text: t("Игра закрылась с ошибкой (код {}).", code), bad: true });
        void refresh(a);
      });
      void check(a);
    }).catch(fail);
    return () => { off(); offAgain(); };
  }, [check, fail, refresh]);

  // The list keeps itself fresh, on the pages that show it.
  const looking = view === "play" || view === "servers";
  useEffect(() => {
    if (!api || !looking) return;
    let on = true, timer: ReturnType<typeof setTimeout>;
    // One lost answer on a busy network is not a closed server; two are.
    let missed = new Set<string>();
    const look = async () => {
      if (!document.hidden) {
        try {
          const found = await api.servers();
          const there = new Set(found.map((s) => s.address)), once = missed;
          missed = new Set();
          if (on) setServers((old) => {
            const late = (old ?? []).filter((s) => !s.here && !there.has(s.address) && !once.has(s.address));
            late.forEach((s) => missed.add(s.address));
            return [...found, ...late].sort((a, b) => a.address.localeCompare(b.address));
          });
        } catch { if (on) setServers((old) => old ?? []); }
      }
      if (on) timer = setTimeout(look, LOOK);
    };
    void look();
    return () => { on = false; clearTimeout(timer); };
  }, [api, looking]);

  // Settings save themselves. Changes made close together go as one write, and
  // whatever needs them - starting the game above all - waits for it.
  const waiting = useRef<{ next: Settings; timer: ReturnType<typeof setTimeout> } | null>(null);
  const flush = useCallback(async () => {
    if (!waiting.current || !api) return;
    clearTimeout(waiting.current.timer);
    const { next } = waiting.current;
    waiting.current = null;
    await api.save(next);
  }, [api]);
  const change = useCallback((patch: Partial<Settings>) => {
    setSettings((old) => {
      if (!old) return old;
      const next = { ...old, ...patch };
      if (waiting.current) clearTimeout(waiting.current.timer);
      waiting.current = { next, timer: setTimeout(() => void flush().catch(fail), 250) };
      return next;
    });
  }, [flush, fail]);
  // The game's own settings go into its file; a slider sends one write at the end.
  const gameTimer = useRef<ReturnType<typeof setTimeout> | null>(null);
  const gameNext = useRef<GameSettings | null>(null);
  const flushGame = useCallback(async () => {
    if (gameTimer.current) clearTimeout(gameTimer.current);
    const next = gameNext.current;
    gameNext.current = null;
    if (next && api) setGame(await api.saveGame(next));
  }, [api]);
  const changeGame = (patch: Partial<GameSettings>) => {
    if (!game) return;
    gameNext.current = { ...game, ...gameNext.current, ...patch };
    setGame(gameNext.current);
    if (gameTimer.current) clearTimeout(gameTimer.current);
    gameTimer.current = setTimeout(() => void flushGame().catch(fail), 250);
  };
  /** For the fields that decide where the game is: saved at once, then re-read. */
  const relocate = useCallback(async (patch: Partial<Settings>) => {
    if (!api || !settings) return;
    try {
      await flush();
      setSettings(await api.save({ ...settings, ...patch }));
      await refresh(api);
      if (patch.source !== undefined) await check(api);
    } catch (e) { fail(e); }
  }, [api, settings, flush, refresh, check, fail]);

  const language = useLanguage(settings?.language ?? "");
  if (!api || !snap || !settings || !game) return <main className="shell" data-view="play">{notice && <p className="toast bad">{notice.text}</p>}</main>;

  const own = settings.customExe !== "";
  const outdated = !own && snap.installed && release && release.version !== snap.installed.version;
  const canPlay = own ? snap.customOk : snap.installed !== null;
  const run = async (work: () => Promise<void>, stage: Progress["stage"]) => {
    setNotice(null);
    setJob({ stage, done: 0, total: 1, perSecond: 0 });
    try { await flush(); await work(); } catch (e) { fail(e); }
    // First what there is now: otherwise "Install" is back for a moment after installing.
    await refresh(api).catch(fail);
    setJob(null);
  };
  const install = () => run(async () => { setRelease(await api.install(setJob)); setNotice({ text: t("Игра установлена."), bad: false }); }, "download");
  const verify = () => run(async () => {
    const broken = await api.verify(setJob);
    setNotice(broken.length
      ? { text: t("Повреждено файлов: {}. Нажмите «Переустановить», сохранения останутся.", broken.length), bad: true, detail: broken.slice(0, 8).join("\n") }
      : { text: t("Все файлы на месте."), bad: false });
  }, "check");
  const start = async (work: () => Promise<Settings | void>, host = false) => {
    setNotice(null);
    setRunning(true);
    setHosting(host);
    try {
      await flush(); await flushGame();
      const changed = await work();
      if (changed) setSettings(changed);
    } catch (e) { setRunning(false); setHosting(false); fail(e); }
  };
  const play = () => start(() => api.play());
  const join = async (address: string) => {
    setJoining(address);
    await start(() => api.join(address));
    setJoining("");
  };
  const near = (servers ?? []).filter((s) => !s.here);
  // What came with the newest build; without a connection, with the one that is here.
  const news = release ?? snap.installed;

  return (
    <main className="shell" data-view={view}>
      <Backdrop still={view !== "play" || running} />
      <header data-tauri-drag-region>
        <div className="brand" data-tauri-drag-region>Five Stars</div>
        <nav aria-label={t("Разделы")}>
          {([["play", "Играть"], ["servers", "Серверы"], ["settings", "Настройки"], ["files", "Файлы"]] as const).map(([v, text]) => (
            <button key={v} aria-current={view === v ? "page" : undefined} onClick={() => setView(v)}>{t(text)}</button>
          ))}
        </nav>
        <div className="window-buttons">
          <button aria-label={t("Свернуть")} onClick={api.minimize}><Minus size={16} /></button>
          <button aria-label={t("Закрыть")} className="close" onClick={api.close}><X size={16} /></button>
        </div>
      </header>

      {view === "play" && (
        <section className="play">
          <div className="start">
            <h1>{t("Город ждёт")}</h1>
            <p className="lead">{t("Район, персонажа и сохранение вы выберете в самой игре.")}</p>
          </div>

          <div className="cards">
            <button className="near" onClick={() => setView("servers")}>
              <span className={near.length ? "dot live" : "dot"} />
              <span>
                <strong>{t("Играть вместе")}</strong>
                <span>{near.length ? t("Открыто серверов рядом: {}", near.length) : t("Создайте сервер или найдите чужой в своей сети")}</span>
              </span>
              <ChevronRight size={20} />
            </button>
            {news && news.notes.length > 0 && (
              <section className="fresh" aria-label={t("Что нового в {}", news.version)}>
                <header><strong>{t("Что нового в {}", news.version)}</strong>{news.date && <time dateTime={news.date}>{day(news.date)}</time>}</header>
                <ul>{news.notes.slice(0, 3).map((n) => <li key={n}>{note(n)}</li>)}</ul>
                {news.notes.length > 3 && <button onClick={() => setView("files")}>{t("Все изменения")}</button>}
              </section>
            )}
          </div>

          <div className="action">
            {job ? (
              <>
                <Stars part={job.total ? job.done / job.total : 0} />
                <div className="status">
                  <strong>{t(stages[job.stage])}</strong>
                  <span>{job.stage === "download" && job.total > 1 ? `${t("{} из {}", bytes(job.done), bytes(job.total))}  ${left(job)}` : `${Math.floor(100 * job.done / (job.total || 1))}%`}</span>
                </div>
                <button className="quiet" onClick={() => void api.cancel()}>{t("Остановить")}</button>
              </>
            ) : (
              <>
                {canPlay ? (
                  <button className="primary" disabled={running} onClick={play}><Play size={20} fill="currentColor" />{running ? t("Игра запущена") : t("Играть")}</button>
                ) : (
                  <button className="primary" disabled={!release || own} onClick={install}>{checking ? t("Ищем сборку") : t("Установить")}</button>
                )}
                {outdated && <button className="quiet" disabled={running} onClick={install}>{t("Обновить до {}", release.version)}</button>}
                <div className="status">
                  {own ? (
                    <><strong>{t("Своя сборка")}</strong><span className="path">{snap.customOk ? settings.customExe : t("Файл не найден. Выберите его заново: «Файлы», «Для разработчика».")}</span></>
                  ) : snap.installed ? (
                    <><strong>{t("Версия {}", snap.installed.version)}</strong><span>{outdated ? t("Обновление весит {}", bytes(release.download)) : release ? t("Обновлений нет") : checkFailed && checkFailed.code !== "not_published" ? t("Не удалось проверить обновления") : ""}</span></>
                  ) : release ? (
                    <><strong>{t("Версия {}", release.version)}</strong><span>{t("Скачать {}, на диске займёт {}", bytes(release.download), bytes(release.unpacked))}</span></>
                  ) : checkFailed ? (
                    <><strong>{t("Игра не установлена")}</strong><span>{checkFailed.code === "network" ? t("Нет связи с сервером. Проверьте интернет.") : explain(checkFailed)}</span></>
                  ) : null}
                </div>
                {!canPlay && !release && !checking && <button className="quiet" onClick={() => { setDeveloper(true); setView("files"); }}>{t("Указать сборку")}</button>}
              </>
            )}
          </div>
        </section>
      )}

      {view === "servers" && (
        <Servers {...{ servers, settings, change, relocate, canPlay, running, hosting, joining, join, fail }} busy={job !== null}
          address={snap.address} version={own ? "" : snap.installed?.version ?? ""}
          host={() => start(() => api.host(), true)} toPlay={() => setView("play")} />
      )}

      {view === "settings" && (
        <section className="page">
          <Row label={language === "ru" ? "Язык · Language" : "Language · Язык"}><Choice label={t("Язык")} value={language} onChange={(v) => { setNotice(null); change({ language: v }); }} options={[["en", "English"], ["ru", "Русский"]]} /></Row>

          <h2>{t("Экран")}</h2>
          <Row label={t("Режим")}><Choice label={t("Режим")} value={settings.fullscreen ? "full" : "window"} onChange={(v) => change({ fullscreen: v === "full" })} options={[["full", t("Во весь экран")], ["window", t("В окне")]]} /></Row>
          {!settings.fullscreen && (
            <Row label={t("Размер окна")}>
              <select aria-label={t("Размер окна")} value={`${settings.width}x${settings.height}`} onChange={(e) => { const [width, height] = e.target.value.split("x").map(Number); change({ width, height }); }}>
                {[...new Set([...snap.resolutions.map((r) => r.join("x")), `${settings.width}x${settings.height}`])].map((r) => <option key={r} value={r}>{r.replace("x", " × ")}</option>)}
              </select>
            </Row>
          )}
          <Row label={t("Вертикальная синхронизация")} hint={t("Убирает разрывы кадра и держит частоту монитора")}><Switch label={t("Вертикальная синхронизация")} value={game.vsync} disabled={running} onChange={(vsync) => changeGame({ vsync })} /></Row>

          <h2>{t("Графика")}</h2>
          <Row label={t("Качество")} hint={running ? t("Пока игра запущена, меняйте это в её меню") : { low: t("Без отражений и мягких теней: для слабых видеокарт"), medium: t("Мягкие тени в углах и глубина резкости"), high: t("Отражения на мокром асфальте и тени от ламп"), ultra: t("Всё сразу, с самыми дальними тенями и гладкими краями"), custom: t("Настроено по частям в меню игры") }[game.quality]}>
            <Choice label={t("Качество")} value={game.quality} disabled={running} onChange={(quality) => changeGame({ quality })} options={[["low", t("Низкое")], ["medium", t("Среднее")], ["high", t("Высокое")], ["ultra", t("Ультра")], ...(game.quality === "custom" ? [["custom", t("Своё")] as const] : [])]} />
          </Row>
          <Row label={t("Трассировка лучей RTX")} hint={!snap.rayTracing ? t("Недоступно: видеокарта или драйвер не умеют лучи") : { off: t("Тени и отражения рисуются обычным способом"), low: t("Настоящие тени и отражения, видно и то, что за кадром"), high: t("Ещё затенение углов и отражённый свет: для мощных видеокарт") }[settings.rays]}>
            <Choice label={t("Трассировка лучей RTX")} value={snap.rayTracing ? settings.rays : "off"} disabled={!snap.rayTracing} onChange={(rays) => change({ rays })} options={[["off", t("Выкл.")], ["low", t("Низкая")], ["high", t("Высокая")]]} />
          </Row>

          <h2>{t("Звук и игрок")}</h2>
          <Row label={t("Громкость")}><input type="range" aria-label={t("Громкость")} min={0} max={100} step={5} disabled={running} value={game.volume} style={{ "--part": `${game.volume}%` } as React.CSSProperties} onChange={(e) => changeGame({ volume: Number(e.target.value) })} /><output>{game.volume}%</output></Row>
          <Row label={t("Имя в сети")} hint={t("До 15 латинских букв, цифр и _")}><input type="text" aria-label={t("Имя в сети")} maxLength={15} spellCheck={false} placeholder={t("Имя Windows")} value={settings.nick} onChange={(e) => change({ nick: e.target.value.replace(/[^A-Za-z0-9_]/g, "") })} /></Row>
          <Row label={t("Сворачивать лаунчер во время игры")}><Switch label={t("Сворачивать лаунчер во время игры")} value={settings.minimize} onChange={(minimize) => change({ minimize })} /></Row>
        </section>
      )}

      {view === "files" && (
        <Files {...{ api, snap, settings, release, busy: job !== null || running, job, install, verify, relocate, fail, developer, setDeveloper }}
          check={() => check(api)} checking={checking}
          uninstall={() => run(async () => { await api.uninstall(); setNotice({ text: t("Игра удалена. Сохранения и снимки остались."), bad: false }); }, "check")} />
      )}

      {notice && (
        <div className={notice.bad ? "toast bad" : "toast"} role={notice.bad ? "alert" : "status"}>
          <span title={notice.detail}>{notice.text}</span>
          <button aria-label={t("Скрыть")} onClick={() => setNotice(null)}><X size={16} /></button>
        </div>
      )}
    </main>
  );
}

function Files({ api, snap, settings, release, busy, job, install, verify, uninstall, relocate, check, checking, fail, developer, setDeveloper }: {
  api: Api; snap: Snapshot; settings: Settings; release: Release | null; busy: boolean; job: Progress | null;
  install: () => void; verify: () => void; uninstall: () => void; relocate: (p: Partial<Settings>) => Promise<void>;
  check: () => void; checking: boolean; fail: (e: unknown) => void;
  developer: boolean; setDeveloper: (open: boolean) => void;
}) {
  const [asking, setAsking] = useState(false);
  const [source, setSource] = useState(settings.source);
  const news = release ?? snap.installed;
  useEffect(() => setSource(settings.source), [settings.source]);
  const pick = async (from: () => Promise<string | null>, to: (path: string) => Partial<Settings>) => {
    try { const p = await from(); if (p) await relocate(to(p)); } catch (e) { fail(e); }
  };
  return (
    <section className="page">
      <h2>{t("Установленная игра")}</h2>
      <Row label={snap.installed ? t("Версия {}", snap.installed.version) : t("Не установлена")} hint={snap.installed ? t("{} на диске", bytes(snap.installed.unpacked)) : undefined}>
        {job ? <><span className="hint">{t(stages[job.stage])}</span><Stars part={job.total ? job.done / job.total : 0} size={22} /><button className="quiet" onClick={() => void api.cancel()}>{t("Остановить")}</button></>
          : snap.installed ? <>
            <button className="quiet" disabled={busy} onClick={verify}>{t("Проверить файлы")}</button>
            <button className="quiet" disabled={busy || !release} onClick={install}>{t("Переустановить")}</button>
            {asking
              ? <><button className="quiet danger" onClick={() => { setAsking(false); uninstall(); }}>{t("Да, удалить")}</button><button className="quiet" onClick={() => setAsking(false)}>{t("Оставить")}</button></>
              : <button className="quiet" disabled={busy} onClick={() => setAsking(true)}>{t("Удалить")}</button>}
          </> : <button className="quiet" disabled={busy || !release} onClick={install}>{t("Установить")}</button>}
      </Row>
      <Row label={t("Папка игры")} hint={snap.gameDir}>
        {snap.installed ? <button className="quiet" onClick={() => void api.openFolder("game").catch(fail)}><FolderOpen size={16} />{t("Открыть")}</button>
          : <button className="quiet" disabled={busy} onClick={() => pick(api.pickFolder, (installDir) => ({ installDir }))}>{t("Выбрать другую")}</button>}
      </Row>
      <Row label={t("Сохранения и снимки экрана")} hint={snap.userDir}><button className="quiet" onClick={() => void api.openFolder("player").catch(fail)}><FolderOpen size={16} />{t("Открыть")}</button></Row>

      {news && news.notes.length > 0 && <>
        <h2>{t("Что нового в {}", news.version)}</h2>
        <ul className="news">{news.notes.map((n) => <li key={n}>{note(n)}</li>)}</ul>
      </>}

      <details className="developer" open={developer || settings.customExe !== ""} onToggle={(e) => setDeveloper(e.currentTarget.open)}>
      <summary><ChevronRight size={18} />{t("Для разработчика")}</summary>
      <h2>{t("Своя сборка")}</h2>
      <Row label={settings.customExe ? t("Запускается своя сборка") : t("Запускается установленная игра")} hint={settings.customExe || t("Для разработки: укажите person.exe, и «Играть» запустит его")}>
        <button className="quiet" disabled={busy} onClick={() => pick(api.pickProgram, (customExe) => ({ customExe }))}>{t("Выбрать файл")}</button>
        {settings.customExe && <button className="quiet" disabled={busy} onClick={() => void relocate({ customExe: "" })}>{t("Не использовать")}</button>}
      </Row>

      <h2>{t("Откуда брать сборки")}</h2>
      <form className="source" onSubmit={(e) => { e.preventDefault(); void relocate({ source }); }}>
        <input type="text" aria-label={t("Адрес manifest.json")} spellCheck={false} value={source} onChange={(e) => setSource(e.target.value)} />
        <button type="button" className="quiet" disabled={busy} onClick={() => pick(api.pickManifest, (s) => ({ source: s }))}>{t("С диска")}</button>
        {source !== settings.source
          ? <button className="quiet" disabled={busy}>{t("Сохранить")}</button>
          : <button type="button" className="quiet" disabled={busy || checking} onClick={check}>{checking ? t("Проверяем") : t("Проверить")}</button>}
      </form>
      <p className="hint">{release ? t("Доступна версия {}. ", release.version) : checking ? "" : t("По этому адресу сборка не найдена. ")}{t("Лаунчер {}", snap.launcher)}</p>
      </details>
    </section>
  );
}
