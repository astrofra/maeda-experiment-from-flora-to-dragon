import java.awt.BasicStroke;
import java.awt.Color;
import java.awt.Graphics2D;
import java.awt.RenderingHints;
import java.awt.geom.Ellipse2D;
import java.awt.geom.Line2D;
import java.awt.geom.Path2D;
import java.awt.image.BufferedImage;
import java.io.IOException;

final class FloraInheritance {
    enum Trial { DEPOSIT, OMIT, REVERSE }

    static final int WIDTH = 960;
    static final int HEIGHT = 600;
    static final int GENERATION_TICKS = 36;
    static final int TICKS_PER_SECOND = 60;
    private static final int FRAGMENTS = 16;
    private static final int WORD_MASK = (1 << FRAGMENTS) - 1;
    private static final int COLUMNS = 5;
    private static final int SHEET = 2 * COLUMNS;
    private static final double SCALE = 0.43;
    private static final int MARK_TICKS = 28;
    static final Color BACKGROUND = Color.BLACK;
    static final Color DIVIDER = new Color(39, 39, 45);
    private static final Color INCISION_COLOR = new Color(255, 106, 115);
    private static final Color[] FLORA_COLORS = {
        Color.BLUE, new Color(104, 41, 94), Color.PINK, Color.ORANGE,
        Color.RED, Color.YELLOW, Color.GREEN, Color.WHITE
    };
    static final BasicStroke NIB = new BasicStroke(2.15f, BasicStroke.CAP_ROUND, BasicStroke.JOIN_ROUND);
    private static final BasicStroke INCISION = new BasicStroke(1.05f, BasicStroke.CAP_ROUND, BasicStroke.JOIN_ROUND);

    record Point(double x, double y) {
        Point plus(Point b) { return new Point(x + b.x, y + b.y); }
        Point minus(Point b) { return new Point(x - b.x, y - b.y); }
        Point times(double weight) { return new Point(x * weight, y * weight); }
        Point toward(Point b, double t) { return plus(b.minus(this).times(t)); }
        double cross(Point b) { return x * b.y - y * b.x; }
        double length() { return Math.hypot(x, y); }
    }

    record Cubic(Point a, Point b, Point c, Point d) {
        Cubic reversed() { return new Cubic(d, c, b, a); }

        record Split(Cubic first, Cubic second) {}

        Split split(double t) {
            Point ab = a.toward(b, t), bc = b.toward(c, t), cd = c.toward(d, t);
            Point abc = ab.toward(bc, t), bcd = bc.toward(cd, t);
            Point midpoint = abc.toward(bcd, t);
            return new Split(new Cubic(a, ab, abc, midpoint), new Cubic(midpoint, bcd, cd, d));
        }

        Cubic transform(double scale, Point translation) {
            return new Cubic(a.times(scale).plus(translation), b.times(scale).plus(translation),
                c.times(scale).plus(translation), d.times(scale).plus(translation));
        }

        Point at(double t) {
            double s = 1 - t;
            return a.times(s*s*s).plus(b.times(3*s*s*t)).plus(c.times(3*s*t*t)).plus(d.times(t*t*t));
        }
    }

    record Glyph(long generation, long birth, int instructions, Cubic[] curves) {}
    record Hit(int fragment, double travel, Point point) {}

    private final Trial trial;
    private final Cubic[] source;
    private final Glyph[] page = new Glyph[SHEET];
    private int instructions;
    private int presses;
    private long tick;
    private long nextBirth = Long.MAX_VALUE;
    private long generation;
    private long markFades;
    private Point cursor;
    private Point strokeStart;
    private Point cutStart, cutEnd;
    private Hit firstHit;
    private int lastEdit = -1;
    private final BufferedImage frame = new BufferedImage(WIDTH, HEIGHT, BufferedImage.TYPE_INT_RGB);

    static Cubic[] sourceFragments() throws IOException {
        AfterFloraModel atelier = new AfterFloraModel();
        var blue = atelier.state(AfterFloraModel.Study.SOURCE, 1).petal();
        Cubic[] pieces = new Cubic[FRAGMENTS];
        Point start = new Point(0, 0);
        int index = 0;
        for (var leg : blue.curves()) {
            Cubic source = new Cubic(start, new Point(leg.x1(), leg.y1()),
                new Point(leg.x2(), leg.y2()), new Point(leg.x3(), leg.y3()));
            // Two midpoint splits follow the De Casteljau construction in Ctm.BCurve.
            Cubic.Split halves = source.split(0.5);
            for (Cubic half : new Cubic[] {halves.first(), halves.second()}) {
                Cubic.Split quarters = half.split(0.5);
                pieces[index++] = quarters.first();
                pieces[index++] = quarters.second();
            }
            start = source.d();
        }
        return pieces;
    }

    FloraInheritance(Cubic[] source, Trial trial) {
        this.source = source;
        this.trial = trial;
        reset();
    }

