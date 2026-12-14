#!/usr/bin/env python3
"""Export the uncaptioned replay and the studio sheets from the Java frames."""

import argparse
import subprocess
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.backends.backend_pdf import PdfPages
from matplotlib.lines import Line2D
from PIL import Image


ROOT = Path(__file__).resolve().parents[1]
WIDTH, HEIGHT = 12.8, 8.6
PAPER = "#f2ebde"
INK = "#2d1c24"
RULE = "#b5a99d"
CAPTION = "#5c4c4a"


def text(fig, x, y, value, size=10, color=INK, **options):
    fig.text(x / WIDTH, y / HEIGHT, value, fontsize=size, color=color, va="baseline", **options)


def line(fig, y):
    fig.add_artist(Line2D((0.55 / WIDTH, 1 - 0.55 / WIDTH), (y / HEIGHT,) * 2,
                          color=RULE, linewidth=0.65, transform=fig.transFigure))


def page(title, subtitle):
    fig = plt.figure(figsize=(WIDTH, HEIGHT), facecolor=PAPER)
    text(fig, .55, 8.14, "AFTER FLORA II", 10, CAPTION)
    text(fig, .55, 7.59, title, 30, fontfamily="DejaVu Serif")
    text(fig, .55, 7.22, subtitle, 11)
    line(fig, 6.99)
    line(fig, .54)
    text(fig, .55, .28, "WHAT THE FLOWER LEAVES BEHIND   /   STUDIO CONTACT SHEETS", 8, CAPTION)
    return fig


def tile(fig, file, x, y, width, height, crop=None):
    ax = fig.add_axes((x / WIDTH, y / HEIGHT, width / WIDTH, height / HEIGHT))
    with Image.open(file) as original:
        data = original.crop(crop) if crop else original.copy()
    ax.imshow(data, interpolation="hanning")
    ax.set_axis_off()


def auditions(frames):
    fig = page("Three ways to inherit a cut",
               "The gesture, the fragments and the playback clock stay fixed across all three auditions.")
    columns = ((3.85, 8.00), (336, 600))
    for x, tick in zip(*columns):
        text(fig, x, 6.68, f"{tick / 60:.2f} s", 10, CAPTION)
        text(fig, x + .13, 6.46, "A", 8, CAPTION)
        text(fig, x + 2.14, 6.46, "B", 8, CAPTION)
    tests = (
        ("deposit", "Deposit", "The contour stays whole.\nThe cut changes the\namount of ink it carries."),
        ("omit", "Omit", "An inherited cut lifts\nthe pen for the selected\nfragment."),
        ("reverse", "Reverse", "A reversed fragment hands\nits endpoint to all the\nfragments that follow."),
    )
    for row, (mode, title, description) in enumerate(tests):
        y = 4.93 - 1.99 * row
        text(fig, .55, y + .97, title, 18, fontfamily="DejaVu Serif")
        text(fig, .55, y + .28, description, 10, CAPTION, linespacing=1.38)
        for x, tick in zip(*columns):
            tile(fig, frames / mode / f"still-{tick:04d}.png", x, y, 4.07, 1.27)
        if row < 2:
            line(fig, y - .23)
    return fig


def histories(frames):
    fig = page("The same cut, two different pages",
               "Both histories reach the same pointer position with one press and three generations. A is on the left.")
    coordinates = ((.55, 4.79), (6.55, 4.79), (.55, 2.49), (6.55, 2.49))
    panels = ((92, "First cuts"), (227, "Rendezvous"), (260, "Shared cut"), (600, "Ten seconds"))
    for (x, y), (tick, name) in zip(coordinates, panels):
        text(fig, x, y + 1.93, f"{name}   /   {tick / 60:.2f} s", 11)
        tile(fig, frames / "reverse" / f"still-{tick:04d}.png", x, y, 5.70, 1.78)
    text(fig, .55, 1.85, "GENERATION TWELVE", 9, CAPTION)
    text(fig, .55, 1.25, "Ten fragments run backwards in both histories.\n"
         "The stroke almost closes in A and stays open in B.", 11.5, linespacing=1.45)
    for x, offset, delta, history in ((6.72, 0, "5.4", "A"), (9.74, 962, "153.0", "B")):
        tile(fig, frames / "reverse" / "still-0600.png", x, .71, 1.55, 1.61,
             crop=(365 + offset, 50, 595 + offset, 290))
        text(fig, x + 1.77, 1.53, history, 10)
        text(fig, x + 1.77, 1.28, f"{delta} px", 9, CAPTION)
    return fig


def rematerialization(frames):
    fig = page("A contour becomes a flower",
               "The twelfth descendant from each history keeps its own shape. A is on the left in each pair.")
    stages = (
        (0, "Open stroke"), (78, "Closed contour"),
        (114, "Filled petal"), (240, "Thirteen copies"),
    )
    for (x, y), (frame, title) in zip(((.55, 4.68), (6.55, 4.68), (.55, 2.20), (6.55, 2.20)), stages):
        text(fig, x, y + 1.97, f"{title}   /   {frame / 30:.2f} s", 11)
        tile(fig, frames / f"frame-{frame:04d}.png", x, y, 5.70, 1.78)
    text(fig, .55, 1.53, "THE SAME SCALE AND NIB THROUGHOUT", 9, CAPTION)
    text(fig, .55, 1.03, "The return is distributed along the line. The closed folds become solid before each petal is repeated.", 11)
    return fig


def movie(frames, output, frame_count):
    subprocess.run(["ffmpeg", "-v", "error", "-y", "-framerate", "30", "-i", frames / "frame-%04d.png",
                    "-frames:v", str(frame_count), "-c:v", "libx264", "-crf", "16", "-pix_fmt", "yuv420p",
                    "-movflags", "+faststart", "-an", output], check=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, default=ROOT / "dist/after-flora-2")
    parser.add_argument("--frames", type=Path, help="reuse an existing frame directory")
    parser.add_argument("--rematerialize", action="store_true", help="export the closing and the two new flowers")
    args = parser.parse_args()
    output = args.output.resolve()
    output.mkdir(parents=True, exist_ok=True)
    if args.rematerialize:
        frames = args.frames.resolve() if args.frames is not None else ROOT / "dist/after-flora-2/rematerialize"
        if args.frames is None:
            subprocess.run([ROOT / "run-java.sh", "--studio-2", "--rematerialize", frames], check=True)
        movie(frames, output / "rematerialization.mp4", 241)
        figure = rematerialization(frames)
        figure.savefig(output / "rematerialization.png", dpi=180)
        plt.close(figure)
        return
    if args.frames is None:
        frames = ROOT / "dist/after-flora-2/auditions"
        subprocess.run([ROOT / "run-java.sh", "--studio-2", "--auditions", frames], check=True)
    else:
        frames = args.frames.resolve()
    movie(frames / "reverse", output / "two-histories.mp4", 331)
    matplotlib.rcParams.update({"pdf.fonttype": 42, "font.family": "DejaVu Sans"})
    metadata = {"Title": "After Flora II — What the Flower Leaves Behind", "CreationDate": None}
    with PdfPages(output / "studio-contact-sheets.pdf", metadata=metadata) as pdf:
        for name, figure in (("auditions", auditions(frames)), ("two-histories", histories(frames))):
            figure.savefig(output / (name + ".png"), dpi=180)
            pdf.savefig(figure, dpi=180)
            plt.close(figure)


if __name__ == "__main__":
    main()
