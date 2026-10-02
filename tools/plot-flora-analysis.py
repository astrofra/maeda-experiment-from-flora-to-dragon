#!/usr/bin/env python3
"""Explain Flora's CFR formulas in a standalone Matplotlib plate (French).

This is a deterministic study, not an applet port. Presets and constants are
read from source/cfr; the small numerical model below translates the cited
methods. No Java execution or network access is needed to generate the plate.
"""
from __future__ import annotations

import argparse
from dataclasses import dataclass
import hashlib
import json
import math
from pathlib import Path
import re

import matplotlib
import numpy as np

ROOT = Path(__file__).resolve().parents[1]
F = np.float32
INTEGER_PARAMETERS = {4, 5, 7}
PARAMETERS = ("a / loarm", "b / arma", "c / armb", "d / rot", "e / x",
              "f / y", "g / hiarm", "h / hiy")
# java.awt.Color's predefined sRGB constants, not Matplotlib's named colors.
AWT_COLORS = {"pink": (255, 175, 175), "blue": (0, 0, 255),
              "orange": (255, 200, 0), "red": (255, 0, 0),
              "white": (255, 255, 255), "green": (0, 255, 0),
              "yellow": (255, 255, 0)}
INK, MUTED, PAPER = "#20313b", "#647078", "#f7f4ee"
TEAL, PLUM, ORANGE = "#087f8c", "#943c75", "#d67b28"


@dataclass
class Preset:
    values: np.ndarray
    rgb: tuple[int, int, int]


class Sources:
    def __init__(self, directory: Path):
        self.directory = directory
        self.text = {name: (directory / name).read_text(encoding="utf-8")
                     for name in ("cal2panel.java", "Ctm.java", "efloat.java", "eint.java")}
        panel = self.text["cal2panel.java"]
        self.duration = int(re.search(r"int gdur = (\d+);", panel)[1])
        self.npetals = int(re.search(r"int npetals = (\d+);", panel)[1])
        self.period = int(re.search(r"t % (\d+)L", panel)[1])
        self.min_scale = F(re.search(r"float sc = ([\d.]+)f", panel)[1])
        self.max_scale = F(re.search(r"float maxsc = ([\d.]+)f", panel)[1])
        self.threshold = int(re.search(r"if \(dx \+ dy > (\d+)\)", self.text["Ctm.java"])[1])
        self.presets = []
        for match in re.finditer(r"this\.addval\(([^;]+), (Color\.\w+|new Color\([\d, ]+\))\);", panel):
            values = [F(v.strip().removesuffix("f")) for v in match[1].split(",")]
            if len(values) != 8:
                raise ValueError("Expected eight petal parameters in addval()")
            color = match[2]
            rgb = (tuple(map(int, re.findall(r"\d+", color))) if color.startswith("new")
                   else AWT_COLORS[color.split(".")[1]])
            self.presets.append(Preset(np.array(values, dtype=np.float32), rgb))
        if len(self.presets) != 8:
            raise ValueError("This analysis expects Flora's eight CFR configurations")

    def method(self, filename: str, name: str) -> tuple[str, int, int]:
        text = self.text[filename]
        declaration = re.search(r"^    public [^\n]*\b" + name + r"\([^\n]*\) \{", text, re.M)
        if declaration is None:
            raise ValueError(f"Missing source method: {filename}:{name}")
        begin = declaration.start()
        depth, end = 1, declaration.end()
        while depth:
            depth += (text[end] == "{") - (text[end] == "}")
            end += 1
        return text[begin:end], text.count("\n", 0, begin) + 1, text.count("\n", 0, end) + 1

    def ref(self, filename: str, method: str) -> str:
        _, first, last = self.method(filename, method)
        return f"{filename}:{first}–{last} · {method}()"


def efloat(a, b, elapsed: int, duration: int):
    """efloat.val(): retain each float32 operation, including the order."""
    a, b = F(a), F(b)
    if elapsed == 0:
        return a
    if elapsed >= duration:
        return b
    top, bot = (duration - elapsed) ** 3, duration ** 3
    return F(F(F(top) * F(a - b)) / F(bot) + b)


def eint(a: int, b: int, elapsed: int, duration: int) -> int:
    """eint.val(): Java signed integer division truncates toward zero."""
    if elapsed == 0:
        return int(a)
    if elapsed >= duration:
        return int(b)
    numerator = (duration - elapsed) ** 3 * (int(a) - int(b))
    quotient = abs(numerator) // duration ** 3
    return (-quotient if numerator < 0 else quotient) + int(b)


def interpolate(start: Preset, end: Preset, elapsed: int, duration: int) -> Preset:
    values = [(eint(int(a), int(b), elapsed, duration) if i in INTEGER_PARAMETERS
               else efloat(a, b, elapsed, duration))
              for i, (a, b) in enumerate(zip(start.values, end.values))]
    rgb = tuple(eint(a, b, elapsed, duration) for a, b in zip(start.rgb, end.rgb))
    return Preset(np.array(values, dtype=np.float32), rgb)