    void reset() {
        java.util.Arrays.fill(page, null);
        tick = generation = markFades = 0;
        nextBirth = Long.MAX_VALUE;
        presses = instructions = 0;
        lastEdit = -1;
        cursor = strokeStart = cutStart = cutEnd = null;
        firstHit = null;
        page[0] = glyph(0, -GENERATION_TICKS, 0);
    }

    void advance() {
        tick++;
        if (tick != nextBirth) return;
        generation++;
        page[(int) (generation % SHEET)] = glyph(generation, tick, instructions);
        // A reversal writes to the next two descendants. A pair of writes cancels.
        instructions ^= rotateWord(instructions, 1) ^ rotateWord(instructions, 3);
        nextBirth = tick + GENERATION_TICKS;
    }

    private static int rotateWord(int word, int steps) {
        return ((word << steps) | (word >>> (FRAGMENTS - steps))) & WORD_MASK;
    }

    private Glyph glyph(long index, long birth, int word) {
        Cubic[] paths = new Cubic[FRAGMENTS];
        Point pen = new Point(0, 0);
        for (int i = 0; i < FRAGMENTS; i++) {
            Cubic curve = source[i];
            boolean changed = (word & (1 << i)) != 0;
            if (trial == Trial.OMIT && changed) continue;
            if (trial == Trial.REVERSE) {
                if (changed) curve = curve.reversed();
                curve = curve.transform(1, pen.minus(curve.a()));
                pen = curve.d();
            }
            paths[i] = curve;
        }
        Point midpoint = boundsCenter(paths);
        int cell = (int) (index % SHEET);
        // Alternating rows follow the page rather than jumping back to its left edge.
        int column = cell < COLUMNS ? cell : SHEET - 1 - cell;
        Point position = new Point(122 + 179 * column, cell < COLUMNS ? 171 : 429);
        Point offset = position.minus(midpoint.times(SCALE));
        for (int i = 0; i < paths.length; i++) {
            if (paths[i] != null) paths[i] = paths[i].transform(SCALE, offset);
        }
        return new Glyph(index, birth, word, paths);
    }

    private static Point boundsCenter(Cubic[] curves) {
        double left = Double.POSITIVE_INFINITY, right = Double.NEGATIVE_INFINITY;
        double top = Double.POSITIVE_INFINITY, bottom = Double.NEGATIVE_INFINITY;
        for (Cubic c : curves) {
            if (c == null) continue;
            for (Point p : new Point[] {c.a(), c.b(), c.c(), c.d()}) {
                left = Math.min(left, p.x());
                right = Math.max(right, p.x());
                top = Math.min(top, p.y());
                bottom = Math.max(bottom, p.y());
            }
        }
        return Double.isFinite(left) ? new Point((left + right) / 2, (top + bottom) / 2) : new Point(0, 0);
    }

    void press(Point position) {
        presses++;
        cursor = strokeStart = position;
        firstHit = null;
    }

    void move(Point position) {
        if (strokeStart != null && firstHit == null) firstHit = firstCrossing(cursor, position);
        cursor = position;
    }

    void release(Point position) {
        if (strokeStart == null) return;
        move(position);
        if (firstHit == null && strokeStart.minus(position).length() < 5) firstHit = nearest(position);
        if (firstHit != null) {
            lastEdit = firstHit.fragment();
            instructions ^= 1 << lastEdit;
            nextBirth = tick + GENERATION_TICKS;
            cutStart = strokeStart;
            cutEnd = position;
            markFades = tick + MARK_TICKS;
        } else lastEdit = -1;
        strokeStart = null;
        firstHit = null;
    }

    void leave() { if (strokeStart == null) cursor = null; }

    private Hit firstCrossing(Point from, Point to) {
        Hit best = null;
        Point delta = to.minus(from);
        if (delta.length() == 0) return null;
        for (Glyph glyph : page) {
            if (glyph == null) continue;
            for (int index = 0; index < FRAGMENTS; index++) {
                Cubic visible = visibleCurve(glyph, index);
                if (visible == null) continue;
                Point prior = visible.a();
                for (int sample = 1; sample <= 10; sample++) {
                    Point point = visible.at(sample / 10.0);
                    Point edge = point.minus(prior);
                    double determinant = delta.cross(edge);
                    if (Math.abs(determinant) > 1e-8) {
                        Point difference = prior.minus(from);
                        double along = difference.cross(edge) / determinant;
                        double onCurve = difference.cross(delta) / determinant;
                        if (along >= 0 && along <= 1 && onCurve >= 0 && onCurve <= 1
                            && (best == null || along < best.travel())) {
                            best = new Hit(index, along, from.toward(to, along));
                        }
                    }
                    prior = point;
                }
            }
        }
        return best;
    }

