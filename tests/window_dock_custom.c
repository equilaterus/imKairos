// Dock layouts on the grid (07-D): a layout is columns x rows of grid cells
// and each slot a range of them. The built-in ones keep their slots (Right
// main mirrors Left main); an application sets its own
// (GUI_SetDockLayoutCustom), a window docks in its slots and an edge between
// them resizes; an invalid one (cells outside the grid, an empty range, too
// many slots, no columns) is rejected and the current layout stays.
#define IDE_SYNTAX_HL 0
#define IMPLEMENT_ALL 1
#define STB_TRUETYPE_IMPLEMENTATION
#include "3rd/stb_truetype.h"
#include "global.h"
#include "gui.h"
#include "tests/input.h"

#define WIN_A 1

static GUI_State    gui_state;
static GUI_Temp     gui_temp;
static Rectangle    limits  = { 0, 40, 800, 360 };

// An editor on 4 columns x 3 rows: a side bar on the left, the main area, a
// panel under it
//
//            col 0   col 1   col 2   col 3
//          +-------+-----------------------+
//  row 0   |       |                       |
//  row 1   | side  |         main          |
//          |       +-----------------------+
//  row 2   |       |         panel         |
//          +-------+-----------------------+
static const GUI_DockLayout ide = {
    .name       = "IDE",
    .columns    = 4,
    .rows       = 3,
    .slot_count = 3,
    .slots      = {
        { .id = "side",     .x = 0, .y = 0,     .x_end = 0, .y_end = 2 },
        { .id = "main",     .x = 1, .y = 0,     .x_end = 3, .y_end = 1 },
        { .id = "panel",    .x = 1, .y = 2,     .x_end = 3, .y_end = 2 },
    },
};

static void Contents(GUI_Window *window) { (void)window; }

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

static bool SameRect(Rectangle a, Rectangle b)
{
    return a.x == b.x && a.y == b.y && a.width == b.width && a.height == b.height;
}

// A layout of `slot_count` copies of `slot` in a 2x2 grid
static GUI_DockLayout Invalid(int columns, int slot_count, GUI_DockSlot slot)
{
    GUI_DockLayout layout = { "Invalid", columns, 2, slot_count, { slot } };
    return layout;
}

int main(void)
{
    InitArtWorkingDirectory();
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(800, 450, "GUI test: dock layouts on the grid");
    SetTargetFPS(60);

    gui_state           = GUI_MakeStateDefault((Vector2){ 800, 450 });
    GUI_Setup gui_setup = GUI_LoadSetupDefault();
    gui_temp            = GUI_MakeTempDefault();
    GUI_SetContext(&gui_state, &gui_setup, &gui_temp);
    GUI_Window *a = GUI_OpenWindowOpt(GUI_MakeWindowOpt(WIN_A, Contents));
    Frame();

    // A built-in layout keeps its slots: Left main, 3 x 2 cells
    GUI_SetDockLayout(EGUI_DockLayout_LeftMain);
    TEST_Expect("left main: main is two thirds", SameRect(GUI_GetDockSlotShape(0, limits), (Rectangle){ 0, 40, 533, 360 }));
    TEST_Expect("left main: top right", SameRect(GUI_GetDockSlotShape(1, limits), (Rectangle){ 533, 40, 267, 180 }));
    TEST_Expect("left main: bottom right", SameRect(GUI_GetDockSlotShape(2, limits), (Rectangle){ 533, 220, 267, 180 }));

    // Right main, its mirror: main on the right, two slots on the left
    GUI_SetDockLayout(EGUI_DockLayout_RightMain);
    TEST_ExpectString("right main: its name", GUI_GetDockLayout(gui_state.dock_layout)->name, "Right main");
    TEST_Expect("right main: main is two thirds", SameRect(GUI_GetDockSlotShape(0, limits), (Rectangle){ 267, 40, 533, 360 }));
    TEST_Expect("right main: top left", SameRect(GUI_GetDockSlotShape(1, limits), (Rectangle){ 0, 40, 267, 180 }));
    TEST_Expect("right main: bottom left", SameRect(GUI_GetDockSlotShape(2, limits), (Rectangle){ 0, 220, 267, 180 }));

    // A custom layout
    TEST_Expect("the custom layout is set", GUI_SetDockLayoutCustom(&ide));
    TEST_Expect("it is the current one", gui_state.dock_layout == EGUI_DockLayout_Custom);
    TEST_ExpectString("its name", GUI_GetDockLayout(gui_state.dock_layout)->name, "IDE");
    Rectangle side  = GUI_GetDockSlotShape(0, limits);
    Rectangle main_ = GUI_GetDockSlotShape(1, limits);
    Rectangle panel = GUI_GetDockSlotShape(2, limits);
    TEST_Expect("side: a column, every row", SameRect(side, (Rectangle){ 0, 40, 200, 360 }));
    TEST_Expect("main: three columns, two rows", SameRect(main_, (Rectangle){ 200, 40, 600, 240 }));
    TEST_Expect("panel: three columns, the last row", SameRect(panel, (Rectangle){ 200, 280, 600, 120 }));
    TEST_Expect("no fourth slot", !GUI_DockWindow(WIN_A, 3));

    // A window docks in it
    TEST_Expect("dock in main", GUI_DockWindow(WIN_A, 1));
    Frame();
    TEST_Expect("the window fills main", SameRect(a->shape, main_));

    // An edge between its slots resizes them: the side bar's right edge
    Vector2 edge = { 200, 200 };
    TEST_IN.mouse = edge;                       Frame();
    TEST_Click(edge);                           Frame();
    TEST_Drag((Vector2){ 250, 200 });           Frame();
    TEST_Release();                             Frame();
    TEST_Expect("the side bar is wider", GUI_GetDockSlotShape(0, limits).width == 250);
    TEST_Expect("main follows", GUI_GetDockSlotShape(1, limits).x == 250 && a->shape.x == 250);

    // Invalid layouts are rejected; the custom one stays
    GUI_DockLayout outside  = Invalid(2, 1, (GUI_DockSlot){ "a", 0, 0, 2, 0 });
    GUI_DockLayout empty    = Invalid(2, 1, (GUI_DockSlot){ "a", 1, 0, 0, 0 });
    GUI_DockLayout too_many = Invalid(2, GUI_DOCK_MAX_SLOTS + 1, (GUI_DockSlot){ "a", 0, 0, 0, 0 });
    GUI_DockLayout no_cols  = Invalid(0, 1, (GUI_DockSlot){ "a", 0, 0, 0, 0 });
    TEST_Expect("a cell outside the grid", !GUI_SetDockLayoutCustom(&outside));
    TEST_Expect("an empty range", !GUI_SetDockLayoutCustom(&empty));
    TEST_Expect("too many slots", !GUI_SetDockLayoutCustom(&too_many));
    TEST_Expect("no columns", !GUI_SetDockLayoutCustom(&no_cols));
    TEST_ExpectString("the custom layout stays", GUI_GetDockLayout(gui_state.dock_layout)->name, "IDE");
    TEST_Expect("the window stays docked", a->docked && a->dock_slot == 1);

    // Back to a built-in layout with fewer slots: the window floats
    GUI_SetDockLayout(EGUI_DockLayout_Single);
    TEST_Expect("main is gone: the window floats", !a->docked);

    GUI_UnloadSetup(&gui_setup);
    GUI_UnloadState(&gui_state);
    CloseWindow();
    return TEST_FAILURES == 0 ? 0 : 1;
}
