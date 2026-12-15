// A focused input keeps its horizontal scroll between frames (task 022): it
// only scrolls when the caret leaves the middle 80% of the visible width, so
// a long text is navigated to both ends without jumps. The caret stays
// visible after keys, mouse drags, typing, pasting and resizing, and clicks
// land on the glyph drawn under the mouse. Refocused, it keeps its scroll.
#define IDE_SYNTAX_HL 0
#define IMPLEMENT_ALL 1
#define STB_TRUETYPE_IMPLEMENTATION
#include "3rd/stb_truetype.h"
#include "global.h"
#include "gui.h"
#include "tests/input.h"

#define TEXT "0123456789012345678901234567890123456789"     // 40 bytes
static char         text[64]    = TEXT;
static Rectangle    shape       = { 40, 40, 120, 30 };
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

static void Key(int key) { TEST_Key(key); Frame(); }

static float Scroll(void)   { return gui_temp.focus_status.scroll_x; }
static int   Caret(void)    { return gui_temp.focus_status.blink_cursor; }

static float VisibleWidth(void)
{
    return shape.width - 2 * GUI_GetFontSetup(EGUI_Font_Default)->border;
}

// The whole caret is drawn inside the input.
static bool IsVisible(void)
{
    float x  = GUI_InputCaretX(text, Caret(), EGUI_Font_Default) - Scroll();
    float w  = GUI_GetFontSetup(EGUI_Font_Default)->blink_size.x;
    return x >= 0 && x + w <= VisibleWidth();
}

static void ExpectVisible(const char *name)
{
    float x  = GUI_InputCaretX(text, Caret(), EGUI_Font_Default) - Scroll();
    char  what[128];
    snprintf(what, sizeof(what), "%s: caret %d at x %.1f of %.1f", name, Caret(), x, VisibleWidth());
    TEST_Expect(what, IsVisible());
}

static void ExpectScroll(const char *name, bool ok)
{
    char what[128];
    snprintf(what, sizeof(what), "%s: scroll %.1f", name, Scroll());
    TEST_Expect(what, ok);
}

// Moves the caret with `key` until it stops, checking that it stays visible,
// that the text never moves more than one glyph per step and how many steps
// kept the scroll.
static int Walk(const char *name, int key)
{
    float glyph     = GUI_InputCaretX(text, 2, EGUI_Font_Default) - GUI_InputCaretX(text, 1, EGUI_Font_Default);   // With spacing
    int   still     = 0;
    bool  visible   = true;
    bool  smooth    = true;
    for (int step = 0; step < 60; step++) {
        int   caret  = Caret();
        float scroll = Scroll();
        Key(key);
        if (Caret() == caret) break;
        visible = visible && IsVisible();
        smooth  = smooth && fabsf(Scroll() - scroll) <= glyph + 0.01f;
        if (Scroll() == scroll) still++;
    }
    char what[96];
    snprintf(what, sizeof(what), "%s: caret always visible", name);
    TEST_Expect(what, visible);
    snprintf(what, sizeof(what), "%s: no jumps", name);
    TEST_Expect(what, smooth);
    return still;
}

// Presses at `x` and holds the button still for a while. A click near an
// edge scrolls once (`scrolls`), but the text that moves under the still
// mouse is not selected and the scroll does not run on.
static void HoldClick(const char *name, float x, bool scrolls)
{
    float before = Scroll();
    TEST_Click((Vector2){ x, shape.y + 15 });
    TEST_Drag((Vector2){ x, shape.y + 15 });
    Frame();
    int   caret  = Caret();
    float scroll = Scroll();
    for (int i = 0; i < 30; i++) Frame();
    TEST_Release(); Frame();
    char what[160];
    snprintf(what, sizeof(what), "%s: scroll %.1f (was %.1f, then %.1f), anchor %d caret %d (clicked %d)",
        name, Scroll(), before, scroll, gui_temp.focus_status.select_anchor, Caret(), caret);
    TEST_Expect(what, (scroll != before) == scrolls && Scroll() == scroll &&
        Caret() == caret && gui_temp.focus_status.select_anchor == caret);
    ExpectVisible(name);
}

