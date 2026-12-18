#pragma once

// Scripted input for GUI tests.
// run/test-linux.sh links every test with -Wl,--wrap=<function> for the raylib
// input functions below. The GUI code runs unchanged in a real raylib window,
// but each frame reads the input that the test script decided.

typedef struct {
    Vector2 mouse;
    bool    mouse_down;         // Left button held
    bool    mouse_pressed;      // Left button went down this frame
    bool    mouse_held;         // Left button held across frames, until TEST_Release
    bool    right_pressed;      // Right button went down this frame
    int     chars[32];          // Characters typed this frame
    int     char_count;
    int     char_next;
    int     keys[8];            // Keys pressed this frame
    int     key_count;
    int     keys_repeat[8];     // Keys that repeat this frame (held down)
    int     key_repeat_count;
    int     keys_held[8];       // Keys held across frames, until TEST_ReleaseKeys
    int     key_held_count;
    char    clipboard[64];      // Replaces the system clipboard
    bool    clipboard_empty;    // GetClipboardText returns NULL
    float   wheel;              // Mouse wheel move this frame
    bool    gamepad;            // A gamepad is connected, until changed
    float   stick_y;            // Its left stick, -1 (up) to 1 (down), until changed
} TEST_Input;

static TEST_Input TEST_IN = { 0 };

Vector2 __wrap_GetMousePosition(void)   { return TEST_IN.mouse; }
float   __wrap_GetMouseWheelMove(void)  { return TEST_IN.wheel; }
bool    __wrap_IsGamepadAvailable(int gamepad)                  { return gamepad == 0 && TEST_IN.gamepad; }
float   __wrap_GetGamepadAxisMovement(int gamepad, int axis)    { return gamepad == 0 && axis == GAMEPAD_AXIS_LEFT_Y ? TEST_IN.stick_y : 0.0f; }
// Tests draw frames as fast as they can (no wait for 60 FPS) on a clock of
// their own: each TEST_EndFrame is 1/60 s, so timing (double clicks, the
// caret's blink) is the same on any machine
#define TEST_FRAME_TIME (1.0 / 60.0)
static double TEST_CLOCK = 1.0;
void    __wrap_SetTargetFPS(int fps)    { (void)fps; }
double  __wrap_GetTime(void)            { return TEST_CLOCK; }

// The unity build of every test (run/tests-unity.sh) opens one window for
// all of them: InitWindow only sets the title and size once one is open, and
// CloseWindow waits for TEST_CloseWindow, at the end
void __real_InitWindow(int width, int height, const char *title);
void __real_CloseWindow(void);
static bool TEST_ONE_WINDOW = false;
void __wrap_InitWindow(int width, int height, const char *title)
{
    if (TEST_ONE_WINDOW && IsWindowReady()) {
        SetWindowTitle(title);
        SetWindowSize(width, height);
        return;
    }
    __real_InitWindow(width, height, title);
}
void __wrap_CloseWindow(void)           { if (!TEST_ONE_WINDOW) __real_CloseWindow(); }
void TEST_CloseWindow(void)             { __real_CloseWindow(); }
float   __wrap_GetFrameTime(void)       { return (float)TEST_FRAME_TIME; }

bool __wrap_IsMouseButtonDown(int button)
{
    return button == MOUSE_BUTTON_LEFT && (TEST_IN.mouse_down || TEST_IN.mouse_held);
}

bool __wrap_IsMouseButtonPressed(int button)
{
    return (button == MOUSE_BUTTON_LEFT && TEST_IN.mouse_pressed) ||
           (button == MOUSE_BUTTON_RIGHT && TEST_IN.right_pressed);
}

int __wrap_GetCharPressed(void)
{
    if (TEST_IN.char_next >= TEST_IN.char_count) return 0;
    return TEST_IN.chars[TEST_IN.char_next++];
}

bool __wrap_IsKeyPressed(int key)
{
    for (int i = 0; i < TEST_IN.key_count; i++) {
        if (TEST_IN.keys[i] == key) return true;
    }
    return false;
}

