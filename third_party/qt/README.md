# Licence texts of what is shipped beside vanilla (vendored)

The package carries the Qt libraries and Qt WebEngine, so it has to carry
their licence texts as well (LGPLv3 asks for the licence itself to travel
with the binaries). The texts are taken unmodified from the Qt sources:

| file | from | SHA256 |
|---|---|---|
| `LGPL-3.0-only.txt` | `qtwebengine/LICENSES/` of Qt WebEngine 6.140.1 (unchanged from Qt 6.11.2) | `EA7D049C7705DC13AFC202DD18E1827F3484F8212FD3FA7B82FC4A0C363432C9` |
| `GPL-3.0-only.txt` | `qtwebengine/LICENSES/` of Qt WebEngine 6.140.1 (unchanged from Qt 6.11.2) | `0B383D5A63DA644F628D99C33976EA6487ED89AAA59F0B3257992DEAC1171E6B` |
| `LICENSE.Chromium` | `qtwebengine/` of Qt WebEngine 6.140.1 (unchanged from Qt 6.11.2) | `9A6D3B2FB747638198147C6AF23E6BDC5B5D929B75E18B4E6DB656596D39811F` |

`NOTICE.txt` is ours: it names what ships, under which licence, where the
source is, and that Qt is linked dynamically. **It carries version numbers
(Qt 6.12.1, Qt WebEngine 6.140.1, Chromium 140.0.7339.264 -- chrome/VERSION of the shipped sources;
Qt WebEngine is versioned apart from Qt since 6.12) -- when the Qt or the Qt WebEngine this is built against
changes, both this table and `NOTICE.txt` have to be updated.**

`THIRD-PARTY-QT.txt` and `THIRD-PARTY-CHROMIUM.txt` carry the notices of the
third-party code inside those libraries, which their licences ask to travel with
the binaries. `make-third-party.py` writes both, from the Qt sources and the SBOMs
installed with Qt. **Run it again when either version changes**:

    python third_party/qt/make-third-party.py C:/Qt/6.12.1 6.140.1

`THIRD-PARTY-GRAPHICS.txt` is put together by hand, for the DLLs `windeployqt` adds:
Mesa in `opengl32sw.dll` (11.2.2 with LLVM 3.6.2, the strings in the DLL; the text is Qt's
[llvmpipe attribution](https://doc.qt.io/qt-6/qt-attribution-llvmpipe.html), and LLVM's
own [LICENSE.TXT](https://releases.llvm.org/3.6.2/LICENSE.TXT)) and the
DirectX Shader Compiler (its part of `sdk_third_party_notices.rtf` of the Windows SDK
10.0.26100.0, whose `Redist/D3D/x64` the DLLs are from). **Look at it again when Qt or the
Windows SDK changes.**

`NOTICE-edge-only.txt` is the same notice for the package without Qt WebEngine
(`VANILLA_EDGE_ONLY`). It is installed as `NOTICE.txt`, and that package leaves
`LICENSE.Chromium` and `THIRD-PARTY-CHROMIUM.txt` out. **Its Qt version has to be updated together.**

The install rules put the files in `licenses/qt/` of the package,
next to `licenses/webview2/`. The application's own `LICENSE` goes beside
the executable.