    private Hit nearest(Point position) {
        Hit best = null;
        for (Glyph glyph : page) {
            if (glyph == null) continue;
            for (int index = 0; index < FRAGMENTS; index++) {
                Cubic visible = visibleCurve(glyph, index);
                if (visible == null) continue;
                for (int sample = 0; sample <= 10; sample++) {
                    Point point = visible.at(sample / 10.0);
                    double distance = point.minus(position).length();
                    if (distance <= 9 && (best == null || distance < best.travel())) best = new Hit(index, distance, point);
                }
            }
        }
        return best;
    }

    private Cubic visibleCurve(Glyph glyph, int index) {
        Cubic original = glyph.curves()[index];
        if (original == null) return null;
        double progress = (tick - glyph.birth()) / 30.0;
        double part = progress * FRAGMENTS - index;
        if (part <= 0) return null;
        return part >= 1 ? original : original.split(part).first();
    }

    BufferedImage render(boolean showCursor) {
        Graphics2D g = frame.createGraphics();
        try {
            g.setRenderingHint(RenderingHints.KEY_ANTIALIASING, RenderingHints.VALUE_ANTIALIAS_ON);
            g.setColor(BACKGROUND);
            g.fillRect(0, 0, WIDTH, HEIGHT);
            g.setStroke(NIB);
            for (Glyph glyph : page) {
                if (glyph == null) continue;
                long age = generation - glyph.generation();
                Color bright = inkForGeneration(glyph.generation());
                Color ink = mix(bright, BACKGROUND, age * 0.045);
                Color highlight = mix(bright, Color.WHITE, 0.32);
                for (int index = 0; index < FRAGMENTS; index++) {
                    Cubic visible = visibleCurve(glyph, index);
                    if (visible == null) continue;
                    boolean changed = (glyph.instructions() & (1 << index)) != 0;
                    if (trial == Trial.DEPOSIT && changed) {
                        g.setColor(mix(ink, BACKGROUND, 0.58));
                        g.setStroke(new BasicStroke(10, BasicStroke.CAP_ROUND, BasicStroke.JOIN_ROUND));
                        draw(g, visible);
                        g.setStroke(NIB);
                    }
                    g.setColor(glyph.generation() == generation && changed ? highlight : ink);
                    draw(g, visible);
                }
            }
            g.setStroke(INCISION);
            if (cutStart != null && markFades > tick) {
                double fade = (markFades - tick) / (double) MARK_TICKS;
                g.setColor(mix(BACKGROUND, INCISION_COLOR, 0.7 * fade));
                g.draw(new Line2D.Double(cutStart.x(), cutStart.y(), cutEnd.x(), cutEnd.y()));
            }
            if (strokeStart != null && cursor != null) {
                g.setColor(mix(BACKGROUND, INCISION_COLOR, 0.75));
                g.draw(new Line2D.Double(strokeStart.x(), strokeStart.y(), cursor.x(), cursor.y()));
                if (firstHit != null) dot(g, firstHit.point(), 5);
            }
            if (showCursor && cursor != null) {
                g.setColor(INCISION_COLOR);
                dot(g, cursor, 2.5);
            }
        } finally { g.dispose(); }
        return frame;
    }

    static Color inkForGeneration(long generation) {
        Color preset = FLORA_COLORS[(int) (generation % FLORA_COLORS.length)];
        // Lift the calendar colors for the thin strokes on black.
        return mix(preset, Color.WHITE, 0.34);
    }

    static Color mix(Color a, Color b, double u) {
        return new Color((int) Math.round(a.getRed() + u * (b.getRed() - a.getRed())),
            (int) Math.round(a.getGreen() + u * (b.getGreen() - a.getGreen())),
            (int) Math.round(a.getBlue() + u * (b.getBlue() - a.getBlue())));
    }

    private static void dot(Graphics2D g, Point p, double radius) {
        g.fill(new Ellipse2D.Double(p.x() - radius, p.y() - radius, radius * 2, radius * 2));
    }

    private static void draw(Graphics2D g, Cubic c) {
        Path2D.Double path = new Path2D.Double();
        path.moveTo(c.a().x(), c.a().y());
        path.curveTo(c.b().x(), c.b().y(), c.c().x(), c.c().y(), c.d().x(), c.d().y());
        g.draw(path);
    }

    long tick() { return tick; }
    long generation() { return generation; }
    Point cursor() { return cursor; }
    int presses() { return presses; }
    int lastEdit() { return lastEdit; }
    int instructions() { return instructions; }
    int ancestorsOnPage() { return (int) java.util.Arrays.stream(page).filter(java.util.Objects::nonNull).count(); }
    boolean hasSeed() { return page[0].generation() == 0; }
    boolean markVisible() { return strokeStart != null || markFades > tick; }
    Glyph generationOnPage(long index) {
        Glyph glyph = page[(int) (index % SHEET)];
        return glyph != null && glyph.generation() == index ? glyph : null;
    }
}
