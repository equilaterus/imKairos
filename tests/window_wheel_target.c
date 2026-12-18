// The mouse wheel scrolls only the target window, the top one under the
// mouse: over two overlapping windows that both scroll, the covered one
// stays still. Where only the back window is under the mouse, it scrolls.
// Over a control of the window that does not take the wheel (a button, the
// close button of its frame) the window still scrolls.
#define IMPLEMENT_ALL
#include "gui.h"
#include "tests/input.h"

#define WIN_BACK 1
#define WIN_TOP 2

static GUI_State    gui_state;
static GUI_Temp     gui_temp;

static Rectangle button_shape = { 110, 330, 100, 20 };    // In the back window, uncovered

// Taller than the windows, so both scroll
static void Contents(GUI_Window *window)
{
    GUI_GridForY(800);
    GUI_GridNextY();
    if (window->id == WIN_BACK)
        GUI_Button(GUI_MakeBox(button_shape), "Button", NULL);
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

int main(void)
{
    InitArtWorkingDirectory();
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(800, 450, "GUI test: the wheel scrolls the target window");
    SetTargetFPS(60);

    gui_state           = GUI_MakeStateDefault((Vector2){ 800, 450 });
    GUI_Setup gui_setup = GUI_LoadSetupDefault();
    gui_temp            = GUI_MakeTempDefault();
    GUI_SetContext(&gui_state, &gui_setup, &gui_temp);

    GUI_Window *back = GUI_OpenWindow(WIN_BACK, "Back", EGUI_ThemeColor_Gray, NULL, true, Contents);
    back->shape = (Rectangle){ 100, 60, 400, 300 };
    GUI_Window *top  = GUI_OpenWindow(WIN_TOP, "Top", EGUI_ThemeColor_Gray, NULL, true, Contents);
    top->shape  = (Rectangle){ 300, 100, 400, 300 };
    gui_state.force_z_index = WIN_TOP;
    Frame();
    Frame();
    TEST_Expect("the top window is on top", gui_state.z_index[0] == WIN_TOP);
    TEST_Expect("both windows scroll",
        back->content_height > back->workspace.height && top->content_height > top->workspace.height);

    // Over both: only the top window scrolls
    TEST_Wheel((Vector2){ 400, 250 }, -1.0f);   Frame();
    TEST_Expect("the top window scrolls", top->scroll_offset > 0.0f);
    TEST_Expect("the covered window does not scroll", back->scroll_offset == 0.0f);

    // Over the back window only: it scrolls, the top one stays
    float top_offset = top->scroll_offset;
    TEST_Wheel((Vector2){ 200, 250 }, -1.0f);   Frame();
    TEST_Expect("the back window scrolls where it is not covered", back->scroll_offset > 0.0f);
    TEST_Expect("the top window stays", top->scroll_offset == top_offset);

    // Over a button of the back window, once focused: it scrolls
    gui_state.force_z_index = WIN_BACK;         Frame();
    float back_offset = back->scroll_offset;
    TEST_Wheel((Vector2){ 150, 340 }, -1.0f);   Frame();
    TEST_Expect("scroll over a button", back->scroll_offset > back_offset);

    // Over the close button of its frame: it scrolls
    Rectangle   panel   = GUI_GetWindowPanel(back->shape);
    float       border  = GUI_GetFontSetup(gui_setup.font)->border * gui_state.scale;
    float       icon    = GUI_GetIconSmallWidth();
    Vector2     close   = { panel.x + border + icon / 2, panel.y + icon / 2 };
    back_offset = back->scroll_offset;
    TEST_Wheel(close, -1.0f);                   Frame();
    TEST_Expect("scroll over the close button", back->scroll_offset > back_offset);

    GUI_UnloadSetup(&gui_setup);
    GUI_UnloadState(&gui_state);
    CloseWindow();
    return TEST_FAILURES == 0 ? 0 : 1;
}
