// Saving and restoring layouts (07-G): GUI_SaveDockLayout writes the layout,
// its resized slots and each open window's place into an INI;
// GUI_LoadDockLayout restores them, checking every value first: an unknown
// layout or slot, an invalid rectangle or a window not open degrade (the
// window floats, keeps its shape or is skipped), a file without version or
// keys loads what it has, and a newer version changes nothing.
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
#define WIN_D 4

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

// Parses `text` and loads it as a layout
static bool Load(const char *text)
{
    GUI_Ini ini;
    char error[256];
    GUI_IniInit(&ini);
    bool parsed = GUI_IniParse(&ini, text, error, sizeof(error));
    bool loaded = parsed && GUI_LoadDockLayout(&ini, limits);
    GUI_IniFree(&ini);
    Frame();
    return loaded;
}

// Undocks, unmaximizes, restores and moves every window, in the Free layout
static void Scramble(GUI_Window **windows, int count)
{
    GUI_SetDockLayout(EGUI_DockLayout_Free);
    for (int i = 0; i < count; i++) {
        GUI_UnmaximizeWindow(windows[i]->id);
        GUI_RestoreWindow(windows[i]->id);
        windows[i]->shape = (Rectangle){ 10 + 20 * (float)i, 60, 330, 250 };
    }
    Frame();
}

