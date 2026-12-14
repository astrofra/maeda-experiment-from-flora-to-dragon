import java.awt.BasicStroke;
import java.awt.Color;
import java.awt.Graphics;
import java.awt.Graphics2D;
import java.awt.RenderingHints;
import java.awt.geom.AffineTransform;
import java.awt.geom.Ellipse2D;
import java.awt.geom.Path2D;
import java.awt.image.BufferedImage;
import java.io.IOException;
import java.time.LocalDate;

final class AfterFloraModel {
    enum Study {
        SOURCE("source", "Flora · 2 → 3", 2000),
        OVERRUN("overrun", "Green Has a Seam", 2600),
        SEAM("seam", "Green Has a Seam · close-up", 2400),
        SILENCE("silence", "At the Width of a Line", 2000),
        HINGES("hinges", "At the Width of a Line · hinge route", 2000),
        RELAY("relay", "The Seam Walks Out", 2800);

        final String id;
        final String title;
        final int milliseconds;

        Study(String id, String title, int milliseconds) {
            this.id = id;
            this.title = title;
            this.milliseconds = milliseconds;
        }

        static Study parse(String id) {
            for (Study study : values()) if (study.id.equals(id)) return study;
            throw new IllegalArgumentException("Unknown study: " + id);
        }
    }

    enum View { FLOWER, PETAL, DETAIL }

    record Cubic(double x1, double y1, double x2, double y2, double x3, double y3) {}

    record Petal(double lo, double armA, double armB, double angle, double x, double y,
                 double hi, double tip) {
        Cubic[] curves() {
            double ax = x - armA * Math.cos(angle), ay = y - armA * Math.sin(angle);
            double bx = x + armB * Math.cos(angle), by = y + armB * Math.sin(angle);
            return new Cubic[] {
                new Cubic(lo, 0, ax, ay, x, y), new Cubic(bx, by, hi, tip, 0, tip),
                new Cubic(-hi, tip, -bx, by, -x, y), new Cubic(-ax, ay, -lo, 0, 0, 0)
            };
        }

        Petal toward(Petal b, double u) {
            return new Petal(mix(lo, b.lo, u), mix(armA, b.armA, u), mix(armB, b.armB, u),
                mix(angle, b.angle, u), mix(x, b.x, u), mix(y, b.y, u), mix(hi, b.hi, u),
                mix(tip, b.tip, u));
        }

        Petal collapse(Petal midpoint, double weight) {
            return new Petal(lo - weight * midpoint.lo, armA, armB,
                angle + weight * (-Math.PI / 2 - midpoint.angle), x - weight * midpoint.x, y,
                hi - weight * midpoint.hi, tip);
        }

        Petal exchangeHeights(double u, double weight) {
            double gap = weight * (tip - y);
            double swing = u == 1 ? 0 : Math.PI * Math.sin(2 * Math.PI * u);
            return new Petal(lo, armA, armB, angle + swing, x, y + gap, hi, tip - gap);
        }

        // The lower right cubic has x(t)=t(1-t)^2[3lo + 3ax*w + x*w^2], w=t/(1-t).
        double foldMargin() {
            return x - armA * Math.cos(angle) + 2 * Math.sqrt(lo * x / 3);
        }

        Fold fold() {
            if (foldMargin() >= 0) return Fold.NONE;
            double ax = x - armA * Math.cos(angle), ay = y - armA * Math.sin(angle);
            double root = Math.sqrt(Math.max(0, 9 * ax * ax - 12 * lo * x));
            double early = (-3 * ax - root) / (2 * x);
            double late = (-3 * ax + root) / (2 * x);
            return new Fold(height(early / (1 + early), ay), height(late / (1 + late), ay));
        }

        private double height(double t, double ay) {
            return 3 * (1 - t) * t * t * ay + t * t * t * y;
        }
    }

    record Fold(double early, double late) {
        static final Fold NONE = new Fold(0, 0);
        double span() { return Math.abs(late - early); }
    }

    record Frame(Petal petal, double progress, Color color, float rotation, double opening) {}

    static final int SIZE = 400;
    static final LocalDate DATE = LocalDate.of(2024, 10, 2);
    static final double SILENCE_PHASE = 1 - Math.cbrt(0.5);
    private static final long ORIGIN = 10_000;
    private static final float SCALE = 0.1f + 152f / SIZE;
    private static final double OVERRUN_START = -0.3;
    private static final double OVERRUN_END = 1.86;
    private static final double SEAM_RADIUS = 0.014;

    private final cal2panel reference;
    private final BufferedImage calendar;
    private final BufferedImage drawing = new BufferedImage(SIZE, SIZE, BufferedImage.TYPE_INT_RGB);
    private final PolygonRenderer polygons = new PolygonRenderer();
    private final Petal violet, blue, red, green, midpoint;
    final double contact;
    final double release;

