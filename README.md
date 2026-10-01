# John Maeda — Flora Calendar

Restoration of **Calendar #3 “Flora”**, from the [1997 Maeda Studio archive](https://maedastudio.com/1997/cal3/index.php?category=all&next=exists&prev=exists&this=flora_calendar).
The supplied page names `cal2.class`, not `cal3.class`, and declares a 400 × 400 applet.
The page has a 2005 site copyright; the class format does not establish a compilation date.

The requested endpoint is a working C++11 / SDL2 port and a root launch script.
No installers, JVM bundle or web port are planned.

## Preservation layout

- `archive/`: unmodified HTML, six Java classes, 22 GIF assets and SHA-256 provenance.
- `source/cfr/`, `source/procyon/`: independent decompilations, **not original Java sources**.
- `evidence/`: HTTP headers, class and media inventories, bytecode disassembly and validation reports.
- `documentation/restoration-log.md`: dated findings, decisions and validation.
- `desktop/`: Java reference adaptation for comparisons.
- `native-sdl2/`: C++11 restoration, build files and embedded media.
- `reference/`: separately identified Java and C++ captures, never historical screenshots.
- `tools/`: reproducible recovery and validation utilities.

Artwork, original bytecode, images and reconstructed logic are by John Maeda.
The supplied page states “Copyright 2005, John Maeda.” No license grant for the
original material was found on that page.