int main(void)
{
    InitArtWorkingDirectory();
    SetTraceLogLevel(LOG_ERROR);
    InitWindow(800, 450, "GUI test: saving and restoring layouts");
    SetTargetFPS(60);

    gui_state           = GUI_MakeStateDefault((Vector2){ 800, 450 });
    GUI_Setup gui_setup = GUI_LoadSetupDefault();
    gui_temp            = GUI_MakeTempDefault();
    GUI_SetContext(&gui_state, &gui_setup, &gui_temp);

    // A mixed layout: A docked left, B docked right, C floating, D maximized
    // and minimized; the edge between the columns moved to 500
    Rectangle shape_a = { 40, 60, 330, 250 };
    Rectangle shape_c = { 120, 140, 330, 250 };
    Rectangle shape_d = { 200, 100, 340, 260 };
    GUI_Window *a = Open(WIN_A, shape_a);
    GUI_Window *b = Open(WIN_B, (Rectangle){ 200, 80, 340, 260 });
    GUI_Window *c = Open(WIN_C, shape_c);
    GUI_Window *d = Open(WIN_D, shape_d);
    GUI_Window *windows[] = { a, b, c, d };
    Frame();
    GUI_SetDockLayout(EGUI_DockLayout_TwoColumns);
    GUI_DockWindow(WIN_A, 0);
    GUI_DockWindow(WIN_B, 1);
    GUI_MaximizeWindow(WIN_D);
    GUI_MinimizeWindow(WIN_D);
    GUI_SetWindowZ(WIN_C, 0);
    Frame();
    Drag((Vector2){ 400, 390 }, (Vector2){ 500, 390 });
    Rectangle left  = GUI_GetDockSlotShape(0, limits);
    int z_a = GUI_GetWindowZ(WIN_A), z_b = GUI_GetWindowZ(WIN_B), z_c = GUI_GetWindowZ(WIN_C), z_d = GUI_GetWindowZ(WIN_D);
    TEST_Expect("setup: left column resized", left.width == 500);

    GUI_Ini ini;
    GUI_IniInit(&ini);
    GUI_IniParse(&ini, "; my layout\n[window.4]\nnote=kept\n[window.9]\ndocked=true\nslot=left\n", NULL, 0);
    GUI_SaveDockLayout(&ini, limits);
    char *text = GUI_IniSerialize(&ini);
    GUI_IniFree(&ini);
    TEST_Expect("saved: the layout by id", strstr(text, "layout=two_columns") != NULL);
    TEST_Expect("saved: a slot by id", strstr(text, "[window.1]\ndocked=true\nslot=left") != NULL);
    TEST_Expect("saved: the slot resized", strstr(text, "[dock.slot.left]\nx=0\ny=0\nwidth=0.625\nheight=1") != NULL);
    TEST_Expect("saved: comments, unknown keys and other windows kept",
        strstr(text, "; my layout") != NULL && strstr(text, "note=kept") != NULL && strstr(text, "[window.9]") != NULL);

    // Round trip: every window back in its place
    Scramble(windows, 4);
    TEST_Expect("scrambled", !a->docked && !d->minimized && GUI_GetDockSlotShape(0, limits).width == 800);
    TEST_Expect("round trip: loaded", Load(text));
    TEST_Expect("round trip: the layout", gui_state.dock_layout == EGUI_DockLayout_TwoColumns);
    TEST_Expect("round trip: the resized slot", SameRect(GUI_GetDockSlotShape(0, limits), left));
    TEST_Expect("round trip: docked windows in their slots",
        a->docked && a->dock_slot == 0 && b->docked && b->dock_slot == 1 && SameRect(a->shape, left));
    TEST_Expect("round trip: a docked window floats back to its shape", (GUI_UndockWindow(WIN_A), SameRect(a->shape, shape_a)));
    GUI_DockWindow(WIN_A, 0);
    TEST_Expect("round trip: floating shape", !c->docked && SameRect(c->shape, shape_c));
    TEST_Expect("round trip: maximized and minimized", d->maximized && d->minimized);
    TEST_Expect("round trip: unmaximized, its shape", (GUI_UnmaximizeWindow(WIN_D), SameRect(d->shape, shape_d)));
    GUI_MaximizeWindow(WIN_D);
    GUI_MinimizeWindow(WIN_D);
    Frame();
    TEST_Expect("round trip: the z-order",
        GUI_GetWindowZ(WIN_A) == z_a && GUI_GetWindowZ(WIN_B) == z_b && GUI_GetWindowZ(WIN_C) == z_c && GUI_GetWindowZ(WIN_D) == z_d);
    free(text);

    // Unknown layout and slot: the layout stays, the window floats
    Scramble(windows, 4);
    GUI_SetDockLayout(EGUI_DockLayout_TwoRows);
    TEST_Expect("unknown: loaded", Load(
        "[dock]\nlayout=hexagons\n"
        "[window.1]\ndocked=true\nslot=nowhere\nx=0.1\ny=0.1\nwidth=0.5\nheight=0.7\n"
        "[window.2]\ndocked=true\nslot=top\n"));
    TEST_Expect("unknown layout: the current one stays", gui_state.dock_layout == EGUI_DockLayout_TwoRows);
    TEST_Expect("unknown slot: floats, at its rectangle", !a->docked && SameRect(a->shape, (Rectangle){ 80, 77, 400, 259 }));
    TEST_Expect("known slot: docked", b->docked && b->dock_slot == 0);
    TEST_Expect("windows not saved: untouched", !c->docked && SameRect(c->shape, (Rectangle){ 50, 60, 330, 250 }));

    // Malformed values: each keeps the window's own; a custom layout the
    // application did not set is unknown
    Scramble(windows, 4);
    TEST_Expect("malformed: loaded", Load(
        "[dock]\nlayout=custom\n"
        "[dock.slot.main]\nx=0\ny=0\nwidth=2\nheight=1\n"
        "[window.3]\ndocked=maybe\nmaximized=yes\nminimized=true\norder=-4\nx=abc\ny=0.1\nwidth=0.5\nheight=0.5\n"
        "[window.4]\nx=0.9\ny=0\nwidth=0.5\nheight=0.5\n"));
    TEST_Expect("malformed: custom without one stays free", gui_state.dock_layout == EGUI_DockLayout_Free);
    TEST_Expect("malformed: invalid booleans keep false", !c->docked && !c->maximized && c->minimized);
    TEST_Expect("malformed: an invalid rectangle keeps the shape", SameRect(c->shape, (Rectangle){ 50, 60, 330, 250 }));
    TEST_Expect("malformed: a rectangle out of the limits keeps the shape", SameRect(d->shape, (Rectangle){ 70, 60, 330, 250 }));

    // An older file: no version, only some keys
    Scramble(windows, 4);
    TEST_Expect("older: loaded", Load("[dock]\nlayout=left_main\n[window.2]\ndocked=true\nslot=main\n"));
    TEST_Expect("older: its layout and window", gui_state.dock_layout == EGUI_DockLayout_LeftMain && b->docked && b->dock_slot == 0);
    TEST_Expect("older: slots at their defaults", GUI_GetDockSlotShape(0, limits).width == 533);

    // A newer version: nothing changes
    Scramble(windows, 4);
    TEST_Expect("newer: refused", !Load("[dock]\nversion=2\nlayout=single\n[window.1]\ndocked=true\nslot=main\n"));
    TEST_Expect("newer: nothing changed", gui_state.dock_layout == EGUI_DockLayout_Free && !a->docked);

    GUI_UnloadSetup(&gui_setup);
    GUI_UnloadState(&gui_state);
    CloseWindow();
    return TEST_FAILURES == 0 ? 0 : 1;
}
