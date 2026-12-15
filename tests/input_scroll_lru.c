// The kept scrolls of the inputs (GUI_INPUT_SCROLLS of them) drop the least
// recently focused input, not the first one kept: an input focused often keeps
// its scroll however many others get the focus.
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
static char         others[GUI_INPUT_SCROLLS][8];
static int          other   = 0;            // The input B shows

// A: a multiline input of 40 lines; B: one single-line input, others[other]
static void Contents(GUI_Window *window)
{
    GUI_GridForXY(0, 0, 0);
    if (window->id == WIN_A) GUI_Input(GUI_MakeBox(GUI_GridNextY()), text, text, sizeof(text), EGUI_Input_Multi);
    else                     GUI_Input(GUI_MakeBox(GUI_GridNextY()), others[other], others[other], sizeof(others[other]), EGUI_Input_Text);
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

// Focuses `count` of B's inputs, each one a new input
static void FocusOthers(GUI_Window *b, int count)
{
    for (int i = 0; i < count; i++) {
        other = (other + 1) % GUI_INPUT_SCROLLS;
        Click((Vector2){ b->workspace.x + 40, b->workspace.y + 12 });
    }
}

int main(void)
{
    InitArtWorkingDirectory();
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(800, 450, "GUI test: kept input scrolls drop the least recently focused");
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
    for (int i = 0; i < GUI_INPUT_SCROLLS; i++) snprintf(others[i], sizeof(others[i]), "%d", i);
    GUI_Window *a = Open(WIN_A, (Rectangle){ 20, 20, 360, 300 });
    GUI_Window *b = Open(WIN_B, (Rectangle){ 420, 20, 340, 300 });
    Frame();
    Frame();

    // A is the first input kept: focus it and scroll it down
    Vector2 top_of_a = { a->workspace.x + 40, a->workspace.y + 12 };
    Click(top_of_a);
    for (int i = 0; i < 10; i++) { TEST_Wheel(top_of_a, -1); Frame(); }
    Frame();
    float scrolled = gui_temp.focus_status.scroll_y;
    TEST_Expect("A scrolled", scrolled > 0);

    // The table fills up, A is focused again, then as many new inputs again
    FocusOthers(b, GUI_INPUT_SCROLLS - 1);
    Click(top_of_a);
    TEST_Expect("A focused again: scroll back", gui_temp.focus_status.scroll_y == scrolled);
    FocusOthers(b, GUI_INPUT_SCROLLS - 1);
    Click(top_of_a);
    TEST_Expect("A recently focused: still kept", gui_temp.focus_status.scroll_y == scrolled);

    // More new inputs than the table holds since A was focused: A is dropped
    FocusOthers(b, GUI_INPUT_SCROLLS);
    Click(top_of_a);
    TEST_Expect("A least recently focused: dropped", gui_temp.focus_status.scroll_y == 0);

    GUI_UnloadSetup(&gui_setup);
    GUI_UnloadState(&gui_state);
    CloseWindow();
    return TEST_FAILURES == 0 ? 0 : 1;
}
