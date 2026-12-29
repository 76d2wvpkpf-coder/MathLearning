"use strict";
/* Idiomas. O texto de origem é o português de Portugal; cada outro idioma é um dicionário em i18n/.
   tr`…` e tr("…") devolvem a tradução, ou o original se ainda não existir. */
const LANGS = [["pt-PT", "Português (Portugal)", ""], ["pt-BR", "Português (Brasil)", "br"], ["en", "English", "en"], ["es", "Español", "es"]];
const LANG = (() => {
  let saved = "";
  try { saved = localStorage.getItem("mathlearning.lang") || ""; } catch (e) {}
  if (LANGS.some(l => l[0] === saved)) return saved;
  const n = (navigator.language || "pt-PT").toLowerCase();
  return n.startsWith("pt-br") ? "pt-BR" : n.startsWith("pt") ? "pt-PT" : n.startsWith("es") ? "es" : "en";
})();
const DEC = LANG === "en" ? "." : ",";
/* a vírgula decimal, em fórmulas e em texto */
const DECT = LANG === "en" ? "." : "{,}";
const num = s => s.replace(",", DEC);
window.DICT = {};
const tr = (() => {
  const join = (parts, values) => {
    let key = parts[0];
    for (let i = 1; i < parts.length; i++) key += `⟨${i - 1}⟩` + parts[i];
    const hit = window.DICT[key];
    if (hit !== undefined) return hit.replace(/⟨(\d+)⟩/g, (m, i) => String(values[i]));
    let out = parts[0];
    for (let i = 1; i < parts.length; i++) out += String(values[i - 1]) + parts[i];
    return out;
  };
  const f = (s, ...values) => typeof s === "string" ? (window.DICT[s] ?? s) : join(s, values);
  f.raw = (s, ...values) => join(s.raw, values);
  return f;
})();
/* só se carrega o dicionário do idioma escolhido */
{
  const file = LANGS.find(l => l[0] === LANG)[2];
  if (file) document.write(`<script src="i18n/${file}.js"><\/script>`);
  document.write(`<script src="i18n/teoria-${file || "pt"}.js"><\/script>`);
  document.write(`<script src="i18n/intro-${file || "pt"}.js"><\/script>`);
}
document.documentElement.lang = LANG;
/* os textos fixos da página */
function translatePage() {
  document.querySelectorAll("[data-tr]").forEach(e => { e.textContent = tr(e.dataset.tr); });
  document.querySelectorAll("[data-tr-label]").forEach(e => { e.setAttribute("aria-label", tr(e.dataset.trLabel)); });
  const select = document.getElementById("lang");
  if (!select) return;
  select.innerHTML = LANGS.map(([id, name]) => `<option value="${id}" ${id === LANG ? "selected" : ""}>${name}</option>`).join("");
  select.onchange = () => { try { localStorage.setItem("mathlearning.lang", select.value); } catch (e) {} location.reload(); };
}
