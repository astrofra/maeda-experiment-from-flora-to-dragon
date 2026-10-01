import java.awt.Graphics;
import java.awt.Event;
import java.awt.Component;
import java.awt.MediaTracker;
import java.awt.LayoutManager;
import java.awt.BorderLayout;
import java.awt.Image;
import java.applet.Applet;

// 
// Decompiled by Procyon v0.6.0
// 

public class cal2 extends Applet
{
    Image shisim;
    Image maedaim;
    Image[] imsr;
    Image[] imsb;
    
    public void init() {
        super.init();
        this.setLayout(new BorderLayout());
        this.resize(400, 400);
        this.shisim = this.getImage(this.getCodeBase(), "ims/shiseido.gif");
        final MediaTracker tracker = new MediaTracker(this);
        tracker.addImage(this.shisim, 0);
        tracker.addImage(this.maedaim = this.getImage(this.getCodeBase(), "ims/maeda2.gif"), 0);
        try {
            tracker.waitForID(0);
        }
        catch (final InterruptedException ex) {
            System.out.println("problem loading shisim");
            return;
        }
        System.out.println("shisim loaded " + this.shisim);
        this.imsr = new Image[10];
        this.imsb = new Image[10];
        final MediaTracker mt = new MediaTracker(this);
        for (int i = 0; i < 10; ++i) {
            mt.addImage(this.imsr[i] = this.getImage(this.getCodeBase(), "ims/r" + i + ".gif"), 1);
            mt.addImage(this.imsb[i] = this.getImage(this.getCodeBase(), "ims/b" + i + ".gif"), 1);
        }
        try {
            mt.waitForID(1);
        }
        catch (final InterruptedException ex2) {
            System.out.println("couldn't load nums");
        }
        this.add("Center", new cal2panel(this.shisim, this.maedaim, this.imsr, this.imsb));
    }
    
    public boolean handleEvent(final Event event) {
        return super.handleEvent(event);
    }
    
    public void paint(final Graphics g) {
    }
}
