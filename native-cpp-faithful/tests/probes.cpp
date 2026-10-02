#include "Ctm.hpp"
#include "cal2.hpp"
#include "efloat.hpp"
#include "eint.hpp"
#include "java_semantics.hpp"
#include <cstring>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <stdexcept>
std::uint32_t bits(float f) { std::uint32_t n; std::memcpy(&n,&f,sizeof n); return n; }
void hex(float f) { std::cout << std::hex << std::setfill('0') << std::setw(8) << bits(f) << std::dec << ' '; }
void state(Ctm& c) {
    for (float f:c.gctm) hex(f);
    std::cout << c.cp << ' ' << c.penx << ' ' << c.peny << ' ' << c.npts << '\n';
    for (int i=0;i<c.npts;++i) std::cout << c.xpts[i] << ' ' << c.ypts[i] << ' ';
    std::cout << '\n';
}
void check(bool condition, const char* message) { if (!condition) throw std::runtime_error(message); }
int main(int argc, char** argv) {
    try {
        if (argc == 2 && std::string(argv[1]) == "ctm") {
            Ctm c; state(c);
            c.push(); c.translate(200,200); c.scale(.6f,.25f); c.rotate(25.75f); c.skew(10.0f,-4.0f); state(c);
            c.moveto(-10,-20); c.curveto(100,20,-50,130,180,-20); c.lineto(-50,-100); state(c);
            std::cout << c.x(-123.5f,24.75f) << ' ' << c.y(-123.5f,24.75f) << ' ' << c.xsc(-31.75f) << ' ' << c.ysc(-31.75f) << '\n';
            c.pop(); state(c);
            c.moveto(0,0);
            for (int i=0;i<300;i++) c.addpt(i,-i);
            state(c);
            c.init(); c.npts=0;
            c.BCurve(std::numeric_limits<int>::min(),0,std::numeric_limits<int>::min(),0,std::numeric_limits<int>::min(),0,std::numeric_limits<int>::min(),0); state(c);
            c.init();
            try { for (int i=0;i<16;i++) c.push(); } catch (const std::out_of_range&) { std::cout << "push-bounds " << c.cp << '\n'; }
            c.init(); c.pop(); state(c);
            try { c.push(); } catch (const std::out_of_range&) { std::cout << "pop-bounds " << c.cp << '\n'; }
        } else if (argc == 2 && std::string(argv[1]) == "lifecycle") {
            host::useFixedTime(0);
            cal2 app; app.init(); cal2panel& p=*app.panel;
            check(p.nmorphs==8 && p.maxmorphs==14 && p.a->a==15.5242f && p.a->cx==p.a->a, "addval initialization");
            host::Frame frame; host::Graphics g(frame);
            p.run(g); check(p.a->t==0,"start/run");
            app.handleEvent({501,320,80}); check(p.mbutton && p.mx==320,"press");
            app.handleEvent({506,300,70}); check(p.mbutton && p.my==70,"drag");
            host::useFixedTime(50); app.handleEvent({502,300,70});
            check(!p.mbutton && p.morphc==1 && p.startmorph==50,"release");
            p.hide(); p.run(g); check(p.a->t==-1,"hide");
            p.show(); p.run(g); check(p.a->t==50,"show");
            p.stop(); host::useFixedTime(100); p.morph(); p.run(g); check(p.a->t==-1,"stop");
            p.start(); p.run(g); check(p.a->t==100,"restart");
            app.paint(g);
            // Retained drawing entry points must consume/reset the original path.
            Ctm c; c.moveto(10,10); c.lineto(30,10); c.lineto(20,30);
            c.strokeandfill(g,host::Color::red,host::Color::white);
            check(c.npts==0 && frame.data()[10*400+10]==host::Color::red.argb(),"strokeandfill");
            for(int n=8;n<14;++n) p.addval(1,2,3,4,5,6,7,8,host::Color::pink);
            bool rejected=false;
            try { p.addval(1,2,3,4,5,6,7,8,host::Color::pink); } catch (const std::out_of_range&) { rejected=true; }
            check(rejected && p.nmorphs==14,"addval bounds");
            std::cout << "lifecycle, events, path drawing and addval bounds passed\n";
        } else if (argc == 3 && std::string(argv[1]) == "numeric") {
            efloat f(2000); eint i(2000);
            std::ifstream input(argv[2]); check(bool(input),"numeric input");
            std::int64_t time; int releases,it; float ft;
            while(input>>time>>releases>>ft>>it) {
                host::useFixedTime(time);
                if (releases==-1) { f.rewind(); i.rewind(); }
                else if (releases==-2) { f.set(ft,ft+7.25f,1733); i.set(it,java::add(it,79),1733); }
                else if (releases==-3) { f=efloat(ft,ft-32.5f,751); i=eint(it,java::sub(it,37),751); }
                else for(int n=0;n<releases;++n) { f.next(ft); i.next(it); }
                float fv=f.val(); int iv=i.val();
                hex(fv); hex(f.a); hex(f.b); hex(f.cx);
                std::cout << f.t << ' ' << int(f.donep) << ' ' << iv << ' ' << i.a << ' ' << i.b << ' ' << i.cx << ' ' << i.t << ' ' << int(i.donep) << '\n';
            }
        } else throw std::runtime_error("Expected ctm, lifecycle, or numeric FILE");
    } catch(const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
}
