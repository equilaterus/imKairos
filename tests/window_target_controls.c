// Controls inside a window take the mouse only while their window is the
// target, the top window under the mouse, and the focused one. A control
// covered by another window is not pressed. A window without focus shows no
// hover on its controls; the click that focuses it already presses them.
#define IMPLEMENT_ALL
#include "gui.h"
#include "tests/input.h"

#define WIN_BACK 1
#define WIN_TOP 2

static GUI_State    gui_state;
static GUI_Temp     gui_temp;
static Rectangle    button_shape    = { 120, 120, 300, 40 };   // Inside the back window
static bool         button_pressed;
static bool         button_hovered;

static void BackContents(GUI_Window *window)
{
    (void)window;
    button_hovered = GUI_CheckCollisionCursorControlWin(button_shape);
    button_pressed = GUI_Button(GUI_MakeBox(button_shape), "Button", NULL);
}

static void TopContents(GUI_Window *window) { (void)window; }

static void Frame(void)
{
    BeginTextureMode(gui_state.buffer);
    ClearBackground(BLACK);
    GUI_BeginDraw(EGUI_Cursor_Default);
    GUI_ResetStyleDefaults();
        GUI_UpdateAndDrawWindows(GetScreenRect());
    GUI_EndDraw();
    EndTextureMode();

    BeginDrawing();
        ClearBackground(BLACK);
    EndDrawing();
    TEST_EndFrame();
}

static void Click(Vector2 position)     { TEST_Click(position); Frame(); }

int main(void)
{
    InitArtWorkingDirectory();
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(800, 450, "GUI test: controls of the target window");
    SetTargetFPS(60);

    gui_state           = GUI_MakeStateDefault((Vector2){ 800, 450 });
    GUI_Setup gui_setup = GUI_LoadSetupDefault();
    gui_temp            = GUI_MakeTempDefault();
    GUI_SetContext(&gui_state, &gui_setup, &gui_temp);

    GUI_Window *back = GUI_OpenWindow(WIN_BACK, "Back", EGUI_ThemeColor_Gray, NULL, true, BackContents);
    back->shape = (Rectangle){ 100, 60, 400, 300 };
    GUI_Window *top  = GUI_OpenWindow(WIN_TOP, "Top", EGUI_ThemeColor_Gray, NULL, true, TopContents);
    top->shape  = (Rectangle){ 300, 40, 400, 300 };     // Covers the right part of the button
    gui_state.force_z_index = WIN_TOP;
    Frame();
    TEST_Expect("the top window is on top", gui_state.z_index[0] == WIN_TOP);

    Vector2 covered     = { 400, 140 };
    Vector2 uncovered   = { 200, 140 };

    // Covered by the top window: no hover, no press, the top window keeps the focus
    TEST_IN.mouse = covered;    Frame();
    TEST_Expect("no hover under the top window", !button_hovered);
    Click(covered);
    TEST_Expect("covered button not pressed", !button_pressed);
    TEST_Expect("the top window keeps the focus", gui_state.z_index[0] == WIN_TOP);

    // Uncovered but the back window has no focus: no hover
    TEST_IN.mouse = uncovered;  Frame();
    TEST_Expect("no hover in a window without focus", !button_hovered);

    // The click that focuses the back window presses the button
    Click(uncovered);
    TEST_Expect("the back window gets the focus", gui_state.z_index[0] == WIN_BACK);
    TEST_Expect("the focusing click presses the button", button_pressed);
    Frame();
    TEST_Expect("hover once focused", button_hovered);

    // Now on top, the whole button works
    Click(covered);
    TEST_Expect("the button works where the top window was over it", button_pressed);

    GUI_UnloadSetup(&gui_setup);
    GUI_UnloadState(&gui_state);
    CloseWindow();
    return TEST_FAILURES == 0 ? 0 : 1;
}
