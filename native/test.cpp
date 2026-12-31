#include "gestures.h"
#include "output.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>

int main() {
    Engine g;
    Action got = Action::none;
    Context focus = 1;
    auto emit = [&](Action a, Context c) {
        if (a == Action::rearUp || a == Action::frontUp || c == focus) {
            assert(got == Action::none);
            got = a;
        }
    };
    auto expect = [&](Action a) { assert(got == a); got = Action::none; };
    for (bool rear : {false, true}) {
        auto press = [&](Tick now) { g.edge(rear, true, now, focus, emit); };
        auto lift = [&](Tick now) { g.edge(rear, false, now, focus, emit); };
        press(0); lift(10); g.poll(309,emit);
        expect(Action::none); assert(g.busy());
        press(310);
        expect(rear ? Action::rearSingle : Action::frontSingle);
        lift(350); press(649); lift(680);
        expect(rear ? Action::rearDouble : Action::frontDouble);
        assert(!g.busy());
        press(700); lift(710); press(720); press(750);
        g.poll(1269,emit); expect(Action::none);
        g.poll(1270,emit); expect(rear ? Action::rearHold : Action::frontHold);
        g.poll(1350,emit); expect(Action::none);
        focus = 2; lift(1400); lift(1401);
        expect(rear ? Action::rearUp : Action::frontUp);
        assert(!g.busy());
        press(1500); lift(1550); focus = 1; g.poll(1900,emit); expect(Action::none);
        press(2000); g = {}; g.poll(3000,emit); expect(Action::none);
    }
    g.edge(true,true,0,1,emit);
    g.edge(false,true,50,1,emit);
    g.edge(false,false,80,1,emit);
    g.poll(380,emit); expect(Action::frontSingle);
    g.poll(550,emit); expect(Action::rearHold);
    g.edge(false,true,600,1,emit);
    g.edge(false,false,610,1,emit);
    g.edge(true,false,650,1,emit); expect(Action::rearUp);
    g.poll(999,emit); expect(Action::frontSingle);
    assert(!g.busy());
    g.edge(false,true,1000,1,emit,150,820);
    g.edge(false,false,1050,1,emit,150,820);
    g.poll(1199,emit); expect(Action::none);
    g.poll(1200,emit); expect(Action::frontSingle);
    g.edge(true,true,1300,1,emit,150,820);
    g.poll(2119,emit); expect(Action::none);
    g.poll(2120,emit); expect(Action::rearHold);
    g.edge(true,false,2121,1,emit,150,820); expect(Action::rearUp);
    Sequence voice(Profile{}.rows[5]);
    assert(voice.total==1 && voice.keys[0]==VK_RMENU && voice.events[0].ki.dwFlags==KEYEVENTF_EXTENDEDKEY);
    assert(input(VK_RMENU,true).ki.dwFlags==(KEYEVENTF_EXTENDEDKEY|KEYEVENTF_KEYUP));
    Sequence wheel({wheelDown,ctrl,false});
    assert(wheel.total==3 && wheel.outstanding(2)==1 && wheel.outstanding(3)==0);
    assert(wheel.events[1].mi.dwFlags==MOUSEEVENTF_WHEEL);
    assert(!valid(0,{VK_RMENU,0,true}) && !valid(2,{VK_LCONTROL,ctrl,true}));
    assert(!valid(5,{wheelUp,0,true}) && !valid(0,{999,0,false}));
    for (unsigned k=0;k<=wheelDown;k++) for (unsigned m=0;m<16;m++) for (bool hold : {false,true}) {
        Binding b{k,m,hold};
        if (!valid(2,b)) continue;
        Sequence seq(b);
        assert(seq.total<=10 && seq.downs<=5);
        for (unsigned j=0;j<=seq.total;j++) assert(seq.outstanding(j)<=5);
        assert(seq.outstanding(seq.total)==(hold ? seq.downs : 0));
    }
    KeyChord mixed;
    for (unsigned k:{unsigned(VK_LSHIFT),unsigned('A'),unsigned('B'),unsigned('C'),unsigned(VK_MBUTTON)})
        assert(mixed.add(k));
    assert(!mixed.add('D') && !mixed.add('B'));
    Sequence combo(mixed.binding(false));
    assert(combo.total==10 && combo.events[0].ki.wVk==VK_LSHIFT && combo.events[3].ki.wVk=='C');
    assert(combo.events[4].mi.dwFlags==MOUSEEVENTF_MIDDLEDOWN && combo.events[5].mi.dwFlags==MOUSEEVENTF_MIDDLEUP);
    assert(combo.events[6].ki.wVk=='C' && combo.events[9].ki.wVk==VK_LSHIFT);
    assert(!valid(2,{'C',0,true,{'C'}}) && !valid(2,{'C',0,false,{0,'B'}}));
    assert(!valid(2,{'C',0,true,{wheelUp}}));
    puts("PASS: native timing, focus, cancellation, concurrent buttons and speech");
}