    AfterFloraModel() throws IOException {
        reference = FloraReference.panel();
        reference.mx = 352;
        reference.my = 200;
        violet = preset(1);
        blue = preset(2);
        red = preset(4);
        green = preset(6);
        midpoint = violet.toward(blue, 0.5);
        contact = threshold(1.14, 1.17);
        release = threshold(1.83, OVERRUN_END);
        setClock(0);
        reference.mouseUp(null, reference.mx, reference.my);
        reference.mouseUp(null, reference.mx, reference.my);
        int originalSlots = reference.npetals;
        reference.npetals = 1;
        calendar = copy(reference.renderFrame());
        reference.npetals = originalSlots;
        reference.renderFrame();
    }

    private Petal preset(int index) {
        return new Petal(reference.as[index], reference.bs[index], reference.cs[index],
            reference.ds[index], reference.es[index], reference.fs[index], reference.gs[index],
            reference.hs[index]);
    }

    private double threshold(double low, double high) {
        boolean lowIsFolded = red.toward(green, low).foldMargin() < 0;
        if (lowIsFolded == (red.toward(green, high).foldMargin() < 0)) {
            throw new IllegalStateException("The selected interval no longer brackets a seam");
        }
        for (int i = 0; i < 44; i++) {
            double mid = (low + high) / 2;
            if ((red.toward(green, mid).foldMargin() < 0) == lowIsFolded) low = mid;
            else high = mid;
        }
        return (low + high) / 2;
    }

    static double overrunPhase(double u) {
        return (u - OVERRUN_START) / (OVERRUN_END - OVERRUN_START);
    }

    static double relayPhase(double u) {
        return (u - 1.10) / (1.63 - 1.10);
    }

    static double mix(double a, double b, double u) { return a + u * (b - a); }

    private static double clamp(double value) { return Math.max(0, Math.min(1, value)); }

    private static void setClock(double phase) {
        FloraClock.time = ORIGIN + Math.round(2000 * phase);
        FloraClock.fixedDate = DATE;
    }

    double progress(Study study, double phase) {
        if (!Double.isFinite(phase) || phase < 0 || phase > 1) {
            throw new IllegalArgumentException("Phase must be between 0 and 1");
        }
        double remaining = 1 - phase;
        return switch (study) {
            case OVERRUN -> mix(OVERRUN_START, OVERRUN_END, phase);
            case SEAM -> mix(contact - SEAM_RADIUS, contact + SEAM_RADIUS, phase);
            case RELAY -> mix(1.10, 1.63, phase);
            default -> phase == SILENCE_PHASE ? 0.5 : 1 - remaining * remaining * remaining;
        };
    }

    Frame state(Study study, double phase) {
        double u = progress(study, phase);
        if (study == Study.OVERRUN || study == Study.SEAM || study == Study.RELAY) {
            double palette = clamp(u);
            Color a = reference.cols[4], b = reference.cols[6];
            Color color = new Color((int) mix(a.getRed(), b.getRed(), palette),
                (int) mix(a.getGreen(), b.getGreen(), palette), (int) mix(a.getBlue(), b.getBlue(), palette));
            double opening = clamp((u - 1.28) / 0.31);
            opening = opening * opening * (3 - 2 * opening);
            return new Frame(red.toward(green, u), u, color, 0, opening);
        }
        setClock(phase);
        double weight = 4 * u * (1 - u);
        Petal baseline = violet.toward(blue, u);
        Petal petal = switch (study) {
            case SOURCE -> new Petal(reference.a.val(), reference.b.val(), reference.c.val(),
                reference.d.val(), reference.e.val(), reference.f.val(), reference.g.val(),
                reference.h.val());
            case SILENCE -> baseline.collapse(midpoint, weight);
            case HINGES -> baseline.exchangeHeights(u, weight);
            default -> throw new AssertionError(study);
        };
        Color color = new Color(reference.colr.val(), reference.colg.val(), reference.colb.val());
        float rotation = (float) (FloraClock.now() % 10000L) * 360.0f / 10000.0f;
        return new Frame(petal, u, color, rotation, 0);
    }

    BufferedImage render(Study study, double phase, View view) {
        Frame frame = state(study, phase);
        polygons.submissions = 0;
        if (view == View.FLOWER && study == Study.SOURCE) return reference.renderFrame();
        Graphics2D g = drawing.createGraphics();
        try {
            g.setColor(Color.BLACK);
            g.fillRect(0, 0, SIZE, SIZE);
            if (view == View.DETAIL) {
                drawDetail(g, frame);
            } else if (view == View.PETAL) {
                drawPetal(g, frame.petal.curves(), frame.color, 200, 113, 0);
            } else {
                if (study == Study.SILENCE || study == Study.HINGES) g.drawImage(calendar, 0, 0, null);
                drawFlower(g, frame, study == Study.RELAY);
            }
        } finally {
            g.dispose();
        }
        return drawing;
    }

