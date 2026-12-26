import type { Failure, Progress } from "./api";
import { decimal, locale, t, type Text } from "./lang";

export function bytes(n: number) {
  if (n >= 1e9) return t("{} ГБ", decimal((n / 1e9).toFixed(1)));
  return t("{} МБ", Math.max(1, Math.round(n / 1e6)));
}

export function left(p: Progress) {
  if (p.perSecond < 1) return "";
  const s = Math.ceil((p.total - p.done) / p.perSecond);
  return s >= 90 ? t("ещё {} мин", Math.round(s / 60)) : t("ещё {} с", s);
}

/** 2026-12-24 as a reader writes it, without the year. */
export function day(date: string) {
  const [y, m, d] = date.split("-").map(Number);
  return new Date(y, m - 1, d).toLocaleDateString(locale(), { day: "numeric", month: "long" });
}

export const stages: Record<Progress["stage"], Text> = {
  download: "Скачиваем игру",
  verify: "Проверяем архив",
  unpack: "Распаковываем",
  check: "Проверяем файлы",
};

// What happened, and what to do about it.
const failures: Record<string, Text> = {
  not_published: "Готовой сборки пока нет. Она появится здесь, когда выйдет.",
  network: "Связь прервалась. Нажмите ещё раз: загрузка продолжится с того же места.",
  corrupt: "Файл пришёл повреждённым, поэтому ничего не менялось. Попробуйте ещё раз.",
  disk_full: "На диске не хватает места. Освободите его или выберите другую папку.",
  file_busy: "Файл занят другой программой. Закройте игру и попробуйте ещё раз.",
  busy: "Дождитесь, пока закончится текущая операция.",
  game_running: "Сначала закройте игру.",
  not_installed: "Игра не установлена.",
  no_program: "Не получилось запустить игру. Проверьте файлы или путь к своей сборке.",
  not_ours: "В этой папке лежат чужие файлы. Выберите другую.",
  installed_elsewhere: "Чтобы сменить папку, сначала удалите установленную игру.",
  bad_source: "Адрес сборки записан с ошибкой.",
  insecure: "Адрес сборки должен начинаться с https://",
  bad_manifest: "Описание сборки не читается. Проверьте её адрес.",
  newer_manifest: "Эта сборка требует более нового лаунчера.",
  bad_address: "Проверьте адрес города: нужен вид 192.168.1.5 или 192.168.1.5:27015.",
  no_answer: "Сервер не отвечает. Проверьте адрес и что игра у хозяина открыта. Ещё его брандмауэр Windows мог не пустить игру в сеть.",
  server_full: "На сервере нет свободных мест.",
  io: "Не получилось записать или прочитать файлы.",
};
export const explain = (f: Failure) => f.code in failures ? t(failures[f.code]) : t("Что-то пошло не так: {}", f.detail);

export const validAddress = (s: string) => /^[a-z0-9][a-z0-9.-]{0,99}(:\d{1,5})?$/i.test(s.trim());
