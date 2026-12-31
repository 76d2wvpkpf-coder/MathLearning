"use strict";
/* ===== Ícones: traços de caneta nos botões; no telemóvel alguns ficam só com o desenho ===== */
const ICONS = {
  perceber: '<path d="M9 18h6M10 21h4M12 3a6 6 0 0 0-4 10.5c.8.8 1 1.6 1 2.5h6c0-.9.2-1.7 1-2.5A6 6 0 0 0 12 3Z"/>',
  teoria: '<path d="M12 6C10 4.5 7 4 3 4.5v14c4-.5 7 0 9 1.5 2-1.5 5-2 9-1.5v-14c-4-.5-7 0-9 1.5Zm0 0v14"/>',
  explorar: '<path d="M4 3v17h17M7 16c3-1 3-9 6-9s2 6 6 4"/>',
  exemplo: '<path d="m4 20 1-4L16 5l3 3L8 19Zm10-13 3 3"/>',
  teste: '<path d="M9 4h6v3H9zM9 5.5H5V21h14V5.5h-4M8.5 14l2.5 2.5 4.5-5"/>',
  matriz: '<path d="M8 4H4v16h4M16 4h4v16h-4M9 9h.01M15 9h.01M9 15h.01M15 15h.01"/>',
  resolver: '<path d="M4 13l5 5L20 6"/>',
  dado: '<rect x="4" y="4" width="16" height="16" rx="3"/><path d="M8.5 8.5h.01M15.5 8.5h.01M12 12h.01M8.5 15.5h.01M15.5 15.5h.01" stroke-width="3"/>',
  mais: '<path d="M3 17c4 0 4-10 8-10M18 12v8M14 16h8"/>',
  borracha: '<path d="m8 20-4.500-4.500L14 5l6 6-9 9Zm0 0h12M9 10l6 6"/>',
  area: '<path d="M4 3v17h17M7 20v-7c4-6 7 2 11-5v12"/>',
  seguinte: '<path d="M4 12h15M13 6l6 6-6 6"/>',
  tudo: '<path d="m4 6 7 6-7 6ZM13 6l7 6-7 6Z"/>',
  repetir: '<path d="M20 12a8 8 0 1 1-2.500-5.800M20 3v5h-5"/>',
  comecar: '<path d="M7 4l13 8-13 8Z"/>',
  menu: '<path d="M4 6h16M4 12h16M4 18h16"/>',
  idioma: '<circle cx="12" cy="12" r="9"/><path d="M3 12h18M12 3c3 3 3 15 0 18M12 3c-3 3-3 15 0 18"/>',
  letra: '<path d="M3 19 8.500 5 14 19M5 14h7M21 12v7M21 14c-4-3-6 1-5 3s4 2 5-1"/>',
  lapis: '<path d="m3 21 2-6L16 4l4 4L9 19Zm11-15 4 4"/>',
  animacoes: '<path d="M9 5l10 7-10 7ZM3 8h3M2 12h4M3 16h3"/>'
};
const icon = name => `<svg class="ic" viewBox="0 0 24 24" aria-hidden="true">${ICONS[name]}</svg>`;

/* [seletor, ícone, «curto»: no telemóvel fica só o ícone] */
const ICON_RULES = [
  ...[["", "resolver"], ["polinomios", "explorar"], ["matrizes", "matriz"], ["vetores", "seguinte"], ["glossario", "perceber"]].map(([k, i]) => [`.ctabs button[data-c="${k}"]`, i]),
  ...["perceber", "teoria", "explorar", "exemplo", "teste"].map(k => [`.tabs button[data-k="${k}"]`, k]),
  ["#main button[type=submit]", "resolver"], ["#main button.rand", "dado", true], ["#addf", "mais", true],
  ['#main button[data-act="clear"]', "borracha", true], ["#main button.area", "area"], ["#main button.skip", "tudo", true],
  ['#pane .row a.btn[href$="-explorar"]', "explorar"], ['#pane .row a.btn:not([href$="-explorar"])', "seguinte"],
  ["#pane .after button.primary", "seguinte"], ["#pane > .card > button.primary", "comecar"],
  ["#menuBtn", "menu", true]
];
function addIcons() {
  for (const [sel, name, short] of ICON_RULES) document.querySelectorAll(sel).forEach(b => {
    if (b.querySelector(":scope > svg.ic")) return;
    const text = b.textContent.replace(/^\+\s*/, "").trim(), label = document.createElement("span");
    label.className = "lbl"; label.textContent = text;
    b.textContent = ""; b.insertAdjacentHTML("afterbegin", icon(name)); b.appendChild(label);
    b.classList.add("withic");
    if (short) { b.classList.add("short"); b.title = text; b.setAttribute("aria-label", text); }
  });
  /* as escolhas do topo trocam a palavra pelo desenho */
  [[".pref.lang", "idioma"], [".pref.anim", "animacoes"], ["#letraBtn", "letra"], ["#speed", "lapis"]].forEach(([sel, name]) => {
    let p = document.querySelector(sel); p = p && p.closest(".pref");
    if (!p || p.querySelector(":scope > svg.ic")) return;
    const word = p.querySelector(":scope > span[data-tr]");
    if (word) p.title = word.textContent;
    p.insertAdjacentHTML("afterbegin", icon(name));
  });
}