int main(void)
{
    InitArtWorkingDirectory();
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(800, 450, "GUI test: input horizontal scroll");
    SetTargetFPS(60);

    gui_state           = GUI_MakeStateDefault((Vector2){ 800, 450 });
    GUI_Setup gui_setup = GUI_LoadSetupDefault();
    gui_temp            = GUI_MakeTempDefault();
    GUI_SetContext(&gui_state, &gui_setup, &gui_temp);

    TEST_Click((Vector2){ shape.x + 5, shape.y + 15 }); Frame();
    ExpectScroll("focused at the start", Scroll() == 0);

    // End, then back to the start one codepoint at a time
    Key(KEY_END);
    ExpectVisible("End");
    float end_scroll = Scroll();
    ExpectScroll("End scrolls", end_scroll > 0);
    Key(KEY_LEFT);
    ExpectScroll("Left from the end keeps the scroll", Scroll() == end_scroll);
    int still = Walk("Left to the start", KEY_LEFT);
    TEST_Expect("Left moves the caret before the text", still >= 8);
    ExpectScroll("at the start", Caret() == 0 && Scroll() == 0);

    // And forward to the end
    still = Walk("Right to the end", KEY_RIGHT);
    TEST_Expect("Right moves the caret before the text", still >= 8);
    ExpectScroll("back at the end", Caret() == 40 && Scroll() == end_scroll);

    // A click lands on the glyph drawn under the mouse
    for (int i = 0; i < 5; i++) Key(KEY_LEFT);
    float inner_x = shape.x + GUI_GetFontSetup(EGUI_Font_Default)->border;
    float x       = inner_x + GUI_InputCaretX(text, 33, EGUI_Font_Default) - Scroll() + 1;
    TEST_Click((Vector2){ x, shape.y + 15 }); Frame();
    TEST_Expect("click on the drawn boundary 33", Caret() == 33);

    // A click near an edge scrolls once; holding it still does not select
    Key(KEY_HOME);
    HoldClick("hold near the right edge", inner_x + VisibleWidth() - 3, true);
    HoldClick("hold in the middle", inner_x + VisibleWidth() / 2, false);
    Key(KEY_END);
    HoldClick("hold near the left edge", inner_x + 3, true);

    // Clicking again and again near an edge walks the text to that end
    // (alternating 6 px apart, so no two clicks make a double click)
    Key(KEY_HOME);
    for (int i = 0; i < 40; i++) {
        TEST_Click((Vector2){ inner_x + VisibleWidth() - 3 - (i % 2) * 6, shape.y + 15 }); Frame();
    }
    TEST_Expect("clicks near the right edge reach the end", Caret() == 40 && Scroll() == end_scroll);
    for (int i = 0; i < 40; i++) {
        TEST_Click((Vector2){ inner_x + 3 + (i % 2) * 6, shape.y + 15 }); Frame();
    }
    TEST_Expect("clicks near the left edge reach the start", Caret() == 0 && Scroll() == 0);
    TEST_Expect("clicks do not select", gui_temp.focus_status.select_anchor == Caret());

    // Dragging past the right edge scrolls to the end
    Key(KEY_HOME);
    TEST_Click((Vector2){ shape.x + 5, shape.y + 15 }); Frame();
    TEST_Drag((Vector2){ shape.x + shape.width + 30, shape.y + 15 });
    for (int i = 0; i < 60; i++) Frame();
    TEST_Release(); Frame();
    ExpectVisible("drag past the right");
    TEST_Expect("drag reaches the end", Caret() == 40);

    // Typing and pasting keep the caret visible
    Key(KEY_HOME);
    TEST_SetClipboard("abcdefghijklmnopqrst");
    TEST_HoldKey(KEY_LEFT_CONTROL); Key(KEY_V); TEST_ReleaseKeys();
    ExpectVisible("paste at the start");
    TEST_Expect("paste moved the caret", Caret() == 20);
    Key(KEY_END);
    TEST_Type("xyz"); Frame();
    ExpectVisible("typing at the end");
    float typed_end = Scroll();

    // Erasing does not leave space after the text
    TEST_Key(KEY_BACKSPACE); Frame();
    TEST_Key(KEY_BACKSPACE); Frame();
    ExpectScroll("Backspace at the end scrolls back", Scroll() < typed_end);
    ExpectVisible("Backspace at the end");

    // Resizing while scrolled
    strcpy(text, TEXT);
    Key(KEY_END);
    shape.width = 80;   Frame();
    ExpectVisible("narrower input");
    shape.width = 500;  Frame();
    ExpectScroll("wide enough for the text", Scroll() == 0);
    ExpectVisible("wider input");
    shape.width = 120;  Frame();
    ExpectVisible("narrow again");

    // Refocused, the input keeps the scroll it had (task 16-C): a click at its
    // left edge lands on the glyph drawn there, not on the first one
    float kept = Scroll();
    TEST_Click((Vector2){ 10, 400 }); Frame();
    TEST_Click((Vector2){ shape.x + 5, shape.y + 15 }); Frame();
    ExpectScroll("refocused input keeps its scroll", kept > 0 && Scroll() > 0 && Caret() > 0);

    GUI_UnloadSetup(&gui_setup);
    GUI_UnloadState(&gui_state);
    CloseWindow();
    return TEST_FAILURES == 0 ? 0 : 1;
}
