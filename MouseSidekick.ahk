#Requires AutoHotkey v1.1.33+
#NoEnv
#SingleInstance Force
#Persistent
#InstallMouseHook
#InstallKeybdHook
SetBatchLines, -1
SetWorkingDir, %A_ScriptDir%
SetKeyDelay, 10, 10
SetStoreCapsLockMode, Off
#Include %A_ScriptDir%\lib\Gestures.ahk
#Include %A_ScriptDir%\lib\VoiceChord.ahk

global ConfigPath := A_ScriptDir . "\config.ini"
global FrontButton, SwapActions, DoubleMs, LongMs, Keys
global Engine, Diagnostic := false, Paused := false
global Voice := new VoiceChord(new WindowsKeyboard())
global OutputLog := "", LogText, StatusText, MappingText
global GuiReady := false

try {
    ReadConfiguration()
} catch e {
    FileAppend, % "Configuration error: " . e.Message . "`n", **
    MsgBox, 16, MouseSidekick, % "配置有误：" . e.Message
    ExitApp, 1
}
Engine := new Gestures(DoubleMs, LongMs)
if (A_Args.Length() && A_Args[1] = "--check") {
    FileAppend, % "OK: AutoHotkey " . A_AhkVersion . "; configuration loaded; front=" . FrontButton . "; send/paste/speech=" . PrimaryButton() . "; swapped=" . SwapActions . ".`n", *
    ExitApp, 0
}
Diagnostic := A_Args.Length() && A_Args[1] = "--diagnose"
if (DllCall("FindWindowW", "WStr", "MouseSidekickNative", "Ptr", 0, "Ptr")) {
    MsgBox, 48, MouseSidekick, 请先退出托盘中的 C++ 版，再启动旧版或检测模式。
    ExitApp, 2
}
OnExit("Cleanup")
OnMessage(0x218, "PowerChanged")
Menu, Tray, NoStandard
Menu, Tray, Tip, MouseSidekick
Menu, Tray, Add, 打开控制面板, OpenPanel
Menu, Tray, Add, 切换检测与改键, ToggleMode
Menu, Tray, Add, 暂停或恢复, TogglePaused
Menu, Tray, Add
Menu, Tray, Add, 退出, ExitProgram
Menu, Tray, Default, 打开控制面板

UpdateStatus()
if (Diagnostic || A_Args[1] != "--tray")
    Gosub, OpenPanel
return

OpenPanel:
if (GuiReady) {
    Gui, Show
    return
}
Gui, Font, s10, Microsoft YaHei UI
Gui, Add, Text, w570 vStatusText
Gui, Add, Text, w570 r3 vMappingText
Gui, Add, Text, w570, 检测模式只显示输入与操作。按住语音侧键说话，松开结束。
Gui, Add, Edit, w570 h235 ReadOnly -Wrap vLogText
Gui, Add, Button, w135 gToggleMode, 检测 / 改键
Gui, Add, Button, x+8 w135 gSwapButtons, 交换前后功能
Gui, Add, Button, x+8 w135 gTogglePaused, 暂停 / 恢复
Gui, Add, Button, x+8 w135 gExitProgram, 退出
Gui, Add, Text, xm w570, 关闭窗口后仍在托盘运行；右键托盘图标可退出。
GuiReady := true
UpdateStatus()
Gui, Show,, MouseSidekick
AppendLog("启动：" . (Diagnostic ? "检测模式" : "改键模式"))
return

#If !Paused
*XButton1::HandleDown("XButton1")
*XButton1 up::HandleUp("XButton1")
*XButton2::HandleDown("XButton2")
*XButton2 up::HandleUp("XButton2")
#If

PollGestures:
Critical
if (!Paused) {
    ; A lost button-up event must not leave the speech chord pressed.
    if (Voice.Held && !GetKeyState(PrimaryButton(), "P")) {
        ReleaseVoice()
        Engine.Reset()
        AppendLog("语音已释放：侧键已松开。")
    }
    Dispatch(Engine.Poll(ClockMs()))
    if (!Engine.NeedsPolling())
        SetTimer, PollGestures, Off
}
return


ToggleMode:
Critical
ResetInput()
Diagnostic := !Diagnostic
AppendLog(Diagnostic ? "已切换至检测模式（不发送快捷键）。" : "已启用改键。")
UpdateStatus()
return

TogglePaused:
Critical
ResetInput()
Paused := !Paused
AppendLog(Paused ? "已暂停，侧键恢复原始功能。" : "已恢复。")
UpdateStatus()
return

SwapButtons:
Critical
ResetInput()
SwapActions := !SwapActions
IniWrite, %SwapActions%, %ConfigPath%, Buttons, SwapActions
if (ErrorLevel)
    AppendLog("前后功能已临时交换；配置保存失败。")
else
    AppendLog("前后功能已交换并保存。")
UpdateStatus()
return

GuiClose:
GuiEscape:
Gui, Hide
return

ExitProgram:
ExitApp
return

