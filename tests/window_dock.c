// Docking (_dock.h): a docked window fills its slot of the dock layout and
// cannot be resized; docking in a taken slot swaps (or floats the other
// window); undocking returns the shape the window had before; a layout with
// fewer slots floats the windows of the missing ones; GUI_DockWindows fills
// the free slots front window first; dragging a docked window's title floats
// it again with its floating size, under the mouse.
#define IDE_SYNTAX_HL 0
#define IMPLEMENT_ALL 1
#define STB_TRUETYPE_IMPLEMENTATION
#include "3rd/stb_truetype.h"
#include "global.h"
#include "gui.h"
#include "tests/input.h"

#define WIN_A 1
#define WIN_B 2
#define WIN_C 3

static GUI_State    gui_state;
static GUI_Temp     gui_temp;
static Rectangle    limits  = { 0, 40, 800, 370 };

static void Contents(GUI_Window *window) { (void)window; }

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

static bool SameRect(Rectangle a, Rectangle b)
{
    return a.x == b.x && a.y == b.y && a.width == b.width && a.height == b.height;
}

int main(void)
{
    InitArtWorkingDirectory();
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(800, 450, "GUI test: window docking");
    SetTargetFPS(60);

    gui_state           = GUI_MakeStateDefault((Vector2){ 800, 450 });
    GUI_Setup gui_setup = GUI_LoadSetupDefault();
    gui_temp            = GUI_MakeTempDefault();
    GUI_SetContext(&gui_state, &gui_setup, &gui_temp);

    Rectangle shape_a = { 40, 60, 330, 250 }, shape_b = { 200, 80, 340, 260 }, shape_c = { 360, 100, 350, 270 };
    GUI_Window *a = Open(WIN_A, shape_a);
    GUI_Window *b = Open(WIN_B, shape_b);
    GUI_Window *c = Open(WIN_C, shape_c);
    Frame();

    // The free layout has no slots
    TEST_Expect("free: no slots", !GUI_DockWindow(WIN_A, 0));
    TEST_Expect("free: the window floats", !a->docked && SameRect(a->shape, shape_a));

    // Two columns: slots split the limits in whole pixels
    GUI_SetDockLayout(EGUI_DockLayout_TwoColumns);
    Rectangle left  = GUI_GetDockSlotShape(0, limits);
    Rectangle right = GUI_GetDockSlotShape(1, limits);
    TEST_Expect("left slot", SameRect(left, (Rectangle){ 0, 40, 400, 370 }));
    TEST_Expect("right slot", SameRect(right, (Rectangle){ 400, 40, 400, 370 }));
    TEST_Expect("no third slot", !GUI_DockWindow(WIN_A, 2));

    TEST_Expect("dock A left", GUI_DockWindow(WIN_A, 0));
    Frame();
    TEST_Expect("A fills the left slot", SameRect(a->shape, left));
    TEST_Expect("the slot knows A", GUI_GetDockedWindow(0) == WIN_A && GUI_GetDockedWindow(1) == 0);

    // A docked window is not resized from its bottom edge
    Vector2 bottom = { a->shape.x + a->shape.width - 5, a->shape.y + a->shape.height - 3 };
    GUI_SetWindowZ(WIN_A, 0);
    TEST_Click(bottom);                                                 Frame();
    TEST_Drag((Vector2){ bottom.x - 100, bottom.y - 100 });             Frame();
    TEST_Release();                                                     Frame();
    TEST_Expect("docked: no resize", SameRect(a->shape, left));

    // B in A's slot: A was there and B floated, so A floats
    GUI_DockWindow(WIN_B, 0);
    Frame();
    TEST_Expect("B takes the left slot", b->docked && SameRect(b->shape, left));
    TEST_Expect("A floats with its old shape", !a->docked && SameRect(a->shape, shape_a));

    // C right, then C onto B's slot: they swap
    GUI_DockWindow(WIN_C, 1);
    GUI_DockWindow(WIN_C, 0);
    Frame();
    TEST_Expect("C left after the swap", c->dock_slot == 0 && SameRect(c->shape, left));
    TEST_Expect("B right after the swap", b->docked && b->dock_slot == 1 && SameRect(b->shape, right));

    // Undock: the shape before docking comes back
    GUI_UndockWindow(WIN_B);
    Frame();
    TEST_Expect("B undocked to its old shape", !b->docked && SameRect(b->shape, shape_b));

    // A layout with fewer slots floats the windows of the missing ones
    GUI_DockWindow(WIN_B, 1);
    GUI_SetDockLayout(EGUI_DockLayout_Single);
    Frame();
    TEST_Expect("single: C keeps slot 0", c->docked && SameRect(c->shape, GUI_GetDockSlotShape(0, limits)));
    TEST_Expect("single: B floats", !b->docked && SameRect(b->shape, shape_b));

    // Dock every floating window: front window first, while slots are free
    GUI_UndockWindow(WIN_C);
    GUI_SetDockLayout(EGUI_DockLayout_Grid2x2);
    GUI_SetWindowZ(WIN_B, 0);
    TEST_Expect("three windows docked", GUI_DockWindows() == 3);
    TEST_Expect("front window in the first slot", GUI_GetDockedWindow(0) == WIN_B);
    TEST_Expect("nothing left to dock", GUI_DockWindows() == 0);
    Frame();

    // Dragging the title of a docked window floats it with its floating size
    GUI_SetWindowZ(WIN_B, 0);
    Frame();
    Rectangle title = GUI_GetWindowTitle(b->shape);
    Vector2 grab    = { title.x + 20, title.y + title.height / 2 };
    TEST_Click(grab);                                                   Frame();
    TEST_Drag((Vector2){ grab.x + 200, grab.y + 60 });                 Frame();
    TEST_Drag((Vector2){ grab.x + 210, grab.y + 60 });                 Frame();
    TEST_Release();                                                     Frame();
    TEST_Expect("dragged: undocked", !b->docked && GUI_GetDockedWindow(0) == 0);
    TEST_Expect("dragged: floating size", b->shape.width == shape_b.width && b->shape.height == shape_b.height);
    TEST_Expect("dragged: under the mouse", CheckCollisionPointRec((Vector2){ grab.x + 210, grab.y + 60 }, GUI_GetWindowTitle(b->shape)));

    // A closed window frees its slot
    GUI_RemoveWindow(WIN_A);
    Frame();
    TEST_Expect("closed: slot free", GUI_GetDockedWindow(1) != WIN_A && GUI_GetDockedWindow(2) != WIN_A);

    GUI_UnloadSetup(&gui_setup);
    GUI_UnloadState(&gui_state);
    CloseWindow();
    return TEST_FAILURES == 0 ? 0 : 1;
}
