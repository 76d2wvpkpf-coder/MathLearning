"use strict";
/* O lápis: escreve as contas da esquerda para a direita e acompanha o traço dos gráficos. */
const CALM = window.matchMedia("(prefers-reduced-motion: reduce)");
const PENCIL = `<svg viewBox="0 0 64 64" width="56" height="56" aria-hidden="true"><path d="M2 62L9 43L21 55Z" fill="#ecd0a4"/><path d="M2 62L5 54L10 59Z" fill="#2b2b33"/><path d="M9 43L44 8L56 20L21 55Z" fill="#f4b71f"/><path d="M9 43L44 8L48 12L13 47Z" fill="#ffd04a"/><path d="M44 8L49 3L61 15L56 20Z" fill="#b9bfca"/><path d="M49 3L52 1Q55 -1 58 2L62 6Q65 9 63 12L61 15Z" fill="#e8807d"/></svg>`;
function pencil(host) {
  const p = document.createElement("span");
  p.className = "pencil"; p.innerHTML = PENCIL; host.appendChild(p);
  /* a ponta do lápis fica em (x, y) */
  p.at = (x, y) => { p.style.transform = `translate(${x - 2}px, ${y - 54}px)`; };
  return p;
}
/* as linhas de texto (e de matemática) de um elemento, relativas ao seu canto */
function textLines(node) {
  const box = node.getBoundingClientRect(), rects = [], range = document.createRange();
  const walk = document.createTreeWalker(node, NodeFilter.SHOW_TEXT, { acceptNode: t => !t.textContent.trim() || t.parentElement.closest(".katex-mathml") ? NodeFilter.FILTER_REJECT : NodeFilter.FILTER_ACCEPT });
  while (walk.nextNode()) {
    range.selectNodeContents(walk.currentNode);
    for (const r of range.getClientRects()) if (r.width > 1 && r.height > 6 && r.right > box.left && r.left < box.right) rects.push(r);
  }
  rects.sort((a, b) => a.top - b.top);
  const lines = [];
  for (const r of rects) {
    const l = lines[lines.length - 1];
    if (l && r.top < l.bottom - 2) { l.bottom = Math.max(l.bottom, r.bottom); l.left = Math.min(l.left, r.left); l.right = Math.max(l.right, r.right); }
    else lines.push({ top: r.top, bottom: r.bottom, left: r.left, right: r.right });
  }
  return lines.map(l => ({ top: l.top - box.top - 4, bottom: l.bottom - box.top + 4, left: l.left - box.left - 2, right: Math.min(l.right, box.right) - box.left + 6 }));
}
/* escreve o elemento; devolve uma função que interrompe (e mostra tudo) */
function write(node, done) {
  const lines = CALM.matches ? [] : textLines(node);
  if (!lines.length) { done?.(); return () => {}; }
  const total = lines.reduce((s, l) => s + l.right - l.left, 0), time = Math.max(350, Math.min(2200, total * 1.5));
  const pen = pencil(document.body);
  let start = null, raf = 0;
  const end = () => { cancelAnimationFrame(raf); pen.remove(); node.style.clipPath = ""; };
  const frame = now => {
    if (!node.isConnected) return end();
    start ??= now;
    let d = total * Math.min(1, (now - start) / time), i = 0;
    while (i < lines.length - 1 && d > lines[i].right - lines[i].left) { d -= lines[i].right - lines[i].left; i++; }
    const l = lines[i], x = l.left + d, box = node.getBoundingClientRect();
    node.style.clipPath = `polygon(-30px -30px, calc(100% + 30px) -30px, calc(100% + 30px) ${l.top}px, ${x}px ${l.top}px, ${x}px ${l.bottom}px, -30px ${l.bottom}px)`;
    /* sobe e desce como quem desenha letras */
    pen.at(box.left + scrollX + x, box.top + scrollY + l.top + (l.bottom - l.top) * (.62 + .2 * Math.sin(now / 45)));
    if (now - start < time) raf = requestAnimationFrame(frame); else { end(); done?.(); }
  };
  node.style.clipPath = "inset(0 100% 0 0)";
  raf = requestAnimationFrame(frame);
  return end;
}
/* vários elementos, um a seguir ao outro */
function writeAll(nodes) {
  const list = [...nodes];
  if (CALM.matches) return;
  list.forEach(n => n.style.clipPath = "inset(0 100% 0 0)");
  const next = () => { const n = list.shift(); if (n) write(n, next); };
  next();
}
