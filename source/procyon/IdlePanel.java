import java.awt.Event;
import java.awt.Graphics;
import java.awt.Panel;

// 
// Decompiled by Procyon v0.6.0
// 

public class IdlePanel extends Panel implements Runnable
{
    Thread engine;
    long sleep;
    public int mx;
    public int my;
    public boolean mbutton;
    
    public void start() {
        if (this.engine == null) {
            (this.engine = new Thread(this)).start();
            this.engine.setPriority(10);
        }
    }
    
    public void stop() {
        if (this.engine != null && this.engine.isAlive()) {
            this.engine.stop();
            this.engine = null;
        }
    }
    
    public void run() {
        while (true) {
            final Graphics g = this.getGraphics();
            if (g != null) {
                this.redraw(g);
            }
            try {
                Thread.sleep(this.sleep);
            }
            catch (final InterruptedException ex) {
                this.stop();
            }
        }
    }
    
    public void redraw(final Graphics g) {
    }
    
    public void hide() {
        this.engine.suspend();
        super.hide();
    }
    
    public void show() {
        this.engine.resume();
        super.show();
    }
    
    public boolean handleEvent(final Event e) {
        switch (e.id) {
            case 501:
            case 506: {
                this.mbutton = true;
                this.mx = e.x;
                this.my = e.y;
                break;
            }
            case 502:
            case 503: {
                this.mbutton = false;
                this.mx = e.x;
                this.my = e.y;
                break;
            }
        }
        return super.handleEvent(e);
    }
    
    public IdlePanel() {
        this.sleep = 5L;
        this.mbutton = false;
    }
}
