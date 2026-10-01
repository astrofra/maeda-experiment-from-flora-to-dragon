import java.nio.file.Path;
import java.util.Locale;
import java.util.Scanner;

/** Oracle uses the unchanged Java interpolators, not a second implementation. */
public final class NumericReference {
    public static void main(String[] args) throws Exception {
        efloat f = new efloat(2000);
        eint i = new eint(2000);
        try (Scanner input = new Scanner(Path.of(args[0])).useLocale(Locale.ROOT)) {
            while (input.hasNextLong()) {
                FloraClock.time = input.nextLong();
                int releases = input.nextInt();
                float ft = input.nextFloat();
                int it = input.nextInt();
                for (int n = 0; n < releases; n++) { f.next(ft); i.next(it); }
                float fv = f.val(); int iv = i.val();
                System.out.printf(Locale.ROOT, "%08x %08x %08x %08x %d %d %d %d %d %d %d %d%n",
                    Float.floatToRawIntBits(fv), Float.floatToRawIntBits(f.a),
                    Float.floatToRawIntBits(f.b), Float.floatToRawIntBits(f.cx),
                    f.t, f.donep ? 1 : 0, iv, i.a, i.b, i.cx, i.t, i.donep ? 1 : 0);
            }
        }
    }
}
