// Mouse wheel and scrollbar of a multiline input: the wheel scrolls the
// focused input under the mouse, clamped to its text, without bringing the
// caret back until it moves; meanwhile the window that holds the input does
// not scroll, but it still does elsewhere or over an input whose text fits.
// Without focus, the wheel over a multiline input gives it the focus, with
// the caret under the mouse as a click, and scrolls it from where it was left
// (an input keeps its scroll without focus, task 16-C).
// A text taller than the input draws a scrollbar like the windows.
#define IDE_SYNTAX_HL 0
#define IMPLEMENT_ALL 1
#define STB_TRUETYPE_IMPLEMENTATION
#include "3rd/stb_truetype.h"
#include "global.h"
#include "gui.h"
#include "tests/input.h"

#define WIN_ID 1
// Line k starts at 3k; 29 bytes
#define PAGES "l0\nl1\nl2\nl3\nl4\nl5\nl6\nl7\nl8\nl9"
static char         lines[64];
static Rectangle    lines_shape     = { 140, 120, 300, 120 };
static GUI_State    gui_state;
static GUI_Temp     gui_temp;
static GUI_Window   *window;

// Taller than the window, so the window scrolls too
static void Contents(GUI_Window *contents_window)
{
    (void)contents_window;
    GUI_GridForY(800);
    GUI_GridNextY();
    GUI_Input(GUI_MakeBox(lines_shape), lines, lines, sizeof(lines), EGUI_Input_Multi);
}

static void Frame(void)
{
    BeginTextureMode(gui_state.buffer);
    ClearBackground(BLACK);
    GUI_BeginDraw(EGUI_Cursor_Default);
    GUI_ResetStyleDefaults();
        GUI_UpdateAndDrawWindows(GetScreenRect());
    GUI_EndDraw();
    EndTextureMode();

    BeginDrawing();
        ClearBackground(BLACK);
    EndDrawing();
    TEST_EndFrame();
}

static float ScrollY(void)  { return gui_temp.focus_status.scroll_y; }

static void ExpectFloat(const char *name, float actual, float expected)
{
    char what[128];
    snprintf(what, sizeof(what), "%s: %.1f (expected %.1f)", name, actual, expected);
    TEST_Expect(what, fabsf(actual - expected) < 0.01f);
}

// Pixel of the GUI buffer at `position`
static Color Pixel(float x, float y)
{
    Image image = LoadImageFromTexture(gui_state.buffer.texture);
    ImageFlipVertical(&image);
    Color color = GetImageColor(image, (int)x, (int)y);
    UnloadImage(image);
    return color;
}

