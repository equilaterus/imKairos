// The title panel of a window: left of close, the menu button opens the
// window menu under it, with Minimize (hides the window) and Maximize (fills the limits),
// which is Unmaximize when maximized; the arrow again closes it. A double
// click on the title maximizes or unmaximizes; a maximized window does not
// move nor resize.
#define IDE_SYNTAX_HL 0
#define IMPLEMENT_ALL 1
#define STB_TRUETYPE_IMPLEMENTATION
#include "3rd/stb_truetype.h"
#include "global.h"
#include "gui.h"
#include "tests/input.h"

#define WIN_ID 1

static GUI_State    gui_state;
static GUI_Temp     gui_temp;
static Rectangle    limits          = { 0, 40, 800, 370 };

static void Contents(GUI_Window *window)
{
    (void)window;
}

static void Frame(void)
{
    BeginTextureMode(gui_state.buffer);
    ClearBackground(BLACK);
    GUI_BeginDraw(EGUI_Cursor_Default);
    GUI_ResetStyleDefaults();
        GUI_UpdateAndDrawWindows(limits);
    GUI_EndDraw();
    EndTextureMode();

    BeginDrawing();
        ClearBackground(BLACK);
    EndDrawing();
    TEST_EndFrame();
}

static void Click(Vector2 position)     { TEST_Click(position); Frame(); }

static bool SameRect(Rectangle a, Rectangle b)
{
    return a.x == b.x && a.y == b.y && a.width == b.width && a.height == b.height;
}

// Center of a button of the title panel
static Vector2 PanelButton(GUI_Window *window, EGUI_WindowButton which)
{
    Rectangle button = GUI_GetWindowButton(window->shape, which);
    return (Vector2){ button.x + button.width / 2, button.y + button.height / 2 };
}

// Opens the window menu with the arrow (its items are drawn from the next
// frame) and clicks item `row` (0: Minimize, 1: Maximize/Unmaximize)
static void MenuItem(GUI_Window *window, int row)
{
    Click(PanelButton(window, EGUI_WindowButton_Menu));
    Frame();
    Rectangle menu  = gui_temp.overlays[EGUI_Overlay_ButtonMenu].final_shape;
    float row_h     = menu.height / 2;
    Click((Vector2){ menu.x + menu.width / 2, menu.y + row_h * row + row_h / 2 });
    Frame();
}

int main(void)
{
    InitArtWorkingDirectory();
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(800, 450, "GUI test: window title buttons");
    SetTargetFPS(60);

    gui_state           = GUI_MakeStateDefault((Vector2){ 800, 450 });
    GUI_Setup gui_setup = GUI_LoadSetupDefault();
    gui_temp            = GUI_MakeTempDefault();
    GUI_SetContext(&gui_state, &gui_setup, &gui_temp);

    Rectangle shape     = { 100, 80, 400, 260 };
    GUI_WindowOpt opt   = GUI_MakeWindowOpt(WIN_ID, Contents);
    opt.title           = "Window";
    opt.shape           = shape;
    GUI_Window *window  = GUI_OpenWindowOpt(opt);
    Frame();
    Frame();

    // The arrow opens the menu under it, and closes it
    Click(PanelButton(window, EGUI_WindowButton_Menu));
    Frame();
    Rectangle menu = gui_temp.overlays[EGUI_Overlay_ButtonMenu].final_shape;
    TEST_Expect("arrow: menu open", GUI_OverlayOpenedBy(window) && menu.height > 0);
    TEST_Expect("menu under the arrow", menu.y >= PanelButton(window, EGUI_WindowButton_Menu).y);
    Click(PanelButton(window, EGUI_WindowButton_Menu));
    TEST_Expect("arrow again: menu closed", !GUI_OverlayOpenedBy(window));

    // Minimize
    MenuItem(window, 0);
    TEST_Expect("Minimize", window->minimized && !GUI_OverlayOpenedBy(window));
    GUI_RestoreWindow(WIN_ID);
    Frame();
    TEST_Expect("restored with its shape", !window->minimized && SameRect(window->shape, shape));

    // Maximize, then Unmaximize
    MenuItem(window, 1);
    TEST_Expect("Maximize", window->maximized && SameRect(window->shape, limits));
    MenuItem(window, 1);
    TEST_Expect("Unmaximize", !window->maximized && SameRect(window->shape, shape));

    // Double click on the title (the mouse moves there first: a click that
    // starts a move takes the mouse's motion since the last frame)
    Vector2 title = { shape.x + 60, shape.y + 15 };
    TEST_IN.mouse = title;
    Frame();
    Click(title);
    Frame();        // Released between the clicks
    Click(title);
    Frame();
    TEST_Expect("double click maximizes", window->maximized && SameRect(window->shape, limits));

    // Maximized: a drag on the title does not move it
    title = (Vector2){ limits.x + 60, limits.y + 15 };
    TEST_IN.mouse = title;
    Frame();
    Click(title);
    TEST_Drag((Vector2){ title.x + 50, title.y + 40 });
    Frame();
    Frame();
    TEST_Release();
    Frame();
    TEST_Expect("maximized: no move", SameRect(window->shape, limits));

    // Double click again unmaximizes (after the double-click window, 0.4 s:
    // 30 frames of the tests' clock)
    for (int i = 0; i < 30; i++) Frame();
    Click(title);
    Frame();        // Released between the clicks
    Click(title);
    Frame();
    TEST_Expect("double click unmaximizes", !window->maximized && SameRect(window->shape, shape));

    // Close still works
    Click(PanelButton(window, EGUI_WindowButton_Close));
    TEST_Expect("close button", GUI_GetWindow(WIN_ID) == NULL);

    GUI_UnloadSetup(&gui_setup);
    GUI_UnloadState(&gui_state);
    CloseWindow();
    return TEST_FAILURES == 0 ? 0 : 1;
}
