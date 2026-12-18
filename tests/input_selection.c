// A focused input keeps a selection between an anchor and the caret
// (tasks 017–019 and Select All of 021). Dragging or Shift+click selects with
// the mouse, Shift+Left/Right/Home/End extend it, an unmodified arrow
// collapses it to its side, Ctrl+A selects everything and typing replaces it.
// Only the selected glyphs are highlighted for forward, backward, empty and
// full ranges.
#define IMPLEMENT_ALL
#include "gui.h"
#include "tests/input.h"

// "a" (0), "ñ" (1, 2 bytes), "b" (3), "€" (4, 3 bytes), "c" (7); 8 bytes
#define TEXT "a\xC3\xB1" "b\xE2\x82\xAC" "c"
static const int    starts[]    = { 0, 1, 3, 4, 7, 8 };   // Boundaries
static char         text[16]    = TEXT;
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

// Screen point just right of the caret at byte `offset` (text is not scrolled).
static Vector2 At(int offset)
{
    float border = GUI_GetFontSetup(EGUI_Font_Default)->border;
    return (Vector2){ shape.x + border + GUI_InputCaretX(text, offset, EGUI_Font_Default) + 1, shape.y + 15 };
}

static void Click(Vector2 position)         { TEST_Click(position); Frame(); }
static void Key(int key)                    { TEST_Key(key);        Frame(); }
static void ShiftKey(int key)
{
    TEST_HoldKey(KEY_LEFT_SHIFT);
    TEST_Key(key);
    Frame();
    TEST_ReleaseKeys();
}

// Presses at `from`, drags to `to` and releases.
static void Drag(Vector2 from, Vector2 to)
{
    Click(from);
    TEST_Drag(to);  Frame();
    TEST_Release(); Frame();
}

static void ExpectRange(const char *name, int anchor, int caret)
{
    GUI_FocusStatus *status = &gui_temp.focus_status;
    char what[128];
    snprintf(what, sizeof(what), "%s: anchor %d caret %d (expected %d %d)",
        name, status->select_anchor, status->blink_cursor, anchor, caret);
    TEST_Expect(what, status->select_anchor == anchor && status->blink_cursor == caret);
}

// Sets the selection, renders a frame with the caret hidden and returns the
// GUI buffer.
static Image Render(int anchor, int caret)
{
    gui_temp.focus_status.select_anchor = anchor;
    gui_temp.focus_status.blink_cursor  = caret;
    gui_temp.focus_status.blink_state   = false;
    gui_temp.focus_status.blink_timer   = 0.4f;
    Frame();
    return LoadImageFromTexture(gui_state.buffer.texture);
}

// Pixel at the top row of the glyph between boundaries i and i+1, where the
// selection is drawn and the glyphs have no ink.
static Color GlyphTop(Image image, int i)
{
    GUI_FontSetup *font_setup = GUI_GetFontSetup(EGUI_Font_Default);
    float left  = GUI_InputCaretX(text, starts[i],     EGUI_Font_Default);
    float right = GUI_InputCaretX(text, starts[i + 1], EGUI_Font_Default);
    int   x     = (int)(shape.x + font_setup->border + (left + right) / 2);
    int   y     = (int)(shape.y + font_setup->border + font_setup->blink_delta.y) + 1;
    return GetImageColor(image, x, image.height - 1 - y);   // Render textures are flipped
}

// Every glyph is highlighted exactly when it is inside [anchor, caret).
static void ExpectHighlight(const char *name, int anchor, int caret)
{
    Image plain    = Render(caret, caret);
    Image selected = Render(anchor, caret);
    int   from     = IntMin(anchor, caret);
    int   to       = IntMax(anchor, caret);
    for (int i = 0; i < 5; i++) {
        Color a       = GlyphTop(plain, i);
        Color b       = GlyphTop(selected, i);
        bool  changed = a.r != b.r || a.g != b.g || a.b != b.b;
        bool  inside  = starts[i] >= from && starts[i + 1] <= to;
        char  what[96];
        snprintf(what, sizeof(what), "%s: glyph at %d %s", name, starts[i],
            inside ? "highlighted" : "not highlighted");
        TEST_Expect(what, changed == inside);
    }
    UnloadImage(plain);
    UnloadImage(selected);
}

int main(void)
{
    InitArtWorkingDirectory();
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(800, 450, "GUI test: input selection");
    SetTargetFPS(60);

    gui_state           = GUI_MakeStateDefault((Vector2){ 800, 450 });
    GUI_Setup gui_setup = GUI_LoadSetupDefault();
    gui_temp            = GUI_MakeTempDefault();
    GUI_SetContext(&gui_state, &gui_setup, &gui_temp);

    Vector2 left_out  = { shape.x - 30,               shape.y + 15 };
    Vector2 right_out = { shape.x + shape.width + 30, shape.y + 15 };

    // Mouse
    Drag(At(1), At(7));             ExpectRange("drag forward",         1, 7);
    Drag(At(7), At(1));             ExpectRange("drag backward",        7, 1);
    Drag(At(1), right_out);         ExpectRange("drag past the right",  1, 8);
    Drag(At(4), left_out);          ExpectRange("drag past the left",   4, 0);
    Click(At(3));                   ExpectRange("click clears",         3, 3);
    TEST_HoldKey(KEY_LEFT_SHIFT);
    Click(At(7));                   ExpectRange("Shift+click extends",  3, 7);
    Click(At(1));                   ExpectRange("Shift+click again",    3, 1);
    TEST_ReleaseKeys();

    // Keyboard
    Click(At(4));
    ShiftKey(KEY_LEFT);             ExpectRange("Shift+Left",           4, 3);
    ShiftKey(KEY_RIGHT);            ExpectRange("Shift+Right to anchor", 4, 4);
    ShiftKey(KEY_RIGHT);            ExpectRange("Shift+Right crosses",  4, 7);
    ShiftKey(KEY_END);              ExpectRange("Shift+End",            4, 8);
    ShiftKey(KEY_HOME);             ExpectRange("Shift+Home",           4, 0);
    Key(KEY_RIGHT);                 ExpectRange("Right collapses to end",   4, 4);
    ShiftKey(KEY_RIGHT);
    ShiftKey(KEY_RIGHT);
    Key(KEY_LEFT);                  ExpectRange("Left collapses to start",  4, 4);
    ShiftKey(KEY_HOME);
    Key(KEY_END);                   ExpectRange("End collapses",        8, 8);

    // Select all, then edit
    TEST_HoldKey(KEY_LEFT_CONTROL);
    Key(KEY_A);                     ExpectRange("Ctrl+A",               0, 8);
    TEST_ReleaseKeys();
    TEST_Type("x");     Frame();    ExpectRange("typing replaces it",   1, 1);
    strcpy(text, TEXT);

    // Drawing
    ExpectHighlight("forward",  1, 7);
    ExpectHighlight("backward", 7, 1);
    ExpectHighlight("empty",    3, 3);
    ExpectHighlight("full",     0, 8);

    GUI_UnloadSetup(&gui_setup);
    GUI_UnloadState(&gui_state);
    CloseWindow();
    return TEST_FAILURES == 0 ? 0 : 1;
}
