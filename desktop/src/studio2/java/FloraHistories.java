import java.awt.Color;
import java.awt.Graphics2D;
import java.awt.image.BufferedImage;
import java.io.IOException;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.Arrays;
import java.util.Locale;
import javax.imageio.ImageIO;

final class FloraHistories {
    enum History { A, B }

    static final int SHARED_PRESS = 228;
    static final int SHARED_RELEASE = 260;
    static final int LAST_TICK = 660;
    private static final int FIRST_PRESS = 60;
    private static final int FIRST_RELEASE = 92;
    private static final FloraInheritance.Point WAIT = new FloraInheritance.Point(221, 78);
    private static final FloraInheritance.Point COMMON_START = new FloraInheritance.Point(134, 73);
    private static final FloraInheritance.Point COMMON_END = new FloraInheritance.Point(134, 146);
    private static final int[] STILLS = {92, SHARED_PRESS - 1, SHARED_RELEASE, 336, 462, 600};

    static final class Replay {
        final FloraInheritance work;
        private final FloraInheritance.Point start;
        private final FloraInheritance.Point end;

        Replay(FloraInheritance.Cubic[] source, FloraInheritance.Trial trial, History history) {
            work = new FloraInheritance(source, trial);
            start = history == History.A ? new FloraInheritance.Point(210, 146) : new FloraInheritance.Point(45, 193);
            end = new FloraInheritance.Point(122, start.y());
            work.move(WAIT);
        }

        void advance() {
            work.advance();
            long t = work.tick();
            if (t < FIRST_PRESS) work.move(WAIT.toward(start, smooth(t / (double) FIRST_PRESS)));
            else if (t == FIRST_PRESS) work.press(start);
            else if (t < FIRST_RELEASE) work.move(start.toward(end, portion(t, FIRST_PRESS, FIRST_RELEASE)));
            else if (t == FIRST_RELEASE) work.release(end);
            else if (t < SHARED_PRESS) work.move(end.toward(COMMON_START, portion(t, 125, 210)));
            else if (t == SHARED_PRESS) work.press(COMMON_START);
            else if (t < SHARED_RELEASE) work.move(COMMON_START.toward(COMMON_END, portion(t, SHARED_PRESS, SHARED_RELEASE)));
            else if (t == SHARED_RELEASE) work.release(COMMON_END);
            else if (t < 315) work.move(COMMON_END.toward(WAIT, portion(t, 279, 315)));
            else work.leave();
        }
    }

    private static double portion(long t, int start, int end) {
        return smooth(Math.min(1, Math.max(0, (t - start) / (double) (end - start))));
    }

    private static double smooth(double t) { return t * t * (3 - 2 * t); }

    static BufferedImage pair(BufferedImage a, BufferedImage b) {
        int width = FloraInheritance.WIDTH;
        int height = FloraInheritance.HEIGHT;
        BufferedImage scene = new BufferedImage(width * 2 + 2, height, BufferedImage.TYPE_INT_RGB);
        Graphics2D g = scene.createGraphics();
        try {
            g.drawImage(a, 0, 0, null);
            g.drawImage(b, width + 2, 0, null);
            g.setColor(new Color(204, 194, 179));
            g.fillRect(width, 0, 2, height);
        } finally { g.dispose(); }
        return scene;
    }

    static void export(FloraInheritance.Cubic[] source, Path destination, boolean audition) throws IOException {
        var choices = audition ? FloraInheritance.Trial.values() : new FloraInheritance.Trial[] {FloraInheritance.Trial.REVERSE};
        for (var trial : choices) {
            Path dir = destination.resolve(trial.name().toLowerCase(Locale.ROOT));
            Files.createDirectories(dir);
            Replay a = new Replay(source, trial, History.A);
            Replay b = new Replay(source, trial, History.B);
            for (int tick = 0; tick <= LAST_TICK; tick++) {
                if (tick > 0) {
                    a.advance();
                    b.advance();
                }
                boolean still = Arrays.binarySearch(STILLS, tick) >= 0;
                if (tick % 2 == 0 || still) {
                    var sheet = pair(a.work.render(true), b.work.render(true));
                    if (tick % 2 == 0) write(sheet, dir.resolve(String.format(Locale.ROOT, "frame-%04d.png", tick / 2)));
                    if (still) write(sheet, dir.resolve(String.format(Locale.ROOT, "still-%04d.png", tick)));
                }
            }
        }
    }

