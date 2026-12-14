#!/usr/bin/env python3
"""Lay out the article plates from the actual After Flora Swing renderer."""

import argparse
import subprocess
from dataclasses import dataclass
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.backends.backend_pdf import PdfPages
from matplotlib.lines import Line2D
from PIL import Image, ImageDraw, ImageFont


ROOT = Path(__file__).resolve().parents[1]
WIDTH, HEIGHT = 12.8, 8.7
PAPER = "#f2eee5"
INK = "#242520"
MUTED = "#4e5446"
LINE = "#bebdb0"
CONTACT = 1.150269352792
SILENCE_MS = 412.5989480318004


@dataclass(frozen=True)
class Frame:
    name: str
    study: str
    phase: float
    view: str = "flower"

    def row(self):
        return f"{self.name}.png\t{self.study}\t{self.phase:.17g}\t{self.view}\n"


def overrun(u):
    return (u + 0.3) / 2.16


def relay(u):
    return (u - 1.10) / 0.53


def plate_frames():
    u_full = (-0.3, 0, 1, CONTACT, 1.47, 1.82)
    u_detail = (-0.010, -0.001, 0.001, 0.010)
    times = (0, 180, 360, SILENCE_MS, 580, 2000)
    u_relay = (1.11, 1.20, 1.28, 1.39, 1.50)
    full = [Frame(f"01-flower-{i}", "overrun", overrun(u)) for i, u in enumerate(u_full)]
    detail = [Frame(f"01-seam-{i}", "seam", (du + 0.014) / 0.028, "detail")
              for i, du in enumerate(u_detail)]
    journeys = [[Frame(f"02-{name}-{i}", study, t / 2000, view) for i, t in enumerate(times)]
                for name, study, view in [("source", "source", "flower"), ("petal", "source", "petal"),
                                          ("silence", "silence", "flower"), ("hinges", "hinges", "flower")]]
    walk = [Frame(f"03-relay-{i}", "relay", relay(u)) for i, u in enumerate(u_relay)]
    controls = [Frame("03-fixed-origin", "overrun", overrun(1.59)),
                Frame("03-stepping-origin", "relay", relay(1.59))]
    return full, detail, journeys, walk, controls


def txt(fig, x, y, label, size=11, color=INK, **options):
    return fig.text(x / WIDTH, y / HEIGHT, label, fontsize=size, color=color, va="baseline", **options)


def rule(fig, y):
    fig.add_artist(Line2D([0.5 / WIDTH, 1 - 0.5 / WIDTH], [y / HEIGHT] * 2,
                          color=LINE, linewidth=0.6, transform=fig.transFigure))


def page(index, title, subtitle):
    fig = plt.figure(figsize=(WIDTH, HEIGHT), facecolor=PAPER)
    txt(fig, 0.5, 8.19, f"AFTER FLORA / STUDY {index}", 10, MUTED, fontweight="medium")
    txt(fig, 0.5, 7.67, title, 30, fontfamily="DejaVu Serif")
    txt(fig, 0.5, 7.35, subtitle, 11.5)
    rule(fig, 7.15)
    rule(fig, 0.64)
    txt(fig, 0.5, 0.31, "CONTEMPORARY EXPERIMENTS AFTER JOHN MAEDA'S FLORA CALENDAR", 8, MUTED)
    return fig


def tile(fig, raw, frame, x, y, width, crop=None, highlight=False):
    axes = fig.add_axes((x / WIDTH, y / HEIGHT, width / WIDTH, width / HEIGHT))
    with Image.open(raw / (frame.name + ".png")) as image:
        data = image.crop(crop) if crop else image.copy()
    axes.imshow(data, interpolation="nearest")
    axes.set_axis_off()
    if highlight:
        fig.add_artist(plt.Rectangle((x / WIDTH, y / HEIGHT), width / WIDTH, width / HEIGHT,
                                     edgecolor="#657a4e", facecolor="none", linewidth=1.5,
                                     transform=fig.transFigure))


def seam_page(raw, full, detail):
    fig = page("1", "Green Has a Seam",
               "The line from red (5) to green (7) continues past its destination. The unwrapped handle angle keeps moving.")
    labels = ("−0.30  Beyond red", "0  Red", "1  Green", "1.15027  Contact", "1.47  Seam open", "1.82  Near release")
    for i, (frame, label) in enumerate(zip(full, labels)):
        x = 0.5 + 2.0 * i
        tile(fig, raw, frame, x, 4.94, 1.80)
        txt(fig, x, 4.69, label, 10)
    txt(fig, 0.5, 4.13, "THE LOWER CURVES AT THE SYMMETRY AXIS", 10, MUTED, fontweight="bold")
    txt(fig, 0.5, 3.90, "Continuous cubic detail at four fixed steps around the first contact (u ≈ 1.15026935).", 10.5)
    for i, (frame, label) in enumerate(zip(detail, ("−0.010", "−0.001", "+0.001", "+0.010"))):
        x = 0.50 + 2.60 * i
        tile(fig, raw, frame, x, 1.12, 2.46)
        txt(fig, x, 0.86, f"Δu  {label}", 10)
    txt(fig, 11.03, 2.74, "Dots mark the\ntwo crossings.\n\nThe raster above\nuses the restored\npolygon renderer.",
        9, MUTED, linespacing=1.38)
    return fig


