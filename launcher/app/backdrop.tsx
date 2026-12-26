import { useEffect, useState } from "react";

/** New York as the game draws it, taken with tools/launcher/shots.ps1. */
const PICTURES = ["/ny-1.jpg", "/ny-2.jpg", "/ny-3.jpg", "/ny-4.jpg"];
const EACH = 14000;

/** The city behind the window. It changes only while somebody is looking at it. */
export function Backdrop({ still }: { still: boolean }) {
  const [at, setAt] = useState(0);
  // The next one is in the page, unseen, before its turn: it never fades in half loaded.
  const next = (at + 1) % PICTURES.length;
  useEffect(() => {
    if (still || matchMedia("(prefers-reduced-motion: reduce)").matches) return;
    const timer = setInterval(() => { if (!document.hidden) setAt((n) => (n + 1) % PICTURES.length); }, EACH);
    return () => clearInterval(timer);
  }, [still]);
  return (
    <div className="backdrop" aria-hidden>
      {PICTURES.map((p, i) => (i === at || i === next || i === (at + PICTURES.length - 1) % PICTURES.length) &&
        <div key={p} className={i === at ? "on" : undefined} style={{ backgroundImage: `url(${p})` }} />)}
    </div>
  );
}
