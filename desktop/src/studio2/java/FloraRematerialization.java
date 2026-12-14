import java.awt.BasicStroke;
import java.awt.Color;
import java.awt.Graphics2D;
import java.awt.RenderingHints;
import java.awt.geom.AffineTransform;
import java.awt.geom.Area;
import java.awt.geom.Path2D;
import java.awt.geom.PathIterator;
import java.awt.geom.Rectangle2D;
import java.awt.image.BufferedImage;
import java.io.IOException;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.Locale;
import javax.imageio.ImageIO;

final class FloraRematerialization {
    static final int LAST_TICK = 480;
    private static final int SEAL_START = 45;
    private static final int SEAL_END = 156;
    private static final int FILL_END = 228;
    private static final int MOUNT_END = 285;
    private static final int COPY_INTERVAL = 11;
    private static final int SLOTS = 14;
    private static final Color HUE = FloraInheritance.inkForGeneration(12);
    private static final Color CENTER = FloraInheritance.BACKGROUND;
    private static final BasicStroke JOIN = new BasicStroke(1, BasicStroke.CAP_ROUND, BasicStroke.JOIN_ROUND);

    private record Specimen(FloraInheritance.Cubic[] raw, Path2D closed, Area material,
                            double centerX, double centerY, double radius) {}

    private final Specimen left, right;
    private final double scale;
    private final BufferedImage a = new BufferedImage(FloraInheritance.WIDTH, FloraInheritance.HEIGHT, BufferedImage.TYPE_INT_RGB);
    private final BufferedImage b = new BufferedImage(FloraInheritance.WIDTH, FloraInheritance.HEIGHT, BufferedImage.TYPE_INT_RGB);

    FloraRematerialization(FloraInheritance.Cubic[] source) {
        left = specimen(descendant(source, FloraHistories.History.A));
        right = specimen(descendant(source, FloraHistories.History.B));
        double radius = Math.max(left.radius(), right.radius());
        scale = Math.min(1.75, 235 / radius);
    }

    private static FloraInheritance.Cubic[] descendant(FloraInheritance.Cubic[] source, FloraHistories.History history) {
        var replay = new FloraHistories.Replay(source, FloraInheritance.Trial.REVERSE, history);
        while (replay.work.tick() < 600) replay.advance();
        return replay.work.generationOnPage(12).curves();
    }

    private static Specimen specimen(FloraInheritance.Cubic[] descendant) {
        var start = descendant[0].a();
        var origin = new FloraInheritance.Point(-start.x(), -start.y());
        var raw = new FloraInheritance.Cubic[descendant.length];
        for (int i = 0; i < descendant.length; i++) raw[i] = descendant[i].transform(1, origin);
        var fixed = repair(raw, 1);
        var outline = path(fixed, true);
        Area material = solidify(outline);
        Rectangle2D bounds = path(raw, false).getBounds2D().createUnion(outline.getBounds2D());
        double radius = 0;
        for (var c : fixed) {
            radius = Math.max(radius, Math.max(Math.max(c.a().length(), c.b().length()), Math.max(c.c().length(), c.d().length())));
        }
        return new Specimen(raw, outline, material, bounds.getCenterX(), bounds.getCenterY(), radius);
    }

    static FloraInheritance.Cubic[] repair(FloraInheritance.Cubic[] raw, double strength) {
        var start = raw[0].a();
        var drift = raw[raw.length - 1].d().minus(start).times(strength);
        var fixed = new FloraInheritance.Cubic[raw.length];
        double h = 1.0 / raw.length;
        for (int i = 0; i < raw.length; i++) {
            double s = i * h, t = (i + 1) * h;
            // Convert the restriction of the global smoothstep to four Bezier controls.
            double a = smooth(s), b = a + 2 * h * s * (1 - s);
            double d = smooth(t), c = d - 2 * h * t * (1 - t);
            var curve = raw[i];
            var beginning = i == 0 ? start : fixed[i - 1].d();
            var end = strength == 1 && i == raw.length - 1 ? start : curve.d().minus(drift.times(d));
            fixed[i] = new FloraInheritance.Cubic(beginning, curve.b().minus(drift.times(b)),
                curve.c().minus(drift.times(c)), end);
        }
        return fixed;
    }

    private static Path2D.Double path(FloraInheritance.Cubic[] curves, boolean closed) {
        var result = new Path2D.Double(Path2D.WIND_NON_ZERO);
        result.moveTo(curves[0].a().x(), curves[0].a().y());
        for (var c : curves) result.curveTo(c.b().x(), c.b().y(), c.c().x(), c.c().y(), c.d().x(), c.d().y());
        if (closed) result.closePath();
        return result;
    }