int main(void)
{
    InitArtWorkingDirectory();
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(800, 450, "GUI test: multiline wheel and scrollbar");
    SetTargetFPS(60);

    gui_state           = GUI_MakeStateDefault((Vector2){ 800, 450 });
    GUI_Setup gui_setup = GUI_LoadSetupDefault();
    gui_temp            = GUI_MakeTempDefault();
    GUI_SetContext(&gui_state, &gui_setup, &gui_temp);

    window = GUI_OpenWindow(WIN_ID, "Window", EGUI_ThemeColor_Gray, NULL, true, Contents);
    window->shape = (Rectangle){ 100, 40, 400, 300 };
    strcpy(lines, PAGES);
    Frame();

    EGUI_Font       font        = gui_setup.font;   // Windows draw with it
    GUI_FontSetup   *setup      = GUI_GetFontSetup(font);
    float           scale       = gui_state.scale;
    float           text_h      = GUI_MeasureText("a", font, scale).y;
    float           visible_h   = lines_shape.height - (2.0f * setup->border + setup->delta.y) * scale;
    float           max_scroll  = GUI_InputCaretY(lines, 29, font) + text_h - visible_h;
    Vector2         over_input  = { lines_shape.x + 100, lines_shape.y + 60 };
    Vector2         over_window = { window->shape.x + 20, window->shape.y + 280 };

    // Focus the input, caret at the start
    TEST_Click(over_input);                 Frame();
    TEST_Key(KEY_HOME);                     Frame();
    TEST_HoldKey(KEY_LEFT_CONTROL); TEST_Key(KEY_HOME); Frame(); TEST_ReleaseKeys();
    ExpectFloat("starts unscrolled", ScrollY(), 0.0f);

    // The wheel scrolls the input, not the window
    TEST_Wheel(over_input, -1.0f);          Frame();
    ExpectFloat("wheel down", ScrollY(), GUI_SCROLL_SPEED);
    ExpectFloat("window does not scroll", window->scroll_offset, 0.0f);
    Frame();
    ExpectFloat("the caret does not bring it back", ScrollY(), GUI_SCROLL_SPEED);
    TEST_Wheel(over_input, -20.0f);         Frame();
    ExpectFloat("wheel stops at the last line", ScrollY(), max_scroll);
    TEST_Wheel(over_input, 1.0f);           Frame();
    ExpectFloat("wheel up", ScrollY(), max_scroll - GUI_SCROLL_SPEED);
    ExpectFloat("window still unscrolled", window->scroll_offset, 0.0f);

    // A wheel move in the frame the mouse enters the input does not reach
    // the window either
    TEST_IN.mouse = over_window;            Frame();
    float before  = ScrollY();
    TEST_Wheel(over_input, -1.0f);          Frame();
    ExpectFloat("wheel when entering the input", ScrollY(), before + GUI_SCROLL_SPEED);
    ExpectFloat("window unscrolled when entering", window->scroll_offset, 0.0f);

    // Moving the caret shows it again
    TEST_Key(KEY_DOWN);                     Frame();
    ExpectFloat("a caret move shows the caret", ScrollY(), GUI_InputCaretY(lines, 3, font));

    // Scrollbar: the thumb is drawn on the right of the input
    float thumb_x   = lines_shape.x + lines_shape.width - 2.5f * setup->border * scale;
    float inside_x  = lines_shape.x + lines_shape.width - 60;
    float thumb_y   = lines_shape.y + setup->border * scale
                      + (ScrollY() / (max_scroll + visible_h)) * (lines_shape.height - 2 * setup->border * scale) + 1;
    TEST_Expect("scrollbar thumb drawn",
        !ColorIsEqual(Pixel(thumb_x, thumb_y), Pixel(inside_x, thumb_y)));

    // Without focus, the wheel gives the input the focus and scrolls it from
    // the scroll it kept
    float kept_x    = gui_temp.focus_status.scroll_x;
    float kept_y    = ScrollY();
    float scrolled  = FloatMin(kept_y + GUI_SCROLL_SPEED, max_scroll);
    TEST_Click(over_window);                Frame();
    Frame();
    TEST_Expect("input unfocused", gui_temp.control_focus_ptr != lines);
    TEST_Wheel(over_input, -1.0f);          Frame();
    TEST_Expect("the wheel focuses the input", gui_temp.control_focus_ptr == lines);
    ExpectFloat("and scrolls it from where it was left", ScrollY(), scrolled);
    ExpectFloat("the window does not scroll with it", window->scroll_offset, 0.0f);
    Frame();
    TEST_Expect("the caret under the mouse", gui_temp.focus_status.blink_cursor ==
        GUI_InputHitTestMouse(lines_shape, lines, kept_x, kept_y, font));
    ExpectFloat("the caret does not bring it back", ScrollY(), scrolled);

    // Elsewhere in the window the wheel scrolls the window
    TEST_Wheel(over_window, -1.0f);         Frame();
    Frame();
    TEST_Wheel(over_window, -1.0f);         Frame();
    TEST_Expect("window scrolls elsewhere", window->scroll_offset > 0.0f);
    window->scroll_offset = 0.0f;

    // A text that fits: no scrollbar, and the wheel scrolls the window
    strcpy(lines, "short\ntext");
    TEST_Click(over_input);                 Frame();
    Frame();
    TEST_Expect("no scrollbar when the text fits",
        ColorIsEqual(Pixel(thumb_x, lines_shape.y + 10), Pixel(inside_x, lines_shape.y + 10)));
    TEST_Wheel(over_input, -1.0f);          Frame();
    ExpectFloat("input with fitting text does not scroll", ScrollY(), 0.0f);
    TEST_Expect("window scrolls over a fitting input", window->scroll_offset > 0.0f);

    GUI_UnloadSetup(&gui_setup);
    GUI_UnloadState(&gui_state);
    CloseWindow();
    return TEST_FAILURES == 0 ? 0 : 1;
}
