// The overlay takes the mouse wheel before the windows. The wheel closes an
// open dropdown (GUI_ButtonMenu); over its list, the window that the list
// covers does not scroll in that frame. Beside the list, over the window, the
// wheel closes the dropdown and scrolls the window.
#define IDE_SYNTAX_HL 0
#define IMPLEMENT_ALL 1
#define STB_TRUETYPE_IMPLEMENTATION
#include "3rd/stb_truetype.h"
#include "global.h"
#include "gui.h"
#include "tests/input.h"

#define ROW_H 40
#define WIN_ID 1

static GUI_State    gui_state;
static GUI_Temp     gui_temp;
static int          menu_owner;
static int          selected        = 0;
static const GUI_MenuItem elements[] = {
    { .value = 0, .label = "Zero" },
    { .value = 1, .label = "One" },
    { .value = 2, .label = "Two" },
    { .value = 3, .label = "Three" },
};
static GUI_MenuItems items          = { &selected, 4, elements };
static Rectangle    menu_shape      = { 40, 10, 300, ROW_H };

static void MenuContents(void)
{
    Rectangle final_shape;
    GUI_BeginOverlay(false, true);
        GUI_ButtonMenuContents(0, 0, 1, GUI_OverlayColors(), &items, &final_shape);
    GUI_EndOverlay(final_shape, true);
}

// Taller than the window, so it scrolls
static void WindowContents(GUI_Window *window)
{
    (void)window;
    GUI_GridForY(800);
    GUI_GridNextY();
}

static void Frame(void)
{
    BeginTextureMode(gui_state.buffer);
    ClearBackground(BLACK);
    GUI_BeginDraw(EGUI_Cursor_Default);
    GUI_ResetStyleDefaults();
        GUI_GridReset(menu_shape);
        GUI_GridForY(ROW_H);
        GUI_ButtonMenu(GUI_MakeBox(menu_shape), &menu_owner, "Menu", NULL, MenuContents);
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
    InitWindow(800, 450, "GUI test: the wheel over an overlay does not scroll the window under it");
    SetTargetFPS(60);

    gui_state           = GUI_MakeStateDefault((Vector2){ 800, 450 });
    GUI_Setup gui_setup = GUI_LoadSetupDefault();
    gui_temp            = GUI_MakeTempDefault();
    GUI_SetContext(&gui_state, &gui_setup, &gui_temp);

    // The window is under the menu button, wider than its list
    GUI_Window *window = GUI_OpenWindow(WIN_ID, "Window", EGUI_ThemeColor_Gray, NULL, true, WindowContents);
    window->shape = (Rectangle){ 20, 60, 700, 350 };
    Frame();
    Frame();
    TEST_Expect("the window scrolls", window->content_height > window->workspace.height);

    // Open the menu: its list covers the window
    TEST_Click((Vector2){ 80, menu_shape.y + ROW_H / 2 });  Frame();
    Frame();
    Rectangle list = gui_temp.overlays[gui_temp.overlay_button_menu].final_shape;
    TEST_Expect("the menu opens", GUI_OverlayOpenedBy(&menu_owner));
    Vector2 over_list = { list.x + 20, list.y + list.height / 2 };
    TEST_Expect("the list covers the window", CheckCollisionPointRec(over_list, list) &&
                                              CheckCollisionPointRec(over_list, window->workspace));

    // Over the list: the dropdown closes, the window under it stays
    TEST_Wheel(over_list, -1.0f);   Frame();
    TEST_Expect("the wheel closes the menu", !GUI_OverlayOpenedBy(&menu_owner));
    TEST_Expect("the window under the list does not scroll", window->scroll_offset == 0.0f);

    // Closed: the same place scrolls the window
    TEST_Wheel(over_list, -1.0f);   Frame();
    TEST_Expect("once closed, the window scrolls there", window->scroll_offset > 0.0f);

    // Open again; beside the list, over the window: it closes and the window scrolls
    float offset = window->scroll_offset;
    TEST_Click((Vector2){ 80, menu_shape.y + ROW_H / 2 });  Frame();
    Frame();
    TEST_Expect("the menu opens again", GUI_OverlayOpenedBy(&menu_owner));
    Vector2 beside = { 600, 300 };
    TEST_Expect("beside the list", !CheckCollisionPointRec(beside, list) && CheckCollisionPointRec(beside, window->workspace));
    TEST_Wheel(beside, -1.0f);      Frame();
    TEST_Expect("the wheel beside the list closes the menu", !GUI_OverlayOpenedBy(&menu_owner));
    TEST_Expect("the window scrolls beside the list", window->scroll_offset > offset);

    GUI_UnloadSetup(&gui_setup);
    GUI_UnloadState(&gui_state);
    CloseWindow();
    return TEST_FAILURES == 0 ? 0 : 1;
}
