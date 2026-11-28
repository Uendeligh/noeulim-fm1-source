#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Make the NOEULIM site:

  index.html                    what NOEULIM is, and the ways in (web/site/index.html)
  guide/index.html              the controls (web/site/guide.html)
  img/                          screens (docs/img; the gallery from the host simulator: tools/site_gallery.sh)
  emu/                          NOEULIM in the browser (build/emu, from web/emu/build.sh)
  install/index.html            the web installer (web/zen_installer.html, with fm1pkg.js, fm1ota.js and
                                the package's metadata inlined; Chrome or Edge, Web MIDI)
  firmware/noeulim-VERSION.fwsc   the package the installer writes; also the download

  NOEULIM_REPO=https://github.com/OWNER/REPO tools/make_pages.py build/noeulim-1.0.fwsc 1.0 OUT_DIR

The package is NOEULIM's (its identity, FM-1_4XXYYZZ): that is what
the installer checks the download against and what the FM-1 reports after the install. The wasm,
worklet scripts get the version as a query string so a plain reload sees a new build."""
import hashlib
import html
import json
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path

from build import release_product

SRC = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(SRC / "web"))
from make_site import product_of, strip_module  # noqa: E402  (Felucca's: the package format)

REPO = os.environ.get("NOEULIM_REPO", "")      # the public repository: the installer links its source and recovery notes

SITE = SRC / "web" / "site"                     # the landing page and the guide (their text lives there)

# FoMni's tools/fm1_rescue.sh (protected: kept as upstream) fetches fm1_rescue.py from fm1-x0x's main branch and
# runs it with sudo. The site's copy pins the commit (fm1_rescue.py with the UC25HQ80 fixes) and checks the file.
RESCUE_PIN = "86e7e1f98572537cb3e59be71c6b1de558e7e39f"
RESCUE_SHA256 = "d4fb6265ed1908ff074c08c611c9f0ffe2f44249ec12779583fc2e67c37399ec"


def rescue_script():
    """tools/fm1_rescue.sh with fm1_rescue.py pinned to RESCUE_PIN and checked against RESCUE_SHA256 before it runs"""
    t = (SRC / "tools/fm1_rescue.sh").read_text(encoding="utf-8")
    raw = 'RAW="https://raw.githubusercontent.com/charlesvestal/fm1-x0x/main/tools"\n'
    fetch = 'curl -fsSL -o fm1_rescue.py "$RAW/fm1_rescue.py"\n'
    if t.count(raw) != 1 or t.count(fetch) != 1:
        raise SystemExit("tools/fm1_rescue.sh changed: check RESCUE_PIN in tools/make_pages.py")
    check = (f'if [ "$(shasum -a 256 fm1_rescue.py | cut -d\' \' -f1)" != "{RESCUE_SHA256}" ]; then\n'
             '    echo "fm1_rescue.py is not the expected file. Nothing was done; send this output."\n'
             '    rm -f fm1_rescue.py\n'
             '    exit 1\n'
             'fi\n')
    return t.replace(raw, raw.replace("/main/", f"/{RESCUE_PIN}/")).replace(fetch, fetch + check)


def bust(path, version):
    """the scripts and the wasm are fetched by name: give them the version as a query string"""
    v = re.sub(r"[^A-Za-z0-9.-]", "-", version)
    s = path.read_text(encoding="utf-8")
    for name in ("zen1.wasm", "worklet.js", "bench.js", "syx.js", "session.js"):
        s = re.sub(r'(["\'](?:\./)?' + re.escape(name) + r')(["\'])', r"\1?v=" + v + r"\2", s)
    path.write_text(s, encoding="utf-8")


def installer_lib():
    pkg = strip_module((SRC / "web/fm1pkg.js").read_text(encoding="utf-8"))
    ota = strip_module((SRC / "web/fm1ota.js").read_text(encoding="utf-8"))
    noeulim = (SRC / "web/noeulim_ota.js").read_text(encoding="utf-8")
    return "\n".join((pkg, ota, noeulim))


def main(pkg, version, out):
    if not re.fullmatch(r"https://[^\s]+", REPO):
        raise SystemExit("set NOEULIM_REPO to the public repository URL (the install page links its source to it)")
    pkg, out = Path(pkg), Path(out)
    raw = pkg.read_bytes()
    product = product_of(raw)
    if product == "FM-1_4000000" or product != release_product(version):
        raise SystemExit(f"{pkg}: identity {product!r} does not identify a public release {version}")
    if b"FELUCCA-LOADER-1" not in raw:
        raise SystemExit(f"{pkg}: no update loader in it")
    name = f"noeulim-{re.sub(r'[^A-Za-z0-9.-]', '-', version)}.fwsc"
    sha = os.environ.get("SITE_SHA", "")       # (a commit named by hand)
    try:
        sha = sha or subprocess.run(["git", "rev-parse", "--short", "HEAD"], cwd=SRC, capture_output=True, text=True).stdout.strip() or "?"
    except OSError:
        sha = "?"
    def fill(t):
        return t.replace("__VERSION__", html.escape(version)).replace("__PKG__", name).replace("__REPO_SHORT__", re.sub(r"^https?://", "", REPO)) \
                .replace("__REPO__", REPO) \
                .replace("__SHA__", sha)
    if out.exists():
        shutil.rmtree(out)
    for d in ("install", "firmware"):
        (out / d).mkdir(parents=True)
    (out / "install/fm1_rescue.sh").write_text(rescue_script(), encoding="utf-8")
    shutil.copy(pkg, out / "firmware" / name)
    page = fill((SRC / "web" / "zen_installer.html").read_text(encoding="utf-8"))
    lib = installer_lib()
    meta = json.dumps({"version": version, "product": product, "pkg": "../firmware/" + name, "sha256": hashlib.sha256(raw).hexdigest()})
    for mark in ("/*LIB*/", "/*META*/"):
        if page.count(mark) != 1:
            raise SystemExit(f"zen_installer.html must contain {mark} once")
    (out / "install" / "index.html").write_text(page.replace("/*LIB*/", lib).replace("/*META*/", meta), encoding="utf-8")
    shutil.copytree(SRC / "docs" / "img", out / "img")
    shutil.copytree(SITE / "field", out / "field")
    (out / "index.html").write_text(fill((SITE / "index.html").read_text(encoding="utf-8")), encoding="utf-8")
    (out / "guide").mkdir()
    # the manual sits in guide/ on the site, the screens in img/ beside it
    manual = (SRC / "docs" / "사용설명서.md").read_text(encoding="utf-8").replace("](img/", "](../img/")
    (out / "guide" / "noeulim-manual.ko.md").write_text(manual, encoding="utf-8")
    (out / "guide" / "index.html").write_text(fill((SITE / "guide.html").read_text(encoding="utf-8")), encoding="utf-8")
    for page, base in ((out / "index.html", out), (out / "guide" / "index.html", out / "guide")):   # (every picture
        for src in re.findall(r'src="([^"]+\.png)"', page.read_text(encoding="utf-8")):            # there)
            if not (base / src).resolve().exists():
                raise SystemExit(f"{page}: no {src}: run tools/site_gallery.sh")
    emu = SRC / "build" / "emu"                 # (the audition bench is a developer's tool: web/bench/, not on the site)
    if not (emu / "zen1.wasm").exists():
        raise SystemExit("no build/emu/zen1.wasm: run web/emu/build.sh (needs Emscripten)")
    (out / "emu").mkdir()
    for f in ("worklet.js", "zen1.wasm"):
        shutil.copy(emu / f, out / "emu" / f)
    (out / "emu" / "index.html").write_text(fill((SRC / "web" / "emu" / "index.html").read_text(encoding="utf-8")), encoding="utf-8")
    for f in ("emu/index.html",):
        bust(out / f, version)
    shutil.copy(SITE / "site.css", out / "site.css")
    shutil.copy(SITE / "language.js", out / "language.js")
    shutil.copy(SITE / "motion.js", out / "motion.js")
    shutil.copy(SITE / "inkfield.js", out / "inkfield.js")
    shutil.copytree(SITE / "reel", out / "reel")
    shutil.copy(SITE / "showreel.js", out / "showreel.js")
    routes = {"": ("Overview", "소개"), "guide": ("Guide", "사용법"), "emu": ("Emulator", "에뮬레이터"),
              "install": ("Install", "설치")}
    for route in routes:
        root = "../" if route else "./"
        template = (out / route / "index.html").read_text(encoding="utf-8")
        for index, lang in enumerate(("en", "ko")):
            korean = lang == "ko"
            suffix = "index.ko.html" if korean else ""
            path = out / route / (suffix or "index.html")
            page = re.sub(r"\{\{([^{}]*?)\|\|([^{}]*?)\}\}", lambda m: m[index + 1], template)
            page = re.sub(r'<html lang="(?:en|ko)">', f'<html lang="{lang}">', page, count=1)
            if korean:
                page = re.sub(r'href="((?:\.\./|\./)?(?:guide/|emu/|install/)|\.\./|\./)"',
                              lambda m: f'href="{m[1]}{suffix}"', page)
                if route == "emu":
                    start = page.index('<div class="help">')
                    end = page.index("</main>", start)
                    page = page[:start] + (SITE / "emu-help.ko.html").read_text() + page[end:]
                    for original, translation in json.loads((SITE / "emu-ko.json").read_text()).items():
                        page = page.replace(original, translation)
                elif route == "install":
                    page = page.replace("Install · NOEULIM", "설치 · Noeulim").replace(">Install NOEULIM<", ">Noeulim 설치<")
                    start = page.index("NOEULIM is built on", page.index("<footer>"))
                    end = page.index('<span data-t="license">', start)
                    page = page[:start] + ("Noeulim은 ZEN-1, FuMi-1, FoMni와 Felucca를 바탕으로 합니다. "
                                           "FM 엔진은 Dexed msfa(Apache-2.0), 현장 녹음은 Freesound(CC0)입니다. "
                                           "M-VAVE 및 FM-1 상표는 각 소유자에게 속하며 Noeulim은 독립 프로젝트입니다.<br>") + page[end:]
            links = []
            for target, labels in routes.items():
                current = ' aria-current="page"' if target == route else ""
                href = root + (target + "/" if target else "") + suffix
                links.append(f'<a href="{href}"{current}>{labels[index]}</a>')
            other, label = ("en", "English") if korean else ("ko", "한국어")
            switch = "index.html" if korean else "index.ko.html"
            bar = (f'<div class="sitebar"><div class="sitebar-inner"><a class="signature" href="{root}{suffix}">Noeulim</a>'
                   f'<nav aria-label="{("Site menu", "사이트 메뉴")[index]}">{"".join(links)}</nav>'
                   f'<a class="language-choice" lang="{other}" hreflang="{other}" href="{switch}?lang={other}">{label}</a></div></div>')
            page = page.replace("</head>", f'<link rel="stylesheet" href="{root}site.css"><script src="{root}language.js"></script></head>', 1)
            page = page.replace("<body>", f'<body class="site-page {route or "home"}">{bar}', 1)
            if route:
                foot = (f'<footer class="colophon"><span><a href="{root}{suffix}">Noeulim</a> · Uendeligh · <a href="https://www.youtube.com/@uendeligh" rel="me noopener">{("Check out my YouTube to learn Noeulim", "제 유튜브에서 노을림을 배워 보세요")[index]}</a></span>'
                        f'<span>FM-1 · {html.escape(version)} · GPL-3.0</span></footer>')
                if route in ("guide", "emu"):
                    page = page.replace(bar, bar + '<canvas id="ink-field" aria-hidden="true"></canvas>', 1)
                    foot = foot.replace("</footer>", '<button id="ink-toggle" type="button" hidden></button></footer>')
                    foot += f'<script type="module" src="{root}inkfield.js"></script>'
                page = page.replace("</body>", foot + "</body>", 1)
            path.write_text(page, encoding="utf-8")
    (out / ".nojekyll").write_text("")
    print(f"site: {out}: index.html, install/ ({product}), emu/, firmware/{name} ({len(raw)} B)")


if __name__ == "__main__":
    if len(sys.argv) != 4:
        sys.exit(__doc__)
    main(*sys.argv[1:4])
