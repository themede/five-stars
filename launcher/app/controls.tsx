"use client";
import { useId } from "react";

export function Row({ label, hint, children }: { label: string; hint?: string; children: React.ReactNode }) {
  return (
    <div className="row">
      <div><div className="row-label">{label}</div>{hint && <div className="hint">{hint}</div>}</div>
      <div className="row-control">{children}</div>
    </div>
  );
}

export function Choice<T extends string | number>({ label, value, options, onChange, disabled = false }: {
  label: string; value: T; options: readonly (readonly [T, string])[]; onChange: (v: T) => void; disabled?: boolean;
}) {
  const name = useId();
  return (
    <div className="choice" role="radiogroup" aria-label={label} aria-disabled={disabled}>
      {options.map(([v, text]) => (
        <label key={v}>
          <input type="radio" name={name} checked={v === value} disabled={disabled} onChange={() => onChange(v)} />
          <span>{text}</span>
        </label>
      ))}
    </div>
  );
}

export function Switch({ label, value, onChange, disabled = false }: { label: string; value: boolean; onChange: (v: boolean) => void; disabled?: boolean }) {
  return <input type="checkbox" role="switch" className="switch" aria-label={label} disabled={disabled} checked={value} onChange={(e) => onChange(e.target.checked)} />;
}

const POINTS = "12,1.8 15.1,8.4 22.3,9.3 17,14.3 18.4,21.4 12,17.9 5.6,21.4 7,14.3 1.7,9.3 8.9,8.4";

/** Five stars that fill from left to right: the launcher's progress bar. */
export function Stars({ part, size = 34 }: { part: number; size?: number }) {
  const id = useId();
  return (
    <div className="stars" role="progressbar" aria-valuemin={0} aria-valuemax={100} aria-valuenow={Math.round(part * 100)}>
      {[0, 1, 2, 3, 4].map((i) => {
        const fill = Math.min(1, Math.max(0, part * 5 - i));
        return (
          <svg key={i} width={size} height={size} viewBox="0 0 24 24" aria-hidden>
            <clipPath id={`${id}${i}`}><rect x="0" y="0" width={24 * fill} height="24" /></clipPath>
            <polygon points={POINTS} className="star-empty" />
            <polygon points={POINTS} className="star-full" clipPath={`url(#${id}${i})`} />
          </svg>
        );
      })}
    </div>
  );
}