def petal2(preset: Preset) -> np.ndarray:
    """cal2panel.petal2(): the four cubic control polygons, in drawing order."""
    loarm, arma, armb, rot, x, y, hiarm, hiy = preset.values
    cosine, sine = math.cos(float(rot)), math.sin(float(rot))
    ax, ay = F(x - F(float(arma) * cosine)), F(y - F(float(arma) * sine))
    bx, by = F(x + F(float(armb) * cosine)), F(y + F(float(armb) * sine))
    return np.array([
        [(0, 0), (loarm, 0), (ax, ay), (x, y)],
        [(x, y), (bx, by), (hiarm, hiy), (0, hiy)],
        [(0, hiy), (-hiarm, hiy), (-bx, by), (-x, y)],
        [(-x, y), (-ax, ay), (-loarm, 0), (0, 0)],
    ], dtype=np.float32)


def circle_reference(radius=150.) -> tuple[Preset, np.ndarray]:
    """Construct a standard circular approximation, absent from CFR's presets.

    Return both float32 Flora parameters and the ideal float64 controls, so
    that the tiny cubic approximation error is not confused with Ctm rounding.
    """
    kappa = 4 * (math.sqrt(2) - 1) / 3
    arm = kappa * radius
    preset = Preset(np.array([arm, arm, arm, math.pi / 2, radius, radius, arm, 2 * radius],
                             dtype=np.float32), (8, 127, 140))
    quarter = np.array([(0., -1.), (kappa, -1.), (1., -kappa), (1., 0.)])
    curves = np.array([quarter, np.column_stack((-quarter[:, 1], quarter[:, 0])),
                       -quarter, np.column_stack((quarter[:, 1], -quarter[:, 0]))])
    return preset, curves * radius + (0., radius)


def bezier_points(curve: np.ndarray, t: np.ndarray) -> np.ndarray:
    """Evaluate an ideal polynomial cubic in float64 for the error diagram."""
    t = np.asarray(t, dtype=float)
    weights = np.stack(((1 - t) ** 3, 3 * (1 - t) ** 2 * t,
                        3 * (1 - t) * t ** 2, t ** 3), axis=-1)
    return weights @ np.asarray(curve, dtype=float)


def circle_radial_error(curve, t, radius=150.):
    return np.linalg.norm(bezier_points(curve, t) - (0., radius), axis=-1) / radius - 1


def transform(curves: np.ndarray, scale=1., angle=0., center=(0., 0.)) -> np.ndarray:
    """Ctm: translate, uniform scale, then rotate; float32 matrix products."""
    theta = float(F(angle)) * math.pi / 180.
    cosine, sine, scale = F(math.cos(theta)), F(math.sin(theta)), F(scale)
    c, s = F(cosine * scale), F(sine * scale)
    x, y = curves[..., 0], curves[..., 1]
    return np.stack((F(F(x * c + y * F(-s)) + F(center[0])),
                     F(F(x * s + y * c) + F(center[1]))), axis=-1)


def BCurve(points, threshold: int) -> list[tuple[int, int]]:
    """Ctm.BCurve(): 16.16 midpoint recursion (Flora's bounded coordinates).

    The recursion tests distance to the midpoint, not curvature or flatness.
    Python integers are safe here; this study does not emulate Java overflow
    for arbitrary inputs outside the original 400 x 400 demonstration domain.
    """
    p1, p2, p3, p4 = points
    mid = lambda a, b: tuple((x + y) >> 1 for x, y in zip(a, b))
    p12, p23, p34 = mid(p1, p2), mid(p2, p3), mid(p3, p4)
    p123, p234 = mid(p12, p23), mid(p23, p34)
    p1234 = mid(p123, p234)
    distance = lambda a, b: sum(abs(x - y) >> 16 for x, y in zip(a, b))
    result = BCurve((p1, p12, p123, p1234), threshold) if distance(p1, p1234) > threshold else []
    result.append(tuple((v + 32768) >> 16 for v in p1234))
    if distance(p1234, p4) > threshold:
        result.extend(BCurve((p1234, p234, p34, p4), threshold))
    return result


def polygon(curves: np.ndarray, threshold=10) -> np.ndarray:
    # Ctm.x()/y(): Java casts toward zero, including for negative coordinates.
    controls = np.trunc(F(curves + F(.5))).astype(np.int64)
    points = [tuple(controls[0, 0])]
    for curve in controls:
        fixed = [tuple(int(v) << 16 for v in point) for point in curve]
        points.extend(BCurve(fixed, threshold))
        points.append(tuple(curve[-1]))
    return np.array(points)


def rotation(time_ms: int, sources: Sources):
    return F(F(F(time_ms % sources.period) * F(360)) / F(sources.period))


def blend(rgb, i: int, n: int) -> tuple[int, int, int]:
    per = F(F(i) / F(n - 1))
    return tuple(int(F(F(channel) * per)) for channel in rgb)


def scale_at(distance: float, width: int, sources: Sources):
    return min(F(sources.min_scale + F(distance) / F(width)), sources.max_scale)


