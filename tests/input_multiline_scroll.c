// Vertical scroll of a multiline input (task 025): the caret line stays
// inside the input after keys, typing and clicks, without moving while it is
// already visible; a click or drag lands on the line drawn under the mouse;
// erasing lines scrolls back; a single-line input never scrolls.
#define IMPLEMENT_ALL
#include "gui.h"
#include "tests/input.h"

// Line k starts at 3k; 29 bytes
#define PAGES "l0\nl1\nl2\nl3\nl4\nl5\nl6\nl7\nl8\nl9"
static char         lines[64];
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

static void Focus(char *buffer, const char *value, Rectangle shape, int caret)
{
    strcpy(buffer, value);
    TEST_Click((Vector2){ shape.x + 5, shape.y + 15 });
    Frame();
    gui_temp.focus_status.select_anchor = caret;
    gui_temp.focus_status.blink_cursor  = caret;
    Frame();
}

static void Key(int key)            { TEST_Key(key); Frame(); }
static void CtrlKey(int key)        { TEST_HoldKey(KEY_LEFT_CONTROL); Key(key); TEST_ReleaseKeys(); }

static float ScrollY(void)          { return gui_temp.focus_status.scroll_y; }

// Top of the text and height of the area it is drawn in
static float TextTop(void)
{
    GUI_FontSetup *setup = GUI_GetFontSetup(GUI_GetFont());
    return lines_shape.y + (setup->border + setup->delta.y) * gui_state.scale;
}
static float VisibleH(void)
{
    return lines_shape.y + lines_shape.height - GUI_GetFontSetup(GUI_GetFont())->border * gui_state.scale - TextTop();
}

// The whole caret line is inside the input
static void ExpectCaretVisible(const char *name)
{
    EGUI_Font font  = GUI_GetFont();
    float     top   = GUI_InputCaretY(lines, gui_temp.focus_status.blink_cursor, font) - ScrollY();
    float     h     = GUI_MeasureText("a", font, gui_state.scale).y;
    char what[128];
    snprintf(what, sizeof(what), "%s: caret line at %.1f-%.1f of %.1f", name, top, top + h, VisibleH());
    TEST_Expect(what, top >= 0.0f && top + h <= VisibleH());
}

static void ExpectScroll(const char *name, float expected)
{
    char what[128];
    snprintf(what, sizeof(what), "%s: scroll %.1f (expected %.1f)", name, ScrollY(), expected);
    TEST_Expect(what, fabsf(ScrollY() - expected) < 0.01f);
}

int main(void)
{
    InitArtWorkingDirectory();
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(800, 450, "GUI test: multiline scroll");
    SetTargetFPS(60);

    gui_state           = GUI_MakeStateDefault((Vector2){ 800, 450 });
    GUI_Setup gui_setup = GUI_LoadSetupDefault();
    gui_temp            = GUI_MakeTempDefault();
    GUI_SetContext(&gui_state, &gui_setup, &gui_temp);

    EGUI_Font font   = GUI_GetFont();
    float     line_h = GUI_InputCaretY("\n", 1, font);
    float     text_h = GUI_MeasureText("a", font, gui_state.scale).y;

    // Down to a line below the input scrolls just enough to show it
    Focus(lines, PAGES, lines_shape, 0);
    ExpectScroll("starts unscrolled", 0.0f);
    int first_hidden = (int)((VisibleH() - text_h) / line_h) + 1;
    for (int i = 0; i < first_hidden; i++) Key(KEY_DOWN);
    ExpectCaretVisible("down past the bottom");
    ExpectScroll("down past the bottom", first_hidden * line_h + text_h - VisibleH());

    // To the end and back to the start
    CtrlKey(KEY_END);   ExpectCaretVisible("ctrl+end");
    ExpectScroll("ctrl+end", 9 * line_h + text_h - VisibleH());
    float bottom = ScrollY();
    Key(KEY_UP);        ExpectScroll("up inside does not scroll", bottom);
    Key(KEY_PAGE_UP);   ExpectCaretVisible("page up");
    CtrlKey(KEY_HOME);  ExpectScroll("ctrl+home", 0.0f);

    // A click lands on the line drawn under the mouse
    CtrlKey(KEY_END);
    float click_y = TextTop() + 2 * line_h + 8;     // Third visible line
    int   line    = (int)((click_y - TextTop() + ScrollY()) / line_h);
    TEST_Click((Vector2){ lines_shape.x + 4, click_y });   Frame();
    char what[64];
    snprintf(what, sizeof(what), "click on a scrolled line: caret %d (expected %d)",
        gui_temp.focus_status.blink_cursor, 3 * line);
    TEST_Expect(what, gui_temp.focus_status.blink_cursor == 3 * line);
    ExpectScroll("click does not scroll", bottom);

    // Dragging above the input scrolls up, a line at a time
    TEST_Click((Vector2){ lines_shape.x + 4, click_y + 2 * line_h });   Frame();
    TEST_Drag((Vector2){ lines_shape.x + 4, lines_shape.y - 10 });
    for (int i = 0; i < 20; i++) Frame();
    TEST_Release(); Frame();
    ExpectScroll("drag above scrolls to the top", 0.0f);
    ExpectCaretVisible("drag above");

    // Typing a new line at the bottom keeps it visible
    Focus(lines, PAGES, lines_shape, 29);
    Key(KEY_ENTER); Key(KEY_ENTER);
    ExpectCaretVisible("enter at the bottom");
    ExpectScroll("enter at the bottom", 11 * line_h + text_h - VisibleH());

    // Erasing lines scrolls back
    CtrlKey(KEY_A);     Key(KEY_BACKSPACE);
    ExpectScroll("erase all", 0.0f);

    // The caret is drawn on screen after scrolling
    Focus(lines, PAGES, lines_shape, 0);
    CtrlKey(KEY_END);
    Image image = LoadImageFromTexture(gui_state.buffer.texture);
    ImageFlipVertical(&image);
    float caret_x = lines_shape.x + GUI_GetFontSetup(font)->border * gui_state.scale + GUI_InputCaretX(lines, 29, font);
    float caret_y = TextTop() + GUI_InputCaretY(lines, 29, font) - ScrollY() + 8;
    Color bg      = GetImageColor(image, (int)(lines_shape.x + 250), (int)caret_y);
    TEST_Expect("scrolled caret drawn", !ColorIsEqual(GetImageColor(image, (int)caret_x, (int)caret_y), bg));
    UnloadImage(image);

    // Another input that gains focus starts unscrolled; a single-line input
    // never scrolls
    Focus(single, "abc", single_shape, 3);
    ExpectScroll("single", 0.0f);
    Key(KEY_ENTER);
    ExpectScroll("single enter", 0.0f);

    GUI_UnloadSetup(&gui_setup);
    GUI_UnloadState(&gui_state);
    CloseWindow();
    return TEST_FAILURES == 0 ? 0 : 1;
}
