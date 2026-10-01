// 
// Decompiled by Procyon v0.6.0
// 

class efloat
{
    long t;
    long dur;
    public boolean donep;
    float a;
    float b;
    float cx;
    
    public efloat(final int mdur) {
        this.t = -1L;
        this.donep = false;
        this.dur = mdur;
    }
    
    public void rewind() {
        this.t = -1L;
        this.donep = false;
    }
    
    public void next(final float c) {
        this.a = this.cx;
        this.b = c;
        this.rewind();
        this.cx = c;
    }
    
    public efloat(final float ia, final float ib, final int idur) {
        this.t = -1L;
        this.donep = false;
        this.set(ia, ib, idur);
    }
    
    public void set(final float ia, final float ib, final int idur) {
        this.a = ia;
        this.b = ib;
        this.dur = idur;
        this.cx = this.a;
    }
    
    public float val() {
        if (this.t == -1L) {
            this.t = System.currentTimeMillis();
            return this.a;
        }
        final long nt = System.currentTimeMillis();
        long dt = nt - this.t;
        if (dt >= this.dur) {
            this.donep = true;
            this.cx = this.b;
            return this.b;
        }
        boolean tostartp = false;
        dt = this.dur - dt;
        final long top = dt * dt * dt;
        final long bot = this.dur * this.dur * this.dur;
        tostartp = true;
        if (tostartp) {
            this.cx = top * (this.a - this.b) / bot + this.b;
        }
        else {
            this.cx = top * (this.b - this.a) / bot + this.a;
        }
        return this.cx;
    }
}