// Keys held repeat: the keys repeated this frame (TEST_KeyRepeat)
bool __wrap_IsKeyPressedRepeat(int key)
{
    for (int i = 0; i < TEST_IN.key_repeat_count; i++) {
        if (TEST_IN.keys_repeat[i] == key) return true;
    }
    return false;
}

bool __wrap_IsKeyDown(int key)
{
    for (int i = 0; i < TEST_IN.key_held_count; i++) {
        if (TEST_IN.keys_held[i] == key) return true;
    }
    return false;
}

const char *__wrap_GetClipboardText(void)
{
    return TEST_IN.clipboard_empty ? NULL : TEST_IN.clipboard;
}

void __wrap_SetClipboardText(const char *text)
{
    snprintf(TEST_IN.clipboard, sizeof(TEST_IN.clipboard), "%s", text);
    TEST_IN.clipboard_empty = false;
}

// Clears the one-frame events. Call after every frame.
void TEST_EndFrame(void)
{
    TEST_IN.mouse_pressed   = false;
    TEST_IN.right_pressed   = false;
    TEST_IN.mouse_down      = false;
    TEST_IN.char_count      = 0;
    TEST_IN.char_next       = 0;
    TEST_IN.key_count       = 0;
    TEST_IN.key_repeat_count = 0;
    TEST_IN.wheel           = 0.0f;
    TEST_CLOCK             += TEST_FRAME_TIME;
}

void TEST_Click(Vector2 position)
{
    TEST_IN.mouse           = position;
    TEST_IN.mouse_pressed   = true;
    TEST_IN.mouse_down      = true;
}

void TEST_RightClick(Vector2 position)
{
    TEST_IN.mouse           = position;
    TEST_IN.right_pressed   = true;
}

// Moves the mouse wheel this frame (positive is up, as raylib).
void TEST_Wheel(Vector2 position, float move)
{
    TEST_IN.mouse   = position;
    TEST_IN.wheel   = move;
}

void TEST_Type(const char *text)
{
    for (int i = 0; text[i] != '\0' && TEST_IN.char_count < 32; i++) {
        TEST_IN.chars[TEST_IN.char_count++] = (unsigned char)text[i];
    }
}

// Types one codepoint, as raylib's GetCharPressed reports it (not UTF-8 bytes).
void TEST_TypeCodepoint(int codepoint)
{
    if (TEST_IN.char_count < 32) TEST_IN.chars[TEST_IN.char_count++] = codepoint;
}

void TEST_Key(int key)
{
    if (TEST_IN.key_count < 8) TEST_IN.keys[TEST_IN.key_count++] = key;
}

// Repeats `key` this frame, as raylib does for a key held down
void TEST_KeyRepeat(int key)
{
    if (TEST_IN.key_repeat_count < 8) TEST_IN.keys_repeat[TEST_IN.key_repeat_count++] = key;
}

// Holds `key` (for example Shift) until TEST_ReleaseKeys.
void TEST_HoldKey(int key)
{
    if (TEST_IN.key_held_count < 8) TEST_IN.keys_held[TEST_IN.key_held_count++] = key;
}

void TEST_ReleaseKeys(void)
{
    TEST_IN.key_held_count = 0;
}

// Puts `text` on the clipboard; NULL makes GetClipboardText fail.
void TEST_SetClipboard(const char *text)
{
    if (text != NULL) __wrap_SetClipboardText(text);
    TEST_IN.clipboard_empty = text == NULL;
}

// Moves the mouse with the left button held, until TEST_Release.
void TEST_Drag(Vector2 position)
{
    TEST_IN.mouse       = position;
    TEST_IN.mouse_held  = true;
}

void TEST_Release(void)
{
    TEST_IN.mouse_held  = false;
}

// Reports a failed check without stopping the test.
static int TEST_FAILURES = 0;

void TEST_ExpectString(const char *name, const char *actual, const char *expected)
{
    bool ok = strcmp(actual, expected) == 0;
    if (!ok) TEST_FAILURES++;
    printf("%s %s: \"%s\" (expected \"%s\")\n", ok ? "PASS" : "FAIL", name, actual, expected);
}

void TEST_Expect(const char *name, bool ok)
{
    if (!ok) TEST_FAILURES++;
    printf("%s %s\n", ok ? "PASS" : "FAIL", name);
}
