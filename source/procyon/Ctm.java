import java.awt.Color;
import java.awt.Graphics;

// 
// Decompiled by Procyon v0.6.0
// 

class Ctm
{
    public float[] gctm;
    int cp;
    final int N = 16;
    public float[][] ctms;
    int penx;
    int peny;
    int ONEHALF;
    int[] xpts;
    int[] ypts;
    int growchunk;
    int npts;
    Graphics gr;
    
    void MultMat3x3(final float[] a, final float[] b, final float[] dest) {
        dest[0] = a[0] * b[0] + a[1] * b[3] + a[2] * b[6];
        dest[1] = a[0] * b[1] + a[1] * b[4] + a[2] * b[7];
        dest[2] = 0.0f;
        dest[3] = a[3] * b[0] + a[4] * b[3] + a[5] * b[6];
        dest[4] = a[3] * b[1] + a[4] * b[4] + a[5] * b[7];
        dest[5] = 0.0f;
        dest[6] = a[6] * b[0] + a[7] * b[3] + a[8] * b[6];
        dest[7] = a[6] * b[1] + a[7] * b[4] + a[8] * b[7];
        dest[8] = 1.0f;
    }
    
    void identityctm(final float[] a) {
        a[0] = 1.0f;
        a[1] = 0.0f;
        a[3] = (a[2] = 0.0f);
        a[4] = 1.0f;
        a[5] = 0.0f;
        a[7] = (a[6] = 0.0f);
        a[8] = 1.0f;
    }
    
    void CopyMat3x3(final float[] a, final float[] b) {
        b[0] = a[0];
        b[1] = a[1];
        b[2] = a[2];
        b[3] = a[3];
        b[4] = a[4];
        b[5] = a[5];
        b[6] = a[6];
        b[7] = a[7];
        b[8] = a[8];
    }
    
    void MakeTranslationMatrix(final float[] a, final float dx, final float dy) {
        a[0] = 1.0f;
        a[1] = 0.0f;
        a[3] = (a[2] = 0.0f);
        a[4] = 1.0f;
        a[5] = 0.0f;
        a[6] = dx;
        a[7] = dy;
        a[8] = 1.0f;
    }
    
    void MakeScaleMatrix(final float[] a, final float sx, final float sy) {
        a[0] = sx;
        a[1] = 0.0f;
        a[3] = (a[2] = 0.0f);
        a[4] = sy;
        a[5] = 0.0f;
        a[7] = (a[6] = 0.0f);
        a[8] = 1.0f;
    }
    
    void MakeRotationMatrix(final float[] a, final float rtheta) {
        final double theta = rtheta * 3.141592653589793 / 180.0;
        a[0] = (float)Math.cos(theta);
        a[1] = (float)Math.sin(theta);
        a[2] = 0.0f;
        a[3] = -(float)Math.sin(theta);
        a[4] = (float)Math.cos(theta);
        a[5] = 0.0f;
        a[7] = (a[6] = 0.0f);
        a[8] = 1.0f;
    }
    
    void MakeSkewMatrix(final float[] a, final float rtheta, final float rtheta2) {
        final double theta = rtheta * 3.141592653589793 / 180.0;
        final double theta2 = rtheta2 * 3.141592653589793 / 180.0;
        a[0] = 1.0f;
        a[1] = (float)Math.tan(theta);
        a[2] = 0.0f;
        a[3] = -(float)Math.tan(theta2);
        a[4] = 1.0f;
        a[5] = 0.0f;
        a[7] = (a[6] = 0.0f);
        a[8] = 1.0f;
    }
    
    void rotctm(final float[] a, final float theta) {
        final float[] scratch = new float[9];
        final float[] rotmat = new float[9];
        this.CopyMat3x3(a, scratch);
        this.MakeRotationMatrix(rotmat, theta);
        this.MultMat3x3(rotmat, scratch, a);
    }
    
    void skewctm(final float[] a, final float theta, final float theta2) {
        final float[] scratch = new float[9];
        final float[] rotmat = new float[9];
        this.CopyMat3x3(a, scratch);
        this.MakeSkewMatrix(rotmat, theta, theta2);
        this.MultMat3x3(rotmat, scratch, a);
    }
    
    void transctm(final float[] a, final float dx, final float dy) {
        final float[] scratch = new float[9];
        final float[] xlatemat = new float[9];
        this.CopyMat3x3(a, scratch);
        this.MakeTranslationMatrix(xlatemat, dx, dy);
        this.MultMat3x3(xlatemat, scratch, a);
    }
    
    void scalectm(final float[] a, final float sx, final float sy) {
        final float[] scratch = new float[9];
        final float[] scalemat = new float[9];
        this.CopyMat3x3(a, scratch);
        this.MakeScaleMatrix(scalemat, sx, sy);
        this.MultMat3x3(scalemat, scratch, a);
    }
    
    public void init() {
        this.cp = 0;
        this.identityctm(this.gctm);
        this.CopyMat3x3(this.gctm, this.ctms[0]);
    }
    
    public Ctm() {
        this.gctm = new float[9];
        this.ctms = new float[16][9];
        this.ONEHALF = 32768;
        this.xpts = new int[256];
        this.ypts = new int[256];
        this.growchunk = 256;
        this.init();
    }
    
