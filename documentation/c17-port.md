# Independent Java to C17 port

## 2026-10-01 — Request and source boundary

The user requested a second native port, in C17, directly from `desktop/src`,
using the same SDL version as the C++ application. The purpose is to study the
transformation from Java's object-oriented structure to procedural C. The user
explicitly excluded inspiration from any previous C port.

This implementation reads the seven files in `desktop/src/main/java/` as its
behavioral source. No previous C implementation or C++ application source is
read or translated. The existing root README, native CMake configuration,
launcher, CMake cache, STB provenance and language-neutral scenario data were
inspected for environment and validation interoperability only. The working
tree and index were clean at the start. The installed native configuration uses
classic SDL **2.32.6**, linked statically. The C port will require that exact
version by default. STB is a third-party C decoder, not artwork logic; its
unchanged, licensed upstream header may be reused.

## Source observations and implementation decisions

- `cal2panel` owns eight presets, five float interpolators and six integer
  interpolators. Although `npetals` is 14, the loop draws **13** petals.
- `efloat.next` and `eint.next` set `cx` to the new target immediately. The
  first subsequent `val` returns the previous sample without updating `cx`.
  Repeated releases and interrupted morphs must retain this behavior.
- The geometry uses binary32 arithmetic, double trigonometry, integer degree
  division, Java truncation toward zero and recursive 16.16 Bézier subdivision.
  C must explicitly handle Java wrapping and signed right shifts.
- The Java reference samples a coherent epoch-based monotonic clock per frame.
  Rotation and easing depend on elapsed milliseconds, not increments per frame.
  Its Swing timer requests a redraw every 5 ms. No fixed-step movement model
  needs to be invented; interrupted morphs still depend on the last sampled `cx`.
- AWT draws images and the date before petals, then a dark-gray border. Original
  GIF files remain external, copied unchanged from `archive/assets/ims/`.
- New code belongs in `native-c17/`; existing implementations remain intact.
  C structs hold data only. Free functions receive explicit state, time, drawing
  buffers and asset arguments; there is no inheritance or function-pointer
  emulation of Java classes. Resource ownership and failures become explicit.
- Geometry/color traces and decoded assets will be checked against fresh Java
  runs. Raster coverage is a separate measurement, not presumed identical.

This document is maintained during implementation. Results below must describe
checks actually run, not planned checks.

## Runnable implementation milestone

Apple Clang 15 compiled every application and decoder translation unit as C17.
Application code uses `-Wall -Wextra -Wpedantic -Werror -ffp-contract=off`.
`--version` confirmed SDL headers and runtime 2.32.6. CTest passed both the SDL
event-queue probe and invalid leap-date rejection. A Cocoa window rendered and
closed after a bounded live run, and produced `/tmp/flora-c17-live.ppm`.

Fresh Java fixtures and C fixtures for `tools/scenarios.txt` matched every
polygon coordinate and color across all 18 captured states. The decoded-media
atlases were pixel-identical. Initial scan conversion differs from AWT at
0.076875–0.94375% of pixels in these frames; this is measured raster coverage,
not a geometry discrepancy. The full reproducible report is the next milestone.

The first live event probe failed because the synthetic coordinate test ran
after installing logical-size filtering on a real window. Moving the isolated
queue probe before window creation made both dummy and Cocoa checks pass.
The application's live handler still receives SDL logical coordinates.
