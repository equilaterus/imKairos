// Window lifecycle transitions (GUI_MinimizeWindow, GUI_RestoreWindow,
// GUI_MaximizeWindow, GUI_UnmaximizeWindow, GUI_RemoveWindow) and the
// z-order (GUI_SetWindowZ, GUI_GetWindowZ, GUI_CountWindows): a minimized
// window is not drawn, runs no contents, takes no input and goes to the back;
// restored it comes back in front as it was; maximized it fills the limits;
// closed or minimized, the focus and the overlay its contents took are
// cleared. Ids that are not open are ignored.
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
#define ROW_H 40

static GUI_State    gui_state;
static GUI_Temp     gui_temp;
static Rectangle    limits          = { 0, 40, 800, 370 };
static int          runs[4];                // Contents runs per window, last frame
static char         text_a[32]      = "focus me";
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

// Window A: an input on row 0 and a menu on row 1
static void Contents(GUI_Window *window)
{
    runs[window->id]++;
    GUI_GridForY(ROW_H);
    if (window->id != WIN_A) return;
    GUI_Input(GUI_MakeBox(GUI_GridNextY()), text_a, text_a, sizeof(text_a), EGUI_Input_Text);
    GUI_ButtonMenu(GUI_MakeBox(GUI_GridAt(0, 0)), &menu_owner, "Menu", NULL, MenuContents);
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

static void Click(Vector2 position)     { TEST_Click(position); Frame(); }

static bool SameRect(Rectangle a, Rectangle b)
{
    return a.x == b.x && a.y == b.y && a.width == b.width && a.height == b.height;
}

static Vector2 Center(Rectangle shape)
{
    return (Vector2){ shape.x + shape.width / 2, shape.y + shape.height / 2 };
}

int main(void)
{
    InitArtWorkingDirectory();
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(800, 450, "GUI test: window lifecycle");
    SetTargetFPS(60);

    gui_state           = GUI_MakeStateDefault((Vector2){ 800, 450 });
    GUI_Setup gui_setup = GUI_LoadSetupDefault();
    gui_temp            = GUI_MakeTempDefault();
    GUI_SetContext(&gui_state, &gui_setup, &gui_temp);

    // A, B and C overlap; C is in front
    Rectangle shape_a = { 40, 60, 400, 300 }, shape_b = { 200, 80, 400, 300 }, shape_c = { 360, 100, 400, 300 };
    Open(WIN_A, shape_a);
    Open(WIN_B, shape_b);
    Open(WIN_C, shape_c);
    Frame();
    TEST_Expect("three windows", GUI_CountWindows() == 3);
    TEST_Expect("opened last, in front", GUI_GetWindowZ(WIN_C) == 0);
    GUI_SetWindowZ(WIN_B, 1);
    TEST_Expect("opening order", gui_state.open_list[0] == WIN_A && gui_state.open_list[1] == WIN_B &&
                                 gui_state.open_list[2] == WIN_C && gui_state.open_list[3] == 0);

    // Z-order moves
    GUI_SetWindowZ(WIN_A, 0);
    TEST_Expect("A to the front", GUI_GetWindowZ(WIN_A) == 0 && GUI_GetWindowZ(WIN_C) == 1 && GUI_GetWindowZ(WIN_B) == 2);
    GUI_SetWindowZ(WIN_A, 99);
    TEST_Expect("A to the back (clamped)", GUI_GetWindowZ(WIN_A) == 2 && GUI_GetWindowZ(WIN_C) == 0);
    GUI_SetWindowZ(WIN_B, 0);
    GUI_SetWindowZ(WIN_B, 1);
    TEST_Expect("B one place back", GUI_GetWindowZ(WIN_C) == 0 && GUI_GetWindowZ(WIN_B) == 1);
    GUI_RaiseWindow(WIN_A);
    Frame();
    TEST_Expect("A raised and drawn in front", GUI_GetWindowZ(WIN_A) == 0 && runs[WIN_A] == 1);

    // Focus an input of A and open its menu
    Rectangle input_a = { shape_a.x + 20, 0, 100, ROW_H };
    input_a.y = GUI_GetWindow(WIN_A)->workspace.y + 5;
    Click(Center(input_a));
    TEST_Expect("A's input focused", gui_temp.control_focus_ptr == text_a);

    // Minimize A: not drawn, no contents, sent to the back, focus cleared
    GUI_MinimizeWindow(WIN_A);
    Frame();
    TEST_Expect("A minimized", GUI_GetWindow(WIN_A)->minimized);
    TEST_Expect("A runs no contents", runs[WIN_A] == 0 && runs[WIN_B] == 1 && runs[WIN_C] == 1);
    TEST_Expect("A at the back", GUI_GetWindowZ(WIN_A) == 2);
    TEST_Expect("A's input lost the focus", gui_temp.control_focus_ptr == NULL);
    TEST_Expect("A keeps its shape", SameRect(GUI_GetWindow(WIN_A)->shape, shape_a));

    // A click where only A was does not reach it
    Click((Vector2){ 60, 200 });
    TEST_Expect("no window under the click", gui_temp.window_target_id == GUI_NO_WIN);
    TEST_Expect("A stays at the back", GUI_GetWindowZ(WIN_A) == 2);

    // Restore: in front, as it was
    GUI_RestoreWindow(WIN_A);
    Frame();
    TEST_Expect("A restored in front", !GUI_GetWindow(WIN_A)->minimized && GUI_GetWindowZ(WIN_A) == 0 && runs[WIN_A] == 1);
    TEST_Expect("A's shape back", SameRect(GUI_GetWindow(WIN_A)->shape, shape_a));

    // Maximize: fills the limits; minimized and restored it stays maximized
    GUI_MaximizeWindow(WIN_B);
    Frame();
    TEST_Expect("B maximized in front", GUI_GetWindow(WIN_B)->maximized && GUI_GetWindowZ(WIN_B) == 0);
    TEST_Expect("B fills the limits", SameRect(GUI_GetWindow(WIN_B)->shape, limits));
    limits = (Rectangle){ 0, 40, 700, 300 };    // The app is resized
    Frame();
    TEST_Expect("B follows the new limits", SameRect(GUI_GetWindow(WIN_B)->shape, limits));
    GUI_MinimizeWindow(WIN_B);
    GUI_RestoreWindow(WIN_B);
    Frame();
    TEST_Expect("B restored maximized", GUI_GetWindow(WIN_B)->maximized && SameRect(GUI_GetWindow(WIN_B)->shape, limits));
    limits = (Rectangle){ 0, 40, 800, 370 };    // Back to its size: the floating shape fits again
    GUI_UnmaximizeWindow(WIN_B);
    Frame();
    TEST_Expect("B's floating shape back", !GUI_GetWindow(WIN_B)->maximized && SameRect(GUI_GetWindow(WIN_B)->shape, shape_b));

    // Close A with its menu open: the overlay closes
    GUI_RaiseWindow(WIN_A);
    Frame();
    Rectangle menu_a = { shape_a.x + 20, GUI_GetWindow(WIN_A)->workspace.y + ROW_H + 5, 100, 30 };
    Click(Center(menu_a));
    Frame();
    TEST_Expect("A's menu open", GUI_OverlayOpenedBy(&menu_owner));
    GUI_RemoveWindow(WIN_A);
    Frame();
    TEST_Expect("A closed", GUI_GetWindow(WIN_A) == NULL && GUI_CountWindows() == 2);
    TEST_Expect("A's menu closed", !GUI_OverlayOpenedBy(&menu_owner));

    // Ids that are not open are ignored
    GUI_MinimizeWindow(WIN_A);
    GUI_RestoreWindow(WIN_A);
    GUI_MaximizeWindow(WIN_A);
    GUI_UnmaximizeWindow(WIN_A);
    GUI_SetWindowZ(WIN_A, 0);
    GUI_RaiseWindow(WIN_A);
    Frame();
    TEST_Expect("not open: ignored", GUI_CountWindows() == 2 && GUI_GetWindowZ(WIN_A) == -1);

    GUI_UnloadSetup(&gui_setup);
    GUI_UnloadState(&gui_state);
    CloseWindow();
    return TEST_FAILURES == 0 ? 0 : 1;
}
