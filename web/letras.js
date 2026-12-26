"use strict";
/* As letras do caderno: lista, escolha (com amostra escrita a lápis) e memória. */
/* [id, família, nome no menu, grupo, ajuste de tamanho %, entrelinha, tem latin-ext] */
const LETRAS = [
  ["playwrite-pt",  tr("Playwrite PT"),  tr("Escola (Portugal)"),  tr("Cursivas"), 82, 1.8, 0],
  ["playwrite-br",  tr("Playwrite BR"),  tr("Escola (Brasil)"),  tr("Cursivas"), 82, 1.8, 0],
  ["playwrite-es",  tr("Playwrite ES"),  tr("Escola (Espanha)"),  tr("Cursivas"), 82, 1.8, 0],
  ["dancing-script",  tr("Dancing Script"),  tr("Elegante"),  tr("Cursivas"), 108, 1.6, 1],
  ["marck-script",  tr("Marck Script"),  tr("Caneta de tinta"),  tr("Cursivas"), 104, 1.6, 1],
  ["caveat",  tr("Caveat Texto"),  tr("Apontamentos"),  tr("Cursivas"), 122, 1.45, 1],
  ["patrick-hand",  tr("Patrick Hand"),  tr("Clássica do caderno"),  tr("Letra de mão"), 100, 1.55, 1],
  ["kalam",  tr("Kalam"),  tr("Esferográfica"),  tr("Letra de mão"), 94, 1.6, 1],
  ["handlee",  tr("Handlee"),  tr("Redonda"),  tr("Letra de mão"), 104, 1.55, 1],
  ["gochi-hand",  tr("Gochi Hand"),  tr("Marcador fino"),  tr("Letra de mão"), 102, 1.55, 0],
  ["indie-flower",  tr("Indie Flower"),  tr("Descontraída"),  tr("Letra de mão"), 98, 1.6, 1],
  ["gloria-hallelujah",  tr("Gloria Hallelujah"),  tr("Banda desenhada"),  tr("Letra de mão"), 84, 1.9, 0],
  ["coming-soon",  tr("Coming Soon"),  tr("Arredondada"),  tr("Letra de mão"), 92, 1.7, 0],
  ["schoolbell",  tr("Schoolbell"),  tr("Primeiro ciclo"),  tr("Letra de mão"), 100, 1.6, 0],
  ["shadows-into-light",  tr("Shadows Into Light"),  tr("Fina inclinada"),  tr("Letra de mão"), 106, 1.55, 0],
  ["nanum-pen-script",  tr("Nanum Pen Script"),  tr("Caneta rápida"),  tr("Letra de mão"), 134, 1.4, 0],
  ["delius",  tr("Delius"),  tr("Imprensa suave"),  tr("Imprensa"), 98, 1.55, 0],
  ["itim",  tr("Itim"),  tr("Cheia"),  tr("Imprensa"), 98, 1.55, 1],
  ["comic-neue",  tr("Comic Neue"),  tr("Muito legível"),  tr("Imprensa"), 102, 1.55, 0],
  ["mali",  tr("Mali"),  tr("Juvenil"),  tr("Imprensa"), 94, 1.65, 1],
  ["sriracha",  tr("Sriracha"),  tr("Pincel"),  tr("Imprensa"), 92, 1.7, 1],
  ["neucha",  tr("Neucha"),  tr("Estreita"),  tr("Imprensa"), 106, 1.5, 0],
  ["gaegu",  tr("Gaegu"),  tr("Lápis de cera"),  tr("Imprensa"), 112, 1.45, 0],
  ["architects-daughter",  tr("Architects Daughter"),  tr("Técnica"),  tr("Imprensa"), 92, 1.6, 0]
];
{
  const style = document.createElement("style");
  style.textContent = LETRAS.map(([id, family, , , adjust, , ext]) => [["latin", ""], ...(ext ? [["latin-ext", ";unicode-range:U+0100-024F,U+1E00-1EFF"]] : [])]
    .map(([set, range]) => `@font-face{font-family:"${family}";src:url(vendor/fonts-caderno/${id}-${set}-400-normal.woff2) format("woff2");font-display:swap;size-adjust:${adjust}%${range}}`).join("")).join("");
  document.head.appendChild(style);
}
const DEFAULT_LETRA = "playwrite-pt";
/* nomes guardados por versões anteriores */
const OLD_LETRAS = { playwrite: "playwrite-pt", patrick: "patrick-hand", architects: "architects-daughter", shadows: "shadows-into-light" };
let letraId = DEFAULT_LETRA;
try { const saved = localStorage.getItem("mathlearning.letra"), id = OLD_LETRAS[saved] || saved; if (LETRAS.some(l => l[0] === id)) letraId = id; } catch (e) {}
const letraOf = id => LETRAS.find(l => l[0] === id);
const fontVars = id => { const [, family, , , , leading] = letraOf(id); return `--body:'${family}',cursive;--display:${id === "patrick-hand" ? "'Caveat',var(--body)" : "var(--body)"};--leading:${leading}`; };
function applyLetra() {
  document.documentElement.style.cssText = fontVars(letraId);
  const b = document.getElementById("letraBtn");
  if (b) b.querySelector("span").textContent = letraOf(letraId)[2];
}
applyLetra();

