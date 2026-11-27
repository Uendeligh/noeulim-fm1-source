#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The pages' scripts parse: the installer as tools/make_pages.py puts it together (fm1pkg.js and fm1ota.js
inlined), and the emulator's. A script that doesn't parse leaves the page dead: no labels on its buttons, nothing
installs (FoMni 0.4's installer declared STOCK_SHA256 a second time, after fm1ota.js had it). After FoMni's
tests/page_script_test.py.   python3 tests/page_script_test.py   (needs node)"""
import re
import subprocess
import sys
from pathlib import Path

SRC = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(SRC / "tools"))
from make_pages import RESCUE_PIN, RESCUE_SHA256, installer_lib, release_product, rescue_script  # noqa: E402


def check(name, js, module):
    r = subprocess.run(["node", "--check", "--input-type=" + ("module" if module else "commonjs")], input=js,
                       capture_output=True, text=True)
    if r.returncode:
        sys.exit(f"{name}: the script does not parse:\n{r.stderr}")
    print(f"ok {name}")


page = (SRC / "web" / "zen_installer.html").read_text(encoding="utf-8")
lib = installer_lib()
assert release_product("1.0") == "FM-1_4010000"
assert release_product("1.23.4-beta") == "FM-1_4012304"
probe = (SRC / "tests/noeulim_ota_test.js").read_text(encoding="utf-8")
subprocess.run(["node", "--input-type=module"], input=lib + "\n" + probe, text=True, check=True)
assert "new NoeulimUpdater(midi, log)" in page and "up.resume(" not in page
page = page.replace("/*LIB*/", lib).replace("/*META*/", '{"version": "0", "product": "FM-1_6000000", "pkg": ""}')
check("installer", re.search(r'<script type="module">(.*?)</script>', page, re.S).group(1), True)
emu = (SRC / "web" / "emu" / "index.html").read_text(encoding="utf-8")
check("emulator", re.search(r"<script>(.*?)</script>", emu, re.S).group(1), False)
rescue = rescue_script()   # the site's rescue script: fm1_rescue.py pinned and checked before sudo runs it
assert "/main/tools" not in rescue.split("\n", 3)[3] and f"/{RESCUE_PIN}/tools" in rescue
assert rescue.index(RESCUE_SHA256) < rescue.index("exec sudo")
subprocess.run(["bash", "-n"], input=rescue, text=True, check=True)
print("ok rescue script")
