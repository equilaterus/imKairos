// The window manager (GUI_WindowManager), drawn inside its own window as in
// examples/smoke.c. Order lists the windows front to back but the manager's
// own; Front, Up, Down and Back move a window in the z-order, and the order
// shown follows each move. Each window still runs its contents once in the
// frame the manager reorders them. A click on a name selects the window
// shown in Properties, which brings it to the front, minimizes/restores,
// maximizes and closes it.
#define IMPLEMENT_ALL
#include "gui.h"
#include "tests/input.h"

#define WIN_A 1
#define WIN_B 2
#define WIN_C 3
#define WIN_M 4

static GUI_State                gui_state;
static GUI_Temp                 gui_temp;
static Rectangle                manager_box;    // As drawn, in the manager window
static Rectangle                limits      = { 0, 0, 800, 450 };
static int                      runs[5];        // Contents runs per window, last frame

static void Contents(GUI_Window *window)
{
    runs[window->id]++;
}

static void ManagerContents(GUI_Window *window)
{
    runs[window->id]++;
    GUI_GridForY(window->workspace.height);
    manager_box = GUI_GridNextY();
    GUI_WindowManager(GUI_MakeBox(manager_box));
}

static void Open(int id, const char *title, Rectangle shape, void (*contents)(GUI_Window*))
{
    GUI_WindowOpt opt   = GUI_MakeWindowOpt(id, contents);
    opt.title           = title;
    opt.shape           = shape;
    GUI_OpenWindowOpt(opt);
}

static void Frame(void)
{
    memset(runs, 0, sizeof(runs));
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

// Clicks without moving the window under it: the mouse goes there first
static bool once;   // Every window ran its contents once in the click's frame

static void Click(Vector2 position)
{
    TEST_IN.mouse = position;
    Frame();
    TEST_Click(position);
    Frame();
    once = runs[WIN_A] <= 1 && runs[WIN_B] <= 1 && runs[WIN_C] <= 1 && runs[WIN_M] == 1;
    Frame();
}

static float Border(void)   { return SnapFloat(GUI_GetFontSetup(GUI_GetFont())->border * gui_state.scale); }
static float RowH(void)     { return GUI_TabStripHeight(GUI_GetFont()); }

// Row `z` of Order (after its header row), column `col`: -1 the name, 0..3
// Front, Up, Down, Back (the name takes a third of the row, each move a sixth)
static Vector2 OrderAt(int z, int col)
{
    float x0    = manager_box.x + Border();
    float width = manager_box.width - Border() * 2;
    float y     = manager_box.y + RowH() + RowH() * (z + 1) + RowH() / 2;
    if (col < 0) return (Vector2){ x0 + 20, y };
    return (Vector2){ x0 + width * (2 + col) / 6 + width / 12, y };
}

// Tab `index` of the manager's strip (0: Order, 1: Properties)
static Vector2 TabAt(int index)
{
    float x = manager_box.x;
    for (int i = 0; i < index; i++)
    {
        GUI_Tab tab = { .label = i == 0 ? "Order" : "Properties" };
        x += GUI_TabWidth(&tab, RowH(), GUI_GetFont());
    }
    return (Vector2){ x + 20, manager_box.y + RowH() / 2 };
}

// Button `index` of the Properties row (0 Front, 1 Minimize, 2 Maximize, 3 Close)
static Vector2 PropertiesAt(int index)
{
    float x0    = manager_box.x + Border();
    float width = (manager_box.width - Border() * 2) / 4;
    return (Vector2){ x0 + width * index + width / 2, manager_box.y + RowH() + RowH() * 3 + RowH() / 2 };
}

static bool Order(int z0, int z1, int z2, int z3)
{
    return GUI_GetWindowZ(z0) == 0 && GUI_GetWindowZ(z1) == 1 && GUI_GetWindowZ(z2) == 2 && GUI_GetWindowZ(z3) == 3;
}

int main(void)
{
    InitArtWorkingDirectory();
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(800, 450, "GUI test: window manager");
    SetTargetFPS(60);

    gui_state           = GUI_MakeStateDefault((Vector2){ 800, 450 });
    GUI_Setup gui_setup = GUI_LoadSetupDefault();
    gui_temp            = GUI_MakeTempDefault();
    GUI_SetContext(&gui_state, &gui_setup, &gui_temp);

    // A, B, C on the left; the manager on the right, in front
    Open(WIN_A, "Alpha", (Rectangle){ 10, 10, 330, 240 }, Contents);
    Frame();
    Open(WIN_B, "Beta", (Rectangle){ 20, 60, 330, 240 }, Contents);
    Frame();
    Open(WIN_C, "Gamma", (Rectangle){ 30, 110, 330, 240 }, Contents);
    Frame();
    Open(WIN_M, "Window manager", (Rectangle){ 230, 10, 560, 400 }, ManagerContents);
    Frame();
    Frame();
    TEST_Expect("M, C, B, A", Order(WIN_M, WIN_C, WIN_B, WIN_A));
    TEST_Expect("the first listed window selected", gui_temp.window_manager_window == WIN_C);

    // Rows: C, B, A (the manager's own window is not listed)
    Click(OrderAt(2, 3));   // Back on A
    TEST_Expect("Back on the last: unchanged", Order(WIN_M, WIN_C, WIN_B, WIN_A));
    Click(OrderAt(2, 0));   // Front on A
    TEST_Expect("Front: A, M, C, B", Order(WIN_A, WIN_M, WIN_C, WIN_B));
    TEST_Expect("each window ran once in that frame", once);

    // The manager is behind A now: the click raises its window and still
    // reaches the row under the mouse, which did not move (rows: A, C, B)
    Click(OrderAt(0, 3));   // Back on A
    TEST_Expect("Back: M, C, B, A", Order(WIN_M, WIN_C, WIN_B, WIN_A));

    // Up and Down on the middle row (rows: C, B, A)
    Click(OrderAt(1, 1));   // Up on B
    TEST_Expect("Up: M, B, C, A", Order(WIN_M, WIN_B, WIN_C, WIN_A));
    Click(OrderAt(0, 2));   // Down on B
    Click(OrderAt(1, 2));   // Down on B again
    TEST_Expect("Down twice: M, C, A, B", Order(WIN_M, WIN_C, WIN_A, WIN_B));

    // Select A (row 1) and look at it in Properties
    Click(OrderAt(1, -1));
    TEST_Expect("A selected", gui_temp.window_manager_window == WIN_A);
    Click(TabAt(1));
    TEST_Expect("Properties tab", gui_temp.window_manager_tab == 1);

    // Minimize, Restore (in front), Maximize, Close A
    Click(PropertiesAt(1));
    TEST_Expect("Minimize A", GUI_GetWindow(WIN_A)->minimized);
    Click(PropertiesAt(1));
    TEST_Expect("Restore A: in front", !GUI_GetWindow(WIN_A)->minimized && GUI_GetWindowZ(WIN_A) == 0);
    Click(PropertiesAt(2));
    TEST_Expect("Maximize A", GUI_GetWindow(WIN_A)->maximized);
    GUI_UnmaximizeWindow(WIN_A);    // A covers the manager: back to its shape
    Click(PropertiesAt(3));
    TEST_Expect("Close A", GUI_GetWindow(WIN_A) == NULL);
    TEST_Expect("the first listed window selected again", gui_temp.window_manager_window == WIN_C);

    GUI_UnloadSetup(&gui_setup);
    GUI_UnloadState(&gui_state);
    CloseWindow();
    return TEST_FAILURES == 0 ? 0 : 1;
}
