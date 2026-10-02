// Counterpart of source/cfr/IdlePanel.java; SDL replaces Panel and Thread.
#pragma once
#include "host.hpp"
class IdlePanel {
public:
    bool engine = false; // Thread presence -> host loop enabled.
    bool visible = true; // Host state replacing Thread.suspend/resume.
    std::int64_t sleep = 5;
    int mx = 0, my = 0;
    bool mbutton = false;
    virtual ~IdlePanel() {}
    void start();
    void stop();
    void run(host::Graphics& g); // One iteration; SDL owns the outer loop and sleep.
    virtual void redraw(host::Graphics& g);
    void hide();
    void show();
    bool handleEvent(host::Event e);
    virtual bool mouseUp(host::Event, int, int) { return false; } // AWT superclass hook.
    host::Rectangle bounds() const { return {400, 400}; }
};