    private void drawFlower(Graphics g, Frame frame, boolean relay) {
        Cubic[] curves = frame.petal.curves();
        int slots = reference.npetals;
        int copies = slots - 1;
        double[] x = new double[copies], y = new double[copies];
        double centerX = 0, centerY = 0;
        if (relay) {
            double advance = Math.min(70, 0.42 * frame.petal.fold().span());
            for (int i = 1; i < copies; i++) {
                double radians = Math.toRadians(i * 360 / slots);
                // The crossing in copy i writes the origin of copy i+1.
                x[i] = x[i - 1] + advance * mix(-Math.sin(radians), 0.32, frame.opening);
                y[i] = y[i - 1] + advance * mix(Math.cos(radians), 0.14 * (i % 2 == 0 ? 1 : -1), frame.opening);
                centerX += x[i] / copies;
                centerY += y[i] / copies;
            }
        }
        for (int i = 1; i <= copies; i++) {
            float cx = (float) (200 + SCALE * (x[i - 1] - centerX));
            float cy = (float) (200 + SCALE * (y[i - 1] - centerY));
            Color shade = reference.blend(frame.color, Color.black, (float) i / copies);
            float slot = i * 360 / slots + frame.rotation;
            float angle = relay ? (float) mix(slot, 180, frame.opening) : slot;
            drawPetal(g, curves, shade, cx, cy, angle);
        }
    }

    private void drawPetal(Graphics g, Cubic[] curves, Color shade, float cx, float cy, float angle) {
        polygons.init();
        polygons.translate(cx, cy);
        polygons.scale(SCALE, SCALE);
        polygons.rotate(angle);
        polygons.moveto(0, 0);
        for (Cubic c : curves) {
            polygons.checkPoint(c.x1, c.y1);
            polygons.checkPoint(c.x2, c.y2);
            polygons.checkPoint(c.x3, c.y3);
            polygons.curveto((float) c.x1, (float) c.y1, (float) c.x2, (float) c.y2,
                (float) c.x3, (float) c.y3);
        }
        g.setColor(shade);
        polygons.fill(g);
    }

    private static void drawDetail(Graphics2D g, Frame frame) {
        // The magnification uses continuous curves so pixel rounding cannot move the contact.
        g.setRenderingHint(RenderingHints.KEY_ANTIALIASING, RenderingHints.VALUE_ANTIALIAS_ON);
        Path2D.Double path = new Path2D.Double(Path2D.WIND_EVEN_ODD);
        path.moveTo(0, 0);
        for (Cubic c : frame.petal.curves()) path.curveTo(c.x1, c.y1, c.x2, c.y2, c.x3, c.y3);
        path.closePath();
        double zoom = 4;
        double offsetY = 200 - zoom * 74;
        AffineTransform transform = new AffineTransform(zoom, 0, 0, zoom, 200, offsetY);
        var outline = transform.createTransformedShape(path);
        g.setColor(frame.color.darker().darker());
        g.fill(outline);
        g.setColor(new Color(115, 115, 115));
        g.drawLine(200, 0, 200, SIZE);
        g.setColor(new Color(212, 250, 203));
        g.setStroke(new BasicStroke(1.25f));
        g.draw(outline);
        Fold fold = frame.petal.fold();
        if (fold.span() > 0) {
            g.fill(new Ellipse2D.Double(197, offsetY + zoom * fold.early - 3, 6, 6));
            g.fill(new Ellipse2D.Double(197, offsetY + zoom * fold.late - 3, 6, 6));
        }
    }

    int submittedPetals() { return polygons.submissions; }
    BufferedImage emptyCalendar() { return calendar; }

    static BufferedImage copy(BufferedImage source) {
        BufferedImage copy = new BufferedImage(SIZE, SIZE, BufferedImage.TYPE_INT_RGB);
        Graphics g = copy.getGraphics();
        g.drawImage(source, 0, 0, null);
        g.dispose();
        return copy;
    }

    private static final class PolygonRenderer extends Ctm {
        int submissions;

        void checkPoint(double x, double y) {
            double screenX = x * gctm[0] + y * gctm[3] + gctm[6];
            double screenY = x * gctm[1] + y * gctm[4] + gctm[7];
            // This range leaves headroom for the original signed 16.16 midpoint sums.
            if (!(Math.abs(screenX) <= 1024 && Math.abs(screenY) <= 1024)) {
                throw new IllegalArgumentException("Petal exceeds the studio rendering bounds");
            }
        }

        @Override public void fill(Graphics g) {
            submissions++;
            super.fill(g);
        }
    }
}
