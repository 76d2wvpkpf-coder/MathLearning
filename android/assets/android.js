/* Na app para Android: as mesmas pontes que a app da Apple oferece à página (falar.js, voz.js). */
(() => {
  if (!window.Android) return;
  document.documentElement.classList.add("android");  // ajustes de desempenho em style.css
  const bridge = name => ({ postMessage: body => window.Android.post(name, JSON.stringify(body)) });
  window.webkit = { messageHandlers: { fala: bridge("fala"), voz: bridge("voz") } };
})();
