/*
 * Decompiled with CFR 0.152.
 */
import java.awt.Event;
import java.awt.Graphics;
import java.awt.Panel;

public class IdlePanel
extends Panel
implements Runnable {
    Thread engine;
    long sleep = 5L;
    public int mx;
    public int my;
    public boolean mbutton = false;

    public void start() {
        if (this.engine == null) {
            this.engine = new Thread(this);
            this.engine.start();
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
            Graphics g;
            if ((g = this.getGraphics()) != null) {
                this.redraw(g);
            }
            try {
                Thread.sleep(this.sleep);
                continue;
            }
            catch (InterruptedException interruptedException) {
                this.stop();
                continue;
            }
            break;
        }
    }

    public void redraw(Graphics g) {
    }

    public void hide() {
        this.engine.suspend();
        super.hide();
    }

    public void show() {
        this.engine.resume();
        super.show();
    }

    public boolean handleEvent(Event e) {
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
}
