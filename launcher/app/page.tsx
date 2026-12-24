"use client";
import { FolderOpen, Minus, Play, X } from "lucide-react";
import { useCallback, useEffect, useRef, useState } from "react";
import { asFailure, loadApi, type Api, type Failure, type Progress, type Release, type Settings, type Snapshot } from "@/lib/api";
import { bytes, explain, left, stages, validAddress } from "@/lib/text";
import { Choice, Row, Stars, Switch } from "./controls";

type View = "play" | "settings" | "files";
type Notice = { text: string; bad: boolean; detail?: string };

const WEATHER = [
  ["auto", "Как пойдёт"], ["clear", "Ясно"], ["cloudy", "Облачно"], ["overcast", "Пасмурно"], ["fog", "Туман"],
  ["rain", "Дождь"], ["storm", "Гроза"], ["snow", "Снег"], ["blizzard", "Метель"],
] as const;

export default function Launcher() {
  const [api, setApi] = useState<Api | null>(null);
  const [snap, setSnap] = useState<Snapshot | null>(null);
  const [settings, setSettings] = useState<Settings | null>(null);
  const [release, setRelease] = useState<Release | null>(null);
  const [checkFailed, setCheckFailed] = useState<Failure | null>(null);
  const [checking, setChecking] = useState(true);
  const [view, setView] = useState<View>("play");
  const [job, setJob] = useState<Progress | null>(null);
  const [running, setRunning] = useState(false);
  const [notice, setNotice] = useState<Notice | null>(null);

  const fail = useCallback((e: unknown) => {
    const f = asFailure(e);
    if (f.code !== "cancelled") setNotice({ text: explain(f), bad: true, detail: f.detail });
  }, []);

  const refresh = useCallback(async (a: Api) => {
    const s = await a.snapshot();
    setSnap(s);
    setRunning(s.running);
    return s;
  }, []);

  const check = useCallback(async (a: Api) => {
    setChecking(true);
    try { setRelease(await a.check()); setCheckFailed(null); }
    catch (e) { setRelease(null); setCheckFailed(asFailure(e)); }
    finally { setChecking(false); }
  }, []);

  useEffect(() => {
    let off = () => {};
    loadApi().then(async (a) => {
      setApi(a);
      setSettings((await refresh(a)).settings);
      off = a.onExit((code) => {
        setRunning(false);
        if (code !== 0) setNotice({ text: `Игра закрылась с ошибкой (код ${code}).`, bad: true });
        void refresh(a);
      });
      void check(a);
    }).catch(fail);
    return () => off();
  }, [check, fail, refresh]);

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

  if (!api || !snap || !settings) return <main className="shell" data-view="play">{notice && <p className="toast bad">{notice.text}</p>}</main>;

  const own = settings.customExe !== "";
  const outdated = !own && snap.installed && release && release.version !== snap.installed.version;
  const canPlay = own ? snap.customOk : snap.installed !== null;
  const badAddress = settings.online === "join" && !validAddress(settings.address);

  const run = async (work: () => Promise<void>, stage: Progress["stage"]) => {
    setNotice(null);
    setJob({ stage, done: 0, total: 1, perSecond: 0 });
    try { await flush(); await work(); } catch (e) { fail(e); }
    setJob(null);
    await refresh(api).catch(fail);
  };
  const install = () => run(async () => { setRelease(await api.install(setJob)); setNotice({ text: "Игра установлена.", bad: false }); }, "download");
  const verify = () => run(async () => {
    const broken = await api.verify(setJob);
    setNotice(broken.length
      ? { text: `Повреждено файлов: ${broken.length}. Нажмите «Переустановить», сохранения останутся.`, bad: true, detail: broken.slice(0, 8).join("\n") }
      : { text: "Все файлы на месте.", bad: false });
  }, "check");
  const play = async () => {
    setNotice(null);
    if (badAddress) { fail({ code: "bad_address", detail: "" }); return; }
    setRunning(true);
    try { await flush(); await api.play(); } catch (e) { setRunning(false); fail(e); }
  };

  return (
    <main className="shell" data-view={view}>
      <header data-tauri-drag-region>
        <div className="brand" data-tauri-drag-region>Five Stars</div>
        <nav aria-label="Разделы">
          {([["play", "Играть"], ["settings", "Настройки"], ["files", "Файлы"]] as const).map(([v, t]) => (
            <button key={v} aria-current={view === v ? "page" : undefined} onClick={() => setView(v)}>{t}</button>
          ))}
        </nav>
        <div className="window-buttons">
          <button aria-label="Свернуть" onClick={api.minimize}><Minus size={16} /></button>
          <button aria-label="Закрыть" className="close" onClick={api.close}><X size={16} /></button>
        </div>
      </header>

      {view === "play" && (
        <section className="play">
          <div className="start">
            <h1>{settings.online === "solo" ? "Город ждёт" : settings.online === "host" ? "Откройте свой город" : "Город на всех"}</h1>
            <div className="options">
              <Row label="Персонаж"><Choice label="Персонаж" value={settings.character} onChange={(character) => change({ character })} options={[["man", "Мужчина"], ["woman", "Женщина"]]} /></Row>
              <Row label="Район"><Choice label="Район" value={settings.district} onChange={(district) => change({ district })} options={[["times", "Таймс-сквер"], ["village", "Виллидж"]]} /></Row>
              <Row label="Время"><Choice label="Время" value={settings.time} onChange={(time) => change({ time })} options={[["day", "День"], ["night", "Ночь"]]} /></Row>
              <Row label="Погода">
                <select aria-label="Погода" value={settings.weather} onChange={(e) => change({ weather: e.target.value })}>
                  {WEATHER.map(([v, t]) => <option key={v} value={v}>{t}</option>)}
                </select>
              </Row>
              <Row label="Игра"><Choice label="Игра" value={settings.online} onChange={(online) => change({ online })} options={[["solo", "Один"], ["host", "Открыть город"], ["lan", "Найти в сети"], ["join", "По адресу"]]} /></Row>
              {settings.online === "join" && (
                <Row label="Адрес"><input type="text" aria-label="Адрес" placeholder="192.168.1.5:27015" spellCheck={false} aria-invalid={settings.address !== "" && badAddress} value={settings.address} onChange={(e) => change({ address: e.target.value })} /></Row>
              )}
              {snap.hasSave && (
                <Row label="Продолжить с сохранения" hint="Место, время, погода и персонаж возьмутся из него"><Switch label="Продолжить с сохранения" value={settings.resume} onChange={(resume) => change({ resume })} /></Row>
              )}
            </div>
          </div>

          <div className="action">
            {job ? (
              <>
                <Stars part={job.total ? job.done / job.total : 0} />
                <div className="status">
                  <strong>{stages[job.stage]}</strong>
                  <span>{job.stage === "download" && job.total > 1 ? `${bytes(job.done)} из ${bytes(job.total)}  ${left(job)}` : `${Math.floor(100 * job.done / (job.total || 1))}%`}</span>
                </div>
                <button className="quiet" onClick={() => void api.cancel()}>Остановить</button>
              </>
            ) : (
              <>
                {canPlay ? (
                  <button className="primary" disabled={running} onClick={play}><Play size={20} fill="currentColor" />{running ? "Игра запущена" : "Играть"}</button>
                ) : (
                  <button className="primary" disabled={!release || own} onClick={install}>{checking ? "Ищем сборку" : "Установить"}</button>
                )}
                {outdated && <button className="quiet" disabled={running} onClick={install}>Обновить до {release.version}</button>}
                <div className="status">
                  {own ? (
                    <><strong>Своя сборка</strong><span className="path">{snap.customOk ? settings.customExe : "Файл не найден. Выберите его заново на вкладке «Файлы»."}</span></>
                  ) : snap.installed ? (
                    <><strong>Версия {snap.installed.version}</strong><span>{outdated ? `Обновление весит ${bytes(release.download)}` : release ? "Обновлений нет" : checkFailed && checkFailed.code !== "not_published" ? "Не удалось проверить обновления" : ""}</span></>
                  ) : release ? (
                    <><strong>Версия {release.version}</strong><span>Скачать {bytes(release.download)}, на диске займёт {bytes(release.unpacked)}</span></>
                  ) : checkFailed ? (
                    <><strong>Игра не установлена</strong><span>{checkFailed.code === "network" ? "Нет связи с сервером. Проверьте интернет." : explain(checkFailed)}</span></>
                  ) : null}
                </div>
                {!canPlay && !release && !checking && <button className="quiet" onClick={() => setView("files")}>Указать сборку</button>}
              </>
            )}
          </div>
        </section>
      )}

      {view === "settings" && (
        <section className="page">
          <h2>Экран</h2>
          <Row label="Режим"><Choice label="Режим" value={settings.fullscreen ? "full" : "window"} onChange={(v) => change({ fullscreen: v === "full" })} options={[["full", "Во весь экран"], ["window", "В окне"]]} /></Row>
          {!settings.fullscreen && (
            <Row label="Размер окна">
              <select aria-label="Размер окна" value={`${settings.width}x${settings.height}`} onChange={(e) => { const [width, height] = e.target.value.split("x").map(Number); change({ width, height }); }}>
                {[...new Set([...snap.resolutions.map((r) => r.join("x")), `${settings.width}x${settings.height}`])].map((r) => <option key={r} value={r}>{r.replace("x", " × ")}</option>)}
              </select>
            </Row>
          )}
          <Row label="Вертикальная синхронизация" hint="Убирает разрывы кадра и держит частоту монитора"><Switch label="Вертикальная синхронизация" value={settings.vsync} onChange={(vsync) => change({ vsync })} /></Row>

          <h2>Графика</h2>
          <Row label="Качество" hint={{ low: "Без отражений и мягких теней: для слабых видеокарт", medium: "Мягкие тени в углах и свечение", high: "Отражения на мокром асфальте и смаз движения", ultra: "Всё сразу, с тенями от каждой лампы" }[settings.quality]}>
            <Choice label="Качество" value={settings.quality} onChange={(quality) => change({ quality })} options={[["low", "Низкое"], ["medium", "Среднее"], ["high", "Высокое"], ["ultra", "Ультра"]]} />
          </Row>
          <Row label="Трассировка лучей RTX" hint={!snap.rayTracing ? "Недоступно: видеокарта или драйвер не умеют лучи" : { off: "Тени и отражения рисуются обычным способом", low: "Настоящие тени и отражения, видно и то, что за кадром", high: "Ещё затенение углов и отражённый свет: для мощных видеокарт" }[settings.rays]}>
            <Choice label="Трассировка лучей RTX" value={snap.rayTracing ? settings.rays : "off"} disabled={!snap.rayTracing} onChange={(rays) => change({ rays })} options={[["off", "Выкл."], ["low", "Низкая"], ["high", "Высокая"]]} />
          </Row>
          <Row label="Сглаживание краёв" hint="MSAA, сильно нагружает видеокарту"><Choice label="Сглаживание краёв" value={settings.msaa} onChange={(msaa) => change({ msaa })} options={[[1, "Выкл."], [2, "2×"], [4, "4×"]]} /></Row>

          <h2>Звук и игрок</h2>
          <Row label="Громкость"><input type="range" aria-label="Громкость" min={0} max={100} step={5} value={settings.volume} style={{ "--part": `${settings.volume}%` } as React.CSSProperties} onChange={(e) => change({ volume: Number(e.target.value) })} /><output>{settings.volume}%</output></Row>
          <Row label="Имя в сети" hint="До 15 латинских букв, цифр и _"><input type="text" aria-label="Имя в сети" maxLength={15} spellCheck={false} placeholder="Имя Windows" value={settings.nick} onChange={(e) => change({ nick: e.target.value.replace(/[^A-Za-z0-9_]/g, "") })} /></Row>
          <Row label="Сворачивать лаунчер во время игры"><Switch label="Сворачивать лаунчер во время игры" value={settings.minimize} onChange={(minimize) => change({ minimize })} /></Row>
        </section>
      )}

      {view === "files" && (
        <Files {...{ api, snap, settings, release, busy: job !== null || running, job, install, verify, relocate, fail }}
          check={() => check(api)} checking={checking}
          uninstall={() => run(async () => { await api.uninstall(); setNotice({ text: "Игра удалена. Сохранения и снимки остались.", bad: false }); }, "check")} />
      )}

      {notice && (
        <div className={notice.bad ? "toast bad" : "toast"} role={notice.bad ? "alert" : "status"}>
          <span title={notice.detail}>{notice.text}</span>
          <button aria-label="Скрыть" onClick={() => setNotice(null)}><X size={16} /></button>
        </div>
      )}
    </main>
  );
}

