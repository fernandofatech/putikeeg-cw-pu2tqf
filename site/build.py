#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Fernando Azevedo PU2TQF
# SPDX-License-Identifier: BSD-3-Clause
"""Writes the static site. Usage: build.py <out-dir> <course.json> <firmware.ihx>. Needs the markdown package.

Portuguese is at the root and English below en/. The wiki is docs/pt and docs/en. [[a||b]] holds both languages.
"""
import html, json, pathlib, re, shutil, sys
import markdown

ROOT = pathlib.Path(__file__).resolve().parent.parent
SITE, DOCS = ROOT / "site", ROOT / "docs"
URL = "https://fernandofatech.github.io/putikeeg-cw-pu2tqf/"
REPO = "https://github.com/fernandofatech/putikeeg-cw-pu2tqf"
WIKI = ["start", "buttons", "course", "games", "qso", "keys", "install", "customize", "build", "help"]
out, course_file, firmware = map(pathlib.Path, sys.argv[1:4])
course = json.loads(course_file.read_text())
version = (ROOT / "firmware/VERSION").read_text().split()[0]
PROSIGNS = {1: "SK", 2: "AR", 3: "BT", 4: "KN", 5: "AS"}

def lang(text, i): return re.sub(r"\[\[(.*?)\|\|(.*?)\]\]", lambda m: m[i + 1], text, flags=re.S)
def show(text): return "".join(f"<{PROSIGNS[ord(c)]}>" if ord(c) < 32 else c for c in text)
def bars(text): return '<span class="code" aria-hidden="true">' + "".join(f'<i class="{"dah" if e == "-" else "dit"}"></i>' for e in course["morse"][text]) + "</span>"
def play(text, i):
    letters = "&ensp;".join(bars(c) for c in text)
    return f'<button class="play" type="button" data-morse="{text}" aria-label="{("Ouvir ", "Play ")[i]}{text}">{letters}</button>'

def page(path, i, body, title, description, current=""):
    """Writes one page. path is relative to the root of its language."""
    depth = path.count("/") + i
    top = "../" * depth or "./"
    root = "../" * path.count("/") or "./"
    twin = top + ("" if i else "en/") + path
    here = URL + ("en/" if i else "") + path
    nav = "".join(f'<a href="{root}{slug}"{" aria-current=page" if slug == current else ""}>{name}</a>' for slug, name in (
        ("course/", ("Curso", "Course")[i]), ("trainer/", ("Treinador", "Trainer")[i]), ("install/", ("Instalar", "Install")[i]), ("wiki/", "Wiki")))
    other = ("English", "Português")[i]
    code = ("pt-BR", "en")
    foot = lang(f"""<p>CW Trainer {version}. [[Feito por||Made by]] Fernando Azevedo, PU2TQF. [[Código em||Code on]] <a href="{REPO}">GitHub</a>, [[licença||license]] BSD-3-Clause.</p>
<p>[[Baseado no||Based on the]] <a href="https://github.com/Quard/putikeeg_cw_trainer">putikeeg_cw_trainer</a> [[de Vadym Zakovinko, UT2UBM. Projeto independente, sem ligação com a PuTiKeeg.||firmware by Vadym Zakovinko, UT2UBM. Independent project, not affiliated with PuTiKeeg.]]</p>""", i)
    text = f"""<!doctype html>
<html lang="{code[i]}">
<head>
<meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>{title}</title>
<meta name="description" content="{html.escape(description, quote=True)}">
<meta property="og:title" content="{html.escape(title, quote=True)}"><meta property="og:description" content="{html.escape(description, quote=True)}">
<meta property="og:image" content="{URL}assets/social.png"><meta property="og:url" content="{here}"><meta name="twitter:card" content="summary_large_image">
<link rel="canonical" href="{here}"><link rel="alternate" hreflang="pt-BR" href="{URL}{path}"><link rel="alternate" hreflang="en" href="{URL}en/{path}">
<link rel="icon" href="{top}assets/icon.svg"><link rel="stylesheet" href="{top}assets/style.css">
</head>
<body>
<header class="top"><div class="wrap"><a class="brand" href="{root}">CW Trainer</a><nav aria-label="{("Principal", "Main")[i]}">{nav}<a href="{twin}" lang="{code[1 - i]}">{other}</a></nav></div></header>
{body.replace("{{root}}", root).replace("{{assets}}", top + "assets").replace("{{shots}}", top + "assets/screens/" + ("pt", "en")[i])}
<footer><div class="wrap">{foot}</div></footer>
</body>
</html>
"""
    assert "{{" not in text and "||" not in re.sub(r"<script.*?</script>|<pre>.*?</pre>", "", text, flags=re.S), path
    target = out / ("en" if i else "") / path / "index.html"
    target.parent.mkdir(parents=True, exist_ok=True)
    target.write_text(text)

