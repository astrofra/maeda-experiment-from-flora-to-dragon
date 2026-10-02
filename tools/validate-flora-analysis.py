#!/usr/bin/env python3
"""Compare the analytical Python model to execution of the CFR Java classes.

Needs a JDK, plus the plotting dependencies. Temporary instrumentation reuses
the project's CFR oracle: only clock/host services and polygon capture change.
"""
import argparse
import importlib.util
import json
from pathlib import Path
import subprocess
import sys
import tempfile

import numpy as np

ROOT = Path(__file__).resolve().parents[1]


def module(name, path):
    spec = importlib.util.spec_from_file_location(name, path)
    result = importlib.util.module_from_spec(spec)
    sys.modules[name] = result
    spec.loader.exec_module(result)
    return result


plot = module("flora_analysis", ROOT / "tools/plot-flora-analysis.py")
oracle = module("flora_cfr_oracle", ROOT / "tools/validate-cpp-faithful.py")

# The arrays and easing methods are taken from the Java classes themselves.
NUMERIC_ORACLE = r"""
import java.awt.Image;
import java.awt.image.BufferedImage;
import java.util.Arrays;

public class AnalysisNumericReference {
    public static void main(String[] args) {
        BufferedImage im = new BufferedImage(1, 1, BufferedImage.TYPE_INT_RGB);
        Image[] images = new Image[10]; Arrays.fill(images, im);
        cal2panel p = new cal2panel(im, im, images, images);
        float[][] values = new float[p.nmorphs][8];
        for (int i = 0; i < p.nmorphs; i++)
            values[i] = new float[]{p.as[i], p.bs[i], p.cs[i], p.ds[i],
                                   p.es[i], p.fs[i], p.gs[i], p.hs[i]};
        for (int i = 0; i < p.nmorphs; i++) {
            int j = (i + 1) % p.nmorphs;
            efloat[] floats = new efloat[8];
            eint[] integers = new eint[8];
            for (int k = 0; k < 8; k++) {
                floats[k] = new efloat(values[i][k], values[j][k], p.gdur);
                integers[k] = new eint((int)values[i][k], (int)values[j][k], p.gdur);
            }
            eint[] rgb = {
                new eint(p.cols[i].getRed(), p.cols[j].getRed(), p.gdur),
                new eint(p.cols[i].getGreen(), p.cols[j].getGreen(), p.gdur),
                new eint(p.cols[i].getBlue(), p.cols[j].getBlue(), p.gdur)};
            for (int t = 0; t <= p.gdur; t++) {
                TestClock.time = t;
                StringBuilder out = new StringBuilder();
                out.append(i).append(' ').append(t);
                for (int k = 0; k < 8; k++) {
                    float value = (k == 4 || k == 5 || k == 7) ? integers[k].val() : floats[k].val();
                    out.append(' ').append(Integer.toUnsignedString(Float.floatToRawIntBits(value)));
                }
                for (eint c : rgb) out.append(' ').append(c.val());
                System.out.println(out);
            }
        }
    }
}
"""


def numeric(work, classes, sources):
    source = work / "AnalysisNumericReference.java"
    source.write_text(NUMERIC_ORACLE, encoding="utf-8")
    oracle.run(["javac", "-cp", classes, "-d", classes, source])
    output = oracle.run(["java", "-Djava.awt.headless=true", "-cp", classes, "AnalysisNumericReference"]).stdout
    samples = 0
    for line in output.splitlines():
        index, elapsed, *expected = map(int, line.split())
        state = plot.interpolate(sources.presets[index], sources.presets[(index + 1) % 8], elapsed, sources.duration)
        actual = [*map(int, state.values.view(np.uint32)), *state.rgb]
        if actual != expected:
            raise AssertionError(f"Numeric mismatch: configuration {index + 1}, t={elapsed}: {actual} != {expected}")
        samples += 1
    assert samples == 8 * (sources.duration + 1)
    return {"states": samples, "scalar_comparisons": samples * 11,
            "result": "Exact float32 bits, integer coordinates and RGB at every millisecond of all eight complete transitions."}


