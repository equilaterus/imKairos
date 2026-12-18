// Wrapped multiline input (tasks 15-A, 15-B): EGUI_Input_Wrap cuts each line
// into rows by the input's width, after the last space that fits, or after
// the last character that fits when a word does not. Drawing, clicks,
// Up/Down, Home/End and the selection use the same rows; there is no
// horizontal scroll; a wider input wraps again. UTF-8 characters are never
// split. GUI_Editor takes EGUI_Input_Wrap too: its highlighted text wraps on
// the same rows.
#define IDE_SYNTAX_HL 0
#define IMPLEMENT_ALL 1
#define STB_TRUETYPE_IMPLEMENTATION
#include "3rd/stb_truetype.h"
#include "global.h"
#include "gui.h"
#include "tests/input.h"

// With 11 characters per row:
//   row 0  "alpha beta "    0-10  (cut after the space)
//   row 1  "gamma "        11-16
//   row 2  "deltas zz"     17-25, newline 26
//   row 3  "abcdefghijk"   27-37  (a word longer than a row: cut by character)
//   row 4  "lmnopq"        38-43
#define TEXT "alpha beta gamma deltas zz\nabcdefghijklmnopq"
static char         text[128];
static Rectangle    shape           = { 40, 40, 0, 200 };     // Width: 11 characters of wrap (main)
static GUI_State    gui_state;
static GUI_Temp     gui_temp;
static float        wrap_w;                                   // The width rows wrap at
static bool         editor;                                   // Draw GUI_Editor (C) instead of GUI_Input

static void Frame(void)
{
    BeginTextureMode(gui_state.buffer);
    ClearBackground(BLACK);
    GUI_BeginDraw(EGUI_Cursor_Default);
        if (editor) GUI_Editor(GUI_MakeBox(shape), text, text, sizeof(text), EGUI_Input_Wrap, EGUI_Lang_C);
        else        GUI_Input(GUI_MakeBox(shape), text, text, sizeof(text), EGUI_Input_Wrap);
    GUI_EndDraw();
    EndTextureMode();
    BeginDrawing();
        ClearBackground(BLACK);
    EndDrawing();
    TEST_EndFrame();
}

static void Key(int key)            { TEST_Key(key); Frame(); }
static void ShiftKey(int key)       { TEST_HoldKey(KEY_LEFT_SHIFT); Key(key); TEST_ReleaseKeys(); }

static void Expect(const char *name, int anchor, int caret)
{
    GUI_FocusStatus *status = &gui_temp.focus_status;
    TEST_Expect(TextFormat("%s: anchor %d caret %d (expected %d %d)", name,
        status->select_anchor, status->blink_cursor, anchor, caret),
        status->select_anchor == anchor && status->blink_cursor == caret);
}

static void SetCaret(int caret)
{
    gui_temp.focus_status.select_anchor = caret;
    gui_temp.focus_status.blink_cursor  = caret;
    gui_temp.focus_status.multi_goal_x  = 0;     // A new vertical move
}

// Screen position of the caret at byte `offset`, in the middle of its row,
// with the rows of the input
static Vector2 At(int offset)
{
    EGUI_Font       font    = GUI_GetFont();
    GUI_FontSetup   *setup  = GUI_GetFontSetup(font);
    float           scale   = gui_state.scale;
    gui_temp.current_input_wrap_w   = wrap_w;
    Vector2 at = {
        shape.x + setup->border * scale + GUI_InputCaretX(text, offset, font),
        shape.y + (setup->border + setup->delta.y) * scale + GUI_InputCaretY(text, offset, font) + 6
    };
    gui_temp.current_input_wrap_w   = 0;
    return at;
}

static void Click(Vector2 at)
{
    TEST_Click(at);     Frame();
    TEST_Release();     Frame();
}

// Pixels of text (light) in `rect` of the drawn GUI
static int Ink(Rectangle rect)
{
    Image image = LoadImageFromTexture(gui_state.buffer.texture);
    ImageFlipVertical(&image);
    int ink = 0;
    for (int y = (int)rect.y; y < (int)(rect.y + rect.height); y++)
        for (int x = (int)rect.x; x < (int)(rect.x + rect.width); x++) {
            Color c = GetImageColor(image, x, y);
            if (c.r + c.g + c.b > 600) ink++;
        }
    UnloadImage(image);
    return ink;
}

