; Separate the held-key lifecycle from Windows IO so release paths are testable.
class VoiceChord {
    __New(keyboard) {
        this.keyboard := keyboard
        this.Held := false
        this.Context := 0
        this.Started := 0
    }

    Start(context, now) {
        k := this.keyboard
        if (this.Held || k.Physical("LAlt") || k.Physical("RAlt"))
            return
        this.Context := context
        this.Started := now
        this.Held := true
        k.Send("{Blind}{RAlt down}")
    }

    Release() {
        if (!this.Held)
            return
        this.Held := false
        k := this.keyboard
        if (!k.Physical("RAlt"))
            k.Send("{Blind}{RAlt up}")
    }
}

class WindowsKeyboard {
    Physical(key) {
        return GetKeyState(key, "P")
    }

    Send(keys) {
        ; Allow a speech hotkey implemented by another AHK script to see events.
        previousLevel := A_SendLevel
        SendLevel, 1
        SendEvent, %keys%
        SendLevel, %previousLevel%
    }
}
