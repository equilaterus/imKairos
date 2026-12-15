// Docked and floating windows together (07-E). By default (GUI_DOCKED_BEHIND
// 1) docked windows stay behind every floating window, as a desktop: a click
// on a docked window gives it the focus, but a floating window over it is
// still drawn on top and takes the input where they overlap. Without
// setup.docked_behind they are in the z-order with the floating ones: a click
// on a docked window raises it over a floating one, which it then covers.
#define IDE_SYNTAX_HL 0
#define IMPLEMENT_ALL 1
#define STB_TRUETYPE_IMPLEMENTATION
#include "3rd/stb_truetype.h"
#include "global.h"
#include "gui.h"
#include "tests/input.h"

#define WIN_DOCKED      1
#define WIN_FLOATING    2

static GUI_State    gui_state;
static GUI_Temp     gui_temp;
static Rectangle    limits      = { 0, 40, 800, 370 };
static int          presses[3];     // By window id

// A button over the whole workspace counts the presses of its window
static void Contents(GUI_Window *window)
{
    GUI_GridForY(window->workspace.height);
    if (GUI_Button(GUI_MakeBox(GUI_GridNextY()), "Press", NULL)) presses[window->id]++;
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
        GUI_UpdateAndDrawWindows(limits);
    GUI_EndDraw();
    EndTextureMode();
    BeginDrawing();
        ClearBackground(BLACK);
    EndDrawing();
    TEST_EndFrame();
}

static void Click(Vector2 p)
{
    TEST_IN.mouse = p;  Frame();
    TEST_Click(p);      Frame();
    TEST_Release();     Frame();
    Frame();
}

// The window under the mouse at `p`: the one drawn on top there
static int TargetAt(Vector2 p)
{
    TEST_IN.mouse = p;
    Frame();
    return GUI_CTX.temp->window_target_id;
}

int main(void)
{
    InitArtWorkingDirectory();
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(800, 450, "GUI test: docked and floating windows together");
    SetTargetFPS(60);

    gui_state           = GUI_MakeStateDefault((Vector2){ 800, 450 });
    GUI_Setup gui_setup = GUI_LoadSetupDefault();
    gui_temp            = GUI_MakeTempDefault();
    GUI_SetContext(&gui_state, &gui_setup, &gui_temp);
    TEST_Expect("by default docked windows are behind", gui_setup.docked_behind);
    gui_setup.docked_behind = false;    // First the shared z-order

    // The docked window fills the left half; the floating one covers its right part
    GUI_SetDockLayout(EGUI_DockLayout_TwoColumns);
    Open(WIN_DOCKED, (Rectangle){ 0, 40, 300, 300 });
    Open(WIN_FLOATING, (Rectangle){ 250, 100, 300, 250 });
    Frame();
    TEST_Expect("dock the first window", GUI_DockWindow(WIN_DOCKED, 0));
    GUI_RaiseWindow(WIN_FLOATING);
    Frame();
    Frame();
    Vector2 docked_only = { 100, 300 };
    Vector2 overlap     = { 330, 300 };
    TEST_Expect("the floating window is over the docked one", TargetAt(overlap) == WIN_FLOATING);

    // Shared z-order: a click raises the docked window, which then covers the floating one
    Click(docked_only);
    TEST_Expect("shared: the docked window has the focus", gui_state.z_index[0] == WIN_DOCKED);
    TEST_Expect("shared: its button is pressed", presses[WIN_DOCKED] == 1);
    TEST_Expect("shared: it is now over the floating one", TargetAt(overlap) == WIN_DOCKED);
    Click(overlap);
    TEST_Expect("shared: the overlap presses the docked window's button", presses[WIN_DOCKED] == 2 && presses[WIN_FLOATING] == 0);

    // Docked behind: the floating window is over it again, though it has the focus
    gui_setup.docked_behind = true;
    Frame();
    TEST_Expect("behind: the docked window keeps the focus", gui_state.z_index[0] == WIN_DOCKED);
    TEST_Expect("behind: the floating window is drawn over it", TargetAt(overlap) == WIN_FLOATING);
    Click(docked_only);
    TEST_Expect("behind: a click on the docked window presses its button", presses[WIN_DOCKED] == 3);
    TEST_Expect("behind: and gives it the focus", gui_state.z_index[0] == WIN_DOCKED);
    TEST_Expect("behind: the floating window stays over it", TargetAt(overlap) == WIN_FLOATING);
    Click(overlap);
    TEST_Expect("behind: the overlap presses the floating window's button", presses[WIN_FLOATING] == 1 && presses[WIN_DOCKED] == 3);
    TEST_Expect("behind: the floating window takes the focus", gui_state.z_index[0] == WIN_FLOATING);

    // Floating again, the window is back in the z-order: a click raises it
    GUI_UndockWindow(WIN_DOCKED);
    Frame();
    Vector2 undocked = { GUI_GetWindow(WIN_DOCKED)->shape.x + 20, GUI_GetWindow(WIN_DOCKED)->shape.y + 60 };
    Click(undocked);
    TEST_Expect("undocked: a click raises it", gui_state.z_index[0] == WIN_DOCKED);

    GUI_UnloadSetup(&gui_setup);
    GUI_UnloadState(&gui_state);
    CloseWindow();
    return TEST_FAILURES == 0 ? 0 : 1;
}
