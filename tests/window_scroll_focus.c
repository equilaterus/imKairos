// A window keeps its scroll when the focus moves to another window and back
// (user report: changing the focused window sent it back to the top).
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

// 20 rows: taller than the window
static void Contents(GUI_Window *window)
{
    (void)window;
    GUI_GridForY(30);
    for (int i = 0; i < 20; i++) GUI_Text(GUI_MakeBox(GUI_GridNextY()), "Row");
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

int main(void)
{
    InitArtWorkingDirectory();
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(800, 450, "GUI test: window scroll kept on focus change");
    SetTargetFPS(60);

    gui_state           = GUI_MakeStateDefault((Vector2){ 800, 450 });
    GUI_Setup gui_setup = GUI_LoadSetupDefault();
    gui_temp            = GUI_MakeTempDefault();
    GUI_SetContext(&gui_state, &gui_setup, &gui_temp);

    GUI_Window *a = Open(WIN_A, (Rectangle){ 20, 20, 340, 300 });
    GUI_Window *b = Open(WIN_B, (Rectangle){ 420, 20, 340, 300 });
    Frame();
    Frame();

    // Scroll A down with the wheel
    Vector2 in_a = { a->workspace.x + 50, a->workspace.y + 50 };
    Click(in_a);
    for (int i = 0; i < 5; i++) { TEST_Wheel(in_a, -1); Frame(); }
    Frame();
    float scrolled = a->scroll_offset;
    TEST_Expect("A scrolled", scrolled > 0);

    // Focus B (its body, then its title), then A again (its body)
    Click((Vector2){ b->workspace.x + 50, b->workspace.y + 50 });
    TEST_Expect("B focused: A keeps its scroll", a->scroll_offset == scrolled);
    Rectangle title_b = GUI_GetWindowTitle(b->shape);
    Click((Vector2){ title_b.x + 30, title_b.y + title_b.height / 2 });
    TEST_Expect("B's title clicked: A keeps its scroll", a->scroll_offset == scrolled);
    Click(in_a);
    TEST_Expect("A focused again: it keeps its scroll", a->scroll_offset == scrolled);
    Rectangle title_a = GUI_GetWindowTitle(a->shape);
    Click((Vector2){ title_a.x + 30, title_a.y + title_a.height / 2 });
    TEST_Expect("A's title clicked: it keeps its scroll", a->scroll_offset == scrolled);

    GUI_UnloadSetup(&gui_setup);
    GUI_UnloadState(&gui_state);
    CloseWindow();
    return TEST_FAILURES == 0 ? 0 : 1;
}
