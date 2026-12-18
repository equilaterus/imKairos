// Immediate-mode tabs (GUI_TabView): only the contents callback of the
// selected tab runs in a frame, laid out on a grid reset to the panel under
// the strip. A click on a tab selects it; the caller's selection changes.
#define IMPLEMENT_ALL
#include "gui.h"
#include "tests/input.h"

static GUI_State    gui_state;
static GUI_Temp     gui_temp;
static int          runs[3];
static Rectangle    first_row;          // First grid row of the contents, as drawn
static Rectangle    view_shape      = { 40, 40, 500, 300 };
static int          selected        = 0;
static bool         changed;

static void Contents(int i)         { runs[i]++; GUI_GridForY(30); first_row = GUI_GridNextY(); }
static void Contents0(void)         { Contents(0); }
static void Contents1(void)         { Contents(1); }
static void Contents2(void)         { Contents(2); }
static const GUI_Tab tab_list[]     = { { "Zero", NULL, Contents0 }, { "One", NULL, Contents1 }, { "Two", NULL, Contents2 } };
static GUI_Tabs     tabs            = { &selected, 3, tab_list, 0, 0 };

static void Frame(void)
{
    BeginTextureMode(gui_state.buffer);
    ClearBackground(BLACK);
    GUI_BeginDraw(EGUI_Cursor_Default);
    GUI_ResetStyleDefaults();
        changed = GUI_TabView(GUI_MakeBox(view_shape), &tabs);
    GUI_EndDraw();
    EndTextureMode();

    BeginDrawing();
        ClearBackground(BLACK);
    EndDrawing();
    TEST_EndFrame();
}

static bool Runs(int a, int b, int c) { return runs[0] == a && runs[1] == b && runs[2] == c; }

int main(void)
{
    InitArtWorkingDirectory();
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(800, 450, "GUI test: immediate-mode tabs");
    SetTargetFPS(60);

    gui_state           = GUI_MakeStateDefault((Vector2){ 800, 450 });
    GUI_Setup gui_setup = GUI_LoadSetupDefault();
    gui_temp            = GUI_MakeTempDefault();
    GUI_SetContext(&gui_state, &gui_setup, &gui_temp);

    Frame();
    Frame();
    TEST_Expect("only the selected tab runs", Runs(2, 0, 0));
    float strip_h = GUI_TabStripHeight(GUI_GetFont());
    TEST_Expect("the contents start under the strip", first_row.y >= view_shape.y + strip_h - 1 &&
        first_row.x > view_shape.x && first_row.width < view_shape.width);

    // A click on the second tab (right of the first one)
    TEST_Click((Vector2){ view_shape.x + 90, view_shape.y + strip_h - 5 });
    Frame();
    TEST_Expect("the click selects the tab", selected == 1);
    TEST_Expect("GUI_TabView reports the change", changed);
    TEST_Expect("the new tab runs in that frame, not the old one", Runs(2, 1, 0));
    Frame();
    TEST_Expect("no change reported after it", !changed);
    TEST_Expect("only the new tab runs after it", Runs(2, 2, 0));

    // The caller selects a tab
    selected = 2;
    Frame();
    TEST_Expect("a selection by the caller is reported", changed);
    TEST_Expect("and runs that tab", Runs(2, 2, 1));

    GUI_UnloadSetup(&gui_setup);
    GUI_UnloadState(&gui_state);
    CloseWindow();
    return TEST_FAILURES == 0 ? 0 : 1;
}
