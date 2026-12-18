// A control of a window takes the mouse only inside the window workspace:
// the part scrolled up under the title bar, or sticking out of the window,
// is not pressed. The visible part is.
#define IMPLEMENT_ALL
#include "gui.h"
#include "tests/input.h"

#define WIN_ID 1
#define ROW_H 40

static GUI_State    gui_state;
static GUI_Temp     gui_temp;
static bool         pressed[10];
static Rectangle    rows[10];
static GUI_Window   *window;

// Ten rows of buttons, taller than the window, so it scrolls
static void Contents(GUI_Window *contents_window)
{
    (void)contents_window;
    GUI_GridForY(ROW_H);
    for (int i = 0; i < 10; i++) {
        rows[i]     = GUI_GridNextY();
        pressed[i]  = GUI_Button(GUI_MakeBox(rows[i]), "Row", NULL);
    }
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

// The mouse gets there first, as a real one does: a press on the title bar
// moves the window by the mouse motion since the last frame. A frame
// without the button ends that move.
static void Click(Vector2 position)
{
    TEST_IN.mouse = position;   Frame();
    TEST_Click(position);       Frame();
}
static void Release(void)       { Frame(); }

int main(void)
{
    InitArtWorkingDirectory();
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(800, 450, "GUI test: controls outside the window workspace");
    SetTargetFPS(60);

    gui_state           = GUI_MakeStateDefault((Vector2){ 800, 450 });
    GUI_Setup gui_setup = GUI_LoadSetupDefault();
    gui_temp            = GUI_MakeTempDefault();
    GUI_SetContext(&gui_state, &gui_setup, &gui_temp);

    window = GUI_OpenWindow(WIN_ID, "Window", EGUI_ThemeColor_Gray, NULL, true, Contents);
    window->shape = (Rectangle){ 100, 60, 400, 250 };
    Frame();
    Frame();
    TEST_Expect("the window scrolls", window->content_height > window->workspace.height);

    // Scroll one row and a half: row 1 is half under the title bar
    window->scroll_offset = ROW_H * 1.5f;
    Frame();
    Rectangle   workspace   = window->workspace;
    Rectangle   row1        = rows[1];
    TEST_Expect("row 1 starts above the workspace", row1.y < workspace.y && row1.y + row1.height > workspace.y);

    Vector2 hidden  = { row1.x + 20, row1.y + 5 };                  // Under the title bar
    Vector2 visible = { row1.x + 20, row1.y + row1.height - 5 };    // In the workspace
    Click(hidden);
    TEST_Expect("hidden part not pressed", !pressed[1]);
    Release();
    Click(visible);
    TEST_Expect("visible part pressed", pressed[1]);

    // A row partly below the workspace: the part out of the window does nothing
    int last = 0;
    for (int i = 0; i < 10; i++)
        if (rows[i].y < workspace.y + workspace.height) last = i;
    Rectangle   cut     = rows[last];
    Vector2     inside  = { cut.x + 20, workspace.y + workspace.height - 3 };
    Vector2     outside = { cut.x + 20, window->shape.y + window->shape.height + 5 };
    TEST_Expect("the last visible row is cut", cut.y + cut.height > workspace.y + workspace.height);
    if (outside.y < cut.y + cut.height) {
        Click(outside);
        TEST_Expect("part out of the window not pressed", !pressed[last]);
        Release();
    }
    Click(inside);
    TEST_Expect("part inside the workspace pressed", pressed[last]);

    GUI_UnloadSetup(&gui_setup);
    GUI_UnloadState(&gui_state);
    CloseWindow();
    return TEST_FAILURES == 0 ? 0 : 1;
}
