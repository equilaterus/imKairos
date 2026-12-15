// Three overlapping windows and an overlay, with the z-order changing in the
// same frame as the input (04-F): each click presses only the front window
// under the mouse; a window minimized or closed just before a click does not
// take it, the window under it does; minimizing or maximizing a window while
// it is being moved ends the move; a click on another window closes an open
// dropdown without selecting an item, and raises that window.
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
static Rectangle    limits          = { 0, 0, 800, 450 };
static int          presses[4];     // Button presses per window, last frame
static int          menu_owner;
static int          selected        = 0;
static const GUI_MenuItem elements[] = { { .value = 0, .label = "Zero" }, { .value = 1, .label = "One" } };
static GUI_MenuItems items          = { &selected, 2, elements };

static void MenuContents(void)
{
    Rectangle final_shape;
    GUI_BeginOverlay(false, true);
        GUI_ButtonMenuContents(0, 0, 1, GUI_OverlayColors(), &items, &final_shape);
    GUI_EndOverlay(final_shape, true);
}

// A dropdown on the first row (window C only), a button filling the rest
static void Contents(GUI_Window *window)
{
    GUI_GridForY(40);
    if (window->id == WIN_C)
        GUI_ButtonMenu(GUI_MakeBox(GUI_GridAt(0, 0)), &menu_owner, "Menu", NULL, MenuContents);
    GUI_GridNextY();
    GUI_GridForY(window->workspace.height - 40);
    if (GUI_Button(GUI_MakeBox(GUI_GridNextY()), "Press", NULL))
        presses[window->id]++;
}

static void Open(int id, Rectangle shape)
{
    GUI_WindowOpt opt   = GUI_MakeWindowOpt(id, Contents);
    opt.shape           = shape;
    GUI_OpenWindowOpt(opt);
}

static void Frame(void)
{
    memset(presses, 0, sizeof(presses));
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

// Clicks where the mouse already is, then lets the button go
static void Click(Vector2 position)
{
    TEST_IN.mouse = position;
    Frame();
    TEST_Click(position);
}

static bool Only(int id)
{
    for (int i = 1; i <= 3; i++)
        if (presses[i] != (i == id ? 1 : 0)) return false;
    return true;
}

static bool SameRect(Rectangle a, Rectangle b)
{
    return a.x == b.x && a.y == b.y && a.width == b.width && a.height == b.height;
}

int main(void)
{
    InitArtWorkingDirectory();
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(800, 450, "GUI test: input while the z-order changes");
    SetTargetFPS(60);

    gui_state           = GUI_MakeStateDefault((Vector2){ 800, 450 });
    GUI_Setup gui_setup = GUI_LoadSetupDefault();
    gui_temp            = GUI_MakeTempDefault();
    GUI_SetContext(&gui_state, &gui_setup, &gui_temp);

    // A, B, C overlap around P; C in front
    Vector2 p = { 380, 280 };
    Open(WIN_A, (Rectangle){ 100, 60, 400, 300 });
    Frame();
    Open(WIN_B, (Rectangle){ 200, 90, 400, 300 });
    Frame();
    Open(WIN_C, (Rectangle){ 300, 120, 400, 300 });
    Frame();
    Frame();

    // A click over the three: only the front one
    Click(p);
    Frame();
    TEST_Expect("C pressed, not B nor A", Only(WIN_C));

    // Rapid clicks: B where only it and A are, then P at once: B in front now
    Click((Vector2){ 250, 300 });
    Frame();
    TEST_Expect("B raised and pressed", GUI_GetWindowZ(WIN_B) == 0 && Only(WIN_B));
    TEST_Click(p);
    Frame();
    TEST_Expect("the next click at P: B only", Only(WIN_B));

    // B minimized just before a click at P: C under it takes the click
    TEST_IN.mouse = p;
    Frame();
    GUI_MinimizeWindow(WIN_B);
    TEST_Click(p);
    Frame();
    TEST_Expect("minimized B takes no click, C does", Only(WIN_C) && GUI_GetWindowZ(WIN_C) == 0);
    GUI_RestoreWindow(WIN_B);
    Frame();

    // B closed just before a click at P: C again
    TEST_IN.mouse = p;
    Frame();
    GUI_RemoveWindow(WIN_B);
    TEST_Click(p);
    Frame();
    TEST_Expect("closed B takes no click, C does", Only(WIN_C));

    // A moved by its title, then minimized while moving: the move ends
    Vector2 title_a = { 130, 75 };
    Click(title_a);
    Frame();
    TEST_Drag((Vector2){ 160, 95 });
    Frame();
    TEST_Expect("A moving", gui_temp.window_current_action == EGUI_WindowAction_Moving);
    GUI_MinimizeWindow(WIN_A);
    Frame();
    TEST_Expect("minimized: no move left", gui_temp.window_current_action == EGUI_WindowAction_None);
    TEST_Release();
    Frame();
    Click(p);
    Frame();
    TEST_Expect("the next click works: C", Only(WIN_C));

    // A moved, then maximized while moving: it fills the limits and stays
    GUI_RestoreWindow(WIN_A);
    Frame();
    title_a = (Vector2){ GUI_GetWindow(WIN_A)->shape.x + 30, GUI_GetWindow(WIN_A)->shape.y + 15 };
    Click(title_a);
    Frame();
    TEST_Drag((Vector2){ title_a.x + 30, title_a.y + 20 });
    Frame();
    GUI_MaximizeWindow(WIN_A);
    Frame();
    TEST_Drag((Vector2){ title_a.x + 60, title_a.y + 40 });
    Frame();
    TEST_Release();
    Frame();
    TEST_Expect("maximized while moving: fills the limits", SameRect(GUI_GetWindow(WIN_A)->shape, limits));
    TEST_Expect("no move left", gui_temp.window_current_action == EGUI_WindowAction_None);
    GUI_UnmaximizeWindow(WIN_A);
    GUI_MinimizeWindow(WIN_A);
    Frame();

    // C's dropdown open, then a click on A: closes it, selects nothing, raises A
    GUI_RestoreWindow(WIN_A);
    GUI_RaiseWindow(WIN_C);
    Frame();
    Frame();
    Rectangle menu_c = { GUI_GetWindow(WIN_C)->workspace.x + 20, GUI_GetWindow(WIN_C)->workspace.y + 5, 60, 30 };
    Click((Vector2){ menu_c.x + 10, menu_c.y + 10 });
    Frame();
    TEST_Expect("C's dropdown open", GUI_OverlayOpenedBy(&menu_owner));
    Rectangle shape_a = GUI_GetWindow(WIN_A)->shape;
    Vector2 on_a      = { shape_a.x + 10, shape_a.y + shape_a.height - 10 };
    TEST_Expect("the click lands on A only", !CheckCollisionPointRec(on_a, GUI_GetWindow(WIN_C)->shape));
    Click(on_a);
    Frame();
    TEST_Expect("closed by a click on A", !GUI_OverlayOpenedBy(&menu_owner) && selected == 0);
    TEST_Expect("A raised", GUI_GetWindowZ(WIN_A) == 0);

    GUI_UnloadSetup(&gui_setup);
    GUI_UnloadState(&gui_state);
    CloseWindow();
    return TEST_FAILURES == 0 ? 0 : 1;
}
