#pragma once
void uiBegin();
void uiLoop();
// Input, also used by the serial test commands
void uiTurn(int steps);
void uiButton(bool pressed);
void uiTouch(bool down, int x, int y);
