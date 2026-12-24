#include "Controls.h"
#include "Config.h"
#include <Keypad.h>
static Keypad keypad = Keypad(makeKeymap((char (*)[KEYPAD_COLS])KEYMAP), (byte*)ROW_PINS, (byte*)COL_PINS, KEYPAD_ROWS, KEYPAD_COLS);
void initControls() { keypad.setDebounceTime(35); keypad.setHoldTime(500); }
char readKeypad() { return keypad.getKey(); }
