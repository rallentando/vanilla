# Writes the notices of the third-party code inside the Qt libraries which ship with vanilla:
#
#   THIRD-PARTY-QT.txt        what Qt itself bundles, from the 'qt_attribution.json' files of its sources
#   THIRD-PARTY-CHROMIUM.txt  what Qt WebEngine and Qt PDF carry, from the SBOMs installed with them
#
#   python make-third-party.py C:/Qt/6.12.1 6.140.1
#
# The Qt directory needs the sources ('Src'). Run it again when either version changes, and see README.md.

import json
import os
import re
import sys

QT, ENGINE = sys.argv[1], sys.argv[2]
HERE = os.path.dirname(os.path.abspath(__file__))
SBOM = os.path.join(QT, "msvc2022_64", "sbom")
LINE = "=" * 78 + "\n"

# the modules whose libraries are in the package, and the entries of theirs which are not in a
# Windows build: other platforms, build tools, tests, and the parts of Qt Multimedia and Qt SQL
# which are not shipped.
MODULES = ["qtbase", "qtsvg", "qtdeclarative", "qtmultimedia", "qtpositioning", "qtwebchannel", "qtwebview"]
LEFT_OUT = re.compile(
    r"^(extra-cmake-modules|kwin|android-.*|forkfd|pixman|sqlite|dejayvu|appmenu|wayland-.*|wlr-.*|xdg-.*|"
    r"fractional-scale-v1|presentation-time\.xml|xcb-xinput|qeventdispatcher_cf|libdbus-1-headers|"
    r"cocoa-platform-plugin|cmake-runcmake-test-modules|catch2|cycle|linuxperf|valgrind|"
    r"eigen|ffmpeg.*|pffft|resonance-audio|signalsmith-stretch)$")


def read(path):
    with open(path, encoding="utf-8", errors="replace") as f:
        return f.read().replace("\r\n", "\n").strip("\n") + "\n"


def write(name, text):
    with open(os.path.join(HERE, name), "w", encoding="utf-8", newline="\r\n") as f:
        f.write(text)
    print(name, len(text))


def one_line(value):
    return " ".join(("\n".join(value) if isinstance(value, list) else str(value or "")).split())


def qt():
    entries, standard = [], set()
    for module in MODULES:
        for folder, folders, files in os.walk(os.path.join(QT, "Src", module)):
            folders[:] = sorted(d for d in folders if d not in ("tests", "examples"))
            if "qt_attribution.json" not in files:
                continue
            found = json.loads(read(os.path.join(folder, "qt_attribution.json")), strict=False)
            for e in found if isinstance(found, list) else [found]:
                if LEFT_OUT.match(e["Id"]) or "tools" in e.get("QtParts", []):
                    continue
                own = e.get("LicenseFiles") or e.get("LicenseFile") or []
                own = [own] if isinstance(own, str) else own
                texts = [read(os.path.join(folder, f)) for f in own]
                head = e["Name"] + (" " + e["Version"] if e.get("Version") else "") + "\n"
                head += "Licence: " + e["LicenseId"] + "\n"
                if e.get("Homepage"):
                    head += "Home page: " + e["Homepage"] + "\n"
                copyright = e.get("Copyright") or ""
                head += ("\n".join(copyright) if isinstance(copyright, list) else copyright).strip() + "\n"
                if not texts:
                    names = [n for n in re.split(r" AND | OR | WITH |[()]", e["LicenseId"]) if n]
                    standard.update(names)
                    head += "The text is under '" + "', '".join(names) + "' at the end of this file.\n"
                entries.append((e["Name"].lower(), head + "".join("\n" + t for t in texts)))
    if not entries:
        sys.exit("no 'qt_attribution.json' under " + QT)
    text = ("THIRD-PARTY CODE IN THE QT LIBRARIES\n\n"
            "Collected from the sources of Qt by 'make-third-party.py'. Not every library named\n"
            "here is in every package of vanilla.\n\n"
            "This software is based in part on the work of the Independent JPEG Group.\n\n"
            "Portions of this software are copyright (c) The FreeType Project\n"
            "(https://www.freetype.org). All rights reserved.\n\n")
    for _, body in sorted(entries):
        text += LINE + body + "\n"
    for name in sorted(standard):
        folder = os.path.join(QT, "Src", "qtbase", "LICENSES")
        text += LINE + "Licence text: " + name + "\n\n" + read(os.path.join(folder, name + ".txt")) + "\n"
    write("THIRD-PARTY-QT.txt", text)


def chromium():
    text = ("THIRD-PARTY CODE IN QT WEBENGINE AND QT PDF\n\n"
            "Collected from the SBOMs of Qt WebEngine " + ENGINE + " by 'make-third-party.py'.\n\n")
    for title, part in (("Qt WebEngine", "webengine"), ("Qt PDF", "pdf")):
        spdx = read(os.path.join(SBOM, "qtwebengine-chromium-%s-%s.spdx" % (part, ENGINE)))
        found = re.findall(r"LicenseID: LicenseRef-(\S+)\nExtractedText: <text>(.*?)</text>", spdx, re.S)
        if not found:
            sys.exit("no licence texts in the SBOM of " + title)
        for name, body in found:
            name = re.sub(r"^QtWebEngine-Chromium-(Webengine-|Pdf-)?", "", name, flags=re.I)
            text += LINE + title + ": " + name + "\n\n" + body.strip("\n") + "\n\n"
    write("THIRD-PARTY-CHROMIUM.txt", text)


qt()
chromium()
