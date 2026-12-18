// Opening a window brings it to the front: a new window opens over the ones
// already open, and opening an id that is already open raises that window
// (z-priority, so it is the target where windows overlap) without changing
// its shape or scroll, also when opened again and again from a button.
#define IMPLEMENT_ALL
#include "gui.h"
#include "tests/input.h"

#define WIN_A 1
#define WIN_B 2
#define WIN_C 3

static GUI_State    gui_state;
static GUI_Temp     gui_temp;
static Rectangle    open_shape      = { 600, 400, 150, 30 };   // Outside every window
static bool         open_pressed;

// Tall contents, so window A can scroll
static void Contents(GUI_Window *window)
{
    (void)window;
    GUI_GridForY(40);
    for (int row = 0; row < 20; row++)
        GUI_GridNextY();
}

static GUI_Window *Open(int id, Rectangle shape)
{
    GUI_WindowOpt opt   = GUI_MakeWindowOpt(id, Contents);
    opt.shape           = shape;
    return GUI_OpenWindowOpt(opt);
}

static void Frame(void)
{
    BeginTextureMode(gui_state.buffer);
    ClearBackground(BLACK);
    GUI_BeginDraw(EGUI_Cursor_Default);
    GUI_ResetStyleDefaults();
        open_pressed = GUI_Button(GUI_MakeBox(open_shape), "Open A", NULL);
        if (open_pressed)
            GUI_OpenWindow(WIN_A, "A", EGUI_ThemeColor_Gray, NULL, true, Contents);
        GUI_UpdateAndDrawWindows(GetScreenRect());
    GUI_EndDraw();
    EndTextureMode();

    BeginDrawing();
        ClearBackground(BLACK);
    EndDrawing();
    TEST_EndFrame();
}

static void Click(Vector2 position)     { TEST_Click(position); Frame(); }

static int OpenSlots(int id)
{
    int count = 0;
    for (int i = 0; i < GUI_MAX_OPEN_WINS; i++)
        if (gui_state.window_s[i].id == id) count++;
    return count;
}

int main(void)
{
    InitArtWorkingDirectory();
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(800, 450, "GUI test: opening a window brings it to the front");
    SetTargetFPS(60);

    gui_state           = GUI_MakeStateDefault((Vector2){ 800, 450 });
    GUI_Setup gui_setup = GUI_LoadSetupDefault();
    gui_temp            = GUI_MakeTempDefault();
    GUI_SetContext(&gui_state, &gui_setup, &gui_temp);
    Frame();

    // Three overlapping windows, each new one in front
    Vector2 overlap     = { 230, 150 };     // Inside the three windows
    GUI_Window *a       = Open(WIN_A, (Rectangle){ 20, 20, 320, 240 });
    Frame();
    TEST_Expect("a new window is in front", gui_state.z_index[0] == WIN_A);
    Open(WIN_B, (Rectangle){ 120, 60, 320, 240 });
    Frame();
    TEST_Expect("the second new window is in front", gui_state.z_index[0] == WIN_B);
    Open(WIN_C, (Rectangle){ 200, 100, 320, 240 });
    Frame();
    TEST_Expect("the third new window is in front", gui_state.z_index[0] == WIN_C &&
        gui_state.z_index[1] == WIN_B && gui_state.z_index[2] == WIN_A);
    TEST_IN.mouse = overlap;    Frame();
    TEST_Expect("the new window is the target where they overlap", gui_temp.window_target_id == WIN_C);

    // Window A, at the back, was moved, resized and scrolled
    a->shape            = (Rectangle){ 30, 30, 360, 280 };
    a->scroll_offset    = 40.0f;
    Frame();
    Rectangle shape     = a->shape;
    float scroll        = a->scroll_offset;
    TEST_Expect("A is at the back", gui_state.z_index[2] == WIN_A);

    // Opened again from a button: raised, unchanged
    for (int i = 0; i < 3; i++) {
        Click((Vector2){ open_shape.x + 20, open_shape.y + 15 });
        TEST_Expect("the button opens A", open_pressed);
        Frame();
        TEST_Expect("A is raised", gui_state.z_index[0] == WIN_A);
        TEST_Expect("A keeps its shape", a->shape.x == shape.x && a->shape.y == shape.y &&
            a->shape.width == shape.width && a->shape.height == shape.height);
        TEST_Expect("A keeps its scroll", a->scroll_offset == scroll);
        TEST_Expect("A has one slot", OpenSlots(WIN_A) == 1);
        TEST_IN.mouse = overlap;    Frame();
        TEST_Expect("A is the target where they overlap", gui_temp.window_target_id == WIN_A);

        // Another window in front again before the next click
        GUI_ForceZindex(i % 2 == 0 ? WIN_B : WIN_C);
        Frame();
    }

    GUI_UnloadSetup(&gui_setup);
    GUI_UnloadState(&gui_state);
    CloseWindow();
    return TEST_FAILURES == 0 ? 0 : 1;
}
