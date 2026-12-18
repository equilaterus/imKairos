// Clipboard shortcuts of a focused input (task 021): Ctrl+C copies the
// selection without changing the text, Ctrl+X cuts it, Ctrl+V replaces it
// with the characters the input accepts, cut at the buffer capacity. The
// clipboard is the one of tests/input.h.
#define IMPLEMENT_ALL
#include "gui.h"
#include "tests/input.h"

// "a" (0), "ñ" (1, 2 bytes), "b" (3), "€" (4, 3 bytes), "c" (7); 8 bytes
#define TEXT "a\xC3\xB1" "b\xE2\x82\xAC" "c"
static char         first[16];                  // Up to 15 bytes
static char         second[16];
static char         number[8];
static Rectangle    first_shape     = { 40, 40, 300, 30 };
static Rectangle    second_shape    = { 40, 100, 300, 30 };
static Rectangle    number_shape    = { 40, 160, 300, 30 };
static GUI_State    gui_state;
static GUI_Temp     gui_temp;

static void Frame(void)
{
    BeginTextureMode(gui_state.buffer);
    ClearBackground(BLACK);
    GUI_BeginDraw(EGUI_Cursor_Default);
        GUI_Input(GUI_MakeBox(first_shape),  first,  first,  sizeof(first),  EGUI_Input_Text);
        GUI_Input(GUI_MakeBox(second_shape), second, second, sizeof(second), EGUI_Input_Text);
        GUI_Input(GUI_MakeBox(number_shape), number, number, sizeof(number), EGUI_Input_Float);
    GUI_EndDraw();
    EndTextureMode();

    BeginDrawing();
        ClearBackground(BLACK);
        DrawTextureRec(gui_state.buffer.texture,
            FlipYRec(GetSourceRec(gui_state.buffer.texture)),
            (Vector2){ 0, 0 }, WHITE);
    EndDrawing();
    TEST_EndFrame();
}

// Focuses the input of `shape` and selects [anchor, caret).
static void Select(Rectangle shape, int anchor, int caret)
{
    TEST_Click((Vector2){ shape.x + 5, shape.y + 15 });
    Frame();
    gui_temp.focus_status.select_anchor = anchor;
    gui_temp.focus_status.blink_cursor  = caret;
}

// Presses Ctrl+`key` for one frame.
static void Ctrl(int key)
{
    TEST_HoldKey(KEY_LEFT_CONTROL);
    TEST_Key(key);
    Frame();
    TEST_ReleaseKeys();
}

static void ExpectRange(const char *name, int anchor, int caret)
{
    GUI_FocusStatus *status = &gui_temp.focus_status;
    char what[128];
    snprintf(what, sizeof(what), "%s: anchor %d caret %d (expected %d %d)",
        name, status->select_anchor, status->blink_cursor, anchor, caret);
    TEST_Expect(what, status->select_anchor == anchor && status->blink_cursor == caret);
}

int main(void)
{
    InitArtWorkingDirectory();
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(800, 450, "GUI test: input clipboard");
    SetTargetFPS(60);

    gui_state           = GUI_MakeStateDefault((Vector2){ 800, 450 });
    GUI_Setup gui_setup = GUI_LoadSetupDefault();
    gui_temp            = GUI_MakeTempDefault();
    GUI_SetContext(&gui_state, &gui_setup, &gui_temp);

    // Copy does not change the text or the selection
    strcpy(first, TEXT);
    strcpy(second, "xy");
    TEST_SetClipboard("old");
    Select(first_shape, 7, 1);  Ctrl(KEY_C);
    TEST_ExpectString("copy: clipboard", TEST_IN.clipboard, "\xC3\xB1" "b\xE2\x82\xAC");
    TEST_ExpectString("copy: text kept", first, TEXT);
    ExpectRange("copy: selection kept", 7, 1);
    Select(first_shape, 3, 3);  Ctrl(KEY_C);
    TEST_ExpectString("copy without selection", TEST_IN.clipboard, "\xC3\xB1" "b\xE2\x82\xAC");

    // Paste into the second input, at the caret and over a selection
    Select(second_shape, 1, 1); Ctrl(KEY_V);
    TEST_ExpectString("paste at the caret", second, "x\xC3\xB1" "b\xE2\x82\xAC" "y");
    ExpectRange("paste at the caret", 7, 7);
    Select(second_shape, 0, 1); Ctrl(KEY_V);
    TEST_ExpectString("paste over a selection", second, "\xC3\xB1" "b\xE2\x82\xAC\xC3\xB1" "b\xE2\x82\xAC" "y");
    ExpectRange("paste over a selection", 6, 6);

    // Cut, then paste back: a round trip
    Select(first_shape, 0, 3);  Ctrl(KEY_X);
    TEST_ExpectString("cut: clipboard", TEST_IN.clipboard, "a\xC3\xB1");
    TEST_ExpectString("cut: text", first, "b\xE2\x82\xAC" "c");
    ExpectRange("cut", 0, 0);
    Ctrl(KEY_V);
    TEST_ExpectString("paste back", first, TEXT);
    ExpectRange("paste back", 3, 3);
    Select(first_shape, 3, 3);  Ctrl(KEY_X);
    TEST_ExpectString("cut without selection", first, TEXT);

    // Paste skips what the input does not accept and stops when full
    strcpy(first, TEXT);
    TEST_SetClipboard("1\t2\n3\xC4\x80" "4");   // U+0100 is not Latin-1
    Select(first_shape, 8, 8);  Ctrl(KEY_V);
    TEST_ExpectString("paste filters", first, TEXT "1234");
    TEST_SetClipboard("\xC3\xB1\xE2\x82\xAC" "z");
    Select(first_shape, 12, 12);    Ctrl(KEY_V);
    TEST_ExpectString("paste cut at capacity", first, TEXT "1234\xC3\xB1");
    ExpectRange("paste cut at capacity", 14, 14);
    TEST_SetClipboard(NULL);
    Select(first_shape, 0, 3);  Ctrl(KEY_V);
    TEST_ExpectString("empty clipboard", first, TEXT "1234\xC3\xB1");
    ExpectRange("empty clipboard", 0, 3);

    // A float takes digits and one dot
    strcpy(number, "");
    TEST_SetClipboard("-1.2.3x");
    Select(number_shape, 0, 0); Ctrl(KEY_V);
    TEST_ExpectString("float: one dot", number, "1.23");
    Select(number_shape, 1, 2); Ctrl(KEY_V);
    TEST_ExpectString("float: replaced dot", number, "11.2323");

    // Without Ctrl nothing happens
    strcpy(first, TEXT);
    TEST_SetClipboard("z");
    Select(first_shape, 0, 8);  TEST_Key(KEY_V); Frame();
    TEST_ExpectString("V without Ctrl", first, TEXT);

    GUI_UnloadSetup(&gui_setup);
    GUI_UnloadState(&gui_state);
    CloseWindow();
    return TEST_FAILURES == 0 ? 0 : 1;
}
