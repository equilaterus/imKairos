// Resizing docked slots (07-H): dragging the edge between docked slots moves
// every slot side on that line (the windows follow), each slot keeps half the
// minimum window size, a press on the edge neither moves nor undocks a window,
// a floating window over the edge keeps the mouse, and a new layout resets
// the slots.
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

// Drags from `from` to `to` (the mouse gets to `from` first), then one more
// frame so the docked windows take their slots
static void Drag(Vector2 from, Vector2 to)
{
    TEST_IN.mouse = from;                                               Frame();
    TEST_Click(from);                                                   Frame();
    TEST_Drag((Vector2){ (from.x + to.x) / 2, (from.y + to.y) / 2 });   Frame();
    TEST_Drag(to);                                                      Frame();
    TEST_Release();                                                     Frame();
    Frame();
}

static bool SameRect(Rectangle a, Rectangle b)
{
    return a.x == b.x && a.y == b.y && a.width == b.width && a.height == b.height;
}

int main(void)
{
    InitArtWorkingDirectory();
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(800, 450, "GUI test: resizing docked slots");
    SetTargetFPS(60);

    gui_state           = GUI_MakeStateDefault((Vector2){ 800, 450 });
    GUI_Setup gui_setup = GUI_LoadSetupDefault();
    gui_temp            = GUI_MakeTempDefault();
    GUI_SetContext(&gui_state, &gui_setup, &gui_temp);

    Rectangle shape_c = { 300, 300, 330, 100 };
    GUI_Window *a = Open(WIN_A, (Rectangle){ 40, 60, 330, 250 });
    GUI_Window *b = Open(WIN_B, (Rectangle){ 200, 80, 340, 260 });
    GUI_Window *c = Open(WIN_C, shape_c);
    GUI_SetDockLayout(EGUI_DockLayout_TwoColumns);
    GUI_DockWindow(WIN_A, 0);
    GUI_DockWindow(WIN_B, 1);
    GUI_SetWindowZ(WIN_C, 0);
    Frame();

    // Hovering the edge: the resize cursor, and the edge is found
    TEST_IN.mouse = (Vector2){ 400, 150 };                              Frame();
    TEST_Expect("edge hovered", gui_temp.dock_split_at > 0.49f && gui_temp.dock_split_at < 0.51f && gui_temp.dock_split_vertical);
    TEST_Expect("edge hovered: resize cursor", gui_temp.cursor == EGUI_Cursor_Resize);

    // Drag the edge right: both columns follow, the windows too
    Drag((Vector2){ 400, 150 }, (Vector2){ 500, 150 });
    TEST_Expect("left slot wider", SameRect(GUI_GetDockSlotShape(0, limits), (Rectangle){ 0, 40, 500, 370 }));
    TEST_Expect("right slot narrower", SameRect(GUI_GetDockSlotShape(1, limits), (Rectangle){ 500, 40, 300, 370 }));
    TEST_Expect("windows follow", SameRect(a->shape, GUI_GetDockSlotShape(0, limits)) && SameRect(b->shape, GUI_GetDockSlotShape(1, limits)));
    TEST_Expect("the press did not undock", a->docked && b->docked);
    TEST_Expect("the press did not raise a window", GUI_GetWindowZ(WIN_C) == 0);

    // Too far: the right slot keeps half the minimum window width
    Drag((Vector2){ 500, 150 }, (Vector2){ 790, 150 });
    float min_w = GUI_MIN_WIN_RECT.width / 2;
    TEST_Expect("right slot at its minimum", GUI_GetDockSlotShape(1, limits).width == min_w);

    // A floating window over the edge keeps the mouse: C is moved, not the edge
    Rectangle before = GUI_GetDockSlotShape(0, limits);
    c->shape.x       = before.width - 30;      // Its title over the edge (kept inside the limits)
    Frame();
    Rectangle title  = GUI_GetWindowTitle(c->shape);
    float c_x        = c->shape.x;
    Vector2 on_c = { before.width, title.y + title.height / 2 };
    Drag(on_c, (Vector2){ on_c.x - 100, on_c.y + 20 });
    TEST_Expect("floating over the edge: the edge stays", SameRect(GUI_GetDockSlotShape(0, limits), before));
    TEST_Expect("floating over the edge: the window moved", c->shape.x == c_x - 100);

    // Left main: the vertical edge moves the three slots; the horizontal
    // one, only the right column
    GUI_SetDockLayout(EGUI_DockLayout_LeftMain);
    GUI_DockWindow(WIN_C, 2);
    Frame();
    TEST_Expect("a new layout resets the slots", SameRect(GUI_GetDockSlotShape(0, limits), (Rectangle){ 0, 40, 533, 370 }));
    Drag((Vector2){ 533, 300 }, (Vector2){ 433, 300 });
    TEST_Expect("left main: main narrower", GUI_GetDockSlotShape(0, limits).width == 433);
    TEST_Expect("left main: both right slots wider",
        GUI_GetDockSlotShape(1, limits).x == 433 && GUI_GetDockSlotShape(2, limits).x == 433 &&
        GUI_GetDockSlotShape(1, limits).width == 367 && GUI_GetDockSlotShape(2, limits).width == 367);
    Rectangle top_right = GUI_GetDockSlotShape(1, limits);
    Drag((Vector2){ 600, top_right.y + top_right.height }, (Vector2){ 600, 260 });
    TEST_Expect("horizontal edge: top right taller", GUI_GetDockSlotShape(1, limits).height == 220);
    TEST_Expect("horizontal edge: bottom right shorter", GUI_GetDockSlotShape(2, limits).y == 260);
    TEST_Expect("horizontal edge: main unchanged", GUI_GetDockSlotShape(0, limits).height == 370);

    GUI_UnloadSetup(&gui_setup);
    GUI_UnloadState(&gui_state);
    CloseWindow();
    return TEST_FAILURES == 0 ? 0 : 1;
}
