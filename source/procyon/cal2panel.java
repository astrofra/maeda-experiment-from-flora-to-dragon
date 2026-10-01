import java.awt.Event;
import java.awt.Rectangle;
import java.awt.image.ImageObserver;
import java.util.Date;
import java.awt.Graphics;
import java.awt.Image;
import java.awt.Color;

// 
// Decompiled by Procyon v0.6.0
// 

class cal2panel extends IdlePanel
{
    String[] stmo;
    int[] dimo;
    Ctm ai;
    int cury;
    int curd;
    int curm;
    int ndays;
    int curdy;
    int firstdy;
    float[] as;
    float[] bs;
    float[] cs;
    float[] ds;
    float[] gs;
    Color[] cols;
    int maxmorphs;
    int nmorphs;
    int morphc;
    int[] es;
    int[] fs;
    int[] hs;
    efloat a;
    efloat b;
    efloat c;
    efloat d;
    efloat g;
    eint e;
    eint f;
    eint h;
    int gdur;
    eint colr;
    eint colg;
    eint colb;
    int npetals;
    Image shisim;
    int shisimw;
    int shisimh;
    Image maedaim;
    int maedaimw;
    int maedaimh;
    Image[] rims;
    Image[] bims;
    int rimh;
    int bimh;
    int[] rimws;
    int[] bimws;
    Image im;
    long drawtime;
    long startmorph;
    
    public void mvector(final float ca, final float cb, final float cc, final float cd, final int ce, final int cf, final float cg, final int ch, final Color ccol) {
        this.a.next(ca);
        this.b.next(cb);
        this.c.next(cc);
        this.d.next(cd);
        this.e.next(ce);
        this.f.next(cf);
        this.g.next(cg);
        this.h.next(ch);
        this.colr.next(ccol.getRed());
        this.colg.next(ccol.getGreen());
        this.colb.next(ccol.getBlue());
    }
    
    public void addval(final float ca, final float cb, final float cc, final float cd, final int ce, final int cf, final float cg, final int ch, final Color ccol) {
        if (this.as == null) {
            this.as = new float[this.maxmorphs];
            this.bs = new float[this.maxmorphs];
            this.cs = new float[this.maxmorphs];
            this.ds = new float[this.maxmorphs];
            this.gs = new float[this.maxmorphs];
            this.hs = new int[this.maxmorphs];
            this.es = new int[this.maxmorphs];
            this.fs = new int[this.maxmorphs];
            this.a = new efloat(this.gdur);
            this.b = new efloat(this.gdur);
            this.c = new efloat(this.gdur);
            this.d = new efloat(this.gdur);
            this.g = new efloat(this.gdur);
            this.h = new eint(this.gdur);
            this.e = new eint(this.gdur);
            this.f = new eint(this.gdur);
            this.cols = new Color[this.maxmorphs];
            this.colr = new eint(this.gdur);
            this.colg = new eint(this.gdur);
            this.colb = new eint(this.gdur);
            this.mvector(ca, cb, cc, cd, ce, cf, cg, ch, ccol);
            this.mvector(ca, cb, cc, cd, ce, cf, cg, ch, ccol);
        }
        this.as[this.nmorphs] = ca;
        this.bs[this.nmorphs] = cb;
        this.cs[this.nmorphs] = cc;
        this.ds[this.nmorphs] = cd;
        this.gs[this.nmorphs] = cg;
        this.hs[this.nmorphs] = ch;
        this.es[this.nmorphs] = ce;
        this.fs[this.nmorphs] = cf;
        this.cols[this.nmorphs] = ccol;
        ++this.nmorphs;
    }
    
    public void morph() {
        ++this.morphc;
        if (this.morphc >= this.nmorphs) {
            this.morphc = 0;
        }
        this.mvector(this.as[this.morphc], this.bs[this.morphc], this.cs[this.morphc], this.ds[this.morphc], this.es[this.morphc], this.fs[this.morphc], this.gs[this.morphc], this.hs[this.morphc], this.cols[this.morphc]);
    }
    
