// When the application stops drawing a focused input, the focus is dropped:
// when the input comes back, it has no focus and the keys do not reach it
// until it is clicked again.
#define IMPLEMENT_ALL
#include "gui.h"
#include "tests/input.h"

static GUI_State    gui_state;
static GUI_Temp     gui_temp;
static char         text[32]    = "";
static Rectangle    shape       = { 40, 40, 200, 30 };
static bool         show_input  = true;

static void Frame(void)
{
    BeginTextureMode(gui_state.buffer);
    ClearBackground(BLACK);
    GUI_BeginDraw(EGUI_Cursor_Default);
    GUI_ResetStyleDefaults();
        if (show_input)
            GUI_Input(GUI_MakeBox(shape), text, text, sizeof(text), EGUI_Input_Text);
    GUI_EndDraw();
    EndTextureMode();

    BeginDrawing();
        ClearBackground(BLACK);
    EndDrawing();
    TEST_EndFrame();
}

int main(void)
{
    InitArtWorkingDirectory();
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(800, 450, "GUI test: the owner of the focus is gone");
    SetTargetFPS(60);

    gui_state           = GUI_MakeStateDefault((Vector2){ 800, 450 });
    GUI_Setup gui_setup = GUI_LoadSetupDefault();
    gui_temp            = GUI_MakeTempDefault();
    GUI_SetContext(&gui_state, &gui_setup, &gui_temp);
    Frame();

    Vector2 inside = { shape.x + shape.width - 4, shape.y + shape.height / 2 };
    TEST_Click(inside);     Frame();
    TEST_Type("ab");        Frame();
    TEST_ExpectString("typed while focused", text, "ab");

    // The application stops drawing the input for one frame; the next
    // frame starts without the focus, so it comes back without it and the
    // keys do not reach it
    show_input = false;     Frame();
    show_input = true;      Frame();
    TEST_Expect("focus dropped", gui_temp.control_focus_ptr == NULL);
    TEST_Type("x");         Frame();
    TEST_Expect("no focus when it comes back", gui_temp.control_focus_ptr != text);
    TEST_ExpectString("keys do not reach it", text, "ab");

    // A click gives it the focus again
    TEST_Click(inside);     Frame();
    TEST_Type("c");         Frame();
    TEST_ExpectString("typed after the click", text, "abc");

    GUI_UnloadSetup(&gui_setup);
    GUI_UnloadState(&gui_state);
    CloseWindow();
    return TEST_FAILURES == 0 ? 0 : 1;
}
