#!/usr/bin/env python3
"""Copia os textos da versão web para cpp/content, para se corrigirem num só sítio (web/).

Uso:  python3 tools/export_content.py     (precisa de Playwright com o Chromium)
"""
import functools, http.server, json, pathlib, threading
from playwright.sync_api import sync_playwright

ROOT = pathlib.Path(__file__).resolve().parents[2]
OUT = ROOT / "cpp" / "content"


class Quiet(http.server.SimpleHTTPRequestHandler):
    def log_message(self, *args):
        pass


server = http.server.ThreadingHTTPServer(("127.0.0.1", 0), functools.partial(Quiet, directory=str(ROOT / "web")))
threading.Thread(target=server.serve_forever, daemon=True).start()

with sync_playwright() as p:
    browser = p.chromium.launch()
    for lang in ["pt-PT", "pt-BR", "en", "es"]:
        page = browser.new_page()
        page.add_init_script(f"localStorage.setItem('mathlearning.lang','{lang}')")
        page.goto(f"http://127.0.0.1:{server.server_port}/index.html")
        page.wait_for_function("window.INTRO && typeof TOPICS !== 'undefined' && TOPICS.length > 0")
        data = page.evaluate("""() => TOPICS.map(t => ({
            id: t.id, group: t.group, title: t.title, sub: t.sub,
            intro: (INTRO[t.id] || "") + ((window.INVERSA && INVERSA[t.id]) || ""),
            theory: TEORIA[t.id] || "", materia: t.materia ? (({intro, theory, title, sub, group, id, sym, ...rest}) => rest)(t.materia) : undefined, sym: t.thumb ? "" : (t.sym || ""),
            thumb: t.thumb ? Array.from({length: 61}, (_, i) => { const y = t.thumb(-6 + i * 0.2); return isFinite(y) ? Math.round(y * 100) / 100 : null; }) : []
        }))""")
        text = json.dumps({"topics": data}, ensure_ascii=False, indent=1)
        (OUT / f"{lang}.json").write_text(text + "\n", encoding="utf-8")
        print(lang, len(data), "temas")
        dictionary = page.evaluate("() => window.DICT")
        (OUT / f"dict-{lang}.json").write_text(json.dumps(dictionary, ensure_ascii=False, indent=0) + "\n", encoding="utf-8")
        page.close()
    browser.close()
server.shutdown()
