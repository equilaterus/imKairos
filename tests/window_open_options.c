// GUI_OpenWindowOpt opens a window from a GUI_WindowOpt: GUI_MakeWindowOpt
// fills the defaults, so a caller sets only what it needs, including the
// initial shape. GUI_OpenWindow opens the same window as before. Opening an
// id that is already open returns that window unchanged.
#define IMPLEMENT_ALL
#include "gui.h"
#include "tests/input.h"

#define WIN_OLD 1
#define WIN_NEW 2
#define WIN_MIN 3
#define WIN_SHAPE 4

static GUI_State    gui_state;
static GUI_Temp     gui_temp;
static int          contents_calls[5];      // By window id

static void Contents(GUI_Window *window)
{
    contents_calls[window->id]++;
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

static bool SameRect(Rectangle a, Rectangle b)
{
    return a.x == b.x && a.y == b.y && a.width == b.width && a.height == b.height;
}

int main(void)
{
    InitArtWorkingDirectory();
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(800, 450, "GUI test: open a window from options");
    SetTargetFPS(60);

    gui_state           = GUI_MakeStateDefault((Vector2){ 800, 450 });
    GUI_Setup gui_setup = GUI_LoadSetupDefault();
    gui_temp            = GUI_MakeTempDefault();
    GUI_SetContext(&gui_state, &gui_setup, &gui_temp);
    Texture2D *icon     = &GUI_GetIcons()->CloseSmall;

    // The old and the new API open equivalent windows
    GUI_Window *old_window = GUI_OpenWindow(WIN_OLD, "Old", EGUI_ThemeColor_Red, icon, false, Contents);
    GUI_WindowOpt opt   = GUI_MakeWindowOpt(WIN_NEW, Contents);
    opt.title           = "Old";
    opt.colors          = EGUI_ThemeColor_Red;
    opt.icon            = icon;
    opt.focused_face    = false;
    GUI_Window *new_window = GUI_OpenWindowOpt(opt);
    TEST_Expect("both windows open", old_window != NULL && new_window != NULL && old_window != new_window);
    TEST_Expect("same title", new_window->title == old_window->title);
    TEST_Expect("same colors", new_window->colors == old_window->colors);
    TEST_Expect("same icon", new_window->icon == old_window->icon);
    TEST_Expect("same face", new_window->focused_face == old_window->focused_face);
    TEST_Expect("same contents", new_window->contents == old_window->contents);
    TEST_Expect("same shape", SameRect(new_window->shape, old_window->shape));
    TEST_Expect("the old API keeps the minimum shape", SameRect(old_window->shape, GUI_MIN_WIN_RECT));

    // Only the id and contents: the defaults
    GUI_Window *min_window = GUI_OpenWindowOpt(GUI_MakeWindowOpt(WIN_MIN, Contents));
    TEST_Expect("default window opens", min_window != NULL && min_window->id == WIN_MIN);
    TEST_ExpectString("default title is empty", min_window->title, "");
    TEST_Expect("default colors are gray", min_window->colors == EGUI_ThemeColor_Gray);
    TEST_Expect("default icon is none", min_window->icon == NULL);
    TEST_Expect("default face is shown", min_window->focused_face);
    TEST_Expect("default shape is the minimum", SameRect(min_window->shape, GUI_MIN_WIN_RECT));

    // With an initial shape
    opt                 = GUI_MakeWindowOpt(WIN_SHAPE, Contents);
    opt.shape           = (Rectangle){ 300, 100, 400, 300 };
    GUI_Window *shape_window = GUI_OpenWindowOpt(opt);
    TEST_Expect("the initial shape applies", SameRect(shape_window->shape, opt.shape));

    // Every window draws and runs its contents
    Frame();
    Frame();
    TEST_Expect("the windows run their contents", contents_calls[WIN_OLD] > 0 &&
        contents_calls[WIN_NEW] > 0 && contents_calls[WIN_MIN] > 0 && contents_calls[WIN_SHAPE] > 0);

    // An id already open: the same window, unchanged
    Rectangle shape     = shape_window->shape;
    opt.shape           = (Rectangle){ 0, 0, 500, 400 };
    opt.title           = "Again";
    GUI_Window *again   = GUI_OpenWindowOpt(opt);
    TEST_Expect("an open id returns its window", again == shape_window);
    TEST_Expect("an open id keeps its shape", SameRect(again->shape, shape));
    TEST_ExpectString("an open id keeps its title", again->title, "");

    GUI_UnloadSetup(&gui_setup);
    GUI_UnloadState(&gui_state);
    CloseWindow();
    return TEST_FAILURES == 0 ? 0 : 1;
}