int main(void)
{
    InitArtWorkingDirectory();
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(800, 450, "GUI test: wrapped multiline input");
    SetTargetFPS(60);

    gui_state           = GUI_MakeStateDefault((Vector2){ 800, 450 });
    GUI_Setup gui_setup = GUI_LoadSetupDefault();
    gui_temp            = GUI_MakeTempDefault();
    GUI_SetContext(&gui_state, &gui_setup, &gui_temp);

    // The width: 11 characters fit, 12 do not
    EGUI_Font       font    = GUI_GetFont();
    GUI_FontSetup   *setup  = GUI_GetFontSetup(font);
    float           scale   = gui_state.scale;
    wrap_w      = (GUI_InputCaretX("aaaaaaaaaaa", 11, font) + GUI_InputCaretX("aaaaaaaaaaaa", 12, font)) / 2;
    shape.width = wrap_w + (5.0f * setup->border + setup->blink_size.x) * scale;
    float line_h = GUI_InputCaretY("\n", 1, font);

    strcpy(text, TEXT);
    Frame();

    // 15-A: rows and where a click lands
    TEST_Expect("row 1 starts at 11", At(11).y > At(10).y && At(11).x < At(10).x);
    TEST_Expect("row 2 starts after the space", At(17).y > At(16).y);
    TEST_Expect("rows 3 and 4: a long word cut by character", At(38).y > At(37).y && At(38).y - At(27).y == line_h);
    Click(At(11));
    Expect("click: start of row 1", 11, 11);
    Click((Vector2){ shape.x + shape.width - 10, At(0).y });
    Expect("click right of row 0: before its trailing space", 10, 10);
    Click((Vector2){ shape.x + shape.width - 10, At(17).y });
    Expect("click right of row 2: before the newline", 26, 26);
    Click((Vector2){ shape.x + shape.width - 10, At(27).y });
    Expect("click right of row 3: before its last character", 37, 37);
    Click(At(40));
    Expect("click inside row 4", 40, 40);

    // Drawn as hit tested: "gamma" is on row 1, not right of "alpha beta"
    float left = shape.x + setup->border * scale;
    TEST_Expect("drawn: row 1 has text at its start", Ink((Rectangle){ left, At(11).y - 4, At(13).x - left, 8 }) > 0);
    TEST_Expect("drawn: nothing past row 0's width", Ink((Rectangle){ At(10).x + 2, At(0).y - 4, shape.x + shape.width - At(10).x - 6, 8 }) == 0);

    // GUI_Editor, highlighted, on the same rows
    editor = true;
    Frame();
    TEST_Expect("editor: row 1 has text at its start", Ink((Rectangle){ left, At(11).y - 4, At(13).x - left, 8 }) > 0);
    TEST_Expect("editor: nothing past row 0's width", Ink((Rectangle){ At(10).x + 2, At(0).y - 4, shape.x + shape.width - At(10).x - 6, 8 }) == 0);
    Click(At(38));
    Expect("editor: click at the start of row 4", 38, 38);
    editor = false;
    Frame();

    // 15-B: Up/Down keep the x where they started, across wrapped and explicit lines
    SetCaret(2);
    Key(KEY_DOWN);  Expect("down to row 1", 13, 13);
    Key(KEY_DOWN);  Expect("down to row 2", 19, 19);
    Key(KEY_DOWN);  Expect("down over the newline to row 3", 29, 29);
    Key(KEY_DOWN);  Expect("down to row 4", 40, 40);
    Key(KEY_DOWN);  Expect("down from the last row: the end", 44, 44);
    SetCaret(40);
    Key(KEY_UP);    Expect("up to row 3", 29, 29);
    Key(KEY_UP);    Expect("up to row 2", 19, 19);
    SetCaret(2);
    ShiftKey(KEY_DOWN);
    Expect("shift+down selects to row 1", 2, 13);

    // Home/End: the caret's row
    SetCaret(19);
    Key(KEY_HOME);  Expect("home: start of row 2", 17, 17);
    Key(KEY_END);   Expect("end: before the newline", 26, 26);
    SetCaret(13);
    Key(KEY_END);   Expect("end of row 1: before its trailing space", 16, 16);
    SetCaret(29);
    Key(KEY_END);   Expect("end of row 3: before its last character", 37, 37);
    TEST_Expect("no horizontal scroll", gui_temp.focus_status.scroll_x == 0);

    // Typing rewraps: a space in the long word cuts row 3 there
    SetCaret(32);
    TEST_Type(" ");
    Frame();
    TEST_ExpectString("typed", text, "alpha beta gamma deltas zz\nabcde fghijklmnopq");
    TEST_Expect("rewrapped: row 4 starts after the new space", At(33).y > At(32).y && At(33).x == At(27).x);

    // A wider input wraps again: the lines fit
    strcpy(text, TEXT);
    shape.width = 600;
    wrap_w      = shape.width - (5.0f * setup->border + setup->blink_size.x) * scale;
    Frame();
    SetCaret(2);
    Key(KEY_DOWN);  Expect("wider: down to the second line", 29, 29);
    TEST_Expect("wider: one row per line", At(26).y == At(0).y);

    // UTF-8: 13 two-byte characters, 11 per row
    shape.width = (GUI_InputCaretX("aaaaaaaaaaa", 11, font) + GUI_InputCaretX("aaaaaaaaaaaa", 12, font)) / 2
                + (5.0f * setup->border + setup->blink_size.x) * scale;
    wrap_w      = shape.width - (5.0f * setup->border + setup->blink_size.x) * scale;
    strcpy(text, "ééééééééééééé");
    Frame();
    SetCaret(4);
    Key(KEY_DOWN);  Expect("utf-8: down to row 1, on a character", 26, 26);
    SetCaret(24);
    Key(KEY_UP);    Expect("utf-8: up keeps the x, on a character", 2, 2);
    Click((Vector2){ shape.x + shape.width - 10, At(0).y });
    Expect("utf-8: click right of row 0", 20, 20);

    GUI_UnloadSetup(&gui_setup);
    GUI_UnloadState(&gui_state);
    CloseWindow();
    return TEST_FAILURES == 0 ? 0 : 1;
}
