/*
 * Decompiled with CFR 0.152.
 */
import java.applet.Applet;
import java.awt.BorderLayout;
import java.awt.Event;
import java.awt.Graphics;
import java.awt.Image;
import java.awt.MediaTracker;

public class cal2
extends Applet {
    Image shisim;
    Image maedaim;
    Image[] imsr;
    Image[] imsb;

    public void init() {
        super.init();
        this.setLayout(new BorderLayout());
        this.resize(400, 400);
        this.shisim = this.getImage(this.getCodeBase(), "ims/shiseido.gif");
        MediaTracker tracker = new MediaTracker(this);
        tracker.addImage(this.shisim, 0);
        this.maedaim = this.getImage(this.getCodeBase(), "ims/maeda2.gif");
        tracker.addImage(this.maedaim, 0);
        try {
            tracker.waitForID(0);
        }
        catch (InterruptedException interruptedException) {
            System.out.println("problem loading shisim");
            return;
        }
        System.out.println("shisim loaded " + this.shisim);
        this.imsr = new Image[10];
        this.imsb = new Image[10];
        MediaTracker mt = new MediaTracker(this);
        int i = 0;
        while (i < 10) {
            this.imsr[i] = this.getImage(this.getCodeBase(), "ims/r" + i + ".gif");
            mt.addImage(this.imsr[i], 1);
            this.imsb[i] = this.getImage(this.getCodeBase(), "ims/b" + i + ".gif");
            mt.addImage(this.imsb[i], 1);
            ++i;
        }
        try {
            mt.waitForID(1);
        }
        catch (InterruptedException interruptedException) {
            System.out.println("couldn't load nums");
        }
        this.add("Center", new cal2panel(this.shisim, this.maedaim, this.imsr, this.imsb));
    }

    public boolean handleEvent(Event event) {
        return super.handleEvent(event);
    }

    public void paint(Graphics g) {
    }
}