def template(name, path, i):
    text = lang((SITE / "pages" / f"{name}.html").read_text(), i)
    title = re.search(r"<title>(.*?)</title>\n", text); about = re.search(r'<meta name="description" content="(.*?)">\n', text)
    text = text.replace(title[0], "").replace(about[0], "")
    text = re.sub(r"\{\{morse:(.*?)\}\}", lambda m: play(m[1], i), text)
    text = text.replace("{{wiring}}", (DOCS / f"wiring.{('pt', 'en')[i]}.svg").read_text())
    page(path, i, text, title[1] + ("" if name == "index" else " | CW Trainer"), about[1], path)

def table(rows, head):
    line = lambda cells, tag: "<tr>" + "".join(f"<{tag}>{c}</{tag}>" for c in cells) + "</tr>"
    return "<table>" + line(head, "th") + "".join(line(r, "td") for r in rows) + "</table>"

def reference(i):
    key, e = ("pt", "en")[i], html.escape
    sound = lambda text, label: f'<button class="play" type="button" data-morse="{e(text, quote=True)}">{e(label)}</button>'
    plain = lambda name: table([(sound(x["code"], show(x["code"])), e(x["meaning"][key])) for x in course[name]], (("Sinal", "Código")[0] if not i else "Signal", ("Significado", "Meaning")[i]))
    chars = [(sound(c, show(c)), bars(c), course["phonetic"][ord(c) - 65].capitalize() if "A" <= c <= "Z" else "") for c in sorted(course["morse"], key=lambda c: (not c.isalpha(), not c.isdigit(), c))]
    T = lambda pt, en: (pt, en)[i]
    return f"""<h1>{T("Consulta rápida", "Quick reference")}</h1><p>{T("Clique num sinal para ouvir. Estas listas saem do mesmo código que roda no aparelho.", "Click a signal to hear it. These lists come from the code that runs on the trainer.")}</p>
<h2 id="morse">{T("Alfabeto Morse e fonético", "Morse and phonetic alphabet")}</h2>{table(chars, (T("Sinal", "Signal"), T("Som", "Sound"), T("Na fonia", "On voice")))}
<h2 id="q">{T("Código Q", "Q codes")}</h2>{plain("qcodes")}
<h2 id="abbr">{T("Abreviações", "Abbreviations")}</h2>{plain("abbr")}
<h2 id="world">{T("Cortesia pelo mundo", "Courtesy words of the world")}</h2>{plain("world")}
<h2 id="countries">{T("Prefixos", "Prefixes")}</h2>{plain("countries")}"""