def geometry(work, classes, sources):
    fixture_lines = ["0 200 200 0 10 2 initial"]
    expectations = {"initial": (sources.presets[0], 0, 200, 200)}
    for index in range(8):
        for elapsed in (0, 1, 100, 250, 500, 1000, 1500, 1999, sources.duration):
            time = (index + 1) * 10000 + elapsed
            label = f"morph-{index}-{elapsed}"
            fixture_lines.append(f"{time} 340 200 {int(elapsed == 0)} 10 2 {label}")
            state = plot.interpolate(sources.presets[index], sources.presets[(index + 1) % 8], elapsed, sources.duration)
            expectations[label] = state, time, 340, 200
    # Center, an intermediate radius, a corner at the cap, and asymmetric radius.
    for i, (mx, my) in enumerate(((200, 200), (300, 200), (400, 400), (97, 261))):
        time, label = 90017 + i * 317, f"pointer-{i}"
        fixture_lines.append(f"{time} {mx} {my} 0 10 2 {label}")
        expectations[label] = sources.presets[0], time, mx, my
    fixtures = work / "fixtures.txt"
    fixtures.write_text("\n".join(fixture_lines) + "\n", encoding="utf-8")
    output = work / "frames"
    oracle.run(["java", "-Djava.awt.headless=true", "-cp", classes, "LegacyOracle", fixtures, output, ROOT / "archive/assets/ims"])
    count = 0
    for name, (state, time, mx, my) in expectations.items():
        scale = plot.scale_at(((mx - 200) ** 2 + (my - 200) ** 2) ** .5, 400, sources)
        expected_lines = (output / f"{name}.geometry").read_text().splitlines()
        actual = list(plot.flower_polygons(state, sources, scale, time))
        assert len(expected_lines) == len(actual) == 13
        for line, (i, vertices, rgb) in zip(expected_lines, actual):
            color, size, *coordinates = map(int, line.split())
            actual_color = rgb[0] << 16 | rgb[1] << 8 | rgb[2]
            if color != actual_color or size != len(vertices) or coordinates != vertices.ravel().tolist():
                raise AssertionError(f"CFR geometry/color mismatch: {name}, petal {i}")
            count += 1
    return {"frames": len(expectations), "polygons": count,
            "result": "Exact Ctm polygon coordinates and blended RGB, including integer angles, scaling, rotation and morphs."}


def circular_reference():
    nominal, ideal = plot.circle_reference()
    # Independent geometric constraints: cardinal endpoints, joined tangents,
    # midpoint on the circle, and a known nonzero radial drift between them.
    np.testing.assert_allclose(ideal[:, 0], [(0, 0), (150, 150), (0, 300), (-150, 150)], atol=1e-12)
    np.testing.assert_allclose(ideal[:, -1], np.roll(ideal[:, 0], -1, axis=0), atol=1e-12)
    np.testing.assert_allclose(ideal[:, -1] - ideal[:, -2],
                               np.roll(ideal[:, 1] - ideal[:, 0], -1, axis=0), atol=1e-12)
    # The constructed parameters must actually use Flora's petal2 grammar.
    np.testing.assert_allclose(plot.petal2(nominal), ideal, rtol=0, atol=2e-5)
    stationary = np.array([(3 - np.sqrt(3)) / 6, (3 + np.sqrt(3)) / 6])
    for curve in ideal:
        np.testing.assert_allclose(plot.circle_radial_error(curve, np.array([0, .5, 1])), 0, atol=1e-15)
        np.testing.assert_allclose(plot.circle_radial_error(curve, stationary), .0002725300074277,
                                   rtol=0, atol=1e-14)
    return {"radius": 150, "maximum_relative_radial_error": float(plot.circle_radial_error(ideal[0], stationary[0])),
            "result": "Four joined cubics with matching tangents and cardinal/midpoint circle contact; nonzero standard radial drift verified before rounding. Constructed Flora parameters match ideal controls within float32 precision."}


