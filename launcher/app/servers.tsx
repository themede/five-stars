"use client";
import { Copy } from "lucide-react";
import { useState } from "react";
import type { District, Server, Settings } from "@/lib/api";
import { validAddress } from "@/lib/text";
import { t } from "@/lib/lang";
import { Choice, Row } from "./controls";

const PLACES = 8;
const district = (d: District | "") => d === "newyork" ? t("Нью-Йорк") : d === "times" ? t("Таймс-сквер") : d === "village" ? t("Вашингтон-сквер") : "";
const nameOf = (s: Server) => s.title || t("Город игрока {}", s.host);

/** The clipboard proper refuses while the game's window is in front; the old way does not. */
async function toClipboard(text: string) {
  try { await navigator.clipboard.writeText(text); return true; } catch {}
  const area = document.createElement("textarea");
  area.value = text;
  area.style.cssText = "position:fixed;opacity:0";
  document.body.append(area);
  area.select();
  const done = document.execCommand("copy");
  area.remove();
  return done;
}

export function Servers({ servers, settings, change, relocate, canPlay, running, hosting, joining, busy, join, host, address, version, toPlay, fail }: {
  servers: Server[] | null; settings: Settings; change: (p: Partial<Settings>) => void; relocate: (p: Partial<Settings>) => Promise<void>;
  canPlay: boolean; running: boolean; hosting: boolean; joining: string; busy: boolean;
  join: (address: string) => Promise<void>; host: () => void; address: string; version: string; toPlay: () => void; fail: (e: unknown) => void;
}) {
  const [typed, setTyped] = useState("");
  const [copied, setCopied] = useState(false);
  const off = !canPlay || running || busy;
  // The game opens the usual port; another server on this computer is not it.
  const mine = hosting ? servers?.find((s) => s.here && s.address.endsWith(":27015")) : undefined;
  const list = (servers ?? []).filter((s) => s !== mine);
  const full = (a: string) => a.includes(":") ? a : `${a}:27015`;
  // One that answers is in the list above already.
  const recent = settings.recent.filter((r) => !servers?.some((s) => s.address === full(r.address)));
  const shown = mine && !mine.address.startsWith("127.") ? mine.address : address;
  const copy = async () => {
    if (await toClipboard(shown)) { setCopied(true); setTimeout(() => setCopied(false), 2000); }
    else { fail({ code: "unknown", detail: t("Не получилось скопировать: {}", shown) }); }
  };

  return (
    <section className="page">
      {!canPlay && <div className="plate"><div>{t("Сначала установите игру")}</div><button className="quiet" onClick={toPlay}>{t("К установке")}</button></div>}

      {hosting && (
        <div className="plate" role="status">
          <span className={mine ? "dot live" : "dot"} />
          <div>
            <strong>{mine ? t("Сервер открыт") : t("Сервер запускается")}</strong>
            <div className="hint">{mine ? t("Друзья в вашей сети видят его в списке. Если нет, пусть войдут по адресу {}", shown) : t("Он появится в сети, когда вы войдёте в город")}</div>
          </div>
          {mine && <span className="places">{t("{} из {} игроков", mine.players, mine.most)}</span>}
          <button className="quiet" onClick={() => void copy()}><Copy size={16} />{copied ? t("Скопировано") : t("Скопировать адрес")}</button>
        </div>
      )}

      <h2>{t("Серверы в вашей сети")}</h2>
      <div>
        {list.map((s) => {
          const noRoom = s.players >= s.most;
          const other = version !== "" && s.build !== "" && s.build !== version;
          return (
            <div className="server" key={s.address}>
              <span className={noRoom ? "dot" : "dot live"} />
              <div>
                <strong>{nameOf(s)}</strong>
                <div className="hint">
                  {[district(s.district), s.title ? t("хозяин {}", s.host) : "", s.address].filter(Boolean).join(" · ")}
                  {other && <span className="warn"> · {t("у хозяина версия {}", s.build)}</span>}
                </div>
              </div>
              <span className="places">{t("{} из {} игроков", s.players, s.most)}</span>
              <div className="buttons">
                <button className="quiet go" disabled={off || noRoom} onClick={() => void join(s.address)}>{joining === s.address ? t("Входим") : noRoom ? t("Мест нет") : t("Войти")}</button>
              </div>
            </div>
          );
        })}
        {list.length === 0 && <p className="hint">{servers ? t("Пока никого. Список обновляется сам.") : t("Ищем серверы")}</p>}
      </div>

      {recent.length > 0 && <>
        <h2>{t("Недавние")}</h2>
        <div>
          {recent.map((r) => (
            <div className="server" key={r.address}>
              <span className="dot" />
              <div><strong>{r.title || r.address}</strong><div className="hint">{r.address} · {t("сейчас не отвечает")}</div></div>
              <span />
              <div className="buttons">
                <button className="quiet" onClick={() => void relocate({ recent: settings.recent.filter((x) => x.address !== r.address) })}>{t("Убрать")}</button>
                <button className="quiet" disabled={off} onClick={() => void join(r.address)}>{joining === r.address ? t("Входим") : t("Войти")}</button>
              </div>
            </div>
          ))}
        </div>
      </>}

      <h2>{t("Войти по адресу")}</h2>
      <form className="source" onSubmit={(e) => { e.preventDefault(); void join(typed.trim()); }}>
        <input type="text" aria-label={t("Адрес")} placeholder="192.168.1.5:27015" title={t("Его видит хозяин в своём лаунчере")} spellCheck={false}
          aria-invalid={typed !== "" && !validAddress(typed)} value={typed} onChange={(e) => setTyped(e.target.value)} />
        <button className="quiet" disabled={off || !validAddress(typed)}>{joining !== "" && joining === typed.trim() ? t("Входим") : t("Войти")}</button>
      </form>

      <h2>{t("Свой сервер")}</h2>
      <Row label={t("Название")}><input type="text" aria-label={t("Название")} maxLength={31} spellCheck={false} placeholder={t("Мой город")} disabled={running} value={settings.serverTitle} onChange={(e) => change({ serverTitle: e.target.value })} /></Row>
      <Row label={t("Район")}><Choice label={t("Район")} value={settings.serverDistrict} disabled={running} onChange={(serverDistrict) => change({ serverDistrict })} options={[["newyork", t("Нью-Йорк")], ["times", t("Таймс-сквер")], ["village", t("Вашингтон-сквер")]]} /></Row>
      <Row label={t("Сервер работает, пока у вас открыта игра. До {} игроков, в одной сети с вами.", PLACES)} hint={t("Если Windows спросит про доступ к сети, разрешите: иначе к вам не войти.")}>
        <button className="quiet go" disabled={off} onClick={host}>{t("Создать сервер")}</button>
      </Row>
    </section>
  );
}
