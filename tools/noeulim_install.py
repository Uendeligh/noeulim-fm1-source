#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Portions Copyright (C) 2026 Uendeligh
# Port discovery adapted from fm1_install.py, Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments.
"""Run the upstream installer with Noeulim's USB names and FM-1 target checks."""
import re
import sys

import fm1_install as upstream


def ambiguous():
    return upstream.InstallError("model", "multiple FM-1 MIDI ports found; connect only the FM-1 to install")


class NoeulimBackend(upstream.MidoBackend):
    # The upstream backend deduplicates port names, which can hide a second FM-1.
    def input_names(self):
        return self.mido.get_input_names()

    def output_names(self):
        return self.mido.get_output_names()


class NoeulimUpdater(upstream.Updater):
    def find(self, want=None, only_port=True):
        outputs = self.backend.output_names()
        names = self.candidates(False)
        selected = self.candidates(True) if self.port and only_port else names
        if not selected:
            return None
        found = None
        try:
            # Loader port names change on reboot, so check other candidates before --port starts an update.
            for name in names:
                base = re.sub(r"\s+\d+$", "", name)
                same = [o for o in outputs if re.sub(r"\s+\d+$", "", o) == base]
                if len(same) > 1 or sum(re.sub(r"\s+\d+$", "", n) == base for n in names) > 1:
                    raise ambiguous()
                if not same:
                    continue
                try:
                    link = self.backend.open(name, same[0])
                except Exception:
                    continue
                try:
                    ident = upstream.handshake(link, 2)
                except BaseException:
                    link.close()
                    raise
                if ident and ident.model in ("FM-1", "ota-FM-1"):
                    if found is None:
                        found = upstream.Device(link, ident, name)
                        continue
                    link.close()
                    raise ambiguous()
                link.close()
                if ident and want is None and only_port and name in selected:
                    raise upstream.InstallError("model", f"the device is {ident.text}; an FM-1 is required")
            if found and found.name in selected and (want is None or want(found.id)):
                result, found = found, None
                return result
        finally:
            if found:
                found.link.close()
        return None


upstream.PORT_RE = re.compile(r"\bnoeulim\b|" + upstream.PORT_RE.pattern, re.I)
upstream.MidoBackend = NoeulimBackend
upstream.Updater = NoeulimUpdater


def main(argv=None, backend=None, out=sys.stdout, ask=upstream.ask_tty):
    args = sys.argv[1:] if argv is None else argv
    if "--yes" in args and "--info" not in args:    # --yes skips the upstream prompt that carries this warning
        print("Keep the USB cable connected until the FM-1 restarts. Do not unplug it while writing.", file=out)
    return upstream.main(argv, backend, out, ask)

if __name__ == "__main__":
    raise SystemExit(main())