def flower_polygons(preset: Preset, sources: Sources, scale=.48, time_ms=0):
    for i in range(1, sources.npetals):
        angle = F(F(i * 360 // sources.npetals) + rotation(time_ms, sources))
        curves = transform(petal2(preset), scale, angle, (200, 200))
        yield i, polygon(curves, sources.threshold), blend(preset.rgb, i, sources.npetals)


def draw_flower(ax, preset, sources, scale=.48, time_ms=0, labels=False):
    from matplotlib.patches import Polygon
    ax.set(xlim=(0, 400), ylim=(400, 0), aspect="equal", facecolor="black")
    ax.set_xticks([])
    ax.set_yticks([])
    for spine in ax.spines.values():
        spine.set_visible(False)
    for i, vertices, rgb in flower_polygons(preset, sources, scale, time_ms):
        ax.add_patch(Polygon(vertices, closed=True, facecolor=np.array(rgb) / 255,
                             edgecolor="none", antialiased=False, zorder=2 + i))
        if labels:
            theta = math.radians(i * 360 // sources.npetals + float(rotation(time_ms, sources)))
            ax.text(200 - 181 * math.sin(theta), 200 + 181 * math.cos(theta), str(i),
                    color="white", fontsize=8, ha="center", va="center", zorder=20)


def draw_curve(ax, curve, **kwargs):
    from matplotlib.path import Path as MplPath
    from matplotlib.patches import PathPatch
    patch = PathPatch(MplPath(curve, [MplPath.MOVETO] + [MplPath.CURVE4] * 3),
                      fill=False, **kwargs)
    ax.add_patch(patch)


def draw_smooth_petal(ax, preset):
    from matplotlib.path import Path as MplPath
    from matplotlib.patches import PathPatch
    curves = petal2(preset)
    vertices = np.vstack((curves[0, 0], curves[:, 1:].reshape(-1, 2)))
    ax.add_patch(PathPatch(MplPath(vertices, [MplPath.MOVETO] + [MplPath.CURVE4] * 12),
                           facecolor=np.array(preset.rgb) / 255, edgecolor=INK, lw=.6))
    ax.set(xlim=(-220, 220), ylim=(365, -20), aspect="equal")
    ax.axis("off")


def card(fig, slot, title, subtitle, foot, export_name=None):
    ax = fig.add_subplot(slot)
    if export_name:
        ax.set_label(export_name)
    ax.axis("off")
    ax.text(0, 1, title, fontsize=15, weight="bold", color=INK, va="top", transform=ax.transAxes, gid="plate-caption")
    ax.text(0, .922, subtitle, fontsize=10, color=MUTED, va="top", transform=ax.transAxes, gid="plate-caption")
    ax.text(0, .015, foot, fontsize=8.7, color=MUTED, va="bottom", linespacing=1.6,
            transform=ax.transAxes, gid="plate-caption")
    return ax


def graph(parent, bounds=(.11, .24, .86, .57)):
    ax = parent.inset_axes(bounds)
    ax.set_facecolor(PAPER)
    ax.spines[["top", "right"]].set_visible(False)
    ax.spines[["bottom", "left"]].set_color("#c7cac8")
    ax.tick_params(colors=MUTED, labelsize=9)
    ax.grid(alpha=.15)
    return ax


def make_figure(sources: Sources):
    import matplotlib.pyplot as plt
    from PIL import Image

    plt.rcParams.update({"font.family": "DejaVu Sans", "font.size": 10,
                         "text.color": INK, "axes.labelcolor": INK,
                         "svg.fonttype": "none", "pdf.fonttype": 42})
    fig = plt.figure(figsize=(22, 27.5), facecolor=PAPER)
    grid = fig.add_gridspec(4, 3, left=.045, right=.96, top=.91, bottom=.07,
                           wspace=.16, hspace=.13)
    fig.text(.045, .974, "FLORA  /  LE DESSIN EST UN CALCUL", fontsize=29, weight="bold", color=INK)
    fig.text(.045, .951, "John Maeda · Calendar #3  —  dix expériences pour lire le code", fontsize=17)
    fig.text(.045, .933, "Formules traduites de source/cfr · huit configurations extraites du code + une référence circulaire construite pour l’étude", fontsize=11, color=MUTED)
    ref = lambda method: sources.ref("cal2panel.java", method)
    presets, duration = sources.presets, sources.duration
    start, end = presets[1], presets[2]
    delta = float(end.values[3]) - float(start.values[3])
    short_delta = (delta + math.pi) % (2 * math.pi) - math.pi
    short_end = Preset(end.values.copy(), end.rgb)
    short_end.values[3] = F(float(start.values[3]) + short_delta)

    # 1: the actual four control polygons, including the mirrored second half.
    p = card(fig, grid[0, 0], "01  Une grammaire de quatre courbes", "Configuration 2 · coordonnées locales du pétale",
             "A = (e − b cos d, f − b sin d) ; B = (e + c cos d, f + c sin d)\n"
             "Deux courbes à droite, puis leur symétrie x → −x.\n" + ref("petal2"),
             export_name="01-grammaire-bezier")
    ax = p.inset_axes((.02, .24, .96, .58))
    colors = (TEAL, ORANGE, PLUM, "#5164a0")
    for i, (curve, color) in enumerate(zip(petal2(start), colors)):
        ax.plot(*curve.T, "o--", color=color, ms=4, lw=.8, alpha=.6)
        draw_curve(ax, curve, color=color, lw=2.5, label=f"Bézier {i + 1}")
    ax.axvline(0, color=MUTED, lw=.8, ls=":")
    for point, label, offset in [((0, 0), "O", (6, -10)), ((111, 202), "(e, f)", (8, 0)),
                                  ((0, 320), "(0, h)", (8, -3))]:
        ax.annotate(label, point, xytext=offset, textcoords="offset points", fontsize=9)
    ax.set(xlim=(-240, 240), ylim=(365, -35), aspect="equal")
    ax.axis("off")
    ax.legend(loc="upper left", fontsize=8, frameon=False)

    # 1 bis: keep Flora's four-cubic grammar, with constructed circular controls.
    nominal, ideal = circle_reference()
    p = card(fig, grid[0, 1], "01 bis  Une référence circulaire",
             "Configuration d’étude · absente des huit formes CFR",
             "κ = 4(√2 − 1)/3 ≈ 0,55228475 ; a = b = c = g = κR.\n"
             "e = f = R ; h = 2R ; d = π/2. Ici R = 150, centre C = (0, R).\n"
             "Écart cubique maximal ≈ 0,0273 % de R, avant arrondis.",
             export_name="01-bis-reference-circulaire")
    ax = p.inset_axes((.02, .36, .96, .47))
    # Use explicit sin/cos samples: Matplotlib's Circle patch is itself Bézier-based.
    theta = np.linspace(0, 2 * math.pi, 1441)
    ax.plot(150 * np.cos(theta), 150 + 150 * np.sin(theta), color=MUTED,
            ls="--", lw=1.2, label="Cercle idéal (superposé)", zorder=4)
    for curve, color in zip(petal2(nominal), colors):
        ax.plot(*curve.T, "o--", color=color, ms=4, lw=.8, alpha=.6)
        draw_curve(ax, curve, color=color, lw=2.5)
    ax.axvline(0, color=MUTED, ls=":", lw=.8)
    ax.plot([0, 150], [150, 150], color=MUTED, lw=.8)
    ax.scatter([0], [150], color=INK, s=14)
    for point, label, offset in [((0, 0), "O = (0, 0)", (7, 10)),
                                  ((150, 150), "(R, R)", (7, -3)),
                                  ((0, 300), "(0, 2R)", (7, -14)),
                                  ((0, 150), "C", (-14, -13)),
                                  ((75, 150), "R", (0, 8)),
                                  ((42, 0), "κR", (0, -14))]:
        ax.annotate(label, point, xytext=offset, textcoords="offset points", fontsize=8)
    ax.set(xlim=(-205, 235), ylim=(335, -40), aspect="equal")
    ax.axis("off")
    ax.legend(loc="lower left", bbox_to_anchor=(-.05, -.16), frameon=False, fontsize=8)
    ax = graph(p, (.14, .21, .80, .10))
    t = np.linspace(0, 1, 501)
    ax.plot(t, 100 * circle_radial_error(ideal[0], t), color=PLUM, lw=1.6)
    ax.set(xlim=(0, 1), ylim=(-.002, .032), xticks=(0, .5, 1), yticks=(0, .03))
    ax.set_xlabel("t sur un quart de cercle · avant arrondis", fontsize=8, labelpad=2)
    ax.set_ylabel("Écart (%)", fontsize=8, labelpad=2)
    ax.tick_params(labelsize=8, pad=2)

    # 2: identical scale/clock for all eight presets, using Ctm polygons.
    p = card(fig, grid[0, 2], "02  Huit formes, un ordre fixe", "Même échelle : 0,48 · même phase de rotation : 0°",
             "Relâchement → morphc + 1 ; après 8, retour à 1.\n"
             "Géométrie et couleur viennent des huit appels addval().\n" + ref("doinits"),
             export_name="02-huit-configurations")
    for i, preset in enumerate(presets):
        row, col = divmod(i, 4)
        ax = p.inset_axes((col * .25, .47 - row * .29, .235, .26))
        draw_flower(ax, preset, sources)
        ax.set_title(str(i + 1), fontsize=10, pad=3)

    # 3: compare unwrapped source interpolation with an explicitly hypothetical path.
    p = card(fig, grid[1, 0], "03  Le détour angulaire", "Transition 2 → 3 · angle d des poignées, en degrés",
             f"Code : {math.degrees(delta):.2f}° ; trajet court : {math.degrees(short_delta):.2f}°.\n"
             "Le trajet court est une comparaison absente du programme.\n" + sources.ref("efloat.java", "val"),
             export_name="03-detour-angulaire")
    ax = graph(p)
    times = np.linspace(0, duration, 401).astype(int)
    angles = [math.degrees(float(efloat(start.values[3], end.values[3], int(t), duration))) for t in times]
    short_angles = [math.degrees(float(efloat(start.values[3], short_end.values[3], int(t), duration))) for t in times]
    ax.plot(times / 1000, angles, color=PLUM, lw=2.5, label="Code CFR")
    ax.plot(times / 1000, short_angles, color=TEAL, lw=2, ls="--", label="Trajet court (hypothèse)")
    ax.set(xlabel="Temps depuis le début du morphing (s)", ylabel="Angle d (°)", ylim=(-255, 205))
    ax.legend(loc="center right", fontsize=8, frameon=False)
    ax.annotate(f"{angles[0]:.2f}°", (0, angles[0]), (7, -17), textcoords="offset points", fontsize=9)
    ax.annotate(f"{angles[-1]:.2f}°", (duration / 1000, angles[-1]), (-62, 10), textcoords="offset points", fontsize=9)

    # 4: the intermediate silhouettes reveal what endpoint pictures cannot.
    p = card(fig, grid[1, 1], "04  Le trajet produit d’autres formes", "2 → 3 · quatre Béziers lissées pour isoler la géométrie",
             "Toutes les dimensions et la couleur évoluent ensemble.\n"
             "Seul d change de trajet dans la rangée hypothétique.\n" + ref("petal2"),
             export_name="04-formes-intermediaires")
    sample_times = [0, 100, 250, 500, duration]
    for row, (target, label) in enumerate(((end, "Code CFR"), (short_end, "Trajet court · hypothèse"))):
        p.text(0, .79 - .32 * row, label, fontsize=9, color=PLUM if row == 0 else TEAL)
        for i, t in enumerate(sample_times):
            ax = p.inset_axes((i * .20, .51 - row * .32, .19, .245))
            draw_smooth_petal(ax, interpolate(start, target, t, duration))
            ax.set_title(f"{t / 1000:g} s", fontsize=8, pad=0)

    # 5: float easing plus actual integer RGB samples from eint.
    p = card(fig, grid[1, 2], "05  Une vitesse composée", "Même profil temporel pour la forme et les canaux RVB",
             r"$p(u)=p_{fin}+(p_{début}-p_{fin})(1-u)^3$" + "\n"
             "eint tronque le quotient signé avant d’ajouter la cible.\n"
             + sources.ref("efloat.java", "val") + " ; eint.java:val()",
             export_name="05-interpolation-cubique")
    ax = graph(p, (.11, .34, .85, .47))
    progress = [float(efloat(0, 1, int(t), duration)) for t in times]
    ax.plot(times / 1000, progress, color=TEAL, lw=2.5, label="Progression cubique")
    ax.plot(times / 1000, times / duration, color=MUTED, ls="--", lw=1, label="Linéaire (comparaison)")
    ax.scatter([duration / 2000], [.875], color=PLUM, zorder=4)
    ax.annotate("½ durée → 87,5 %", (duration / 2000, .875), (-58, -31), textcoords="offset points", color=PLUM)
    ax.set(xlabel="Temps (s)", ylabel="Déplacement accompli", yticks=(0, .5, 1))
    ax.legend(loc="lower right", fontsize=8, frameon=False)
    for i, t in enumerate(np.linspace(0, duration, 13).astype(int)):
        color = np.array(interpolate(start, end, int(t), duration).rgb) / 255
        p.add_patch(plt.Rectangle((.11 + i * .066, .215), .062, .04, color=color, transform=p.transAxes))
    p.text(.11, .272, "RVB effectif de 2 → 3", fontsize=8, color=MUTED, gid="plate-caption")

    # 6: geometry and draw order use original integer angles, never linspace.
    p = card(fig, grid[2, 0], "06  La profondeur vient de l’ordre", "Treize pétales : i = 1…13, avec n = 14",
             "θᵢ = entier(i × 360 / 14) + rotation ; Cᵢ = entier(C × i / 13).\n"
             "Les derniers pétales, plus clairs, recouvrent les premiers.\n" + ref("petal"),
             export_name="06-ordre-et-profondeur")
    ax = p.inset_axes((.14, .28, .72, .55))
    draw_flower(ax, presets[0], sources, labels=True)
    for i in range(1, sources.npetals):
        p.add_patch(plt.Rectangle(((i - 1) / 13, .19), .074, .045,
                                 color=np.array(blend(presets[0].rgb, i, sources.npetals)) / 255,
                                 transform=p.transAxes))
    p.text(0, .155, "1 · derrière", fontsize=8, color=MUTED)
    p.text(1, .155, "13 · devant", fontsize=8, color=MUTED, ha="right")

    # 7: pointer distance and independent clock rotation.
    p = card(fig, grid[2, 1], "07  Le geste et l’horloge", "Distance au centre · exemple sur une fenêtre de 400 px",
             "s = min(0,6 ; 0,1 + distance / largeur).\n"
             "Rotation = (t mod 10 000) × 360 / 10 000, avec t en ms.\n" + ref("redraw"),
             export_name="07-geste-et-horloge")
    ax = graph(p, (.11, .45, .86, .36))
    distances = np.linspace(0, math.sqrt(2) * 200, 300)
    ax.plot(distances, [scale_at(d, 400, sources) for d in distances], color=TEAL, lw=2.5)
    ax.axvline(200, color=MUTED, ls=":", lw=1)
    ax.set(xlabel="Distance du pointeur au centre (px)", ylabel="Échelle s", ylim=(0, .67))
    ax.annotate("plafond 0,6", (205, .6), (10, -22), textcoords="offset points", fontsize=9)
    ax = graph(p, (.11, .22, .86, .12))
    rt = np.arange(0, sources.period + 1, 20)
    ax.plot(rt / 1000, [rotation(int(t), sources) for t in rt], color=ORANGE)
    ax.set(xlabel="Horloge modulo 10 s", ylabel="°", yticks=(0, 360), xticks=(0, 5, 10))

    # 8: external original digit GIFs, exact drawdate coordinates; fixed example date.
    p = card(fig, grid[2, 2], "08  La fleur peut masquer la date", "Date d’exemple fixée au 2 octobre · chiffres GIF archivés",
             "redraw() : fond → drawdate() → petal().\n"
             "La date et l’indice de forme suivent des règles séparées.\n" + ref("drawdate"),
             export_name="08-date-et-recouvrement")
    for column, with_flower in enumerate((False, True)):
        ax = p.inset_axes((column * .51, .28, .49, .5))
        ax.set(xlim=(0, 400), ylim=(400, 0), aspect="equal", facecolor="black")
        ax.set_xticks([])
        ax.set_yticks([])
        x, y, bimh = 100, 100, 0
        for digit in "10":
            with Image.open(ROOT / f"archive/assets/ims/b{digit}.gif") as image:
                rgba = np.array(image.convert("RGBA"))
            bimh, width = rgba.shape[:2]
            ax.imshow(rgba, extent=(x, x + width, y + bimh, y), interpolation="nearest", zorder=0, gid="calendar-digit")
            x += width + 1
        x += 8
        ax.plot([x - 5] * 2, [y - bimh // 4, y + bimh + bimh // 4], color="white", lw=.5, zorder=1)
        with Image.open(ROOT / "archive/assets/ims/r2.gif") as image:
            rgba = np.array(image.convert("RGBA"))
        height, width = rgba.shape[:2]
        ax.imshow(rgba, extent=(x, x + width, y + height, y), interpolation="nearest", zorder=0, gid="calendar-digit")
        if with_flower:
            draw_flower(ax, presets[0], sources, scale=.6)
        ax.set_title("Date seule" if not with_flower else "Puis la fleur", fontsize=10)
    p.text(0, .21, "Échelle : 0,6 · forme 1 · phase : 0° · cadre 400 × 400", fontsize=9, color=MUTED, gid="plate-caption")

    # 9: compare ideal cubic with the exact original subdivision's polygon.
    p = card(fig, grid[3, 0], "09  Le calcul laisse une texture", "Premier segment de la forme 2 · échelle 0,35 · zoom",
             "Contrôles : int(valeur + 0,5), puis subdivisions 16.16.\n"
             "Récursion si (|Δx| >> 16) + (|Δy| >> 16) > 10.\n" + sources.ref("Ctm.java", "BCurve"),
             export_name="09-subdivision-et-texture")
    ax = graph(p, (.1, .25, .85, .57))
    curve = transform(petal2(start), .35, 0, (200, 200))[:1]
    draw_curve(ax, curve[0], color=TEAL, lw=2, label="Bézier idéale")
    vertices = polygon(curve, sources.threshold)
    ax.plot(*vertices.T, "o--", color=PLUM, ms=4, lw=1.2, label=f"Ctm · {len(vertices)} sommets")
    ax.set(xlim=(222, 254), ylim=(268, 214), aspect="equal", xlabel="x (px)", ylabel="y (px)")
    ax.legend(loc="lower left", fontsize=8, frameon=False)

    # Numeric table: enough precision to display the actual source literals.
    p = card(fig, grid[3, 1:], "LES HUIT CONFIGURATIONS LUES DANS doinits()",
             "a, b, c, g : longueurs de poignées · d : radians · e, f, h : coordonnées entières\nCouleurs java.awt.Color · la référence circulaire n’est pas une neuvième forme du code",
             "Les identifiants 1…8 sont ceux de cette planche ; morphc utilise 0…7.\nLe tableau conserve les décimales des littéraux CFR.")
    table_ax = p.inset_axes((0, .15, 1, .66))
    table_ax.axis("off")
    rows = []
    # Recover textual decimal spellings for the table, instead of float32 noise.
    literal_rows = re.findall(r"this\.addval\(([^;]+), (?:Color\.\w+|new Color\([\d, ]+\))\);", sources.text["cal2panel.java"])
    for i, (literal, preset) in enumerate(zip(literal_rows, presets)):
        rows.append([str(i + 1), *[v.strip().removesuffix("f") for v in literal.split(",")],
                     ", ".join(map(str, preset.rgb))])
    table = table_ax.table(cellText=rows, colLabels=["Forme", *PARAMETERS, "R, V, B"],
                           cellLoc="center", bbox=(0, 0, 1, 1), colWidths=[.05] + [.098] * 8 + [.166])
    table.auto_set_font_size(False)
    table.set_fontsize(10)
    for (row, col), cell in table.get_celld().items():
        cell.set_edgecolor(PAPER)
        cell.set_facecolor("#e2e8e6" if row == 0 else ("#eeece6" if row % 2 else "#ffffff"))
        cell.set_text_props(color=INK, weight="bold" if row == 0 else "normal")
        if row > 0 and col == 9:
            rgb = np.array(presets[row - 1].rgb) / 255
            cell.set_facecolor(rgb)
            cell.set_text_props(color="black" if np.dot(rgb, [.299, .587, .114]) > .5 else "white")

    fig.text(.045, .043, "LECTURE  ·  Les mécanismes sont vérifiables dans le code décompilé ; ils ne prouvent pas à eux seuls une intention artistique.", fontsize=11, weight="bold")
    fig.text(.045, .027, "Modèle à temps fixé, sans clics interrompant une transition. Panneaux 01, 01 bis et 04 : courbes lissées ; fleurs : polygones Ctm, rasterisation Matplotlib.\n"
             "Source du propos : documentation/flora_calendar_artistic_code_analysis_EN.md. CFR reconstruit le bytecode : ce ne sont pas les fichiers Java originaux de Maeda.", fontsize=10, color=MUTED, linespacing=1.5)
    return fig


def remove_digit_black_matte(rgba):
    """Recover straight alpha from the digit GIF's opaque black matte.

    This affects export copies only. Recomposition over black reproduces the
    archived RGB within one 8-bit level, including antialiased edge pixels.
    Never apply this operation to the dark petals or to the whole plate.
    """
    rgba = np.asarray(rgba, dtype=np.uint8)
    rgb = rgba[..., :3].astype(float)
    opacity = rgb.max(axis=-1)
    straight = np.divide(rgb * 255, opacity[..., None],
                         out=np.zeros_like(rgb), where=opacity[..., None] != 0)
    alpha = np.rint(opacity * rgba[..., 3] / 255)
    return np.dstack((np.rint(straight), alpha)).astype(np.uint8)


def export_panels(fig, output_dir: Path, dpi=600):
    """Render the original artists directly to one transparent PNG per panel.

    All visibility and image changes are scoped to this export, so --show and
    later composite exports retain the original plate's captions/backgrounds.
    """
    from contextlib import ExitStack
    from matplotlib.axes import Axes
    from matplotlib.transforms import Bbox
    from PIL import Image
    import zipfile

    directory = output_dir / "figures"
    directory.mkdir(parents=True, exist_ok=True)
    panels = [ax for ax in fig.axes if ax.get_label()]
    records = []
    with ExitStack() as restore:
        def visibility(artist, value):
            restore.callback(artist.set_visible, artist.get_visible())
            artist.set_visible(value)

        for text in fig.texts:
            visibility(text, False)
        for ax in fig.axes:
            visibility(ax, False)
        for ax in fig.findobj(match=Axes):
            for text in ax.texts:
                if text.get_gid() == "plate-caption":
                    visibility(text, False)
            if ax.get_legend() is not None:
                visibility(ax.get_legend(), False)
            # Remove the original canvas outline along with the black matte.
            if ax.get_facecolor()[:3] == (0., 0., 0.):
                for spine in ax.spines.values():
                    visibility(spine, False)
                for text in ax.texts:
                    if text.get_color() == "white":
                        restore.callback(text.set_color, text.get_color())
                        text.set_color(INK)
            for artist in ax.images:
                if artist.get_gid() == "calendar-digit":
                    original = np.asarray(artist.get_array()).copy()
                    restore.callback(artist.set_data, original)
                    artist.set_data(remove_digit_black_matte(original))

        for panel in panels:
            panel.set_visible(True)
            fig.canvas.draw()
            renderer = fig.canvas.get_renderer()
            boxes = [ax.get_tightbbox(renderer) for ax in panel.child_axes if ax.get_visible()]
            boxes.extend(artist.get_window_extent(renderer)
                         for artist in [*panel.texts, *panel.patches] if artist.get_visible())
            bbox = Bbox.union([box for box in boxes if box is not None])
            bbox = bbox.transformed(fig.dpi_scale_trans.inverted()).padded(.08)
            path = directory / f"{panel.get_label()}.png"
            fig.savefig(path, dpi=dpi, transparent=True, bbox_inches=bbox)
            with Image.open(path) as im:
                if im.mode != "RGBA" or im.getchannel("A").getextrema() != (0, 255):
                    raise ValueError(f"Expected both transparent and opaque pixels: {path}")
                records.append({"file": path.name, "pixels": list(im.size), "dpi": dpi,
                                "sha256": hashlib.sha256(path.read_bytes()).hexdigest()})
            print(path.resolve())
            panel.set_visible(False)

    manifest = {
        "description": "One transparent PNG per graphical panel, rendered directly from Matplotlib artists.",
        "removed": "Panel titles/subtitles, explanatory footnotes, plot legends and opaque canvas backgrounds.",
        "retained": "Axis labels/ticks, control-point labels, configuration/time identifiers and in-graphic annotations.",
        "calendar_digits": "Black matte removed from temporary copies only; original GIF files unchanged.",
        "figures": records,
    }
    index = directory / "index.json"
    index.write_text(json.dumps(manifest, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    archive = output_dir / "flora-figures-transparentes.zip"
    with zipfile.ZipFile(archive, "w", compression=zipfile.ZIP_DEFLATED) as bundle:
        for record in records:
            bundle.write(directory / record["file"], record["file"])
        bundle.write(index, index.name)
    print(archive.resolve())
    return manifest


def provenance(sources: Sources) -> dict:
    methods = {"cal2panel.java": ("petal2", "petal", "blend", "doinits", "morph", "mouseUp", "drawdate", "redraw"),
               "efloat.java": ("val",), "eint.java": ("val",), "Ctm.java": ("curveto", "BCurve", "x", "y")}
    nominal, ideal = circle_reference()
    maximum_t = (3 - math.sqrt(3)) / 6
    return {
        "description": "Analytical visualization of CFR reconstructions; not historical imagery or an AWT renderer.",
        "analysis": "documentation/flora_calendar_artistic_code_analysis_EN.md",
        "source_directory": str(sources.directory),
        "source_sha256": {name: hashlib.sha256((sources.directory / name).read_bytes()).hexdigest() for name in sources.text},
        "methods": {name: {method: {"first_line": sources.method(name, method)[1],
                                    "last_line": sources.method(name, method)[2],
                                    "java": sources.method(name, method)[0]}
                           for method in names} for name, names in methods.items()},
        "duration_ms": sources.duration, "rotation_period_ms": sources.period,
        "petals_drawn": sources.npetals - 1,
        "petal_angles_degrees_at_phase_zero": [i * 360 // sources.npetals for i in range(1, sources.npetals)],
        "presets": [{"id": i + 1, "values_float32": dict(zip(PARAMETERS, map(float, p.values))), "rgb": p.rgb}
                    for i, p in enumerate(sources.presets)],
        "circle_reference": {
            "status": "Constructed educational reference, absent from the eight CFR presets; not an exact circle.",
            "radius": 150, "center": [0, 150], "kappa": 4 * (math.sqrt(2) - 1) / 3,
            "parameter_rule": "a=b=c=g=kappa*R; d=pi/2; e=f=R; h=2R",
            "values_float32": dict(zip(PARAMETERS, map(float, nominal.values))),
            "ideal_maximum_relative_radial_error": float(circle_radial_error(ideal[0], maximum_t)),
            "error_scope": "Ideal cubic controls, before Java float32 and Ctm fixed-point rounding.",
            "reference": "https://spencermortensen.com/articles/bezier-circle/",
        },
        "example": {"month": 10, "day": 2, "canvas": [400, 400], "phase_degrees": 0},
        "digit_sha256": {name: hashlib.sha256((ROOT / "archive/assets/ims" / name).read_bytes()).hexdigest()
                         for name in ("b1.gif", "b0.gif", "r2.gif")},
        "versions": {"matplotlib": matplotlib.__version__, "numpy": np.__version__},
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output-dir", type=Path, default=ROOT / "dist/flora-analysis", help="Export directory (default: repository/dist/flora-analysis)")
    parser.add_argument("--formats", nargs="+", choices=("png", "svg", "pdf"), default=("png", "svg", "pdf"))
    parser.add_argument("--dpi", type=int, default=160, help="PNG resolution (default: 160)")
    parser.add_argument("--export-panels", action="store_true", help="Also export ten transparent PNGs without captions/legends, plus a ZIP")
    parser.add_argument("--panels-only", action="store_true", help="Export separate panels and provenance without regenerating the composite plate")
    parser.add_argument("--panel-dpi", type=int, default=600, help="Separate PNG resolution (default: 600)")
    parser.add_argument("--show", action="store_true", help="Also open a Matplotlib window")
    args = parser.parse_args()
    if args.dpi <= 0:
        parser.error("--dpi must be positive")
    if args.panel_dpi <= 0:
        parser.error("--panel-dpi must be positive")
    if not args.show:
        matplotlib.use("Agg")
    sources = Sources(ROOT / "source/cfr")
    fig = make_figure(sources)
    args.output_dir.mkdir(parents=True, exist_ok=True)
    for fmt in (() if args.panels_only else dict.fromkeys(args.formats)):
        path = args.output_dir / f"flora-code-analysis.{fmt}"
        fig.savefig(path, dpi=args.dpi, facecolor=fig.get_facecolor())
        print(path.resolve())
    path = args.output_dir / "flora-code-analysis.json"
    path.write_text(json.dumps(provenance(sources), ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    print(path.resolve())
    if args.export_panels or args.panels_only:
        export_panels(fig, args.output_dir, args.panel_dpi)
    import matplotlib.pyplot as plt
    if args.show:
        plt.show()
    plt.close(fig)


if __name__ == "__main__":
    main()