def transparent_exports(export):
    import hashlib
    import zipfile
    from PIL import Image

    directory = export / "figures"
    index = json.loads((directory / "index.json").read_text())
    assert len(index["figures"]) == 10
    with zipfile.ZipFile(export / "flora-figures-transparentes.zip") as archive:
        assert set(archive.namelist()) == {row["file"] for row in index["figures"]} | {"index.json"}
        for row in index["figures"]:
            path = directory / row["file"]
            assert archive.read(row["file"]) == path.read_bytes()
            assert hashlib.sha256(path.read_bytes()).hexdigest() == row["sha256"]
            with Image.open(path) as im:
                assert im.mode == "RGBA" and list(im.size) == row["pixels"]
                assert abs(im.info["dpi"][0] - row["dpi"]) < .1
                alpha = np.asarray(im.getchannel("A"))
                assert (alpha.min(), alpha.max()) == (0, 255)
                assert not alpha[0, :].any() and not alpha[-1, :].any()
                assert not alpha[:, 0].any() and not alpha[:, -1].any()
    for name in ("b0", "b1", "r2"):
        with Image.open(ROOT / f"archive/assets/ims/{name}.gif") as im:
            original = np.array(im.convert("RGBA"))
        clean = plot.remove_digit_black_matte(original)
        recomposed = np.rint(clean[..., :3].astype(float) * clean[..., 3, None] / 255)
        assert np.max(abs(recomposed - original[..., :3])) <= 1
        assert np.all(clean[..., 3][np.all(original[..., :3] == 0, axis=-1)] == 0)
    return "Ten RGBA PNGs with clear margins, matching dimensions/DPI/hashes and identical ZIP payloads; digit alpha recomposes over black within one RGB level."


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--report", type=Path, default=ROOT / "evidence/flora-analysis-validation.json")
    args = parser.parse_args()
    sources = plot.Sources(ROOT / "source/cfr")
    with tempfile.TemporaryDirectory(prefix="flora-analysis-") as directory:
        work = Path(directory)
        classes, _ = oracle.compile_oracles(work)
        results = {"numeric": numeric(work, classes, sources), "geometry": geometry(work, classes, sources),
                   "circle_reference": circular_reference()}
        # Exercise the complete CLI from outside the repository, including paths with spaces.
        export = work / "exports é espace"
        subprocess.run([sys.executable, str(ROOT / "tools/plot-flora-analysis.py"),
                        "--output-dir", str(export), "--dpi", "50", "--export-panels", "--panel-dpi", "72"],
                       cwd=work, check=True, capture_output=True)
        from PIL import Image
        import xml.etree.ElementTree as ET
        with Image.open(export / "flora-code-analysis.png") as image:
            assert image.size == (1100, 1375)
            assert image.convert("RGB").getextrema()[0][0] < 10
        assert ET.parse(export / "flora-code-analysis.svg").getroot().tag.endswith("svg")
        assert (export / "flora-code-analysis.pdf").read_bytes().startswith(b"%PDF-")
        metadata = json.loads((export / "flora-code-analysis.json").read_text())
        assert metadata["source_sha256"] == plot.provenance(sources)["source_sha256"]
        assert len(metadata["presets"]) == 8
        assert metadata["circle_reference"]["radius"] == 150
        results["exports"] = "PNG, SVG, PDF and source JSON generated headlessly from another working directory with Unicode/spaces."
        results["transparent_exports"] = transparent_exports(export)
    results["source_sha256"] = plot.provenance(sources)["source_sha256"]
    results["scope"] = "Fixed-clock analytical states, not interrupted clicks, historical cadence or pixel-identical AWT rasterization."
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(results, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(results, indent=2))


if __name__ == "__main__":
    main()