    public void petal2(final Graphics gv, final float loarm, final float arma, final float armb, final float rot, final int x, final int y, final float hiarm, final int hiy) {
        final float ax = x - (float)(arma * Math.cos(rot));
        final float ay = y - (float)(arma * Math.sin(rot));
        final float bx = x + (float)(armb * Math.cos(rot));
        final float by = y + (float)(armb * Math.sin(rot));
        this.ai.moveto(0.0f, 0.0f);
        this.ai.curveto(loarm, 0.0f, ax, ay, (float)x, (float)y);
        this.ai.curveto(bx, by, hiarm, (float)hiy, 0.0f, (float)hiy);
        this.ai.curveto(-hiarm, (float)hiy, -bx, by, (float)(-x), (float)y);
        this.ai.curveto(-ax, ay, -loarm, 0.0f, 0.0f, 0.0f);
        this.ai.fill(gv);
    }
    
    public void petal(final Graphics gv) {
        float ca = 0.0f;
        float cb = 0.0f;
        float cc = 0.0f;
        float cd = 0.0f;
        float cg = 0.0f;
        int ce = 0;
        int cf = 0;
        int ch = 0;
        final long t = System.currentTimeMillis();
        final float rotval = t % 10000L * 360.0f / 10000.0f;
        final Color col = new Color(this.colr.val(), this.colg.val(), this.colb.val());
        for (int n = this.npetals, i = 1; i < n; ++i) {
            this.ai.push();
            this.ai.rotate(i * 360 / n + rotval);
            gv.setColor(this.blend(col, Color.black, i / (float)(n - 1)));
            if (i == 1) {
                ca = this.a.val();
                cb = this.b.val();
                cc = this.c.val();
                cd = this.d.val();
                ce = this.e.val();
                cf = this.f.val();
                cg = this.g.val();
                this.petal2(gv, ca, cb, cc, cd, ce, cf, cg, ch = this.h.val());
            }
            else {
                this.petal2(gv, ca, cb, cc, cd, ce, cf, cg, ch);
            }
            this.ai.pop();
        }
    }
    
    public Color blend(final Color c, final Color c2, final float per) {
        final float r = (float)c.getRed();
        final float g = (float)c.getGreen();
        final float b = (float)c.getBlue();
        final float r2 = (float)c2.getRed();
        final float g2 = (float)c2.getGreen();
        final float b2 = (float)c2.getBlue();
        int rn = (int)(r * per + (1.0f - per) * r2);
        if (rn < 0) {
            rn = 0;
        }
        if (rn > 255) {
            rn = 255;
        }
        int gn = (int)(g * per + (1.0f - per) * g2);
        if (gn < 0) {
            gn = 0;
        }
        if (gn > 255) {
            gn = 255;
        }
        int bn = (int)(b * per + (1.0f - per) * b2);
        if (bn < 0) {
            bn = 0;
        }
        if (bn > 255) {
            bn = 255;
        }
        return new Color(rn, gn, bn);
    }
    
    public void doinits() {
        System.currentTimeMillis();
        this.addval(15.5242f, 208.079f, 48.3322f, 2.13347f, 84, 295, 13.0f, 257, Color.pink);
        this.addval(35.3553f, 76.0592f, 94.6256f, 2.52134f, 111, 202, 80.1561f, 320, new Color(104, 41, 94));
        this.addval(30.2655f, 72.2772f, 125.575f, -3.84251f, 104, 305, 58.0086f, 171, Color.blue);
        this.addval(43.0f, 83.1865f, 107.517f, 0.321751f, 61, 116, 140.688f, 310, Color.orange);
        this.addval(12.0416f, 160.178f, 64.2806f, 2.64723f, 110, 244, 9.21954f, 218, Color.red);
        this.addval(90.7965f, 152.856f, 15.8114f, 0.566227f, 164, 249, 114.983f, 332, Color.white);
        this.addval(30.0666f, 260.864f, 60.1664f, 0.855933f, 144, 288, 15.2643f, 147, Color.green);
        this.addval(20.6155f, 50.04f, 54.0833f, 1.5153f, 58, 139, 47.8853f, 348, Color.yellow);
    }
    
