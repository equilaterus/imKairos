// Two text inputs in two windows: click, type and edit each one in turn.
// Records the current behavior so later text editing tasks keep it.
#define IMPLEMENT_ALL
#include "gui.h"
#include "tests/input.h"

static char         text_a[32]  = "";
static char         text_b[32]  = "";
static Rectangle    shape_a     = { 0 };
static Rectangle    shape_b     = { 0 };

static void ContentsA(GUI_Window *window)
{
    shape_a = (Rectangle){ window->workspace.x + 8, window->workspace.y + 8, 200, 30 };
    GUI_Input(GUI_MakeBox(shape_a), text_a, text_a, sizeof(text_a), EGUI_Input_Text);
}

static void ContentsB(GUI_Window *window)
{
    shape_b = (Rectangle){ window->workspace.x + 8, window->workspace.y + 8, 200, 30 };
    GUI_Input(GUI_MakeBox(shape_b), text_b, text_b, sizeof(text_b), EGUI_Input_Text);
}

// Clicking near the right edge places the caret after the last character.
static Vector2 RightEnd(Rectangle shape)
{
    return (Vector2){ shape.x + shape.width - 4, shape.y + shape.height / 2 };
}

static void Frame(GUI_State *gui_state)
{
    BeginTextureMode(gui_state->buffer);
    ClearBackground(BLACK);
    GUI_BeginDraw(EGUI_Cursor_Default);
        GUI_UpdateAndDrawWindows(GetScreenRect());
    GUI_EndDraw();
    EndTextureMode();

    BeginDrawing();
        DrawTextureRec(gui_state->buffer.texture,
            FlipYRec(GetSourceRec(gui_state->buffer.texture)),
            (Vector2){ 0, 0 }, WHITE);
    EndDrawing();
    TEST_EndFrame();
}

int main(void)
{
    InitArtWorkingDirectory();
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(800, 450, "GUI test: input focus");
    SetTargetFPS(60);

    static GUI_State gui_state;
    static GUI_Setup gui_setup;
    static GUI_Temp  gui_temp;
    gui_state = GUI_MakeStateDefault((Vector2){ 800, 450 });
    gui_setup = GUI_LoadSetupDefault();
    gui_temp  = GUI_MakeTempDefault();
    GUI_SetContext(&gui_state, &gui_setup, &gui_temp);

    GUI_OpenWindow(1, "A", EGUI_ThemeColor_Gray, NULL, true, ContentsA)->shape.x = 40;
    GUI_OpenWindow(2, "B", EGUI_ThemeColor_Green, NULL, true, ContentsB)->shape.x = 420;

    Frame(&gui_state);  // Lays out the inputs

    TEST_Click(RightEnd(shape_a));  Frame(&gui_state);
    TEST_Type("abc");               Frame(&gui_state);
    TEST_Click(RightEnd(shape_b));  Frame(&gui_state);
    TEST_Type("xy");                Frame(&gui_state);
    TEST_Click(RightEnd(shape_a));  Frame(&gui_state);
    TEST_Type("Z");                 Frame(&gui_state);
    TEST_ExpectString("type in A, B, then A again", text_a, "abcZ");
    TEST_ExpectString("B keeps its own text", text_b, "xy");

    TEST_Key(KEY_HOME);             Frame(&gui_state);
    TEST_Type("0");                 Frame(&gui_state);
    TEST_ExpectString("Home then type in A", text_a, "0abcZ");

    TEST_Click(RightEnd(shape_b));  Frame(&gui_state);
    TEST_Key(KEY_BACKSPACE);        Frame(&gui_state);
    TEST_ExpectString("Backspace in B", text_b, "x");
    TEST_ExpectString("A is unchanged", text_a, "0abcZ");

    CloseWindow();
    return TEST_FAILURES == 0 ? 0 : 1;
}
