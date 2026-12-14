import java.awt.image.BufferedImage;
import java.awt.image.DataBufferInt;
import java.util.Locale;

final class AfterFloraCheck {
    private static final AfterFloraModel.View FLOWER = AfterFloraModel.View.FLOWER;

    static void run(AfterFloraModel model) {
        double middle = AfterFloraModel.SILENCE_PHASE;
        var source = AfterFloraModel.Study.SOURCE;
        var silence = AfterFloraModel.Study.SILENCE;
        var hinges = AfterFloraModel.Study.HINGES;
        for (double phase : new double[] {0, 1}) {
            var endpoint = AfterFloraModel.copy(model.render(source, phase, FLOWER));
            verify(difference(endpoint, model.render(silence, phase, FLOWER)) == 0, "silence endpoint");
            verify(difference(endpoint, model.render(hinges, phase, FLOWER)) == 0, "hinges endpoint");
        }
        var calendar = model.emptyCalendar();
        verify(difference(calendar, model.render(silence, middle, FLOWER)) == 0, "the empty instant");
        verify(model.submittedPetals() == 13, "all thirteen polygons were submitted");
        verify(difference(calendar, model.render(source, middle, FLOWER)) > 10_000, "source still visible");
        verify(difference(calendar, model.render(hinges, middle, FLOWER)) > 10_000, "hinges still visible");
        int before = difference(calendar, model.render(silence, 0.180, FLOWER));
        int after = difference(calendar, model.render(silence, 0.240, FLOWER));
        verify(before > 0 && after > 0, "visibility returns on both sides");
        for (double delta : new double[] {0.01, 0.001, 0.0001, 0.00001}) {
            verify(foldAt(model, model.contact - delta).span() == 0, "before seam");
            verify(foldAt(model, model.contact + delta).span() > 0, "after seam");
            verify(foldAt(model, model.release - delta).span() > 0, "before release");
            verify(foldAt(model, model.release + delta).span() == 0, "after release");
        }
        for (var study : AfterFloraModel.Study.values()) {
            for (int i = 0; i <= 120; i++) model.render(study, i / 120.0, FLOWER);
        }
        for (double phase : new double[] {Double.NEGATIVE_INFINITY, Double.NaN, -0.01, 1.01}) {
            try {
                model.render(silence, phase, FLOWER);
            } catch (IllegalArgumentException expected) {
                continue;
            }
            throw new AssertionError("Invalid phase was accepted: " + phase);
        }
        System.out.printf(Locale.ROOT, "contact=%.12f release=%.12f%n", model.contact, model.release);
        System.out.printf(Locale.ROOT, "silence_phase=%.16f silence_ms=%.9f changed_pixels=0 petals=13%n",
            middle, 2000 * middle);
        System.out.printf(Locale.ROOT, "neighboring_frames: 360ms=%d pixels, 480ms=%d pixels%n", before, after);
        System.out.println("Both detours match the Java reference pixel for pixel at both endpoints.");
    }

    private static AfterFloraModel.Fold foldAt(AfterFloraModel model, double u) {
        return model.state(AfterFloraModel.Study.OVERRUN, AfterFloraModel.overrunPhase(u)).petal().fold();
    }

    private static int difference(BufferedImage a, BufferedImage b) {
        int[] first = ((DataBufferInt) a.getRaster().getDataBuffer()).getData();
        int[] second = ((DataBufferInt) b.getRaster().getDataBuffer()).getData();
        int changed = 0;
        for (int i = 0; i < first.length; i++) if (first[i] != second[i]) changed++;
        return changed;
    }

    private static void verify(boolean condition, String checkpoint) {
        if (!condition) throw new AssertionError(checkpoint);
    }
}
