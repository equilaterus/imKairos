// Clicking an input places the caret on the visually nearest side of the
// clicked glyph, on a codepoint boundary (task 015). Checked with the default
// font (Unifont, multibyte text), raylib's built-in font (EGUI_Font_GUI) and
// ShareTech (atlas), at GUI scale 1 and 2,
// clicking before, inside and after the text, also on an input already
// focused and scrolled to the end of a long text.
#define IMPLEMENT_ALL
#include "gui.h"
#include "tests/input.h"

static GUI_State    gui_state;
static GUI_Setup    gui_setup;
static GUI_Temp     gui_temp;
static char         text[32];
static EGUI_Font    font;
static Rectangle    shape = { 40, 40, 600, 0 };

static void Frame(void)
{
    BeginTextureMode(gui_state.buffer);
    ClearBackground(BLACK);
    GUI_BeginDraw(EGUI_Cursor_Default);
        GUI_Box box  = GUI_MakeBox(shape);
        box.opt.font = font;
        GUI_Input(box, text, text, sizeof(text), EGUI_Input_Text);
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

// Screen x where the text drawn by the input reaches byte `offset`:
// the draw origin of GUI_DrawAdjustedTextEx plus the measured prefix.
static float EdgeX(int offset)
{
    GUI_FontSetup *font_setup = GUI_GetFontSetup(font);
    float scale = gui_state.scale;
    char prefix[32] = { 0 };
    memcpy(prefix, text, (size_t)offset);
    float width = offset > 0 ? GUI_MeasureText(prefix, font, scale).x : 0.0f;
    return shape.x + font_setup->border * scale + font_setup->delta.x * scale + width;
}

// Unfocuses the input, then clicks it at `x` and returns the caret.
static int ClickAt(float x)
{
    TEST_Click((Vector2){ 10, 400 });                           Frame();
    TEST_Click((Vector2){ x, shape.y + shape.height / 2 });     Frame();
    return gui_temp.focus_status.blink_cursor;
}

static void ExpectCaret(const char *when, const char *what, int actual, int expected)
{
    char name[128];
    snprintf(name, sizeof(name), "%s, %s: caret %d (expected %d)", when, what, actual, expected);
    TEST_Expect(name, actual == expected);
}

// Clicks before the text, at 25% and 75% of every glyph and after the text.
static void CheckClicks(const char *when, const char *value, EGUI_Font value_font, float scale)
{
    strcpy(text, value);
    font            = value_font;
    gui_state.scale = scale;
    shape.height    = GUI_GetFontSetup(font)->default_height * scale;
    int size        = StringSize(text);

    ExpectCaret(when, "before the text", ClickAt(shape.x + 1), 0);
    for (int start = 0; start < size; ) {
        int   end   = GUI_Utf8Next(text, size, start);
        float left  = EdgeX(start);
        float right = EdgeX(end);
        char  what[64];
        snprintf(what, sizeof(what), "left part of glyph at %d", start);
        ExpectCaret(when, what, ClickAt(left + (right - left) * 0.25f), start);
        snprintf(what, sizeof(what), "right part of glyph at %d", start);
        ExpectCaret(when, what, ClickAt(left + (right - left) * 0.75f), end);
        start = end;
    }
    ExpectCaret(when, "after the text", ClickAt(EdgeX(size) + 20), size);
}

// Focuses the input, moves the caret to the end (so it scrolls), then clicks
// it at `x` without unfocusing it and returns the caret.
static int ClickScrolledAt(float x)
{
    TEST_Click((Vector2){ 10, 400 });                           Frame();
    TEST_Click((Vector2){ shape.x + 1, shape.y + 1 });          Frame();
    TEST_Key(KEY_END);                                          Frame();
    TEST_Click((Vector2){ x, shape.y + shape.height / 2 });     Frame();
    return gui_temp.focus_status.blink_cursor;
}

// Clicks every visible glyph of a text wider than the input while it is
// scrolled to the end.
static void CheckScrolledClicks(const char *when, EGUI_Font value_font, float scale)
{
    strcpy(text, "0123456789012345678901234567");
    font            = value_font;
    gui_state.scale = scale;
    shape.width     = 120 * scale;
    shape.height    = GUI_GetFontSetup(font)->default_height * scale;
    int   size      = StringSize(text);
    float scroll    = GUI_InputScrollX(shape, text, size, 0, 0.1f, 0.1f, font);
    float inner_x   = shape.x + GUI_GetFontSetup(font)->border * scale;
    TEST_Expect("text is scrolled", scroll > 0);

    for (int start = 0; start < size; start++) {
        float left  = EdgeX(start) - scroll;
        float right = EdgeX(start + 1) - scroll;
        if (left < inner_x) continue;
        char  what[64];
        snprintf(what, sizeof(what), "scrolled, left part of glyph at %d", start);
        ExpectCaret(when, what, ClickScrolledAt(left + (right - left) * 0.25f), start);
        snprintf(what, sizeof(what), "scrolled, right part of glyph at %d", start);
        ExpectCaret(when, what, ClickScrolledAt(left + (right - left) * 0.75f), start + 1);
    }
    shape.width = 600;
}

int main(void)
{
    InitArtWorkingDirectory();
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(800, 450, "GUI test: input hit testing");
    SetTargetFPS(60);

    gui_state = GUI_MakeStateDefault((Vector2){ 800, 450 });
    gui_setup = GUI_LoadSetupDefault();
    gui_temp  = GUI_MakeTempDefault();
    GUI_SetContext(&gui_state, &gui_setup, &gui_temp);

    // "a", "ñ" (2 bytes), "€" (3 bytes), "W", "i"
    const char *utf8 = "a\xC3\xB1\xE2\x82\xAC" "Wi";
    CheckClicks("Unifont x1",   utf8,   EGUI_Font_Default,   1.0f);
    CheckClicks("Unifont x2",   utf8,   EGUI_Font_Default,   2.0f);
    CheckClicks("raylib x1",    "WiWm", EGUI_Font_GUI,       1.0f);
    CheckClicks("raylib x2",    "WiWm", EGUI_Font_GUI,       2.0f);
    CheckClicks("ShareTech x1", "WiWm", EGUI_Font_ShareTech, 1.0f);
    CheckClicks("ShareTech x2", "WiWm", EGUI_Font_ShareTech, 2.0f);
    CheckScrolledClicks("Unifont x1",   EGUI_Font_Default,   1.0f);
    CheckScrolledClicks("Unifont x2",   EGUI_Font_Default,   2.0f);
    CheckScrolledClicks("ShareTech x1", EGUI_Font_ShareTech, 1.0f);

    GUI_UnloadSetup(&gui_setup);
    GUI_UnloadState(&gui_state);
    CloseWindow();
    return TEST_FAILURES == 0 ? 0 : 1;
}
