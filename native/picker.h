#pragma once
#include "bindings.h"
void describe(const KeyChord& c, wchar_t (&buf)[160]);
bool choose(HWND parent, int row, Binding& b, bool record);
bool testPicker(HINSTANCE instance);
