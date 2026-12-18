// Moving between the lines of a multiline input (asked for with task 023,
// ahead of 024/025): a click or a drag places the caret on the line under the
// mouse; Up and Down move one line, keeping the x where the vertical move
// started; Shift extends the selection. Home and End go to the start and end
// of the line, Ctrl+Home and Ctrl+End to those of the text. PageUp and
// PageDown move the lines that fit in the input. A single-line input ignores
// Up/Down and PageUp/PageDown.
#define IMPLEMENT_ALL
#include "gui.h"
#include "tests/input.h"

// Line 0: "abcdef" (0-6), line 1: "ab" (7-9), line 2: "abcdef" (10-16)
#define TEXT "abcdef\nab\nabcdef"
static char         lines[32];
static char         single[16];
static Rectangle    lines_shape     = { 40, 40, 300, 120 };
static Rectangle    single_shape    = { 40, 200, 300, 30 };
static GUI_State    gui_state;
static GUI_Temp     gui_temp;

static void Frame(void)
{
    BeginTextureMode(gui_state.buffer);
    ClearBackground(BLACK);
    GUI_BeginDraw(EGUI_Cursor_Default);
        GUI_Input(GUI_MakeBox(lines_shape),  lines,  lines,  sizeof(lines),  EGUI_Input_Multi);
        GUI_Input(GUI_MakeBox(single_shape), single, single, sizeof(single), EGUI_Input_Text);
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

// Resets `buffer` and focuses its input with the caret at `caret`.
static void Focus(char *buffer, const char *value, Rectangle shape, int caret)
{
    strcpy(buffer, value);
    TEST_Click((Vector2){ shape.x + 5, shape.y + 15 });
    Frame();
    gui_temp.focus_status.select_anchor = caret;
    gui_temp.focus_status.blink_cursor  = caret;
}

static void Key(int key)            { TEST_Key(key); Frame(); }
static void ShiftKey(int key)       { TEST_HoldKey(KEY_LEFT_SHIFT); Key(key); TEST_ReleaseKeys(); }
static void CtrlKey(int key)        { TEST_HoldKey(KEY_LEFT_CONTROL); Key(key); TEST_ReleaseKeys(); }

static void Expect(const char *name, int anchor, int caret)
{
    GUI_FocusStatus *status = &gui_temp.focus_status;
    char what[128];
    snprintf(what, sizeof(what), "%s: anchor %d caret %d (expected %d %d)",
        name, status->select_anchor, status->blink_cursor, anchor, caret);
    TEST_Expect(what, status->select_anchor == anchor && status->blink_cursor == caret);
}

// Mouse position of the caret at byte `offset` of `lines`, in the middle of
// its line
static Vector2 At(int offset)
{
    EGUI_Font       font    = GUI_GetFont();
    GUI_FontSetup   *setup  = GUI_GetFontSetup(font);
    float           scale   = gui_state.scale;
    return (Vector2){
        lines_shape.x + setup->border * scale + GUI_InputCaretX(lines, offset, font),
        lines_shape.y + (setup->border + setup->delta.y) * scale + GUI_InputCaretY(lines, offset, font) + 8
    };
}

int main(void)
{
    InitArtWorkingDirectory();
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(800, 450, "GUI test: multiline navigation");
    SetTargetFPS(60);

    gui_state           = GUI_MakeStateDefault((Vector2){ 800, 450 });
    GUI_Setup gui_setup = GUI_LoadSetupDefault();
    gui_temp            = GUI_MakeTempDefault();
    GUI_SetContext(&gui_state, &gui_setup, &gui_temp);

    // A click places the caret on the line under the mouse
    Focus(lines, TEXT, lines_shape, 0);
    TEST_Click(At(13));                             Frame();
    Expect("click on line 2", 13, 13);
    Vector2 right_of_line_1 = At(9);  right_of_line_1.x += 40;
    TEST_Click(right_of_line_1);                    Frame();
    Expect("click right of a short line", 9, 9);
    Vector2 below = At(16);  below.y += 40;
    TEST_Click(below);                              Frame();
    Expect("click below the text", 16, 16);

    // A drag selects across lines
    TEST_Click(At(1));                              Frame();
    TEST_Drag(At(12));                              Frame();
    TEST_Release();                                 Frame();
    Expect("drag across lines", 1, 12);

    // Up and Down keep the x where the vertical move started
    Focus(lines, TEXT, lines_shape, 5);
    Key(KEY_DOWN);  Expect("down to a short line", 9, 9);
    Key(KEY_DOWN);  Expect("down keeps the x", 15, 15);
    Key(KEY_UP);    Expect("up to a short line", 9, 9);
    Key(KEY_UP);    Expect("up keeps the x", 5, 5);
    Key(KEY_LEFT);  Key(KEY_LEFT);  Key(KEY_LEFT);  Key(KEY_LEFT);  Key(KEY_DOWN);
    Expect("a horizontal move sets a new x", 8, 8);

    // Past the first or last line, to the start or end
    Focus(lines, TEXT, lines_shape, 3);
    Key(KEY_UP);    Expect("up on line 0", 0, 0);
    Focus(lines, TEXT, lines_shape, 12);
    Key(KEY_DOWN);  Expect("down on the last line", 16, 16);

    // Shift extends the selection; without it the selection collapses
    Focus(lines, TEXT, lines_shape, 2);
    ShiftKey(KEY_DOWN);     Expect("shift+down", 2, 9);
    ShiftKey(KEY_DOWN);     Expect("shift+down again", 2, 12);
    Key(KEY_UP);            Expect("up collapses", 9, 9);

    // Home and End stay on the caret's line; with Ctrl, the whole text
    Focus(lines, TEXT, lines_shape, 8);
    Key(KEY_END);           Expect("end of line 1", 9, 9);
    Key(KEY_HOME);          Expect("home of line 1", 7, 7);
    Key(KEY_HOME);          Expect("home again stays", 7, 7);
    Focus(lines, TEXT, lines_shape, 12);
    Key(KEY_HOME);          Expect("home of the last line", 10, 10);
    Key(KEY_END);           Expect("end of the last line", 16, 16);
    Focus(lines, TEXT, lines_shape, 3);
    Key(KEY_END);           Expect("end of line 0", 6, 6);
    Focus(lines, TEXT, lines_shape, 8);
    CtrlKey(KEY_HOME);      Expect("ctrl+home", 0, 0);
    CtrlKey(KEY_END);       Expect("ctrl+end", 16, 16);
    Focus(lines, TEXT, lines_shape, 8);
    ShiftKey(KEY_END);      Expect("shift+end", 8, 9);
    ShiftKey(KEY_HOME);     Expect("shift+home", 8, 7);
    // Home and End set the x of Up/Down
    Focus(lines, TEXT, lines_shape, 12);
    Key(KEY_END);   Key(KEY_UP);    Expect("end then up", 9, 9);
    Key(KEY_UP);                    Expect("end x kept", 6, 6);

    // PageUp/PageDown move (120 - 2 * 2) / 18 = 6 lines, keeping the x
    #define PAGES "l0\nl1\nl2\nl3\nl4\nl5\nl6\nl7\nl8\nl9"     // Line k starts at 3k
    Focus(lines, PAGES, lines_shape, 4);
    Key(KEY_PAGE_DOWN);         Expect("page down", 22, 22);
    Key(KEY_PAGE_DOWN);         Expect("page down past the end", 29, 29);
    Focus(lines, PAGES, lines_shape, 22);
    Key(KEY_PAGE_UP);           Expect("page up", 4, 4);
    Key(KEY_PAGE_UP);           Expect("page up past the start", 0, 0);
    Focus(lines, PAGES, lines_shape, 4);
    ShiftKey(KEY_PAGE_DOWN);    Expect("shift+page down", 4, 22);

    // A single-line input ignores Up and Down
    Focus(single, "abc", single_shape, 2);
    Key(KEY_UP);    Expect("single up", 2, 2);
    Key(KEY_DOWN);  Expect("single down", 2, 2);
    Key(KEY_HOME);  Expect("single home", 0, 0);
    Key(KEY_END);   Expect("single end", 3, 3);
    Key(KEY_PAGE_UP);   Expect("single page up", 3, 3);

    GUI_UnloadSetup(&gui_setup);
    GUI_UnloadState(&gui_state);
    CloseWindow();
    return TEST_FAILURES == 0 ? 0 : 1;
}
