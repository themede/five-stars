import type { Failure, Progress } from "./api";

export function bytes(n: number) {
  if (n >= 1e9) return `${(n / 1e9).toFixed(1).replace(".", ",")} ГБ`;
  return `${Math.max(1, Math.round(n / 1e6))} МБ`;
}

export function left(p: Progress) {
  if (p.perSecond < 1) return "";
  const s = Math.ceil((p.total - p.done) / p.perSecond);
  return s >= 90 ? `ещё ${Math.round(s / 60)} мин` : `ещё ${s} с`;
}

export const stages: Record<Progress["stage"], string> = {
  download: "Скачиваем игру",
  verify: "Проверяем архив",
  unpack: "Распаковываем",
  check: "Проверяем файлы",
};

// What happened, and what to do about it.
const failures: Record<string, string> = {
  not_published: "Готовой сборки пока нет. Можно указать свою на вкладке «Файлы».",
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
  io: "Не получилось записать или прочитать файлы.",
};
export const explain = (f: Failure) => failures[f.code] ?? `Что-то пошло не так: ${f.detail}`;

export const validAddress = (s: string) => /^[a-z0-9][a-z0-9.-]{0,99}(:\d{1,5})?$/i.test(s.trim());
