#pragma once
#include <cstdint>

enum class Action { frontSingle, frontDouble, frontHold, rearSingle, rearDouble, rearHold, frontUp, rearUp, none };
using Tick = std::uint64_t;
using Context = std::uintptr_t;

struct Button {
    enum class Phase { idle, first, waiting, second, held };
    Phase phase{};
    Tick deadline{};
    Context context{};
    bool busy() const { return phase != Phase::idle; }

    template<class Emit>
    void poll(Tick now, bool rear, Emit emit) {
        if (now < deadline) return;
        if (phase == Phase::waiting) {
            phase = Phase::idle;
            emit(rear ? Action::rearSingle : Action::frontSingle, context);
        } else if (phase == Phase::first || phase == Phase::second) {
            phase = Phase::held;
            emit(rear ? Action::rearHold : Action::frontHold, context);
        }
    }

    template<class Emit>
    void edge(bool rear, bool down, Tick now, Context target, Emit emit, unsigned doubleMs=300, unsigned holdMs=550) {
        if (down) {
            if (phase != Phase::idle && phase != Phase::waiting) return;
            phase = phase == Phase::waiting && context == target ? Phase::second : Phase::first;
            context = target;
            deadline = now + holdMs;
        } else if (phase == Phase::first) {
            phase = Phase::waiting;
            deadline = now + doubleMs;
        } else if (phase == Phase::second) {
            phase = Phase::idle;
            emit(rear ? Action::rearDouble : Action::frontDouble, context);
        } else if (phase == Phase::held) {
            phase = Phase::idle;
            emit(rear ? Action::rearUp : Action::frontUp, context);
        }
    }
};

struct Engine {
    Button front{}, rear{};
    bool busy() const { return front.busy() || rear.busy(); }

    template<class Emit>
    void poll(Tick now, Emit emit) {
        rear.poll(now, true, emit);
        front.poll(now, false, emit);
    }
    template<class Emit>
    void edge(bool back, bool down, Tick now, Context target, Emit emit, unsigned doubleMs=300, unsigned holdMs=550) {
        poll(now, emit);
        (back ? rear : front).edge(back, down, now, target, emit, doubleMs, holdMs);
    }
};
