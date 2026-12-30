"use strict";
/* Ditar expressões: o reconhecimento de voz é o do sistema (na app da Apple, pela ponte em WebView.swift);
   aqui as palavras passam a sinais. */
const VOZ = (() => {
  const NUMBERS = { zero: 0, um: 1, uma: 1, dois: 2, duas: 2, "três": 3, quatro: 4, cinco: 5, seis: 6, sete: 7, oito: 8, nove: 9, dez: 10, onze: 11, doze: 12, treze: 13,
    catorze: 14, quatorze: 14, quinze: 15, dezasseis: 16, dezesseis: 16, dezassete: 17, dezessete: 17, dezoito: 18, dezanove: 19, dezenove: 19, vinte: 20, trinta: 30, quarenta: 40,
    cinquenta: 50, sessenta: 60, setenta: 70, oitenta: 80, noventa: 90, cem: 100 };
  const EN = { zero: 0, one: 1, two: 2, three: 3, four: 4, five: 5, six: 6, seven: 7, eight: 8, nine: 9, ten: 10 };
  const ES = { uno: 1, dos: 2, tres: 3, cuatro: 4, siete: 7, ocho: 8, nueve: 9, diez: 10 };
  /* \b do JavaScript não conta as letras acentuadas: as fronteiras são estas */
  const w = p => new RegExp(`(?<![\\p{L}\\d])(?:${p})(?![\\p{L}\\d])`, "giu");
  const RULES = [
    [w("abr(?:e|ir) (?:os )?par[êe]nte[sz][ei]s?|open (?:bracket|parenthes[ie]s)|abre par[ée]ntesis"), " ( "],
    [w("fech(?:a|ar) (?:os )?par[êe]nte[sz][ei]s?|close (?:bracket|parenthes[ie]s)|cierra par[ée]ntesis|fecha m[óo]dulo"), " ) "],
    [w("mais infinito|plus infinity|m[áa]s infinito"), " inf "], [w("menos infinito|minus infinity"), " -inf "], [w("infinito|infinity"), " inf "],
    [w("ra[ií]z c[úu]bica(?: de)?|cube root(?: of)?"), " ∛ "], [w("ra[ií]z(?: quadrada| cuadrada)?(?: de)?|square root(?: of)?"), " √ "],
    [w("ao quadrado|al cuadrado|squared"), "²"], [w("ao cubo|al cubo|cubed"), "³"],
    [w("elevad[oa] (?:ao|à|a)|(?:[àa] )?pot[êe]ncia(?: de)?|to the power(?: of)?"), "^"],
    [w("(?:a )?dividir por|dividido por|a dividir|sobre|divided by|over|entre par[êe]ntesis"), "/"],
    [w("multiplicado por|vezes|times|multiplied by"), "*"],
    [w("menor ou igual(?: a| que)?|less than or equal(?: to)?|menor o igual(?: que| a)?"), "<="], [w("maior ou igual(?: a| que)?|greater than or equal(?: to)?|mayor o igual(?: que| a)?"), ">="],
    [w("menor (?:do )?que|less than"), "<"], [w("maior (?:do )?que|greater than|mayor que"), ">"],
    [w("(?:é )?igual(?: a)?|equals?(?: to)?"), "="],
    [w("mais|plus|m[áa]s"), "+"], [w("menos|minus"), "-"],
    [w("arco seno(?: de)?|arc sine(?: of)?"), " asin "], [w("arco cosseno(?: de)?|arco coseno(?: de)?"), " acos "], [w("arco tangente(?: de)?"), " atan "],
    [w("co-?sseno(?: de)?|coseno(?: de)?|cosine(?: of)?"), " cos "], [w("seno(?: de)?|sine(?: of)?"), " sen "], [w("tangente(?: de)?|tangent(?: of)?"), " tan "],
    [w("logaritmo (?:natural|neperiano)(?: de)?|natural log(?:arithm)?(?: of)?"), " ln "],
    [w("logaritmo (?:na |de |en )?base (\\d+)(?: de)?|log base (\\d+)(?: of)?"), " log_$1$2 "], [w("logaritmo(?: de)?|logarithm(?: of)?"), " log "],
    [w("m[óo]dulo(?: de)?|valor absoluto(?: de)?|absolute value(?: of)?"), " abs "],
    [w("fatorial de|factorial (?:de|of)"), " fatorial "], [w("fatorial|factorial"), "!"],
    [w("xis|equis"), "x"], [w("[íi]psilon"), "y"]
  ];
  /* «integral de … de 0 a 2» */
  const calculus = s => {
    let m;
    const F = "(?:integral|primitiva)(?: de| of)?", L = "(?:limite|l[íi]mite|limit)(?: de| of)?", S = "(?:somat[óo]rio|sumatorio|sum)(?: de| of)?";
    const to = "(?:tende (?:para|a)|tiende a|tends to|approaches)";
    if ((m = new RegExp(`^(.*?)${F} (.*?) (?:de|entre|from) (\\S+) (?:a|até|e|to|hasta) (\\S+)$`, "iu").exec(s))) return `${m[1]}int(${m[2]}; ${m[3]}; ${m[4]})`;
    if ((m = new RegExp(`^(.*?)${F} (.*)$`, "iu").exec(s))) return `${m[1]}int(${m[2]})`;
    if ((m = new RegExp(`^(.*?)${L} (.*?),? (?:quando|cuando|when|as) x ${to} (.+)$`, "iu").exec(s))) return `${m[1]}lim(${m[2]}; ${m[3]})`;
    if ((m = new RegExp(`^(.*?)(?:limite|l[íi]mite|limit) (?:quando|cuando|when|as) x ${to} (\\S+) (?:de|of) (.+)$`, "iu").exec(s))) return `${m[1]}lim(${m[3]}; ${m[2]})`;
    if ((m = new RegExp(`^(.*?)${S} (.*?) (?:com n |de n )?(?:de|from) (\\S+) (?:a|até|to|hasta) (\\S+)$`, "iu").exec(s))) return `${m[1]}sum(${m[2]}; ${m[3]}; ${m[4]})`;
    if ((m = /^(.*?)(?:derivada(?: de)?|derivative(?: of)?) (.+)$/iu.exec(s))) return `${m[1]}d/dx(${m[2]})`;
    return s;
  };
  function toText(said, lang = "pt-PT") {
    let s = " " + String(said).toLowerCase().replace(/[?]+/g, " ").replace(/[.,;:](?=\s|$)/g, " ") + " ";
    const numbers = lang.startsWith("en") ? EN : lang.startsWith("es") ? { ...NUMBERS, ...ES } : NUMBERS;
    for (const [word, n] of Object.entries(numbers)) s = s.replace(w(word), n);
    s = s.replace(/(\d0) e ([1-9])(?!\d)/g, (_, a, b) => +a + +b).replace(/(\d) (?:v[íi]rgula|ponto|coma|point) (\d)/g, "$1,$2");
    for (const [re, to] of RULES) s = s.replace(re, to);
    s = calculus(s.replace(/\s+/g, " ").trim());
    return s.replace(/\s*([+\-*\/^=<>²³!;()]|<=|>=)\s*/g, "$1").replace(/;/g, "; ").replace(/(\d) (?=[a-zπ√(])/g, "$1").replace(/√ /g, "√").replace(/∛ /g, "∛").replace(/\s+/g, " ").trim();
  }

  /* ---------- ouvir ---------- */
  const bridge = () => window.webkit?.messageHandlers?.voz;
  const Web = window.SpeechRecognition || window.webkitSpeechRecognition;
  const locale = () => ({ "pt-BR": "pt-BR", en: "en-US", es: "es-ES" })[document.documentElement.lang] || "pt-PT";
  let listening = null, recognition = null, quiet = 0;
  const available = () => !!(bridge() || Web);
  function stop() {
    if (!listening) return;
    clearTimeout(quiet);
    if (bridge()) bridge().postMessage({ cmd: "stop" }); else recognition?.stop();
    /* o resultado final ainda pode chegar; se não chegar, desliga-se na mesma */
    const current = listening;
    setTimeout(() => { if (listening === current) end(); }, 1500);
  }
  function end(problem) {
    const l = listening; listening = null; clearTimeout(quiet);
    l?.done(problem);
  }
  /* chamado com o que se ouviu até agora (a ponte da app chama isto) */
  function heard(text, final) {
    if (!listening) return;
    if (text) listening.text(toText(text, locale()), text);
    clearTimeout(quiet);
    if (final) end(); else quiet = setTimeout(stop, 2200);
  }
  function start(text, done) {
    if (listening) { stop(); return false; }
    listening = { text, done };
    quiet = setTimeout(stop, bridge() ? 30000 : 8000); /* a primeira vez, há que responder aos pedidos de permissão */
    if (bridge()) bridge().postMessage({ cmd: "start", lang: locale() });
    else {
      recognition = new Web();
      recognition.lang = locale(); recognition.interimResults = true;
      recognition.onresult = e => heard([...e.results].map(r => r[0].transcript).join(""), e.results[e.results.length - 1].isFinal);
      recognition.onerror = e => end(e.error); recognition.onend = () => end();
      try { recognition.start(); } catch (e) { end(e.message); }
    }
    return true;
  }
  return { toText, available, start, stop, ouvi: heard, erro: end };
})();