    private static void write(BufferedImage img, Path path) throws IOException {
        ImageIO.write(img, "png", path.toFile());
    }

    static void verify(FloraInheritance.Cubic[] source) {
        Replay a = new Replay(source, FloraInheritance.Trial.REVERSE, History.A);
        Replay b = new Replay(source, FloraInheritance.Trial.REVERSE, History.B);
        Replay again = new Replay(source, FloraInheritance.Trial.REVERSE, History.A);
        int firstA = -1, firstB = -1, shared = -1, changed = 0;
        for (int t = 1; t <= LAST_TICK; t++) {
            a.advance();
            b.advance();
            again.advance();
            require(a.work.instructions() == again.work.instructions(), "deterministic inheritance");
            if (t == FIRST_RELEASE) {
                firstA = a.work.lastEdit();
                firstB = b.work.lastEdit();
                require(firstA >= 0 && firstB >= 0 && firstA != firstB, "different first cuts");
            }
            if (t == SHARED_PRESS - 1) {
                require(a.work.tick() == b.work.tick(), "same logical clock");
                require(a.work.presses() == 1 && b.work.presses() == 1, "same prior press count");
                require(a.work.cursor().equals(b.work.cursor()), "same pointer position");
                require(!a.work.markVisible() && !b.work.markVisible(), "the first incisions have faded");
                require(a.work.generation() == b.work.generation(), "same number of generations");
                require(a.work.instructions() != b.work.instructions(), "different inherited instructions");
                System.out.printf(Locale.ROOT, "rendezvous: tick=%d xy=(%.0f, %.0f) presses=%d generation=%d words=%04x/%04x%n",
                    t, a.work.cursor().x(), a.work.cursor().y(), a.work.presses(), a.work.generation(),
                    a.work.instructions(), b.work.instructions());
            }
            if (t == SHARED_RELEASE) {
                shared = a.work.lastEdit();
                require(shared >= 0 && shared == b.work.lastEdit(), "the shared stroke hits the same fragment");
                require(a.work.presses() == 2 && b.work.presses() == 2, "same total press count");
            }
            if (t == 600) {
                require(!a.work.hasSeed() && !b.work.hasSeed(), "the seed has left the page");
                require(!a.work.markVisible() && !b.work.markVisible(), "the shared incision has faded");
                int width = FloraInheritance.WIDTH, height = FloraInheritance.HEIGHT;
                int[] one = a.work.render(true).getRGB(0, 0, width, height, null, 0, width);
                int[] two = b.work.render(true).getRGB(0, 0, width, height, null, 0, width);
                int[] repeated = again.work.render(true).getRGB(0, 0, width, height, null, 0, width);
                for (int i = 0; i < one.length; i++) if (one[i] != two[i]) changed++;
                require(changed > 1500 && Arrays.equals(one, repeated), "visible, repeatable difference");
                var closing = a.work.generationOnPage(12);
                var open = b.work.generationOnPage(12);
                require(Integer.bitCount(closing.instructions()) == 10 && Integer.bitCount(open.instructions()) == 10,
                    "the same reversal count in generation twelve");
                double gapA = endpointGap(closing), gapB = endpointGap(open);
                require(gapA < 6 && gapB > 150, "the almost-closed contour survives the movie export");
                System.out.printf(Locale.ROOT, "generation twelve: endpoint gaps %.3f / %.3f pixels%n", gapA, gapB);
            }
        }
        for (int t = 0; t < 10_000; t++) a.advance();
        require(a.work.ancestorsOnPage() == 10, "bounded page");
        a.work.reset();
        require(a.work.tick() == 0 && a.work.instructions() == 0 && a.work.ancestorsOnPage() == 1, "complete reset");
        System.out.printf(Locale.ROOT, "fragments: A=%d B=%d shared=%d. At 10s: %d pixels differ; A repeats pixel for pixel.%n",
            firstA + 1, firstB + 1, shared + 1, changed);
    }

    private static void require(boolean condition, String checkpoint) {
        if (!condition) throw new AssertionError(checkpoint);
    }

    private static double endpointGap(FloraInheritance.Glyph glyph) {
        var curves = glyph.curves();
        return curves[curves.length - 1].d().minus(curves[0].a()).length();
    }
}
