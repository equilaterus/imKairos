// Ctrl+Left jumps to the start of the previous word and Ctrl+Right to the end
// of the next one, with the classes of the double click: a word (letters and
// digits) ends at a space or a sign, and a run of signs is a stop of its own.
// Covers multibyte text and repeated spaces. Ctrl+Shift extends the selection
// by words.
#define IMPLEMENT_ALL
#include "gui.h"
#include "tests/input.h"

// "año" (0, 4 bytes), two spaces, "€" (6, a sign), "b" (9), space, "c" (11);
// 12 bytes
#define TEXT "a\xC3\xB1o  \xE2\x82\xAC" "b c"
static char         text[32]    = TEXT;
static Rectangle    shape       = { 40, 40, 300, 30 };
static GUI_State    gui_state;
static GUI_Temp     gui_temp;

static void Frame(void)
{
    BeginTextureMode(gui_state.buffer);
    ClearBackground(BLACK);
    GUI_BeginDraw(EGUI_Cursor_Default);
        GUI_Input(GUI_MakeBox(shape), text, text, sizeof(text), EGUI_Input_Text);
    GUI_EndDraw();
    EndTextureMode();

    BeginDrawing();
        ClearBackground(BLACK);
    EndDrawing();
    TEST_EndFrame();
}

static void ExpectInt(const char *name, int actual, int expected)
{
    char what[128];
    snprintf(what, sizeof(what), "%s: %d (expected %d)", name, actual, expected);
    TEST_Expect(what, actual == expected);
}

// Presses `key` with the given modifiers held.
static void Press(int key, bool ctrl, bool shift)
{
    if (ctrl)  TEST_HoldKey(KEY_LEFT_CONTROL);
    if (shift) TEST_HoldKey(KEY_LEFT_SHIFT);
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
    InitWindow(800, 450, "GUI test: word navigation");
    SetTargetFPS(60);

    gui_state           = GUI_MakeStateDefault((Vector2){ 800, 450 });
    GUI_Setup gui_setup = GUI_LoadSetupDefault();
    gui_temp            = GUI_MakeTempDefault();
    GUI_SetContext(&gui_state, &gui_setup, &gui_temp);

    // Helpers
    int size = StringSize(text);
    ExpectInt("next from the start",        GUI_TextWordNext(text, size, 0),   4);
    ExpectInt("next over two spaces to €",  GUI_TextWordNext(text, size, 4),   9);
    ExpectInt("next from inside €",         GUI_TextWordNext(text, size, 7),   9);
    ExpectInt("next from € to the word",    GUI_TextWordNext(text, size, 9),   10);
    ExpectInt("next to the end",            GUI_TextWordNext(text, size, 10),  12);
    ExpectInt("next at the end",            GUI_TextWordNext(text, size, 12),  12);
    ExpectInt("prev from the end",          GUI_TextWordPrev(text, size, 12),  11);
    ExpectInt("prev over a space",          GUI_TextWordPrev(text, size, 11),  9);
    ExpectInt("prev from the word to €",    GUI_TextWordPrev(text, size, 9),   6);
    ExpectInt("prev from inside a word",    GUI_TextWordPrev(text, size, 3),   0);
    ExpectInt("prev over two spaces",       GUI_TextWordPrev(text, size, 6),   0);
    ExpectInt("prev at the start",          GUI_TextWordPrev(text, size, 0),   0);
    ExpectInt("next out of range",          GUI_TextWordNext(text, size, 99),  12);
    ExpectInt("prev out of range",          GUI_TextWordPrev(text, size, -3),  0);
    ExpectInt("only spaces",                GUI_TextWordNext("   ", 3, 0),     3);
    const char *signs = "hola, mundo...";   // ',' at 4, "..." at 11
    ExpectInt("next stops before a comma",  GUI_TextWordNext(signs, 14, 0),    4);
    ExpectInt("next over the comma",        GUI_TextWordNext(signs, 14, 4),    5);
    ExpectInt("next over a space and word", GUI_TextWordNext(signs, 14, 5),    11);
    ExpectInt("next over three dots",       GUI_TextWordNext(signs, 14, 11),   14);
    ExpectInt("prev over three dots",       GUI_TextWordPrev(signs, 14, 14),   11);
    ExpectInt("prev over the word",         GUI_TextWordPrev(signs, 14, 11),   6);
    ExpectInt("prev over a space to comma", GUI_TextWordPrev(signs, 14, 6),    4);
    ExpectInt("prev to the start",          GUI_TextWordPrev(signs, 14, 4),    0);

    // Input
    TEST_Click((Vector2){ shape.x + 1, shape.y + 15 });
    Frame();
    Press(KEY_RIGHT, true,  false);     ExpectRange("Ctrl+Right",           4, 4);
    Press(KEY_RIGHT, true,  false);     ExpectRange("Ctrl+Right again",     9, 9);
    Press(KEY_LEFT,  true,  false);     ExpectRange("Ctrl+Left",            6, 6);
    Press(KEY_RIGHT, true,  true);      ExpectRange("Ctrl+Shift+Right",     6, 9);
    Press(KEY_RIGHT, true,  true);      ExpectRange("Ctrl+Shift+Right again", 6, 10);
    Press(KEY_LEFT,  true,  true);      ExpectRange("Ctrl+Shift+Left",      6, 9);
    Press(KEY_LEFT,  true,  true);      ExpectRange("Ctrl+Shift+Left crosses", 6, 6);
    Press(KEY_LEFT,  true,  true);      ExpectRange("Ctrl+Shift+Left past anchor", 6, 0);
    Press(KEY_RIGHT, false, false);     ExpectRange("Right collapses",      6, 6);
    Press(KEY_LEFT,  false, false);     ExpectRange("Left still one codepoint", 5, 5);
    ExpectInt("text unchanged", strcmp(text, TEXT), 0);

    GUI_UnloadSetup(&gui_setup);
    GUI_UnloadState(&gui_state);
    CloseWindow();
    return TEST_FAILURES == 0 ? 0 : 1;
}
