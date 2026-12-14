// Removing a window clears every reference to it: a move started on its title
// bar does not keep the controls inactive, the next window takes the
// z-priority, a window closed from its own panel does not run its contents and
// a pending forced z-index is dropped.
#define IDE_SYNTAX_HL 0
#define IMPLEMENT_ALL 1
#define STB_TRUETYPE_IMPLEMENTATION
#include "3rd/stb_truetype.h"
#include "global.h"
#include "gui.h"
#include "tests/input.h"

#define WIN_A 1
#define WIN_B 2

static GUI_State    gui_state;
static GUI_Temp     gui_temp;
static Rectangle    button_shape    = { 600, 400, 150, 30 };
static bool         button_pressed;
static int          contents_calls[3];      // By window id; [0] counts freed windows
static int          remove_after_windows;   // Window removed after the windows run

static void Contents(GUI_Window *window)
{
    contents_calls[window->id]++;
}

static void Frame(void)
{
    BeginTextureMode(gui_state.buffer);
    ClearBackground(BLACK);
    GUI_BeginDraw(EGUI_Cursor_Default);
    GUI_ResetStyleDefaults();
        button_pressed = GUI_Button(GUI_MakeBox(button_shape), "Button", NULL);
        GUI_UpdateAndDrawWindows(GetScreenRect());
        if (remove_after_windows) {
            GUI_RemoveWindow(remove_after_windows);
            remove_after_windows = 0;
        }
    GUI_EndDraw();
    EndTextureMode();

    BeginDrawing();
        ClearBackground(BLACK);
    EndDrawing();
    TEST_EndFrame();
}

// Keeps the left button held at `position` for the next frame.
static void Hold(Vector2 position)
{
    TEST_IN.mouse      = position;
    TEST_IN.mouse_down = true;
}

static GUI_Window *Open(int id, float x)
{
    GUI_Window *window = GUI_OpenWindow(id, "Window", EGUI_ThemeColor_Gray, NULL, true, Contents);
    window->shape = (Rectangle){ x, 40, 320, 240 };
    Frame();
    return window;
}

// Point on the title bar of `window`, away from its panel.
static Vector2 Title(GUI_Window *window)
{
    Rectangle title = GUI_GetWindowTitle(window->shape);
    return (Vector2){ title.x + 40, title.y + title.height / 2 };
}

static void ExpectInt(const char *name, int actual, int expected)
{
    char what[128];
    snprintf(what, sizeof(what), "%s: %d (expected %d)", name, actual, expected);
    TEST_Expect(what, actual == expected);
}

int main(void)
{
    InitArtWorkingDirectory();
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(800, 450, "GUI test: remove windows");
    SetTargetFPS(60);

    gui_state           = GUI_MakeStateDefault((Vector2){ 800, 450 });
    GUI_Setup gui_setup = GUI_LoadSetupDefault();
    gui_temp            = GUI_MakeTempDefault();
    GUI_SetContext(&gui_state, &gui_setup, &gui_temp);

    // Removed during a move started on its title bar
    GUI_Window *a = Open(WIN_A, 40);
    TEST_Click(Title(a));
    Frame();
    ExpectInt("pressing the title starts a move", gui_temp.window_current_action, EGUI_WindowAction_Moving);
    Hold(Title(a));
    remove_after_windows = WIN_A;
    Frame();
    Frame();    // Released
    ExpectInt("move cleared after remove", gui_temp.window_current_action, EGUI_WindowAction_None);
    TEST_Click((Vector2){ button_shape.x + 10, button_shape.y + 10 });
    Frame();
    TEST_Expect("a control works after the remove", button_pressed);

    // The next window takes the z-priority (A opens last, so it is in front)
    GUI_Window *b = Open(WIN_B, 420);
    a = Open(WIN_A, 40);
    ExpectInt("z-priority before", gui_state.z_index[0], WIN_A);
    GUI_RemoveWindow(WIN_A);
    ExpectInt("z-priority after removing the top window", gui_state.z_index[0], WIN_B);
    ExpectInt("no gap left in the z-order", gui_state.z_index[1], 0);
    float b_x = b->shape.x;
    TEST_Click(Title(b));   Frame();
    Hold((Vector2){ Title(b).x - 50, Title(b).y });         Frame();
    Frame();    // Released
    TEST_Expect("the next window can be moved at once", b->shape.x < b_x);
    GUI_RemoveWindow(WIN_B);
    Frame();

    // Closed from its own panel
    a = Open(WIN_A, 40);
    Rectangle close     = GUI_GetWindowButton(a->shape, EGUI_WindowButton_Close);
    TEST_Click((Vector2){ close.x + close.width / 2, close.y + close.height / 2 });
    Frame();
    TEST_Expect("closed from the panel", GUI_GetWindow(WIN_A) == NULL);
    ExpectInt("no contents for the closed window", contents_calls[0], 0);
    ExpectInt("window being processed reset", gui_temp.window_current_id, GUI_NO_WIN);

    // A forced z-index of a removed window is dropped
    a = Open(WIN_A, 40);
    GUI_ForceZindex(WIN_A);
    GUI_RemoveWindow(WIN_A);
    ExpectInt("forced z-index dropped", gui_state.force_z_index, 0);
    Frame();

    // Free slots are not windows
    TEST_Expect("GUI_GetWindow(0) is NULL", GUI_GetWindow(0) == NULL);
    GUI_RemoveWindow(WIN_B);
    GUI_RemoveWindow(0);
    TEST_Expect("removing a missing window is harmless", true);

    GUI_UnloadSetup(&gui_setup);
    GUI_UnloadState(&gui_state);
    CloseWindow();
    return TEST_FAILURES == 0 ? 0 : 1;
}
