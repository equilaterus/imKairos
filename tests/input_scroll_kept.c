// An input keeps its scroll when it loses the focus (user report: changing
// the focused window sent the Editor back to the top): unfocused it is drawn
// where it was left, and a click on it lands on the line drawn under the
// mouse, not on the first one.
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
static Rectangle    limits  = { 0, 0, 800, 450 };
static char         text[1024];
static char         other[32] = "other";

// A: a multiline input of 40 lines filling the window; B: a single-line input
static void Contents(GUI_Window *window)
{
    GUI_GridForXY(0, 0, 0);
    if (window->id == WIN_A) GUI_Input(GUI_MakeBox(GUI_GridNextY()), text, text, sizeof(text), EGUI_Input_Multi);
    else                     GUI_Input(GUI_MakeBox(GUI_GridNextY()), other, other, sizeof(other), EGUI_Input_Text);
}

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

static void Click(Vector2 at)
{
    TEST_IN.mouse = at;     Frame();    // The mouse gets there first
    TEST_Click(at);         Frame();
    Frame();
}

// Line of byte `offset` of the text
static int LineOf(int offset)
{
    int line = 0;
    for (int i = 0; i < offset && text[i] != '\0'; i++) if (text[i] == '\n') line++;
    return line;
}

int main(void)
{
    InitArtWorkingDirectory();
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(800, 450, "GUI test: input scroll kept without focus");
    SetTargetFPS(60);

    gui_state           = GUI_MakeStateDefault((Vector2){ 800, 450 });
    GUI_Setup gui_setup = GUI_LoadSetupDefault();
    gui_temp            = GUI_MakeTempDefault();
    GUI_SetContext(&gui_state, &gui_setup, &gui_temp);

    for (int i = 0; i < 40; i++) {
        char line[16];
        snprintf(line, sizeof(line), "line %d\n", i);
        strcat(text, line);
    }
    GUI_Window *a = Open(WIN_A, (Rectangle){ 20, 20, 360, 300 });
    GUI_Window *b = Open(WIN_B, (Rectangle){ 420, 20, 340, 300 });
    Frame();
    Frame();

    // Focus A's input and scroll it down with the wheel
    Vector2 top_of_a = { a->workspace.x + 40, a->workspace.y + 12 };
    Click(top_of_a);
    TEST_Expect("A's input focused", gui_temp.control_focus_ptr == text);
    for (int i = 0; i < 10; i++) { TEST_Wheel(top_of_a, -1); Frame(); }
    Frame();
    float scrolled = gui_temp.focus_status.scroll_y;
    TEST_Expect("A's input scrolled", scrolled > 0);

    // Focus B's input: A keeps its scroll
    Click((Vector2){ b->workspace.x + 40, b->workspace.y + 12 });
    TEST_Expect("B's input focused", gui_temp.control_focus_ptr == other);

    // Back to A, on its top line: the caret lands on the line drawn there
    Click(top_of_a);
    TEST_Expect("A focused again: scroll back", gui_temp.focus_status.scroll_y == scrolled);
    TEST_Expect("the click lands on the scrolled line, not the first", LineOf(gui_temp.focus_status.blink_cursor) > 0);

    GUI_UnloadSetup(&gui_setup);
    GUI_UnloadState(&gui_state);
    CloseWindow();
    return TEST_FAILURES == 0 ? 0 : 1;
}
