// Horizontal scroll of a multiline input (with and without the vertical
// scrollbar): End on a line longer than the input shows the caret even when
// the last line is short, and the caret never hides under the scrollbar.
#define IMPLEMENT_ALL
#include "gui.h"
#include "tests/input.h"

#define LONG "this is a very long line that does not fit in the input width"
static char         lines[256];
static Rectangle    lines_shape     = { 40, 40, 300, 120 };
static GUI_State    gui_state;
static GUI_Temp     gui_temp;

static void Frame(void)
{
    BeginTextureMode(gui_state.buffer);
    ClearBackground(BLACK);
    GUI_BeginDraw(EGUI_Cursor_Default);
        GUI_Input(GUI_MakeBox(lines_shape), lines, lines, sizeof(lines), EGUI_Input_Multi);
    GUI_EndDraw();
    EndTextureMode();

    BeginDrawing();
        ClearBackground(BLACK);
    EndDrawing();
    TEST_EndFrame();
}

static void Key(int key) { TEST_Key(key); Frame(); }

// The whole caret is inside the visible width, left of the scrollbar
static void ExpectCaretVisible(const char *name, float bar_w)
{
    EGUI_Font       font    = GUI_GetFont();
    GUI_FontSetup   *setup  = GUI_GetFontSetup(font);
    float           scale   = gui_state.scale;
    float visible_w = lines_shape.width - 2.0f * setup->border * scale - bar_w;
    float left      = GUI_InputCaretX(lines, gui_temp.focus_status.blink_cursor, font) - gui_temp.focus_status.scroll_x;
    float right     = left + setup->blink_size.x * scale;
    char what[160];
    snprintf(what, sizeof(what), "%s: caret at %.1f-%.1f of %.1f (scroll %.1f)",
        name, left, right, visible_w, gui_temp.focus_status.scroll_x);
    TEST_Expect(what, left >= 0.0f && right <= visible_w);
}

// Focus with the caret at the start, then press `keys`
static void Start(const char *text)
{
    strcpy(lines, text);
    TEST_Click((Vector2){ lines_shape.x + 5, lines_shape.y + 15 });   Frame();
    TEST_HoldKey(KEY_LEFT_CONTROL); Key(KEY_HOME); TEST_ReleaseKeys();
}

int main(void)
{
    InitArtWorkingDirectory();
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(800, 450, "GUI test: multiline horizontal scroll");
    SetTargetFPS(60);

    gui_state           = GUI_MakeStateDefault((Vector2){ 800, 450 });
    GUI_Setup gui_setup = GUI_LoadSetupDefault();
    gui_temp            = GUI_MakeTempDefault();
    GUI_SetContext(&gui_state, &gui_setup, &gui_temp);

    float bar_w = 3.0f * GUI_GetFontSetup(GUI_GetFont())->border * gui_state.scale;

    // Without the vertical scrollbar: a long line before a short last line
    Start("short\n" LONG "\nx");
    TEST_Expect("no scrollbar", GUI_InputScrollbarW(lines_shape, lines, GUI_GetFont()) == 0.0f);
    Key(KEY_DOWN);  Key(KEY_END);
    ExpectCaretVisible("end of a long line, short last line", 0.0f);
    Key(KEY_HOME);
    ExpectCaretVisible("home of the long line", 0.0f);
    Key(KEY_END);   Key(KEY_DOWN);
    ExpectCaretVisible("down to the short last line", 0.0f);

    // With the vertical scrollbar
    Start("short\n" LONG "\n2\n3\n4\n5\n6\n7\n8\n9");
    TEST_Expect("scrollbar", GUI_InputScrollbarW(lines_shape, lines, GUI_GetFont()) == bar_w);
    Key(KEY_DOWN);  Key(KEY_END);
    ExpectCaretVisible("end of a long line, with scrollbar", bar_w);
    Key(KEY_UP);
    ExpectCaretVisible("up to a short line, with scrollbar", bar_w);
    Key(KEY_DOWN);  Key(KEY_END);
    for (int i = 0; i < 9; i++) Key(KEY_DOWN);
    ExpectCaretVisible("down to the last line, with scrollbar", bar_w);

    // Typing at the end of a long line keeps the caret left of the scrollbar
    Start("short\n" LONG "\n2\n3\n4\n5\n6\n7\n8\n9");
    Key(KEY_DOWN);  Key(KEY_END);
    TEST_Type("abc"); Frame();
    ExpectCaretVisible("typing at the end, with scrollbar", bar_w);

    GUI_UnloadSetup(&gui_setup);
    GUI_UnloadState(&gui_state);
    CloseWindow();
    return TEST_FAILURES == 0 ? 0 : 1;
}