    public void push() {
        if (this.cp >= 16) {
            return;
        }
        this.CopyMat3x3(this.gctm, this.ctms[this.cp]);
        ++this.cp;
        this.CopyMat3x3(this.gctm, this.ctms[this.cp]);
    }
    
    public void pop() {
        --this.cp;
        if (this.cp < 0) {
            return;
        }
        this.CopyMat3x3(this.ctms[this.cp], this.gctm);
    }
    
    public void rotate(final float theta) {
        this.rotctm(this.gctm, theta);
    }
    
    public void skew(final float theta, final float theta2) {
        this.skewctm(this.gctm, theta, theta2);
    }
    
    public void translate(final float dx, final float dy) {
        this.transctm(this.gctm, dx, dy);
    }
    
    public void scale(final float sx, final float sy) {
        this.scalectm(this.gctm, sx, sy);
    }
    
    public void moveto(final float x, final float y) {
        this.penx = this.x(x, y);
        this.peny = this.y(x, y);
        this.npts = 0;
        this.addpt(this.penx, this.peny);
    }
    
    public void addpt(final int x, final int y) {
        this.penx = x;
        this.peny = y;
        if (this.npts > this.xpts.length - 16) {
            final int len = this.xpts.length;
            System.out.println("*** Growing internal bezier cache larger to total " + (len + this.growchunk));
            final int[] a = new int[len + this.growchunk];
            final int[] b = new int[len + this.growchunk];
            for (int i = 0; i < len; ++i) {
                a[i] = this.xpts[i];
                b[i] = this.ypts[i];
            }
            final int[] array = null;
            this.ypts = array;
            this.xpts = array;
            this.xpts = a;
            this.ypts = b;
            System.out.println("**> Successful.");
        }
        this.xpts[this.npts] = this.penx;
        this.ypts[this.npts++] = this.peny;
    }
    
    public void curveto(final float p2x, final float p2y, final float p3x, final float p3y, final float p4x, final float p4y) {
        final int a = this.x(p2x, p2y);
        final int b = this.y(p2x, p2y);
        final int c = this.x(p3x, p3y);
        final int d = this.y(p3x, p3y);
        final int e = this.x(p4x, p4y);
        final int f = this.y(p4x, p4y);
        this.BCurve(this.penx << 16, this.peny << 16, a << 16, b << 16, c << 16, d << 16, e << 16, f << 16);
        this.addpt(e, f);
    }
    
    public void lineto(final float x, final float y) {
        this.addpt(this.x(x, y), this.y(x, y));
    }
    
    public void strokeandfill(final Graphics g, final Color cstroke, final Color cfill) {
        g.setColor(cfill);
        (this.gr = g).fillPolygon(this.xpts, this.ypts, this.npts);
        g.setColor(cstroke);
        this.stroke(g);
    }
    
    public void fill(final Graphics g) {
        (this.gr = g).fillPolygon(this.xpts, this.ypts, this.npts);
        this.npts = 0;
    }
    
    public void stroke(final Graphics g) {
        (this.gr = g).drawPolygon(this.xpts, this.ypts, this.npts);
        this.npts = 0;
    }
    
    public void BCurve(final int x1, final int y1, final int x2, final int y2, final int x3, final int y3, final int x4, final int y4) {
        final int x5 = x1 + x2 >> 1;
        final int x6 = x2 + x3 >> 1;
        final int x7 = x3 + x4 >> 1;
        final int x8 = x5 + x6 >> 1;
        final int x9 = x6 + x7 >> 1;
        final int x10 = x8 + x9 >> 1;
        final int y5 = y1 + y2 >> 1;
        final int y6 = y2 + y3 >> 1;
        final int y7 = y3 + y4 >> 1;
        final int y8 = y5 + y6 >> 1;
        final int y9 = y6 + y7 >> 1;
        final int y10 = y8 + y9 >> 1;
        int dx = ((x1 < x10) ? (x10 - x1) : (x1 - x10)) >> 16;
        int dy = ((y1 < y10) ? (y10 - y1) : (y1 - y10)) >> 16;
        if (dx + dy > 10) {
            this.BCurve(x1, y1, x5, y5, x8, y8, x10, y10);
        }
        final int newx = x10 + this.ONEHALF >> 16;
        final int newy = y10 + this.ONEHALF >> 16;
        this.penx = newx;
        this.peny = newy;
        this.addpt(this.penx, this.peny);
        dx = ((x10 < x4) ? (x4 - x10) : (x10 - x4)) >> 16;
        dy = ((y10 < y4) ? (y4 - y10) : (y10 - y4)) >> 16;
        if (dx + dy > 10) {
            this.BCurve(x10, y10, x9, y9, x7, y7, x4, y4);
        }
    }
    
    public int x(final float x, final float y) {
        return (int)(x * this.gctm[0] + y * this.gctm[3] + this.gctm[6] + 0.5f);
    }
    
    public int xsc(final float x) {
        return (int)(x * this.gctm[0] + 0.5f);
    }
    
    public int ysc(final float x) {
        return (int)(x * this.gctm[4] + 0.5f);
    }
    
    public int y(final float x, final float y) {
        return (int)(x * this.gctm[1] + y * this.gctm[4] + this.gctm[7] + 0.5f);
    }
}
