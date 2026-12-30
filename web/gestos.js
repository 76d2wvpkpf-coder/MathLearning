"use strict";
/* ===== Telemóvel: arrastar para a direita puxa os marcadores do menu; para a esquerda arruma-os ===== */
(() => {
  const small = matchMedia("(max-width:820px)");
  const veil = document.createElement("div"); veil.className = "veil"; document.body.appendChild(veil);
  const set = open => { nav.classList.toggle("open", open); menuBtn.setAttribute("aria-expanded", open); };
  /* no ecrã largo os três traços recolhem a coluna dos marcadores; começa recolhida e fica como a deixares */
  let shown = false;
  try { shown = localStorage.getItem("mathlearning.menu") === "1"; } catch (e) {}
  const column = () => { document.body.classList.toggle("sem-menu", !shown); if (!small.matches) menuBtn.setAttribute("aria-expanded", shown); };
  menuBtn.onclick = () => {
    if (small.matches) return set(!nav.classList.contains("open"));
    shown = !shown; column();
    try { localStorage.setItem("mathlearning.menu", shown ? "1" : "0"); } catch (e) {}
  };
  small.addEventListener("change", () => { set(false); column(); });
  column();
  veil.onclick = () => set(false);
  nav.addEventListener("click", e => { if (e.target.closest("a")) set(false); });
  addEventListener("keydown", e => { if (e.key === "Escape") set(false); });
  /* onde o dedo já serve para outra coisa, o gesto não conta (a não ser que comece na margem) */
  const busy = t => {
    if (t.closest("canvas,input,select,math-field,dialog,.matwrap,.keys,.teclado")) return true;
    for (let n = t; n && n !== document.body; n = n.parentElement) if (n.scrollWidth > n.clientWidth + 2 && /auto|scroll/.test(getComputedStyle(n).overflowX) && n.scrollLeft > 0) return true;
    return false;
  };
  /* a gaveta segue o dedo: fica onde ele estiver e só ao largar decide se abre ou fecha */
  let from = null, drag = null;
  const place = x => {
    nav.style.transform = `translateX(${x}px)`;
    veil.style.opacity = 1 + x / drag.width;
  };
  addEventListener("touchstart", e => {
    const p = e.touches[0];
    if (drag) return;
    from = small.matches && e.touches.length === 1 && (p.clientX < 28 || nav.classList.contains("open") || !busy(e.target)) ? { x: p.clientX, y: p.clientY } : null;
  }, { passive: true });
  addEventListener("touchmove", e => {
    if (!from) return;
    const p = e.touches[0], dx = p.clientX - from.x, dy = p.clientY - from.y;
    if (!drag) {
      /* primeiros píxeis: é para o lado ou é para correr a página? */
      if (Math.abs(dx) < 8 && Math.abs(dy) < 8) return;
      const open = nav.classList.contains("open");
      if (Math.abs(dx) < 1.3 * Math.abs(dy) || (open ? dx > 0 : dx < 0)) { from = null; return; }
      const width = nav.offsetWidth * 1.06;
      drag = { width, base: open ? 0 : -width, start: p.clientX, x: p.clientX, at: e.timeStamp, speed: 0 };
      nav.style.transition = veil.style.transition = "none";
      nav.style.visibility = "visible";
      nav.style.boxShadow = "6px 0 24px #0006";
    }
    if (e.cancelable) e.preventDefault();
    drag.speed = (p.clientX - drag.x) / Math.max(1, e.timeStamp - drag.at);
    drag.x = p.clientX; drag.at = e.timeStamp;
    drag.pos = Math.max(-drag.width, Math.min(0, drag.base + p.clientX - drag.start));
    place(drag.pos);
  }, { passive: false });
  const drop = e => {
    from = null;
    if (!drag) return;
    const d = drag, pos = d.pos ?? d.base, quick = e.timeStamp - d.at < 100 && Math.abs(d.speed) > .35;
    drag = null;
    nav.style.cssText = ""; veil.style.cssText = "";
    set(quick ? d.speed > 0 : pos > -d.width / 2);
  };
  addEventListener("touchend", drop);
  addEventListener("touchcancel", drop);
})();