function Files({ api, snap, settings, release, busy, job, install, verify, uninstall, relocate, check, checking, fail }: {
  api: Api; snap: Snapshot; settings: Settings; release: Release | null; busy: boolean; job: Progress | null;
  install: () => void; verify: () => void; uninstall: () => void; relocate: (p: Partial<Settings>) => Promise<void>;
  check: () => void; checking: boolean; fail: (e: unknown) => void;
}) {
  const [asking, setAsking] = useState(false);
  const [source, setSource] = useState(settings.source);
  useEffect(() => setSource(settings.source), [settings.source]);
  const pick = async (from: () => Promise<string | null>, to: (path: string) => Partial<Settings>) => {
    try { const p = await from(); if (p) await relocate(to(p)); } catch (e) { fail(e); }
  };
  return (
    <section className="page">
      <h2>Установленная игра</h2>
      <Row label={snap.installed ? `Версия ${snap.installed.version}` : "Не установлена"} hint={snap.installed ? `${bytes(snap.installed.unpacked)} на диске` : undefined}>
        {job ? <><span className="hint">{stages[job.stage]}</span><Stars part={job.total ? job.done / job.total : 0} size={22} /><button className="quiet" onClick={() => void api.cancel()}>Остановить</button></>
          : snap.installed ? <>
            <button className="quiet" disabled={busy} onClick={verify}>Проверить файлы</button>
            <button className="quiet" disabled={busy || !release} onClick={install}>Переустановить</button>
            {asking
              ? <><button className="quiet danger" onClick={() => { setAsking(false); uninstall(); }}>Да, удалить</button><button className="quiet" onClick={() => setAsking(false)}>Оставить</button></>
              : <button className="quiet" disabled={busy} onClick={() => setAsking(true)}>Удалить</button>}
          </> : <button className="quiet" disabled={busy || !release} onClick={install}>Установить</button>}
      </Row>
      <Row label="Папка игры" hint={snap.gameDir}>
        {snap.installed ? <button className="quiet" onClick={() => void api.openFolder("game").catch(fail)}><FolderOpen size={16} />Открыть</button>
          : <button className="quiet" disabled={busy} onClick={() => pick(api.pickFolder, (installDir) => ({ installDir }))}>Выбрать другую</button>}
      </Row>
      <Row label="Сохранения и снимки экрана" hint={snap.userDir}><button className="quiet" onClick={() => void api.openFolder("player").catch(fail)}><FolderOpen size={16} />Открыть</button></Row>

      {release && release.notes.length > 0 && <>
        <h2>Что нового в {release.version}</h2>
        <ul className="news">{release.notes.map((n) => <li key={n}>{n}</li>)}</ul>
      </>}

      <h2>Своя сборка</h2>
      <Row label={settings.customExe ? "Запускается своя сборка" : "Запускается установленная игра"} hint={settings.customExe || "Для разработки: укажите person.exe, и «Играть» запустит его"}>
        <button className="quiet" disabled={busy} onClick={() => pick(api.pickProgram, (customExe) => ({ customExe }))}>Выбрать файл</button>
        {settings.customExe && <button className="quiet" disabled={busy} onClick={() => void relocate({ customExe: "" })}>Не использовать</button>}
      </Row>

      <h2>Откуда брать сборки</h2>
      <form className="source" onSubmit={(e) => { e.preventDefault(); void relocate({ source }); }}>
        <input type="text" aria-label="Адрес manifest.json" spellCheck={false} value={source} onChange={(e) => setSource(e.target.value)} />
        <button type="button" className="quiet" disabled={busy} onClick={() => pick(api.pickManifest, (s) => ({ source: s }))}>С диска</button>
        {source !== settings.source
          ? <button className="quiet" disabled={busy}>Сохранить</button>
          : <button type="button" className="quiet" disabled={busy || checking} onClick={check}>{checking ? "Проверяем" : "Проверить"}</button>}
      </form>
      <p className="hint">{release ? `Доступна версия ${release.version}. ` : checking ? "" : "По этому адресу сборка не найдена. "}Лаунчер {snap.launcher}</p>
    </section>
  );
}
