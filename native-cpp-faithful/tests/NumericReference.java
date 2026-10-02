import java.nio.file.Path;
import java.util.Locale;
import java.util.Scanner;

/** Runs CFR easing classes with only System.currentTimeMillis replaced by TestClock.now. */
public final class NumericReference {
    public static void main(String[] args) throws Exception {
        efloat f = new efloat(2000);
        eint i = new eint(2000);
        try (Scanner input = new Scanner(Path.of(args[0])).useLocale(Locale.ROOT)) {
            while (input.hasNextLong()) {
                TestClock.time = input.nextLong();
                int releases = input.nextInt();
                float ft = input.nextFloat();
                int it = input.nextInt();
                if (releases == -1) { f.rewind(); i.rewind(); }
                else if (releases == -2) { f.set(ft, ft + 7.25f, 1733); i.set(it, it + 79, 1733); }
                else if (releases == -3) { f = new efloat(ft, ft - 32.5f, 751); i = new eint(it, it - 37, 751); }
                else for (int n = 0; n < releases; n++) { f.next(ft); i.next(it); }
                float fv = f.val(); int iv = i.val();
                System.out.printf(Locale.ROOT, "%08x %08x %08x %08x %d %d %d %d %d %d %d %d%n",
                    Float.floatToRawIntBits(fv), Float.floatToRawIntBits(f.a),
                    Float.floatToRawIntBits(f.b), Float.floatToRawIntBits(f.cx),
                    f.t, f.donep ? 1 : 0, iv, i.a, i.b, i.cx, i.t, i.donep ? 1 : 0);
            }
        }
    }
}
class TestClock {
    static long time;
    static long now() { return time; }
}
