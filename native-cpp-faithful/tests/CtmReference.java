import java.util.Locale;
/** Compiled against archive/classes/Ctm.class itself: no Java geometry rewrite. */
public final class CtmReference {
    static void state(Ctm c) {
        for (float f : c.gctm) System.out.printf(Locale.ROOT,"%08x ", Float.floatToRawIntBits(f));
        System.out.printf(Locale.ROOT,"%d %d %d %d%n", c.cp,c.penx,c.peny,c.npts);
        for (int i=0;i<c.npts;i++) System.out.printf(Locale.ROOT,"%d %d ",c.xpts[i],c.ypts[i]);
        System.out.println();
    }
    public static void main(String[] args) {
        Ctm c = new Ctm(); state(c);
        c.push(); c.translate(200,200); c.scale(.6f,.25f); c.rotate(25.75f); c.skew(10.0f,-4.0f); state(c);
        c.moveto(-10,-20); c.curveto(100,20,-50,130,180,-20); c.lineto(-50,-100); state(c);
        System.out.printf(Locale.ROOT,"%d %d %d %d%n",c.x(-123.5f,24.75f),c.y(-123.5f,24.75f),c.xsc(-31.75f),c.ysc(-31.75f));
        c.pop(); state(c);
        c.moveto(0,0);
        for (int i=0;i<300;i++) c.addpt(i,-i);
        state(c);
        c.init(); c.npts=0;
        // Wrapping shifts and negative arithmetic shifts with no unbounded curve.
        c.BCurve(Integer.MIN_VALUE,0,Integer.MIN_VALUE,0,Integer.MIN_VALUE,0,Integer.MIN_VALUE,0); state(c);
        c.init();
        try { for (int i=0;i<16;i++) c.push(); } catch (IndexOutOfBoundsException e) { System.out.println("push-bounds " + c.cp); }
        c.init(); c.pop(); state(c);
        try { c.push(); } catch (IndexOutOfBoundsException e) { System.out.println("pop-bounds " + c.cp); }
    }
}