def journeys_page(raw, journeys):
    fig = page("2", "At the Width of a Line",
               "Three two-second journeys from violet (2) to blue (3), sampled on the same timeline.")
    labels = ("Java reference", "Isolated petal", "Axis detour", "Height exchange")
    for i, stamp in enumerate(("0", "180", "360", "412.599", "580", "2000")):
        txt(fig, 2.26 + 1.69 * i + 0.677, 6.90, stamp + " ms", 10, MUTED, ha="center")
    for row, (sequence, label) in enumerate(zip(journeys, labels)):
        y = 5.38 - 1.48 * row
        txt(fig, 0.50, y + 0.62, label, 10.5)
        for column, frame in enumerate(sequence):
            tile(fig, raw, frame, 2.26 + 1.69 * column, y, 1.355,
                 crop=(113, 108, 287, 282) if row == 1 else None,
                 highlight=(row, column) == (2, 3))
    txt(fig, 0.5, 0.76, "The isolated petal is enlarged. At the outlined instant, all thirteen fills cover zero pixels.", 9.5, MUTED)
    return fig


def relay_page(raw, walk, controls):
    fig = page("3", "The Seam Walks Out",
               "A crossing inside one petal sets the origin of the next. The gap between crossings becomes a distance.")
    for i, (frame, u) in enumerate(zip(walk, (1.11, 1.20, 1.28, 1.39, 1.50))):
        x = 0.50 + 2.40 * i
        tile(fig, raw, frame, x, 4.57, 2.22)
        txt(fig, x, 4.33, f"u = {u:.2f}", 10)
    txt(fig, 0.5, 3.78, "SAME PETAL AND SCALE AT u = 1.59", 10, MUTED, fontweight="bold")
    for x, frame, label in zip((0.5, 3.30), controls, ("Shared origin", "Origin handed forward")):
        tile(fig, raw, frame, x, 1.06, 2.59)
        txt(fig, x, 0.81, label, 10)
    txt(fig, 6.45, 2.71, "The ring opens into a row of parallel folds.", 13, fontfamily="DejaVu Serif")
    txt(fig, 6.45, 1.86, "The hand-off turns from the outgoing slot direction into\n"
        "a step to the right. The petals turn to face the same way,\n"
        "keeping the original shade order.", 11, linespacing=1.5)
    return fig


def write_manifest(path, frames):
    path.write_text("# filename\tstudy\tnormalized playback phase\tview\n" + "".join(frame.row() for frame in frames))


def render(raw, manifest):
    subprocess.run([ROOT / "run-java.sh", "--studio", "--batch", manifest, raw], check=True)


def film_frames():
    for label, count in [("normal", 79), ("detail", 73)]:
        for i in range(count):
            phase = i / (count - 1)
            if label == "normal":
                u = -0.3 + 2.16 * phase
                detail = Frame(f"film-{label}-{i:03d}-detail", "overrun", phase, "detail")
            else:
                u = CONTACT + 0.028 * (phase - 0.5)
                detail = Frame(f"film-{label}-{i:03d}-detail", "seam", phase, "detail")
            full = Frame(f"film-{label}-{i:03d}-full", "overrun", overrun(u))
            yield label, u, full, detail


def make_film(raw, work, output, frames):
    video = work / "video"
    video.mkdir(exist_ok=True)
    font = ImageFont.truetype(matplotlib.get_data_path() + "/fonts/ttf/DejaVuSans.ttf", 16)
    for i, (label, u, full, detail) in enumerate(frames):
        image = Image.new("RGB", (824, 460), "#131511")
        g = ImageDraw.Draw(image)
        speed = "Normal speed" if label == "normal" else "Slow passage through contact"
        g.text((8, 11), f"Green Has a Seam  /  {speed}  /  u = {u: .5f}", font=font, fill="#f2eee5")
        for frame, x, caption in [(full, 8, "Restored polygon renderer"), (detail, 416, "Continuous cubic detail")]:
            with Image.open(raw / (frame.name + ".png")) as still:
                image.paste(still, (x, 34))
            g.text((x, 437), caption, font=font, fill="#d9dacd")
        image.save(video / f"{i:04d}.png")
    subprocess.run(["ffmpeg", "-loglevel", "error", "-y", "-framerate", "30", "-i", video / "%04d.png",
                    "-frames:v", str(len(frames)), "-c:v", "libx264", "-crf", "16", "-pix_fmt", "yuv420p",
                    "-movflags", "+faststart", output / "green-has-a-seam.mp4"], check=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, default=ROOT / "dist/after-flora")
    parser.add_argument("--film", action="store_true", help="also produce the contact film (needs ffmpeg)")
    args = parser.parse_args()
    output = args.output.resolve()
    output.mkdir(parents=True, exist_ok=True)
    work = ROOT / "dist/after-flora"
    work.mkdir(parents=True, exist_ok=True)
    raw = work / "frames"
    full, detail, journeys, walk, controls = plate_frames()
    stills = full + detail + [frame for row in journeys for frame in row] + walk + controls
    write_manifest(output / "frames.tsv", stills)
    if args.film:
        frames = list(film_frames())
        write_manifest(work / "render.tsv", stills + [frame for _, _, a, b in frames for frame in (a, b)])
        render(raw, work / "render.tsv")
        make_film(raw, work, output, frames)
    else:
        render(raw, output / "frames.tsv")
    matplotlib.rcParams.update({"pdf.fonttype": 42, "font.family": "DejaVu Sans"})
    with PdfPages(output / "after-flora-studies.pdf", metadata={"Title": "After Flora — The Unwritten Petal",
                                                                "CreationDate": None}) as pdf:
        for name, fig in [("01-green-has-a-seam", seam_page(raw, full, detail)),
                          ("02-at-the-width-of-a-line", journeys_page(raw, journeys)),
                          ("03-the-seam-walks-out", relay_page(raw, walk, controls))]:
            fig.savefig(output / (name + ".png"), dpi=180)
            pdf.savefig(fig, dpi=180)
            plt.close(fig)


if __name__ == "__main__":
    main()
