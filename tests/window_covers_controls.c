// Controls outside the windows are drawn under them: while the mouse is over a
// window, a button or input it covers is not under the mouse (no press, no
// focus, no text cursor). The part of a control the window leaves uncovered
// still works, and so does the whole control once the window moves away. A
// window covered by another one does not close from its covered panel.
#define IMPLEMENT_ALL
#include "gui.h"
#include "tests/input.h"

#define WIN_ID 1
#define WIN_TOP 2

static GUI_State    gui_state;
static GUI_Temp     gui_temp;
static Rectangle    button_shape    = { 60, 100, 300, 30 };    // Its left part sticks out of the window
static Rectangle    input_shape     = { 60, 160, 300, 30 };
static char         text[16]        = "abc";
static bool         button_pressed;
static GUI_Window   *window;

static void Contents(GUI_Window *contents_window) { (void)contents_window; }

static void Frame(void)
{
    BeginTextureMode(gui_state.buffer);
    ClearBackground(BLACK);
    GUI_BeginDraw(EGUI_Cursor_Default);
    GUI_ResetStyleDefaults();
        button_pressed = GUI_Button(GUI_MakeBox(button_shape), "Button", NULL);
        GUI_Input(GUI_MakeBox(input_shape), text, text, sizeof(text), EGUI_Input_Text);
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
    InitWindow(800, 450, "GUI test: windows cover the controls under them");
    SetTargetFPS(60);

    gui_state           = GUI_MakeStateDefault((Vector2){ 800, 450 });
    GUI_Setup gui_setup = GUI_LoadSetupDefault();
    gui_temp            = GUI_MakeTempDefault();
    GUI_SetContext(&gui_state, &gui_setup, &gui_temp);

    window = GUI_OpenWindow(WIN_ID, "Window", EGUI_ThemeColor_Gray, NULL, true, Contents);
    window->shape = (Rectangle){ 200, 60, 320, 240 };
    Frame();

    Vector2 covered_button   = { 300, 115 };
    Vector2 uncovered_button = { 100, 115 };
    Vector2 covered_input    = { 300, 175 };

    // Covered: no press, no focus, no text cursor
    Click(covered_button);
    TEST_Expect("covered button not pressed", !button_pressed);
    Click(covered_input);
    TEST_Expect("covered input not focused", gui_temp.control_focus_ptr != text);
    TEST_IN.mouse = covered_input;  Frame();
    TEST_Expect("no text cursor over a covered input", gui_temp.cursor != EGUI_Cursor_Text);

    // The uncovered part of the button still works
    Click(uncovered_button);
    TEST_Expect("uncovered part pressed", button_pressed);

    // Once the window moves away, the whole controls work
    window->shape.x = 420;
    Frame();
    Click(covered_button);
    TEST_Expect("button pressed after the window moved", button_pressed);
    Click(covered_input);
    TEST_Expect("input focused after the window moved", gui_temp.control_focus_ptr == text);

    // The close button of a window covered by another window
    Rectangle   panel   = GUI_GetWindowPanel(window->shape);
    float       border  = GUI_GetFontSetup(gui_setup.font)->border * gui_state.scale;
    float       icon    = GUI_GetIconSmallWidth();
    Vector2     close   = { panel.x + border + icon / 2, panel.y + icon / 2 };
    GUI_Window  *top    = GUI_OpenWindow(WIN_TOP, "Top", EGUI_ThemeColor_Gray, NULL, true, Contents);
    top->shape = (Rectangle){ close.x - 200, close.y - 20, 320, 240 };
    Frame();
    gui_state.force_z_index = WIN_TOP;      // Raise it
    Frame();
    TEST_Expect("the covering window is on top", gui_state.z_index[0] == WIN_TOP);
    Click(close);
    TEST_Expect("covered close button does nothing", GUI_GetWindow(WIN_ID) != NULL);

    GUI_UnloadSetup(&gui_setup);
    GUI_UnloadState(&gui_state);
    CloseWindow();
    return TEST_FAILURES == 0 ? 0 : 1;
}
