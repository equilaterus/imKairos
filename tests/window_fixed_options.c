// Window options for a fixed window: no_close and no_menu hide the close
// button and the menu arrow (a click there does nothing), no_move ignores a
// drag on the title and no_resize a drag on the bottom edge and a double
// click on the title. no_title hides the title bar: the workspace starts at
// the top, with no buttons nor a handle to move it. The program still moves,
// resizes and maximizes it.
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

static Vector2 Center(Rectangle r)      { return (Vector2){ r.x + r.width / 2, r.y + r.height / 2 }; }

// Presses at `from`, drags to `to` and releases
static void Drag(Vector2 from, Vector2 to)
{
    TEST_IN.mouse = from;
    Frame();
    Click(from);
    TEST_Drag(to);
    Frame();
    Frame();
    TEST_Release();
    Frame();
}

int main(void)
{
    InitArtWorkingDirectory();
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(800, 450, "GUI test: fixed window options");
    SetTargetFPS(60);

    gui_state           = GUI_MakeStateDefault((Vector2){ 800, 450 });
    GUI_Setup gui_setup = GUI_LoadSetupDefault();
    gui_temp            = GUI_MakeTempDefault();
    GUI_SetContext(&gui_state, &gui_setup, &gui_temp);

    // By default, every option is off
    GUI_WindowOpt opt   = GUI_MakeWindowOpt(WIN_ID, Contents);
    TEST_Expect("defaults: all off", !opt.no_close && !opt.no_menu && !opt.no_move && !opt.no_resize && !opt.no_title);

    Rectangle shape     = { 100, 80, 400, 260 };
    opt.title           = "Fixed";
    opt.shape           = shape;
    opt.no_close        = true;
    opt.no_menu         = true;
    opt.no_move         = true;
    opt.no_resize       = true;
    GUI_Window *window  = GUI_OpenWindowOpt(opt);
    Frame();
    Frame();
    TEST_Expect("options copied", window->no_close && window->no_menu && window->no_move && window->no_resize);

    // The buttons are not there
    Click(Center(GUI_GetWindowButton(window->shape, EGUI_WindowButton_Close)));
    Frame();
    TEST_Expect("no_close: still open", GUI_GetWindow(WIN_ID) == window && window->id == WIN_ID);
    Click(Center(GUI_GetWindowButton(window->shape, EGUI_WindowButton_Menu)));
    Frame();
    TEST_Expect("no_menu: no menu", !GUI_OverlayOpenedBy(window));

    // The user does not move it, resize it nor maximize it
    Vector2 title = { shape.x + 60, shape.y + 15 };
    Drag(title, (Vector2){ title.x + 50, title.y + 40 });
    TEST_Expect("no_move: drag on the title", SameRect(window->shape, shape));
    Vector2 corner = { shape.x + shape.width - 10, shape.y + shape.height - 2 };
    Drag(corner, (Vector2){ corner.x + 60, corner.y + 30 });
    TEST_Expect("no_resize: drag on the bottom", SameRect(window->shape, shape));
    TEST_IN.mouse = corner;
    Frame();
    TEST_Expect("no_resize: no resize cursor", gui_temp.cursor != EGUI_Cursor_Resize);
    for (int i = 0; i < 30; i++) Frame();      // Past the double-click window (0.4 s of the tests' clock)
    Click(title);
    Frame();        // Released between the clicks
    Click(title);
    Frame();
    TEST_Expect("no_resize: double click does not maximize", !window->maximized && SameRect(window->shape, shape));

    // The program does
    Rectangle moved = { 200, 100, 340, 250 };
    window->shape   = moved;
    Frame();
    TEST_Expect("API: shape", SameRect(window->shape, moved));
    GUI_MaximizeWindow(WIN_ID);
    Frame();
    TEST_Expect("API: maximize", window->maximized && SameRect(window->shape, limits));
    GUI_RemoveWindow(WIN_ID);
    TEST_Expect("API: close", GUI_GetWindow(WIN_ID) == NULL);

    // Without the options, the same window moves and closes
    opt.no_close = opt.no_menu = opt.no_move = opt.no_resize = false;
    window = GUI_OpenWindowOpt(opt);
    Frame();
    Frame();
    Drag(title, (Vector2){ title.x + 50, title.y + 40 });
    TEST_Expect("default: drag moves", !SameRect(window->shape, shape));
    float titled_y = window->workspace.y - window->shape.y;
    Click(Center(GUI_GetWindowButton(window->shape, EGUI_WindowButton_Close)));
    TEST_Expect("default: close button", GUI_GetWindow(WIN_ID) == NULL);

    // No title bar: the workspace takes its place; no buttons, no move
    opt.no_title    = true;
    window          = GUI_OpenWindowOpt(opt);
    Frame();
    Frame();
    TEST_Expect("no_title: copied", window->no_title);
    TEST_Expect("no_title: workspace at the top", window->workspace.y - window->shape.y < titled_y / 2);
    Click(Center(GUI_GetWindowButton(window->shape, EGUI_WindowButton_Close)));
    Frame();
    TEST_Expect("no_title: no close button", GUI_GetWindow(WIN_ID) == window && window->id == WIN_ID);
    Click(Center(GUI_GetWindowButton(window->shape, EGUI_WindowButton_Menu)));
    Frame();
    TEST_Expect("no_title: no menu", !GUI_OverlayOpenedBy(window));
    Drag(title, (Vector2){ title.x + 50, title.y + 40 });
    TEST_Expect("no_title: no move", SameRect(window->shape, shape));
    GUI_RemoveWindow(WIN_ID);

    GUI_UnloadSetup(&gui_setup);
    GUI_UnloadState(&gui_state);
    CloseWindow();
    return TEST_FAILURES == 0 ? 0 : 1;
}
