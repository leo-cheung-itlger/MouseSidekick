#Requires AutoHotkey v1.1.33+
#NoEnv
#SingleInstance Off
#NoTrayIcon
SetBatchLines, -1
#Include %A_ScriptDir%\..\lib\Gestures.ahk
#Include %A_ScriptDir%\..\lib\VoiceChord.ahk

global Checks := 0
try {
    ; A short press waits, then emits one single and never repeats.
    g := new Gestures(300, 550)
    Expect(g.Down("XButton2", 0, 7), "")
    Expect(g.Up("XButton2", 40), "")
    Expect(g.Poll(339), "")
    Expect(g.Poll(340), "XButton2:single:7")
    Expect(g.Poll(900), "")

    ; A double emits no single click before or after its double operation.
    g := new Gestures(300, 550)
    g.Down("XButton2", 0, 7), g.Up("XButton2", 40)
    Expect(g.Down("XButton2", 150, 7), "")
    Expect(g.Up("XButton2", 200), "XButton2:double:7")
    Expect(g.Poll(1000), "")

    ; At the exact double deadline, two separate single clicks result.
    g := new Gestures(300, 550)
    g.Down("XButton1", 0), g.Up("XButton1", 40)
    Expect(g.Down("XButton1", 340), "XButton1:single:0")
    Expect(g.Up("XButton1", 400), "")
    Expect(g.Poll(700), "XButton1:single:0")

    ; Speech starts while held, only once, and ends on release.
    g := new Gestures(300, 550)
    g.Down("XButton2", 100, 9)
    Expect(g.Poll(649), "")
    Expect(g.Poll(650), "XButton2:hold-down:9")
    Expect(g.Poll(900), "")
    Expect(g.Up("XButton2", 950), "XButton2:hold-up:9")
    Expect(g.Poll(2000), "")

    ; Even when polling was delayed, a long release is not a click.
    g := new Gestures(300, 550)
    g.Down("XButton1", 0, 8)
    Expect(g.Up("XButton1", 550), "XButton1:hold-down:8|XButton1:hold-up:8")
    Expect(g.Poll(1000), "")

    ; A click followed immediately by a hold chooses hold, not single/double.
    g := new Gestures(300, 550)
    g.Down("XButton2", 0), g.Up("XButton2", 50)
    g.Down("XButton2", 200)
    Expect(g.Poll(750), "XButton2:hold-down:0")
    Expect(g.Up("XButton2", 800), "XButton2:hold-up:0")
    Expect(g.Poll(1500), "")

    ; The buttons maintain separate click sequences.
    g := new Gestures(300, 550)
    g.Down("XButton1", 0), g.Up("XButton1", 40)
    g.Down("XButton2", 50), g.Up("XButton2", 80)
    Expect(g.Poll(340), "XButton1:single:0")
    Expect(g.Poll(380), "XButton2:single:0")

    ; Reset cancels a pending single click, and releases an active hold once.
    g := new Gestures(300, 550)
    g.Down("XButton1", 0), g.Up("XButton1", 40)
    Expect(g.Reset(), "")
    Expect(g.Poll(1000), "")
    g.Down("XButton2", 1000), g.Poll(1550)
    Expect(g.Reset(), "XButton2:hold-up:0")
    Expect(g.Reset(), "")
    Expect(g.Up("XButton2", 1700), "")

    ; Repeated down messages and orphaned up messages do not add clicks.
    g := new Gestures(300, 550)
    Expect(g.Up("XButton1", 0), "")
    g.Down("XButton1", 10)
    Expect(g.Down("XButton1", 200), "")
    Expect(g.Poll(560), "XButton1:hold-down:0")
    g.Up("XButton1", 600)
    Expect(g.Up("XButton1", 620), "")
    Expect(g.Poll(1000), "")

    ; A focus change prevents unrelated presses becoming a double click.
    g := new Gestures(300, 550)
    g.Down("XButton2", 0, 1), g.Up("XButton2", 40)
    Expect(g.Down("XButton2", 150, 2), "XButton2:single:1")
    Expect(g.Up("XButton2", 200), "")
    Expect(g.Poll(500), "XButton2:single:2")

    ; A triple click is one double plus one delayed single.
    g := new Gestures(300, 550)
    g.Down("XButton1", 0), g.Up("XButton1", 20)
    g.Down("XButton1", 80)
    Expect(g.Up("XButton1", 100), "XButton1:double:0")
    g.Down("XButton1", 150), g.Up("XButton1", 180)
    Expect(g.Poll(480), "XButton1:single:0")

    ; Uptime beyond 32 bits must not wrap the supplied timestamps.
    g := new Gestures(300, 550)
    base := 4294967290
    g.Down("XButton2", base), g.Up("XButton2", base + 20)
    Expect(g.Poll(base + 320), "XButton2:single:0")
    g := new Gestures(300, 550)
    Equal(g.NeedsPolling(), false)
    g.Down("XButton1", 0)
    Equal(g.NeedsPolling(), true)
    g.Up("XButton1", 10)
    Equal(g.NeedsPolling(), true)
    g.Poll(310)
    Equal(g.NeedsPolling(), false)
    g.Down("XButton2", 400)
    g.Poll(950)
    Equal(g.NeedsPolling(), true)
    g.Reset()
    Equal(g.NeedsPolling(), false)

    ; Hold right Alt until release.
    keyboard := new FakeKeyboard()
    voice := new VoiceChord(keyboard)
    voice.Start(7, 1000)
    Equal(voice.Held, true)
    Equal(voice.Context, 7)
    Equal(voice.Started, 1000)
    Equal(keyboard.log, "{Blind}{RAlt down}|")
    voice.Start(8, 1100)
    Equal(voice.Context, 7)
    Equal(keyboard.log, "{Blind}{RAlt down}|")
    voice.Release()
    Equal(voice.Held, false)
    Equal(keyboard.log, "{Blind}{RAlt down}|{Blind}{RAlt up}|")
    before := keyboard.log
    voice.Release()
    Equal(keyboard.log, before)

    ; CapsLock is untouched.
    keyboard := new FakeKeyboard()
    keyboard.toggle := true
    voice := new VoiceChord(keyboard)
    voice.Start(7, 0), voice.Release()
    Equal(keyboard.log, "{Blind}{RAlt down}|{Blind}{RAlt up}|")

    ; Physical Alt belongs to the user and is never synthetically released.
    keyboard := new FakeKeyboard()
    keyboard.physicalKeys.LAlt := true
    voice := new VoiceChord(keyboard)
    voice.Start(7, 0), voice.Release()
    Equal(keyboard.log, "")

    ; If the user presses right Alt while speaking, leave that physical key alone.
    keyboard := new FakeKeyboard()
    voice := new VoiceChord(keyboard)
    voice.Start(7, 0)
    keyboard.physicalKeys.RAlt := true
    voice.Release()
    Equal(keyboard.log, "{Blind}{RAlt down}|")

    ; Do not borrow right Alt that the user is already physically holding.
    keyboard := new FakeKeyboard()
    keyboard.physicalKeys.RAlt := true
    voice := new VoiceChord(keyboard)
    voice.Start(7, 0), voice.Release()
    Equal(voice.Held, false)
    Equal(keyboard.log, "")

    ; Physical left Alt must not prevent synthetic right Alt release.
    keyboard := new FakeKeyboard()
    voice := new VoiceChord(keyboard)
    voice.Start(7, 0)
    keyboard.physicalKeys.LAlt := true
    voice.Release()
    Equal(keyboard.log, "{Blind}{RAlt down}|{Blind}{RAlt up}|")

    FileAppend, % "PASS: " . Checks . " gesture and speech-lifecycle assertions.`n", *
    ExitApp, 0
} catch e {
    FileAppend, % "FAIL: " . e.Message . " (line " . e.Line . ")`n", **
    ExitApp, 1
}

Expect(events, expected) {
    global Checks
    actual := ""
    for _, event in events
        actual .= (actual = "" ? "" : "|") . event.button . ":" . event.kind . ":" . event.context
    Checks += 1
    if (actual != expected)
        throw Exception("assertion " . Checks . ": expected [" . expected . "], got [" . actual . "]")
}

Equal(actual, expected) {
    global Checks
    Checks += 1
    if (actual != expected)
        throw Exception("assertion " . Checks . ": expected [" . expected . "], got [" . actual . "]")
}

class FakeKeyboard {
    __New() {
        this.physicalKeys := {}
        this.toggle := false
        this.log := ""
    }
    Physical(key) {
        return this.physicalKeys[key] ? true : false
    }
    CapsToggle() {
        return this.toggle
    }
    Send(keys) {
        this.log .= keys . "|"
    }
    RestoreCaps(state) {
        this.log .= "caps:" . (state ? 1 : 0) . "|"
    }
}