def wiki(i):
    key = ("pt", "en")[i]
    texts = {slug: (DOCS / key / f"{slug}.md").read_text() for slug in WIKI}
    titles = {slug: re.match(r"# (.*)", t)[1] for slug, t in texts.items()}
    titles["reference"] = ("Consulta rápida", "Quick reference")[i]
    order = WIKI[:6] + ["reference"] + WIKI[6:]
    for n, slug in enumerate(order):
        if slug == "reference": body = reference(i)
        else:
            text = texts[slug]
            text = text.replace("{{ranks}}", "\n".join(f"{k}. {r['name'][key].capitalize()}" for k, r in enumerate(course["ranks"], 1)))
            text = text.replace("{{medals}}", ("| Medalha | Como ganhar |", "| Medal | How to get it |")[i] + "\n|---|---|\n" + "\n".join(f"| {m['name'][key]} | {m['how'][key]} |" for m in course["medals"]))
            body = markdown.markdown(text, extensions=["tables", "fenced_code", "toc", "sane_lists"])
            def link(m):
                name = m[1]
                assert name in titles, f"{slug}: {name}"
                return 'href="../"' if name == WIKI[0] else f'href="{{{{root}}}}wiki/{name}/"'
            body = re.sub(r'href="(\w+)\.md"', link, body)
            body = body.replace(f"../screens/{key}/", "{{shots}}/").replace('src="../', 'src="{{assets}}/')
            for src in re.findall(r'src="(.*?)"', body):
                name = src.replace("{{shots}}", f"screens/{key}").replace("{{assets}}/", "")
                assert (DOCS / name).exists(), f"{slug}: {src}"
        where = lambda s: "{{root}}wiki/" + ("" if s == WIKI[0] else s + "/")
        body = body.replace("<table>", '<div class="scroll"><table>').replace("</table>", "</table></div>")
        side = "".join(f'<li><a href="{where(s)}"{" aria-current=page" if s == slug else ""}>{titles[s]}</a></li>' for s in order)
        around = "".join(f'<a href="{where(order[k])}">{mark[0]}{titles[order[k]]}{mark[1]}</a>' if 0 <= k < len(order) else "<span></span>" for k, mark in ((n - 1, ("← ", "")), (n + 1, ("", " →"))))
        first = re.sub(r"<.*?>", "", re.search(r"<p>(.*?)</p>", body, re.S)[1])[:155]
        page("wiki/" + ("" if slug == WIKI[0] else slug + "/"), i,
             f'<main class="band"><div class="wrap wiki"><nav aria-label="Wiki"><ul>{side}</ul></nav><article>{body}<div class="pager">{around}</div></article></div></main>\n<script type="module" src="{{{{assets}}}}/reference.js"></script>',
             titles[slug] + " | Wiki CW Trainer", html.unescape(first), "wiki/")

if out.exists(): shutil.rmtree(out)
out.mkdir(parents=True)
shutil.copytree(SITE / "assets", out / "assets")
shutil.copytree(DOCS / "screens", out / "assets/screens")
for name in ("fw_download.jpg", "wiring.pt.svg", "wiring.en.svg", "social.png"):
    if (DOCS / name).exists(): shutil.copy(DOCS / name, out / "assets" / name)
shutil.copy(course_file, out / "assets/course.json")
shutil.copy(firmware, out / "assets/firmware.ihx")
(out / ".nojekyll").touch()
for i in (0, 1):
    for name in ("index", "course", "trainer", "install"): template(name, "" if name == "index" else name + "/", i)
    wiki(i)
pages = sorted(out.rglob("index.html"))
# Every internal link and file must exist.
for p in pages:
    for ref in re.findall(r'(?:href|src)="([^"#]*?)(?:#[^"]*)?"', p.read_text()):
        if not ref or re.match(r"https?:|mailto:", ref): continue
        target = (p.parent / ref).resolve()
        assert (target / "index.html").exists() if ref.endswith("/") else target.exists(), f"{p}: {ref}"
(out / "sitemap.xml").write_text('<?xml version="1.0" encoding="UTF-8"?>\n<urlset xmlns="http://www.sitemaps.org/schemas/sitemap/0.9">' + "".join(f"<url><loc>{URL}{p.parent.relative_to(out).as_posix().replace('.', '') + '/' if p.parent != out else URL and ''}</loc></url>" for p in pages) + "</urlset>\n")
print(f"site: {len(pages)} pages in {out}")
