// Left, Right, Home and End move the caret one codepoint at a time over mixed
// ASCII and multibyte text, stop at both ends and show the caret right after
// moving it (task 016).
#define IMPLEMENT_ALL
#include "gui.h"
#include "tests/input.h"

// "a" (0), "ñ" (1, 2 bytes), "€" (3, 3 bytes), "b" (6); 7 bytes
static char         text[16]    = "a\xC3\xB1\xE2\x82\xAC" "b";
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
        DrawTextureRec(gui_state.buffer.texture,
            FlipYRec(GetSourceRec(gui_state.buffer.texture)),
            (Vector2){ 0, 0 }, WHITE);
    EndDrawing();
    TEST_EndFrame();
}

// Presses `key` with the caret hidden and checks where the caret ends up and
// that it is shown again.
static void Press(const char *name, int key, int expected)
{
    gui_temp.focus_status.blink_state = false;
    gui_temp.focus_status.blink_timer = 0.4f;     // Hidden, mid cycle
    TEST_Key(key);
    Frame();

    int  caret = gui_temp.focus_status.blink_cursor;
    char what[96];
    snprintf(what, sizeof(what), "%s: caret %d (expected %d)", name, caret, expected);
    TEST_Expect(what, caret == expected);
    snprintf(what, sizeof(what), "%s: caret shown", name);
    // The blink restarts, then advances by one frame
    TEST_Expect(what, gui_temp.focus_status.blink_state && gui_temp.focus_status.blink_timer < 0.1f);
}

int main(void)
{
    InitArtWorkingDirectory();
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(800, 450, "GUI test: input caret navigation");
    SetTargetFPS(60);

    gui_state           = GUI_MakeStateDefault((Vector2){ 800, 450 });
    GUI_Setup gui_setup = GUI_LoadSetupDefault();
    gui_temp            = GUI_MakeTempDefault();
    GUI_SetContext(&gui_state, &gui_setup, &gui_temp);

    // Focus the input
    TEST_Click((Vector2){ shape.x + 1, shape.y + 1 });
    Frame();

    Press("End",                KEY_END,    7);
    Press("Left over b",        KEY_LEFT,   6);
    Press("Left over euro",     KEY_LEFT,   3);
    Press("Left over n tilde",  KEY_LEFT,   1);
    Press("Left over a",        KEY_LEFT,   0);
    Press("Left at the start",  KEY_LEFT,   0);
    Press("Right over a",       KEY_RIGHT,  1);
    Press("Right over n tilde", KEY_RIGHT,  3);
    Press("Right over euro",    KEY_RIGHT,  6);
    Press("Right over b",       KEY_RIGHT,  7);
    Press("Right at the end",   KEY_RIGHT,  7);
    Press("Home",               KEY_HOME,   0);

    // Backspace after moving deletes the whole codepoint before the caret
    Press("Right twice, first",  KEY_RIGHT, 1);
    Press("Right twice, second", KEY_RIGHT, 3);
    TEST_Key(KEY_BACKSPACE);
    Frame();
    TEST_ExpectString("Backspace after n tilde", text, "a\xE2\x82\xAC" "b");

    GUI_UnloadSetup(&gui_setup);
    GUI_UnloadState(&gui_state);
    CloseWindow();
    return TEST_FAILURES == 0 ? 0 : 1;
}
