# Vendored stb_image

- Upstream: https://github.com/nothings/stb
- Commit: `2c980bb59875b0d32144a71867fbdebb2f77cd20`
- Version: stb_image 2.30
- Retrieved: 2026-10-01
- Files are unmodified; dual MIT/public-domain license is preserved in `LICENSE` and the header.
- `stb_image.h` SHA-256: `594c2fe35d49488b4382dbfaec8f98366defca819d916ac95becf3e75f4200b3`
- `LICENSE` SHA-256: `bebfe904b14301657e4e5d655c811d51fd31b97c455b9cc2d8600d6bac6cff63`

The implementation is compiled once, in `src/stb_image.c`, with the GIF
decoder enabled. The 22 archived GIFs are single-frame images, copied unchanged
to `assets/ims/` beside the executable and decoded with `stbi_load()` at runtime.
No image conversion is needed. Windows filenames use STB's UTF-8 support.

Retrieve exact copies from
`https://raw.githubusercontent.com/nothings/stb/2c980bb59875b0d32144a71867fbdebb2f77cd20/stb_image.h`
and the `LICENSE` file at the same revision.

Copied unchanged from the native C++ dependency; the implementation is compiled as C17.