/* os gráficos (canvas) só mudam de letra quando são redesenhados */
function redrawLetters() {
  document.fonts?.load(`14px ${css("--body")}`).then(() => { PLOTS.forEach(p => p.draw()); thumbs(); });
}

function letterPicker() {
  const button = document.getElementById("letraBtn");
  if (!button) return;
  const dialog = document.createElement("dialog");
  dialog.id = "letras"; dialog.setAttribute("aria-label",  tr("Escolher a letra do caderno"));
  const groups = [...new Set(LETRAS.map(l => l[3]))];
  dialog.innerHTML =  tr`<div class="lhead"><h2>Escolhe a tua letra</h2><button type="button" class="primary" data-close>Pronto</button></div>
    <div class="sample" aria-live="polite"><p class="s1">Função do 2.º grau</p><p class="s2">A parábola não toca o eixo: não há solução.</p><p class="s3">0123456789 · f(x) = x + 1</p></div>` +
    groups.map(g => `<h3>${g}</h3><div class="lgrid">${LETRAS.filter(l => l[3] === g).map(l =>  tr`<button type="button" class="lcard" data-letra="${l[0]}" style="${fontVars(l[0]).replace(/"/g, "'")}"><span class="big">Aa Çã 123</span><span class="eq">A equação</span><small>${l[2]}</small></button>`).join("")}</div>`).join("");
  document.body.appendChild(dialog);
  const sample = dialog.querySelector(".sample");
  let stop = () => {};
  const preview = () => {
    stop();
    sample.style.cssText = fontVars(letraId);
    dialog.querySelectorAll(".lcard").forEach(c => c.setAttribute("aria-pressed", c.dataset.letra === letraId));
    sample.classList.add("writing");
    const family = letraOf(letraId)[1];
    let cancelled = false, cancel = () => {};
    document.fonts.load(`20px '${family}'`,  tr("Função")).then(() => { if (!cancelled && dialog.open) cancel = write(sample, null, { quick: true }); });
    stop = () => { cancelled = true; cancel(); sample.classList.remove("writing"); };
  };
  button.onclick = () => { dialog.showModal(); dialog.scrollTop = 0; preview(); };
  dialog.addEventListener("close", () => stop());
  dialog.onclick = e => {
    if (e.target === dialog || e.target.closest("[data-close]")) return dialog.close();
    const card = e.target.closest(".lcard");
    if (!card) return;
    letraId = card.dataset.letra;
    try { localStorage.setItem("mathlearning.letra", letraId); } catch (err) {}
    applyLetra(); redrawLetters();
    dialog.scrollTo({ top: 0, behavior: "smooth" });
    preview();
  };
}
letterPicker();
