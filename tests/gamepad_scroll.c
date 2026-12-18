// Scrolling with the gamepad (16-E, user request: the Steam Deck's left pad or
// a gamepad's left stick): the left stick scrolls as the wheel what is under
// the mouse (a window, a multiline input, which it focuses as the wheel
// does); with the mouse over no scroll, the focused one: a focused multiline
// input or file editor, else the front window. Pushed down scrolls down; a
// dead zone ignores a stick at rest; no gamepad or a speed of 0 scrolls
// nothing; the mouse wheel keeps working.
#define IDE_SYNTAX_HL 0
#define IMPLEMENT_ALL 1
#define STB_TRUETYPE_IMPLEMENTATION
#include "3rd/stb_truetype.h"
#include "global.h"
#include "gui.h"
#include "tests/input.h"

#define WIN_BACK    1
#define WIN_FRONT   2
#define WIN_EDITOR  3
#define DOC_PATH    "bin/tests-linux/gamepad_scroll.txt"

static GUI_State    gui_state;
static GUI_Temp     gui_temp;
static GUI_Document doc;
static char         lines[512];
static Rectangle    lines_shape;        // Where the front window drew its input
static Vector2      outside = { 790, 440 };   // Over no window

// Taller than the windows, so they scroll
static void Contents(GUI_Window *window)
{
    (void)window;
    GUI_GridForY(800);
    GUI_Text(GUI_MakeBox(GUI_GridNextY()), "Tall");
}

// A multiline input taller than it fits, then rows to scroll the window
static void FrontContents(GUI_Window *window)
{
    (void)window;
    GUI_GridForY(80);
    lines_shape = GUI_GridNextY();
    GUI_Input(GUI_MakeBox(lines_shape), lines, lines, sizeof(lines), EGUI_Input_Multi);
    GUI_GridForY(800);
    GUI_Text(GUI_MakeBox(GUI_GridNextY()), "Tall");
}

static void EditorContents(GUI_Window *window)
{
    (void)window;
    GUI_GridForY(150);
    GUI_FileEditor(GUI_MakeBox(GUI_GridNextY()), &doc);
}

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

// Some frames with the left stick at `y` and the mouse at `mouse`
static void Stick(float y, Vector2 mouse, int frames)
{
    TEST_IN.mouse   = mouse;
    TEST_IN.stick_y = y;
    for (int i = 0; i < frames; i++) Frame();
    TEST_IN.stick_y = 0;
    Frame();
}

int main(void)
{
    InitArtWorkingDirectory();
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(800, 450, "GUI test: scroll with the gamepad");
    SetTargetFPS(60);

    gui_state           = GUI_MakeStateDefault((Vector2){ 800, 450 });
    GUI_Setup gui_setup = GUI_LoadSetupDefault();
    gui_temp            = GUI_MakeTempDefault();
    GUI_SetContext(&gui_state, &gui_setup, &gui_temp);

    for (int i = 0; i < 30; i++) strcat(lines, "line\n");
    GUI_WindowOpt opt   = GUI_MakeWindowOpt(WIN_BACK, Contents);
    opt.shape           = (Rectangle){ 10, 10, 300, 250 };
    GUI_Window *back    = GUI_OpenWindowOpt(opt);
    opt                 = GUI_MakeWindowOpt(WIN_FRONT, FrontContents);
    opt.shape           = (Rectangle){ 400, 10, 300, 250 };
    GUI_Window *front   = GUI_OpenWindowOpt(opt);
    Frame();
    Frame();
    TEST_IN.gamepad     = true;

    // Under the mouse: the back window, as the wheel
    Vector2 over_back = { back->shape.x + 150, back->shape.y + 150 };
    Stick(1.0f, over_back, 10);
    float scrolled = back->scroll_offset;
    TEST_Expect("down: the window under the mouse scrolls down", scrolled > 0);
    TEST_Expect("down: the front window stays", front->scroll_offset == 0);
    Stick(-1.0f, over_back, 5);
    TEST_Expect("up: it scrolls back up", back->scroll_offset < scrolled);
    back->scroll_offset = 0;
    Stick(0.1f, over_back, 10);
    TEST_Expect("dead zone: a stick at rest scrolls nothing", back->scroll_offset == 0);
    TEST_Wheel(over_back, -1);  Frame();
    TEST_Expect("the mouse wheel keeps working", back->scroll_offset > 0);
    back->scroll_offset = 0;

    // Over the multiline input: it takes the focus and scrolls, not its window
    Vector2 over_lines = { lines_shape.x + 20, lines_shape.y + 20 };
    Stick(1.0f, over_lines, 10);
    TEST_Expect("over an input: it takes the focus", GUI_IsFocused(lines));
    float lines_scroll = gui_temp.focus_status.scroll_y;
    TEST_Expect("over an input: it scrolls", lines_scroll > 0);
    TEST_Expect("over an input: its window does not", front->scroll_offset == 0);

    // The mouse over no scroll: the focused input
    Stick(1.0f, outside, 10);
    TEST_Expect("outside: the focused input scrolls", gui_temp.focus_status.scroll_y > lines_scroll);
    TEST_Expect("outside: the windows do not", front->scroll_offset == 0 && back->scroll_offset == 0);

    // No focused scroll: the front window
    GUI_SetFocus(NULL);
    Frame();
    Stick(1.0f, outside, 10);
    TEST_Expect("outside, nothing focused: the front window scrolls", front->scroll_offset > 0);
    TEST_Expect("outside, nothing focused: the back window does not", back->scroll_offset == 0);
    front->scroll_offset = 0;

    // A focused file editor
    char error[256];
    SaveFileText(DOC_PATH, (char *)TextFormat("%s%s%s", lines, lines, lines));
    TEST_Expect("open", GUI_DocOpen(&doc, DOC_PATH, error, sizeof(error)));
    opt                 = GUI_MakeWindowOpt(WIN_EDITOR, EditorContents);
    opt.shape           = (Rectangle){ 200, 200, 300, 200 };
    GUI_OpenWindowOpt(opt);
    Frame();
    GUI_SetFocus(&doc);
    Frame();
    Stick(1.0f, outside, 10);
    TEST_Expect("outside: the focused file editor scrolls", doc.scroll_y > 0);
    TEST_Expect("outside: the windows do not", front->scroll_offset == 0 && back->scroll_offset == 0);
    GUI_DocClose(&doc);
    GUI_RemoveWindow(WIN_EDITOR);
    GUI_SetFocus(NULL);
    Frame();

    // Off: a speed of 0, or no gamepad
    gui_setup.gamepad_scroll = 0;
    Stick(1.0f, over_back, 10);
    TEST_Expect("speed 0: nothing scrolls", back->scroll_offset == 0);
    gui_setup.gamepad_scroll = GUI_GAMEPAD_SCROLL;
    TEST_IN.gamepad = false;
    Stick(1.0f, over_back, 10);
    TEST_Expect("no gamepad: nothing scrolls", back->scroll_offset == 0);

    GUI_UnloadSetup(&gui_setup);
    GUI_UnloadState(&gui_state);
    CloseWindow();
    return TEST_FAILURES == 0 ? 0 : 1;
}
