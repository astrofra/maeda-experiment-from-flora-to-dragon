#!/usr/bin/env python3
"""Recreate Flora panel 01 with named anchors, tangent handles and a legend.

Reuse the original plotting model and configuration 2 without editing the
original exports. The labels are editorial, not names recovered from Java.
"""
from __future__ import annotations

import argparse
import importlib.util
from pathlib import Path
import sys

import matplotlib

ROOT = Path(__file__).resolve().parents[1]
STEM = "01-grammaire-bezier-annotee"


def load_model():
    spec = importlib.util.spec_from_file_location(
        "flora_analysis", ROOT / "tools/plot-flora-analysis.py")
    model = importlib.util.module_from_spec(spec)
    sys.modules[spec.name] = model
    spec.loader.exec_module(model)
    return model


def make_figure(model):
    import matplotlib.pyplot as plt

    plt.rcParams.update({"font.family": "DejaVu Sans", "font.size": 12,
                         "text.color": model.INK, "pdf.fonttype": 42})
    sources = model.Sources(ROOT / "source/cfr")
    curves = model.petal2(sources.presets[1])
    colors = (model.TEAL, model.ORANGE, model.PLUM, "#5164a0")
    fig = plt.figure(figsize=(10.5, 7))
    ax = fig.add_axes((.015, .045, .66, .91))
    ax.set(xlim=(-240, 240), ylim=(365, -35), aspect="equal")
    ax.axis("off")
    # Stop the axis before the centered O/Q labels to keep their text clear.
    ax.plot([0, 0], [-8, 328], color=model.MUTED, lw=1, ls=":", zorder=0)

    # Each cubic is P0, P1, P2, P3. Only P0 and P3 lie on the contour.
    handles = (("U", "A"), ("B", "V"), ("V′", "B′"), ("A′", "U′"))
    offsets = (((8, 10), (12, 0)), ((-12, 0), (10, -13)),
               ((-10, -13), (12, 0)), ((-12, 0), (-8, 10)))
    for curve, color, labels, positions in zip(curves, colors, handles, offsets):
        ax.plot(*curve.T, color=color, lw=1.25, ls="--", alpha=.85)
        model.draw_curve(ax, curve, color=color, lw=3, zorder=3)
        ax.plot(*curve[1:3].T, linestyle="none", marker="s", ms=7,
                markerfacecolor="none", markeredgecolor=color,
                markeredgewidth=1.6, zorder=5)
        for point, label, offset in zip(curve[1:3], labels, positions):
            ax.annotate(label, point, xytext=offset, textcoords="offset points",
                        ha="left" if offset[0] > 0 else "right", va="center",
                        color=color, fontsize=13, weight="bold", zorder=6)

    anchors = (("O", (0, 16), "center"),
               ("P  (e, f)", (12, -10), "left"),
               ("Q  (0, h)", (0, -23), "center"),
               ("P′  (−e, f)", (-12, -10), "right"))
    for curve, (label, offset, alignment) in zip(curves, anchors):
        ax.plot(*curve[0], "o", color=model.INK, ms=6.5, zorder=5)
        ax.annotate(label, curve[0], xytext=offset, textcoords="offset points",
                    ha=alignment, va="center", fontsize=12, zorder=6)

    legend = fig.add_axes((.70, .12, .28, .76))
    legend.set(xlim=(0, 1), ylim=(0, 1))
    legend.axis("off")
    legend.text(0, .96, "LES QUATRE BÉZIERS", fontsize=12, weight="bold")
    endpoints = ("O → P", "P → Q", "Q → P′", "P′ → O")
    for index, (color, ends, controls) in enumerate(zip(colors, endpoints, handles)):
        y = .86 - index * .135
        legend.plot([0, .16], [y, y], color=color, lw=3, solid_capstyle="round")
        legend.text(.22, y, f"Bézier {index + 1}  ·  {ends}", va="center", fontsize=12)
        legend.text(.22, y - .044, f"Poignées : {controls[0]}, {controls[1]}",
                    va="center", fontsize=10, color=model.MUTED)

    legend.text(0, .32, "LES POINTS DE CONTRÔLE", fontsize=11, weight="bold")
    legend.plot([.025], [.255], "o", color=model.INK, ms=6.5)
    legend.text(.11, .255, "Sur la courbe : O, P, Q, P′", va="center", fontsize=10)
    legend.plot([.025], [.195], marker="s", ms=7, markerfacecolor="none",
                markeredgecolor=model.MUTED, markeredgewidth=1.6)
    legend.text(.11, .195, "Poignées des tangentes", va="center", fontsize=10)
    legend.plot([0, .08], [.135, .135], color=model.MUTED, lw=1.25, ls="--")
    legend.text(.11, .135, "Polygones de contrôle", va="center", fontsize=10)
    legend.text(0, .025, "Le signe ′ indique le point symétrique.\nO = (0, 0)",
                fontsize=9, color=model.MUTED, linespacing=1.6, va="top")
    return fig


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output-dir", type=Path,
                        default=ROOT / "dist/flora-analysis/figures")
    parser.add_argument("--dpi", type=int, default=600)
    args = parser.parse_args()
    if args.dpi <= 0:
        parser.error("--dpi must be positive")
    matplotlib.use("Agg")
    import matplotlib.pyplot as plt

    fig = make_figure(load_model())
    args.output_dir.mkdir(parents=True, exist_ok=True)
    for extension in ("png", "pdf"):
        output = args.output_dir / f"{STEM}.{extension}"
        fig.savefig(output, dpi=args.dpi, transparent=True)
        print(output.resolve())
    plt.close(fig)


if __name__ == "__main__":
    main()
