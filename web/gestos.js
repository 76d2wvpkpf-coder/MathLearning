"use strict";
/* ===== Telemóvel: deslizar para a direita puxa os marcadores do menu; para a esquerda arruma-os ===== */
(() => {
  const small = matchMedia("(max-width:820px)");
  const veil = document.createElement("div"); veil.className = "veil"; document.body.appendChild(veil);
  const set = open => { nav.classList.toggle("open", open); menuBtn.setAttribute("aria-expanded", open); };
  menuBtn.onclick = () => set(!nav.classList.contains("open"));
  veil.onclick = () => set(false);
  nav.addEventListener("click", e => { if (e.target.closest("a")) set(false); });
  addEventListener("keydown", e => { if (e.key === "Escape") set(false); });
  /* onde o dedo já serve para outra coisa, o gesto não conta (a não ser que comece na margem) */
  const busy = t => {
    if (t.closest("canvas,input,select,math-field,dialog,.matwrap,.keys,.teclado")) return true;
    for (let n = t; n && n !== document.body; n = n.parentElement) if (n.scrollWidth > n.clientWidth + 2 && /auto|scroll/.test(getComputedStyle(n).overflowX) && n.scrollLeft > 0) return true;
    return false;
  };
  let from = null;
  addEventListener("touchstart", e => {
    const p = e.touches[0];
    from = small.matches && e.touches.length === 1 && (p.clientX < 28 || nav.classList.contains("open") || !busy(e.target)) ? { x: p.clientX, y: p.clientY, at: e.timeStamp } : null;
  }, { passive: true });
  addEventListener("touchmove", e => {
    if (!from) return;
    const p = e.touches[0], dx = p.clientX - from.x, dy = p.clientY - from.y;
    if (Math.abs(dy) > 40 && Math.abs(dy) > Math.abs(dx)) { from = null; return; }
    if (e.timeStamp - from.at < 800 && Math.abs(dx) > 60 && Math.abs(dx) > 1.6 * Math.abs(dy)) { set(dx > 0); from = null; }
  }, { passive: true });
})();
