// Translation/adaptation of source/cfr/cal2.java (Applet/MediaTracker replacement).
#include "cal2.hpp"
void cal2::init() {
    // The host creates the original 400x400 logical surface. Synchronous STB
    // loading replaces getImage(getCodeBase(), ...), MediaTracker and waitForID.
    // assets.cpp preserves all original filenames and reports failed resources.
    const flora::media::Assets& assets = flora::media::images();
    this->shisim = &assets.shiseido; // ims/shiseido.gif
    this->maedaim = &assets.maeda2; // ims/maeda2.gif
    int i = 0;
    while (i < 10) {
        this->imsr[i] = &assets.r_digits[i]; // ims/r<i>.gif
        this->imsb[i] = &assets.b_digits[i]; // ims/b<i>.gif
        ++i;
    }
    this->panel.reset(new cal2panel(this->shisim, this->maedaim, this->imsr, this->imsb));
}
bool cal2::handleEvent(host::Event event) {
    // SDL delivers to the sole child in place of AWT's container dispatch.
    return this->panel ? this->panel->handleEvent(event) : false;
}
void cal2::paint(host::Graphics&) {}