    private static Area solidify(Path2D outline) {
        Area material = new Area(outline);
        material.add(new Area(JOIN.createStrokedShape(outline)));
        // Area resolves self-crossings into boundary loops. Filling every loop fills the holes.
        Area solid = new Area();
        var loop = new Path2D.Double();
        double[] p = new double[6];
        for (PathIterator it = material.getPathIterator(null); !it.isDone(); it.next()) {
            switch (it.currentSegment(p)) {
                case PathIterator.SEG_MOVETO -> loop.moveTo(p[0], p[1]);
                case PathIterator.SEG_LINETO -> loop.lineTo(p[0], p[1]);
                case PathIterator.SEG_QUADTO -> loop.quadTo(p[0], p[1], p[2], p[3]);
                case PathIterator.SEG_CUBICTO -> loop.curveTo(p[0], p[1], p[2], p[3], p[4], p[5]);
                case PathIterator.SEG_CLOSE -> {
                    loop.closePath();
                    solid.add(new Area(loop));
                    loop.reset();
                }
                default -> throw new IllegalStateException("Unknown path segment");
            }
        }
        return solid;
    }

    BufferedImage left(long tick) { return render(left, a, tick); }
    BufferedImage right(long tick) { return render(right, b, tick); }

    private BufferedImage render(Specimen seed, BufferedImage image, long tick) {
        Graphics2D g = image.createGraphics();
        try {
            g.setRenderingHint(RenderingHints.KEY_ANTIALIASING, RenderingHints.VALUE_ANTIALIAS_ON);
            g.setColor(CENTER);
            g.fillRect(0, 0, image.getWidth(), image.getHeight());
            g.setStroke(FloraInheritance.NIB);
            double seal = progress(tick, SEAL_START, SEAL_END);
            double fill = progress(tick, SEAL_END, FILL_END);
            double mount = progress(tick, FILL_END, MOUNT_END);
            double shading = progress(tick, MOUNT_END, MOUNT_END + (SLOTS - 2) * COPY_INTERVAL);
            Path2D outline = seal == 1 ? seed.closed() : path(repair(seed.raw(), seal), false);
            double x = image.getWidth() / 2.0, y = image.getHeight() / 2.0;
            int copies = Math.min(SLOTS - 1, 1 + (int) Math.max(0, tick - MOUNT_END) / COPY_INTERVAL);
            for (int i = 1; i <= copies; i++) {
                double turn = Math.toRadians((i * 360 / SLOTS) * mount);
                var transform = new AffineTransform();
                transform.translate(x - (1 - mount) * scale * seed.centerX(), y - (1 - mount) * scale * seed.centerY());
                transform.rotate(turn);
                transform.scale(scale, scale);
                double shade = 1 - shading * (1 - i / (double) (SLOTS - 1));
                if (fill > 0) {
                    g.setColor(FloraInheritance.mix(CENTER, HUE, 0.84 * fill * shade));
                    g.fill(transform.createTransformedShape(seed.material()));
                }
                g.setColor(FloraInheritance.mix(CENTER, HUE, shade));
                g.draw(transform.createTransformedShape(outline));
            }
        } finally { g.dispose(); }
        return image;
    }

    private static double progress(long tick, int a, int b) {
        return smooth(Math.max(0, Math.min(1, (tick - a) / (double) (b - a))));
    }

    private static double smooth(double t) { return t * t * (3 - 2 * t); }

    void export(Path directory) throws IOException {
        Files.createDirectories(directory);
        for (int tick = 0; tick <= LAST_TICK; tick += 2) {
            BufferedImage image = FloraHistories.pair(left(tick), right(tick));
            ImageIO.write(image, "png", directory.resolve(String.format(Locale.ROOT, "frame-%04d.png", tick / 2)).toFile());
        }
    }

    void verify() {
        for (Specimen seed : new Specimen[]{left, right}) {
            var fixed = repair(seed.raw(), 1);
            var first = fixed[0];
            var last = fixed[fixed.length - 1];
            require(first.a().equals(last.d()), "identical start and end");
            for (int i = 1; i < fixed.length; i++) require(fixed[i-1].d().equals(fixed[i].a()), "continuous join");
            require(first.b().minus(first.a()).minus(seed.raw()[0].b().minus(seed.raw()[0].a())).length() < 1e-10,
                "initial tangent retained");
            var tail = seed.raw()[seed.raw().length - 1];
            require(last.d().minus(last.c()).minus(tail.d().minus(tail.c())).length() < 1e-10,
                "final tangent retained");
            require(!seed.material().isEmpty(), "fillable region");
        }
        var ring = new Path2D.Double(Path2D.WIND_EVEN_ODD);
        ring.append(new Rectangle2D.Double(0, 0, 100, 100), false);
        ring.append(new Rectangle2D.Double(30, 30, 40, 40), false);
        require(!new Area(ring).contains(50, 50) && solidify(ring).contains(50, 50), "holes are filled");
        BufferedImage l = left(LAST_TICK), r = right(LAST_TICK);
        int changed = 0;
        for (int y = 0; y < l.getHeight(); y++) {
            for (int x = 0; x < l.getWidth(); x++) if (l.getRGB(x, y) != r.getRGB(x, y)) changed++;
        }
        require(changed > 8000, "different inherited flowers");
        System.out.printf(Locale.ROOT, "Both contours close exactly, without changing their endpoint tangents. "
            + "The resulting flowers differ at %,d pixels.%n", changed);
    }

    private static void require(boolean valid, String check) {
        if (!valid) throw new AssertionError(check);
    }
}