    public void drawdate(final Graphics gv) {
        final Rectangle r = this.bounds();
        int x = r.width / 4;
        final int y = r.height / 4;
        final Date d = new Date();
        this.curm = d.getMonth() + 1;
        this.curd = d.getDate();
        String s = Integer.toString(this.curm);
        for (int i = 0; i < s.length(); ++i) {
            final char c = s.charAt(i);
            gv.drawImage(this.bims[c - '0'], x, y, this);
            x += this.bimws[c - '0'] + 1;
        }
        x += 8;
        gv.setColor(Color.white);
        gv.drawLine(x - 5, y - this.bimh / 4, x - 5, y + this.bimh + this.bimh / 4);
        s = Integer.toString(this.curd);
        for (int i = 0; i < s.length(); ++i) {
            final char c = s.charAt(i);
            gv.drawImage(this.rims[c - '0'], x, y, this);
            x += this.rimws[c - '0'] + 1;
        }
    }
    
    public cal2panel(final Image sim, final Image mim, final Image[] rim, final Image[] bim) {
        this.stmo = new String[] { "JANUARY", "FEBRUARY", "MARCH", "APRIL", "MAY", "JUNE", "JULY", "AUGUST", "SEPTEMBER", "OCTOBER", "NOVEMBER", "DECEMBER" };
        this.dimo = new int[] { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
        this.ai = new Ctm();
        this.maxmorphs = 14;
        this.gdur = 2000;
        this.npetals = 14;
        this.rimws = new int[10];
        this.bimws = new int[10];
        this.startmorph = -1L;
        this.maedaim = mim;
        this.rims = rim;
        this.bims = bim;
        this.doinits();
        this.start();
        this.shisim = sim;
        this.shisimw = this.shisim.getWidth(this);
        this.shisimh = this.shisim.getHeight(this);
        this.maedaimw = this.maedaim.getWidth(this);
        this.maedaimh = this.maedaim.getHeight(this);
        for (int i = 0; i < 10; ++i) {
            this.rimws[i] = this.rims[i].getWidth(this);
            this.bimws[i] = this.bims[i].getWidth(this);
        }
        int i = 0;
        this.rimh = this.rims[i].getHeight(this);
        this.bimh = this.bims[i].getHeight(this);
    }
    
    public boolean mouseUp(final Event ev, final int x, final int y) {
        this.startmorph = System.currentTimeMillis();
        this.morph();
        return true;
    }
    
    public void redraw(final Graphics gv) {
        final Rectangle r = this.bounds();
        final long t = System.currentTimeMillis();
        Graphics g;
        if (r.width > 16) {
            if (this.im == null) {
                this.im = this.createImage(r.width, r.height);
            }
            g = this.im.getGraphics();
        }
        else {
            g = gv;
        }
        g.setColor(Color.black);
        g.fillRect(0, 0, r.width, r.height);
        g.drawImage(this.shisim, 8, r.height - this.shisimh - 8, this);
        g.drawImage(this.maedaim, r.width - this.maedaimw - 1, 0, this);
        this.drawdate(g);
        this.ai.push();
        this.ai.translate((float)(r.width / 2), (float)(r.height / 2));
        final int cx = r.width / 2;
        final int cy = r.height / 2;
        final long dist = (super.mx - cx) * (super.mx - cx) + (super.my - cy) * (super.my - cy);
        float sc = 0.1f + (float)Math.sqrt((double)dist) / r.width;
        final float maxsc = 0.6f;
        if (sc > maxsc) {
            sc = maxsc;
        }
        this.ai.scale(sc, sc);
        this.petal(g);
        this.ai.pop();
        g.setColor(Color.darkGray);
        g.drawRect(0, 0, r.width - 1, r.height - 1);
        if (this.im != null) {
            gv.drawImage(this.im, 0, 0, this);
        }
        this.drawtime = System.currentTimeMillis() - t;
    }
}
