// Tabs that do not fit their strip (GUI_TabStrip in a window): they are
// clipped to the strip and the window, a scrollbar over the strip shows
// where they are, the wheel over the strip scrolls the tabs and not the window, and
// a selected tab scrolls into view. Drawing the
// tab view leaves the caller's grid and style as they were, also after a
// switch, so the controls after it keep their place.
#define IMPLEMENT_ALL
#include "gui.h"
#include "tests/input.h"

#define WIN_ID 1
#define TAB_COUNT 8

static GUI_State    gui_state;
static GUI_Temp     gui_temp;
static int          selected        = 0;
static GUI_Tab      tab_list[TAB_COUNT];
static GUI_Tabs     tabs            = { &selected, TAB_COUNT, tab_list, 0, 0 };
static GUI_GridTemp grid_before;
static GUI_GridTemp grid_after;
static GUI_Opt      opt_before;
static GUI_Opt      opt_after;
static Rectangle    view_shape;
static GUI_Window   *window;

static bool SameColor(Color a, Color b) { return a.r == b.r && a.g == b.g && a.b == b.b; }

static void TallContents(void)
{
    GUI_GridForY(30);
    for (int i = 0; i < 20; i++) GUI_Text(GUI_MakeBox(GUI_GridNextY()), "row");
    GUI_SetFont(EGUI_Font_ShareTech);       // Style changed by the contents
}

static void Contents(GUI_Window *contents_window)
{
    (void)contents_window;
    GUI_GridForY(200);
    view_shape  = GUI_GridAt(0, 0);
    grid_before = gui_temp.grid;
    opt_before  = gui_temp.opt;
    GUI_TabView(GUI_MakeBox(view_shape), &tabs);
    grid_after  = gui_temp.grid;
    opt_after   = gui_temp.opt;
    GUI_GridNextY();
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

int main(void)
{
    InitArtWorkingDirectory();
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(800, 450, "GUI test: tabs that do not fit");
    SetTargetFPS(60);

    gui_state           = GUI_MakeStateDefault((Vector2){ 800, 450 });
    GUI_Setup gui_setup = GUI_LoadSetupDefault();
    gui_temp            = GUI_MakeTempDefault();
    GUI_SetContext(&gui_state, &gui_setup, &gui_temp);
    for (int i = 0; i < TAB_COUNT; i++)
        tab_list[i] = (GUI_Tab){ "A long label", NULL, TallContents };

    GUI_WindowOpt opt   = GUI_MakeWindowOpt(WIN_ID, Contents);
    opt.shape           = (Rectangle){ 100, 50, 360, 300 };
    window              = GUI_OpenWindowOpt(opt);
    Frame();
    Frame();

    // Clipped: nothing drawn right of the window
    Image image = LoadImageFromTexture(gui_state.buffer.texture);
    ImageFlipVertical(&image);
    Color right = GetImageColor(image, (int)(window->shape.x + window->shape.width + 20), (int)(view_shape.y + 10));
    UnloadImage(image);
    TEST_Expect("the tabs are clipped to the window", right.r == 0 && right.g == 0 && right.b == 0);

    // The grid and style after the view are the caller's
    TEST_Expect("the grid workspace is restored", grid_after.current_workspace.y == grid_before.current_workspace.y &&
        grid_after.vertical_size == grid_before.vertical_size && grid_after.vertical_count == grid_before.vertical_count &&
        grid_after.current_scroll == grid_before.current_scroll);
    TEST_Expect("the style is restored", opt_after.font == opt_before.font && opt_after.colors == opt_before.colors);
    TEST_Expect("taller contents grow the caller's grid", grid_after.used_height > grid_before.used_height);

    // A horizontal scrollbar over the top of the strip: a dark track and a
    // light thumb at the start
    float strip_h   = GUI_TabStripHeight(GUI_GetFont());
    GUI_ThemeColors colors = GUI_GetThemeColors(EGUI_ThemeColor_Gray);
    float border    = SnapFloat(GUI_GetFontSetup(GUI_GetFont())->border * gui_state.scale);
    float thumb_y   = view_shape.y + border * 1.5f;
    float track_y   = view_shape.y + border * 0.5f;
    Vector2 first   = { view_shape.x + border, thumb_y };
    Vector2 last    = { window->workspace.x + window->workspace.width - border * 2, thumb_y };
    image = LoadImageFromTexture(gui_state.buffer.texture);
    ImageFlipVertical(&image);
    Color at_first  = GetImageColor(image, (int)first.x, (int)first.y);
    Color at_last   = GetImageColor(image, (int)last.x, (int)last.y);
    Color at_track  = GetImageColor(image, (int)last.x, (int)track_y);
    UnloadImage(image);
    TEST_Expect("a scrollbar over the strip, its thumb at the start", SameColor(at_first, colors.tx_color_0) &&
        SameColor(at_last, colors.bg_color_2) && SameColor(at_track, colors.bg_color_2));

    // The wheel over the strip scrolls the tabs, not the window
    Vector2 strip   = { view_shape.x + 100, view_shape.y + strip_h / 2 };
    TEST_Wheel(strip, -1.0f);       Frame();
    TEST_Expect("the wheel scrolls the tabs", tabs.scroll > 0);
    TEST_Expect("and not the window", window->scroll_offset == 0);
    for (int i = 0; i < 50; i++) { TEST_Wheel(strip, -1.0f); Frame(); }
    float max_scroll = tabs.scroll;
    TEST_Wheel(strip, -1.0f);       Frame();
    TEST_Expect("the scroll stops at the last tab", tabs.scroll == max_scroll && max_scroll > 0);
    image = LoadImageFromTexture(gui_state.buffer.texture);
    ImageFlipVertical(&image);
    at_first        = GetImageColor(image, (int)first.x, (int)first.y);
    at_last         = GetImageColor(image, (int)last.x, (int)last.y);
    UnloadImage(image);
    TEST_Expect("the thumb at the end", SameColor(at_first, colors.bg_color_2) && SameColor(at_last, colors.tx_color_0));

    // A selected tab scrolls into view
    for (int i = 0; i < 50; i++) { TEST_Wheel(strip, 1.0f); Frame(); }
    TEST_Expect("scrolled back to the first tab", tabs.scroll == 0);
    selected = TAB_COUNT - 1;
    Frame();
    TEST_Expect("the selected last tab is in view", tabs.scroll == max_scroll);
    TEST_Expect("the grid is restored after a switch", grid_after.current_workspace.y == grid_before.current_workspace.y &&
        grid_after.vertical_count == grid_before.vertical_count && grid_after.current_scroll == grid_before.current_scroll);
    TEST_Expect("the style is restored after a switch", opt_after.font == opt_before.font);

    GUI_UnloadSetup(&gui_setup);
    GUI_UnloadState(&gui_state);
    CloseWindow();
    return TEST_FAILURES == 0 ? 0 : 1;
}
