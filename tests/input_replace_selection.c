// Editing a focused input with a selection (task 020): typing replaces the
// selected range, Backspace and Delete erase it, in both directions, with
// multibyte text and near the buffer capacity.
#define IMPLEMENT_ALL
#include "gui.h"
#include "tests/input.h"

// "a" (0), "ñ" (1, 2 bytes), "b" (3), "€" (4, 3 bytes), "c" (7); 8 bytes
#define TEXT "a\xC3\xB1" "b\xE2\x82\xAC" "c"
static char         text[16];                   // Up to 15 bytes
static char         number[8];
static Rectangle    text_shape      = { 40, 40, 300, 30 };
static Rectangle    number_shape    = { 40, 100, 300, 30 };
static GUI_State    gui_state;
static GUI_Temp     gui_temp;

static void Frame(void)
{
    BeginTextureMode(gui_state.buffer);
    ClearBackground(BLACK);
    GUI_BeginDraw(EGUI_Cursor_Default);
        GUI_Input(GUI_MakeBox(text_shape),   text,   text,   sizeof(text),   EGUI_Input_Text);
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

// Resets `buffer`, focuses its input and selects [anchor, caret).
static void Select(char *buffer, const char *value, Rectangle shape, int anchor, int caret)
{
    strcpy(buffer, value);
    TEST_Click((Vector2){ shape.x + 5, shape.y + 15 });
    Frame();
    gui_temp.focus_status.select_anchor = anchor;
    gui_temp.focus_status.blink_cursor  = caret;
}

static void Type(const char *typed)         { TEST_Type(typed);              Frame(); }
static void TypeCodepoint(int codepoint)    { TEST_TypeCodepoint(codepoint); Frame(); }
static void Key(int key)                    { TEST_Key(key);                 Frame(); }

// The selection is empty and the caret is at `caret`.
static void ExpectCaret(const char *name, int caret)
{
    GUI_FocusStatus *status = &gui_temp.focus_status;
    char what[128];
    snprintf(what, sizeof(what), "%s: anchor %d caret %d (expected %d)",
        name, status->select_anchor, status->blink_cursor, caret);
    TEST_Expect(what, status->select_anchor == caret && status->blink_cursor == caret);
}

int main(void)
{
    InitArtWorkingDirectory();
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(800, 450, "GUI test: edits replace the selection");
    SetTargetFPS(60);

    gui_state           = GUI_MakeStateDefault((Vector2){ 800, 450 });
    GUI_Setup gui_setup = GUI_LoadSetupDefault();
    gui_temp            = GUI_MakeTempDefault();
    GUI_SetContext(&gui_state, &gui_setup, &gui_temp);

    // Typing replaces the selection, forward and backward
    Select(text, TEXT, text_shape, 1, 7);   Type("x");
    TEST_ExpectString("type over forward", text, "axc");
    ExpectCaret("type over forward", 2);
    Select(text, TEXT, text_shape, 7, 1);   Type("x");
    TEST_ExpectString("type over backward", text, "axc");
    ExpectCaret("type over backward", 2);
    Select(text, TEXT, text_shape, 3, 4);   Type("z");
    TEST_ExpectString("same size replace", text, "a\xC3\xB1" "z\xE2\x82\xAC" "c");
    ExpectCaret("same size replace", 4);
    Select(text, TEXT, text_shape, 4, 1);   Type("xy");
    TEST_ExpectString("several characters in one frame", text, "axy\xE2\x82\xAC" "c");
    ExpectCaret("several characters in one frame", 3);
    Select(text, TEXT, text_shape, 1, 4);   TypeCodepoint(0x20AC);
    TEST_ExpectString("type multibyte", text, "a\xE2\x82\xAC\xE2\x82\xAC" "c");
    ExpectCaret("type multibyte", 4);

    // An invalid character keeps the selection
    Select(text, TEXT, text_shape, 1, 7);   TypeCodepoint(0x0100);
    TEST_ExpectString("invalid character", text, TEXT);
    TEST_Expect("invalid character keeps the selection",
        gui_temp.focus_status.select_anchor == 1 && gui_temp.focus_status.blink_cursor == 7);

    // Backspace and Delete erase the selection
    Select(text, TEXT, text_shape, 1, 4);   Key(KEY_BACKSPACE);
    TEST_ExpectString("Backspace forward", text, "a\xE2\x82\xAC" "c");
    ExpectCaret("Backspace forward", 1);
    Select(text, TEXT, text_shape, 7, 4);   Key(KEY_BACKSPACE);
    TEST_ExpectString("Backspace backward", text, "a\xC3\xB1" "bc");
    ExpectCaret("Backspace backward", 4);
    Select(text, TEXT, text_shape, 4, 7);   Key(KEY_DELETE);
    TEST_ExpectString("Delete forward", text, "a\xC3\xB1" "bc");
    ExpectCaret("Delete forward", 4);
    Select(text, TEXT, text_shape, 8, 0);   Key(KEY_DELETE);
    TEST_ExpectString("Delete everything", text, "");
    ExpectCaret("Delete everything", 0);

    // Full buffer (15 bytes): the selection makes room
    #define FULL "abcdefghij\xE2\x82\xAC" "kl"
    Select(text, FULL, text_shape, 10, 13); TypeCodepoint(0x00F1);
    TEST_ExpectString("full: ñ replaces €", text, "abcdefghij\xC3\xB1" "kl");
    ExpectCaret("full: ñ replaces €", 12);
    Select(text, FULL, text_shape, 0, 3);   TypeCodepoint(0x20AC);
    TEST_ExpectString("full: € replaces three bytes", text, "\xE2\x82\xAC" "defghij\xE2\x82\xAC" "kl");
    ExpectCaret("full: € replaces three bytes", 3);
    // Two free bytes after erasing: the selection goes, the € is dropped whole
    Select(text, FULL, text_shape, 0, 2);   TypeCodepoint(0x20AC);
    TEST_ExpectString("full: € does not fit in two bytes", text, "cdefghij\xE2\x82\xAC" "kl");
    ExpectCaret("full: € does not fit in two bytes", 0);
    Select(text, FULL, text_shape, 0, 0);   TypeCodepoint(0x20AC);
    TEST_ExpectString("full: no selection, € dropped", text, FULL);
    Select(text, FULL, text_shape, 13, 15); Key(KEY_BACKSPACE);
    TEST_ExpectString("full: Backspace", text, "abcdefghij\xE2\x82\xAC");
    ExpectCaret("full: Backspace", 13);

    // A float accepts a dot that replaces the selected one
    Select(number, "1.5", number_shape, 1, 3);  Type(".");
    TEST_ExpectString("float: dot replaces dot", number, "1.");
    Select(number, "1.5", number_shape, 2, 3);  Type(".");
    TEST_ExpectString("float: second dot ignored", number, "1.5");

    GUI_UnloadSetup(&gui_setup);
    GUI_UnloadState(&gui_state);
    CloseWindow();
    return TEST_FAILURES == 0 ? 0 : 1;
}
