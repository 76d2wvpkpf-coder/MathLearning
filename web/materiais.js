"use strict";
/* Os materiais do estojo: cada um tem o seu papel.
   Lápis: as contas. Caneta azul: o texto. Caneta vermelha: os títulos.
   Marca-texto: o que é importante. Régua: os eixos. Borracha: apagar. */
const sprite = (body) => `<svg viewBox="0 0 64 64" width="56" height="56" aria-hidden="true">${body}</svg>`;
const pen = (color, dark) => sprite(`<path d="M2 62L7 49L15 57Z" fill="#c8ced8"/><path d="M2 62L4 57L7 60Z" fill="${dark}"/><path d="M7 49L42 14L50 22L15 57Z" fill="${color}"/><path d="M7 49L42 14L45 17L10 52Z" fill="#fff" opacity=".28"/><path d="M42 14L50 6Q54 3 57 6L58 7Q61 10 58 14L50 22Z" fill="${dark}"/><path d="M38 18L52 8L55 11L42 22Z" fill="#c8ced8"/>`);
const TOOLS = {
  lapis: sprite(`<path d="M2 62L9 43L21 55Z" fill="#ecd0a4"/><path d="M2 62L5 54L10 59Z" fill="#2b2b33"/><path d="M9 43L44 8L56 20L21 55Z" fill="#f4b71f"/><path d="M9 43L44 8L48 12L13 47Z" fill="#ffd04a"/><path d="M44 8L49 3L61 15L56 20Z" fill="#b9bfca"/><path d="M49 3L52 1Q55 -1 58 2L62 6Q65 9 63 12L61 15Z" fill="#e8807d"/>`),
  azul: pen("#2a52c9", "#172a73"),
  vermelha: pen("#d5342c", "#86180f"),
  marcador: sprite(`<path d="M2 62L4 50L14 60Z" fill="#f2d000"/><path d="M4 50L13 41L23 51L14 60Z" fill="#454a5c"/><path d="M13 41L42 12Q45 9 48 12L52 16Q55 19 52 22L23 51Z" fill="#ffe14a"/><path d="M13 41L42 12L46 15L17 45Z" fill="#fff" opacity=".35"/><path d="M42 12L49 5Q52 3 55 5L59 9Q61 12 59 15L52 22Z" fill="#454a5c"/>`),
  borracha: sprite(`<g transform="rotate(-38 24 42)"><rect x="4" y="31" width="44" height="24" rx="5" fill="#f08a86"/><rect x="24" y="31" width="24" height="24" rx="3" fill="#3f66c4"/><rect x="4" y="31" width="44" height="7" rx="3" fill="#fff" opacity=".22"/></g>`)
};
/* a ponta do material fica em (x, y) */
function pencil(host, kind = "lapis") {
  const p = document.createElement("span");
  p.className = "pencil"; host.appendChild(p);
  let now = null;
  p.use = k => { if (k !== now) p.innerHTML = TOOLS[now = k]; };
  p.use(kind);
  p.at = (x, y) => { p.style.transform = `translate3d(${x - 2}px, ${y - 54}px, 0)`; };
  return p;
}
/* passa o marca-texto por cima do que está destacado */
function highlight(elements, host, speed, done) {
  const list = elements.filter(el => el.isConnected && el.getClientRects().length);
  if (!list.length) { done?.(); return () => {}; }
  const tool = pencil(host, "marcador"), dialog = host !== document.body;
  list.forEach(el => { el.style.backgroundRepeat = "no-repeat"; el.style.backgroundSize = "0% 100%"; });
  let index = 0, start = null, raf = 0;
  const end = () => { cancelAnimationFrame(raf); tool.remove(); list.forEach(el => { el.style.backgroundSize = ""; el.style.backgroundRepeat = ""; }); };
  const frame = now => {
    const el = list[index], rects = [...el.getClientRects()];
    if (!rects.length) { if (!el.isConnected) { end(); return; } index++; start = null; if (index >= list.length) { end(); done?.(); return; } raf = requestAnimationFrame(frame); return; }
    const width = rects.reduce((s, r) => s + r.width, 0);
    start ??= now;
    const p = Math.min(1, (now - start) / Math.max(180, width / (.55 / speed)));
    el.style.backgroundSize = `${p * 100}% 100%`;
    let along = width * p, r = rects[0];
    for (const q of rects) { r = q; if (along <= q.width) break; along -= q.width; }
    const x = r.left + Math.min(along, r.width), y = r.top + r.height * .75;
    if (dialog) { const d = host.getBoundingClientRect(); tool.at(x - d.left + host.scrollLeft, y - d.top + host.scrollTop); }
    else tool.at(x + scrollX, y + scrollY);
    if (p === 1) { el.style.backgroundSize = "100% 100%"; index++; start = null; }
    if (index >= list.length) { end(); done?.(); return; }
    raf = requestAnimationFrame(frame);
  };
  raf = requestAnimationFrame(frame);
  return end;
}
/* a borracha passa em ziguezague e o conteúdo desaparece atrás dela */
function erase(target, done) {
  const box = target.getBoundingClientRect();
  const top = Math.max(box.top, 0), bottom = Math.min(box.bottom, innerHeight), height = bottom - top;
  if (matchMedia("(prefers-reduced-motion: reduce)").matches || height < 20 || box.width < 20) { done?.(); return () => {}; }
  const tool = pencil(document.body, "borracha");
  tool.classList.add("rubber");
  const passes = Math.max(2, Math.min(6, Math.round(height / 110))), time = 260 + passes * 90, before = top - box.top;
  let start = null, raf = 0, crumbs = 0;
  const end = () => { cancelAnimationFrame(raf); tool.remove(); target.style.clipPath = ""; };
  const frame = now => {
    start ??= now;
    const p = Math.min(1, (now - start) / time), lane = p * passes, f = lane % 1;
    const x = box.left + (Math.floor(lane) % 2 ? 1 - f : f) * (box.width - 30), y = top + height * p + 24;
    tool.at(x + scrollX, y + scrollY);
    target.style.clipPath = `inset(${before + height * p}px 0 0 0)`;
    if (now - crumbs > 45 && p < 1) {                       /* migalhas de borracha */
      crumbs = now;
      const c = document.createElement("i"); c.className = "crumb";
      c.style.left = x + scrollX + 8 + Math.random() * 30 + "px"; c.style.top = y + scrollY + "px";
      document.body.appendChild(c); setTimeout(() => c.remove(), 600);
    }
    if (p === 1) { end(); done?.(); return; }
    raf = requestAnimationFrame(frame);
  };
  raf = requestAnimationFrame(frame);
  return end;
}
