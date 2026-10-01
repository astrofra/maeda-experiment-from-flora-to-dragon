// 
// Decompiled by Procyon v0.6.0
// 

class eint
{
    long t;
    long dur;
    public boolean donep;
    int a;
    int b;
    int cx;
    
    public void rewind() {
        this.t = -1L;
        this.donep = false;
    }
    
    public void next(final int c) {
        this.a = this.cx;
        this.b = c;
        this.rewind();
        this.cx = c;
    }
    
    public eint(final int mdur) {
        this.t = -1L;
        this.donep = false;
        this.dur = mdur;
    }
    
    public eint(final int ia, final int ib, final int idur) {
        this.t = -1L;
        this.donep = false;
        this.set(ia, ib, idur);
    }
    
    public void set(final int ia, final int ib, final int idur) {
        this.a = ia;
        this.b = ib;
        this.dur = idur;
        this.cx = this.a;
    }
    
    public int val() {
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
            this.cx = (int)(top * (this.a - this.b) / bot + this.b);
        }
        else {
            this.cx = (int)(top * (this.b - this.a) / bot + this.a);
        }
        return this.cx;
    }
}
