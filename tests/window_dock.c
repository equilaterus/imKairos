// Docking (_dock.h): a docked window fills its slot of the dock layout and
// cannot be resized (a click on its title keeps it docked); docking in a taken slot swaps (or floats the other
// window); undocking returns the shape the window had before; a layout with
// fewer slots floats the windows of the missing ones; GUI_DockWindows fills
// the free slots front window first; dragging a docked window's title floats
// it again with its floating size, under the mouse.
// Drag and drop (07-B): while a title is dragged the slots are drawn; a drop
// on a slot's target docks the window, on a taken slot the windows swap (or
// the other floats), elsewhere or with Shift held the window floats.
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

// Drags `window` by its title and drops it at `to`; `during` gets the GUI
// buffer while the mouse is still down at `to`
static void DragTitle(GUI_Window *window, Vector2 to, Image *during)
{
    GUI_SetWindowZ(window->id, 0);
    Frame();
    Rectangle title = GUI_GetWindowTitle(window->shape);
    Vector2 grab    = { title.x + 30, title.y + title.height / 2 };
    TEST_Click(grab);                                                   Frame();
    TEST_Drag((Vector2){ (grab.x + to.x) / 2, (grab.y + to.y) / 2 });   Frame();
    TEST_Drag(to);                                                      Frame();
    if (during != NULL) *during = LoadImageFromTexture(gui_state.buffer.texture);
    TEST_Release();                                                     Frame();
    Frame();    // A docked window takes its slot's shape from the frame after the drop
}

// A pixel of the GUI buffer is drawn (the frames clear it black)
static bool Drawn(Image image, Vector2 p)
{
    Color c = GetImageColor(image, (int)p.x, image.height - 1 - (int)p.y);     // Render textures are upside down
    return c.r != 0 || c.g != 0 || c.b != 0;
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

    // A click on a docked window's title (pressed and released without
    // moving) only focuses it: it stays docked
    Rectangle title_a = GUI_GetWindowTitle(a->shape);
    Vector2 on_title  = { title_a.x + 30, title_a.y + title_a.height / 2 };
    TEST_IN.mouse     = on_title;                                       Frame();    // The mouse gets there first
    TEST_Click(on_title);                                               Frame();
    TEST_Release();                                                     Frame();
    Frame();
    TEST_Expect("title clicked: still docked", a->docked && SameRect(a->shape, left));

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
    TEST_HoldKey(KEY_LEFT_SHIFT);       // Not docked again on release (07-B)
    TEST_Click(grab);                                                   Frame();
    TEST_Drag((Vector2){ grab.x + 200, grab.y + 60 });                 Frame();
    TEST_Drag((Vector2){ grab.x + 210, grab.y + 60 });                 Frame();
    TEST_Release();                                                     Frame();
    TEST_ReleaseKeys();
    TEST_Expect("dragged: undocked", !b->docked && GUI_GetDockedWindow(0) == 0);
    TEST_Expect("dragged: floating size", b->shape.width == shape_b.width && b->shape.height == shape_b.height);
    TEST_Expect("dragged: under the mouse", CheckCollisionPointRec((Vector2){ grab.x + 210, grab.y + 60 }, GUI_GetWindowTitle(b->shape)));

    // Drag and drop in two columns; every window floating first
    GUI_UndockWindow(WIN_A); GUI_UndockWindow(WIN_B); GUI_UndockWindow(WIN_C);
    GUI_SetDockLayout(EGUI_DockLayout_TwoColumns);
    Frame();
    Vector2 left_target     = { 200, 225 };     // Middle of each column
    Vector2 right_target    = { 600, 225 };
    Vector2 right_outline   = { 797, 300 };     // The right slot's outline, 2 px inside it, where no window is
    TEST_Expect("targets in the middle of the slots",
        GUI_GetDockTargetAt(left_target, limits) == 0 && GUI_GetDockTargetAt(right_target, limits) == 1 &&
        GUI_GetDockTargetAt((Vector2){ 20, 60 }, limits) == -1);

    Image during;
    DragTitle(a, left_target, &during);
    TEST_Expect("dragging: the slots are drawn", Drawn(during, right_outline));
    UnloadImage(during);
    Image after = LoadImageFromTexture(gui_state.buffer.texture);
    TEST_Expect("dropped: no slots drawn", !Drawn(after, right_outline));
    UnloadImage(after);
    TEST_Expect("drop on a target docks", a->docked && a->dock_slot == 0 && SameRect(a->shape, left));

    // B was floating: dropped on A's slot, A floats
    DragTitle(b, left_target, NULL);
    TEST_Expect("drop on a taken slot: B docked", b->docked && b->dock_slot == 0);
    TEST_Expect("drop on a taken slot: A floats", !a->docked);

    // A docked on the left dragged onto B's slot: they swap
    GUI_DockWindow(WIN_B, 1);
    GUI_DockWindow(WIN_A, 0);
    Frame();
    DragTitle(a, right_target, NULL);
    TEST_Expect("swap: A right", a->docked && a->dock_slot == 1 && SameRect(a->shape, right));
    TEST_Expect("swap: B left", b->docked && b->dock_slot == 0 && SameRect(b->shape, left));

    // Outside every target, or with Shift held, the window floats
    DragTitle(c, (Vector2){ 60, 60 }, NULL);
    TEST_Expect("drop outside the targets: floats", !c->docked);
    TEST_HoldKey(KEY_LEFT_SHIFT);
    DragTitle(c, left_target, NULL);
    TEST_ReleaseKeys();
    TEST_Expect("Shift: floats", !c->docked && GUI_GetDockedWindow(0) == WIN_B);

    // A closed window frees its slot
    GUI_RemoveWindow(WIN_A);
    Frame();
    TEST_Expect("closed: slot free", GUI_GetDockedWindow(1) != WIN_A && GUI_GetDockedWindow(2) != WIN_A);

    GUI_UnloadSetup(&gui_setup);
    GUI_UnloadState(&gui_state);
    CloseWindow();
    return TEST_FAILURES == 0 ? 0 : 1;
}
