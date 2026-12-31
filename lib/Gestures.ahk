; Time is supplied by the caller so the recognizer can be tested without input.
class Gestures {
    __New(doubleMs, longMs) {
        this.doubleMs := doubleMs
        this.longMs := longMs
        this.states := {}
        for _, button in ["XButton1", "XButton2"]
            this.states[button] := this.NewState()
    }

    NewState() {
        return {down: false, at: 0, pending: false, until: 0
            , second: false, held: false, context: 0}
    }

    Down(button, now, context := 0) {
        events := this.Poll(now)
        s := this.states[button]
        if (s.down)
            return events
        ; A second press within the window consumes the pending single click.
        s.second := s.pending && now < s.until && s.context = context
        if (s.pending && !s.second)
            events.Push(this.Event(button, "single", s.context))
        s.pending := false
        s.down := true
        s.at := now
        s.held := false
        s.context := context
        return events
    }

    Up(button, now) {
        events := this.Poll(now)
        s := this.states[button]
        if (!s.down)
            return events
        s.down := false
        if (s.held) {
            events.Push(this.Event(button, "hold-up", s.context))
        } else if (s.second) {
            events.Push(this.Event(button, "double", s.context))
        } else {
            s.pending := true
            s.until := now + this.doubleMs
        }
        s.second := false
        return events
    }

    Poll(now) {
        events := []
        for button, s in this.states {
            if (s.down && !s.held && now - s.at >= this.longMs) {
                s.held := true
                s.pending := false
                s.second := false
                events.Push(this.Event(button, "hold-down", s.context))
            }
            if (!s.down && s.pending && now >= s.until) {
                s.pending := false
                events.Push(this.Event(button, "single", s.context))
            }
        }
        return events
    }

    NeedsPolling() {
        for _, state in this.states
            if (state.down || state.pending)
                return true
        return false
    }

    Reset() {
        events := []
        for button, s in this.states {
            if (s.down && s.held)
                events.Push(this.Event(button, "hold-up", s.context))
            this.states[button] := this.NewState()
        }
        return events
    }

    Event(button, kind, context) {
        return {button: button, kind: kind, context: context}
    }
}