ReadConfiguration() {
    global ConfigPath, FrontButton, SwapActions, DoubleMs, LongMs, Keys
    IniRead, DoubleMs, %ConfigPath%, Timing, DoubleClickMs, 300
    IniRead, LongMs, %ConfigPath%, Timing, LongPressMs, 550
    IniRead, FrontButton, %ConfigPath%, Buttons, FrontButton, XButton2
    IniRead, SwapActions, %ConfigPath%, Buttons, SwapActions, 0
    if (!RegExMatch(DoubleMs, "^\d+$") || DoubleMs < 100 || DoubleMs > 1000)
        throw Exception("DoubleClickMs 需要在 100–1000 之间。")
    if (!RegExMatch(LongMs, "^\d+$") || LongMs < 250 || LongMs > 3000)
        throw Exception("LongPressMs 需要在 250–3000 之间。")
    if (FrontButton != "XButton1" && FrontButton != "XButton2")
        throw Exception("FrontButton 需要是 XButton1 或 XButton2。")
    if (!RegExMatch(SwapActions, "^[01]$"))
        throw Exception("SwapActions 需要是 0 或 1。")
    Keys := {}
    for name, default in {Send: "{Enter}", Paste: "^v", Copy: "^c", Alternate: "!v", Delete: "{Backspace}"} {
        IniRead, value, %ConfigPath%, Keys, %name%, %default%
        if (value = "")
            throw Exception("Keys." . name . " 不能为空。")
        Keys[name] := value
    }
}

ClockMs() {
    return DllCall("GetTickCount64", "Int64")
}

PrimaryButton() {
    global FrontButton, SwapActions
    return SwapActions ? (FrontButton = "XButton2" ? "XButton1" : "XButton2") : FrontButton
}

HandleDown(button) {
    global Engine
    Critical
    SetTimer, PollGestures, 10
    AppendLog(button . " 按下")
    Dispatch(Engine.Down(button, ClockMs(), WinExist("A")))
}

HandleUp(button) {
    global Engine
    Critical
    AppendLog(button . " 松开")
    Dispatch(Engine.Up(button, ClockMs()))
}

Dispatch(events) {
    global Diagnostic, Keys, Voice
    for _, event in events {
        primary := event.button = PrimaryButton()
        kind := event.kind
        if (kind = "hold-up") {
            if (primary) {
                if (!Diagnostic)
                    ReleaseVoice()
                AppendLog("语音：松开")
            }
            continue
        }
        if (kind = "single")
            action := primary ? "Paste" : "Copy"
        else if (kind = "double")
            action := primary ? "Send" : "Alternate"
        else
            action := primary ? "Voice" : "Delete"
        names := {Send: "发送 Enter", Alternate: "Alt+V", Paste: "粘贴", Copy: "复制", Voice: "按住右 Alt", Delete: "删除 Backspace"}
        AppendLog(event.button . " " . kind . " → " . names[action])
        if (Diagnostic)
            continue
        ; A delayed click belongs to the window where the press began.
        if (event.context != WinExist("A")) {
            AppendLog("已跳过：操作期间活动窗口改变。")
            continue
        }
        if (action = "Voice") {
            Voice.Start(event.context, ClockMs())
        } else if (Voice.Held) {
            AppendLog("已跳过：语音按键正在按住。")
        } else {
            SendEvent, % Keys[action]
        }
    }
}

ReleaseVoice() {
    global Voice
    Voice.Release()
}

ResetInput() {
    global Engine
    SetTimer, PollGestures, Off
    ReleaseVoice()
    Engine.Reset()
}

Cleanup(reason, code) {
    ReleaseVoice()
}

PowerChanged(wParam, lParam, msg, hwnd) {
    if (wParam = 4)
        ResetInput()
}

UpdateStatus() {
    global Diagnostic, Paused, FrontButton, SwapActions, DoubleMs, LongMs
    status := Paused ? "已暂停" : (Diagnostic ? "检测模式：不发送快捷键" : "改键模式：已启用")
    status .= "    靠前 = " . FrontButton
    GuiControl,, StatusText, %status%
    primaryActions := "单击粘贴 / 双击发送 / 长按右 Alt 语音"
    otherActions := "单击复制 / 双击 Alt+V / 长按 Backspace"
    mapping := "靠前：" . (SwapActions ? otherActions : primaryActions)
        . "`n靠后：" . (SwapActions ? primaryActions : otherActions)
        . "`n单击等待 " . DoubleMs . " ms；长按 " . LongMs . " ms 后触发。"
    GuiControl,, MappingText, %mapping%
    Menu, Tray, Tip, % "MouseSidekick — " . status
}

AppendLog(message) {
    global GuiReady, OutputLog
    if (!GuiReady)
        return
    FormatTime, stamp,, HH:mm:ss
    OutputLog := stamp . "  " . message . "`r`n" . OutputLog
    if (StrLen(OutputLog) > 10000)
        OutputLog := SubStr(OutputLog, 1, 8000)
    GuiControl,, LogText, %OutputLog%
}
