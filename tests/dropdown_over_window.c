// A dropdown (GUI_ButtonMenu list) open over a window: the click on an item
// selects it and closes the list; the window button under the item is not
// pressed and the window does not move.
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
static Rectangle    menu_shape      = { 40, 40, 300, ROW_H };
static Rectangle    win_button_shape;   // Button on the first row of the window, as drawn
static bool         win_button_pressed;

static void MenuContents(void)
{
    Rectangle final_shape;
    GUI_BeginOverlay(false, true);
    GUI_ButtonMenuContents(0, 0, 1, GUI_OverlayColors(), &items, &final_shape);
    GUI_EndOverlay(final_shape, true);
}

static void WindowContents(GUI_Window *window)
{
    (void)window;
    GUI_GridForY(ROW_H);
    win_button_shape    = GUI_GridAt(0, 0);
    win_button_pressed  = GUI_Button(GUI_MakeBox(win_button_shape), "Window button", NULL);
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

static void Click(Vector2 position)     { TEST_Click(position); Frame(); }

int main(void)
{
    InitArtWorkingDirectory();
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(800, 450, "GUI test: dropdown over a window");
    SetTargetFPS(60);

    gui_state           = GUI_MakeStateDefault((Vector2){ 800, 450 });
    GUI_Setup gui_setup = GUI_LoadSetupDefault();
    gui_temp            = GUI_MakeTempDefault();
    GUI_SetContext(&gui_state, &gui_setup, &gui_temp);

    // The window starts right of the menu button and under its list
    GUI_Window *window = GUI_OpenWindow(WIN_ID, "Window", EGUI_ThemeColor_Gray, NULL, true, WindowContents);
    window->shape = (Rectangle){ 120, 60, 400, 300 };
    Frame();
    Frame();
    Rectangle window_shape = window->shape;

    // Open the menu: its list covers the window button
    Click((Vector2){ 80, menu_shape.y + ROW_H / 2 });
    Frame();
    Rectangle list = gui_temp.overlays[gui_temp.overlay_button_menu].final_shape;
    TEST_Expect("the menu opens", GUI_OverlayOpenedBy(&menu_owner));
    Vector2 over = { win_button_shape.x + 20, win_button_shape.y + win_button_shape.height / 2 };
    TEST_Expect("the list covers the window button", CheckCollisionPointRec(over, list));

    // The click selects the item, not the window button under it
    int row = (int)((over.y - list.y) / ROW_H);
    Click(over);
    TEST_Expect("the window button is not pressed", !win_button_pressed);
    TEST_Expect("the item under the click selects", selected == elements[row + 1].value);
    Frame();
    TEST_Expect("the menu closes", !GUI_OverlayOpenedBy(&menu_owner));
    TEST_Expect("the window does not move", window->shape.x == window_shape.x && window->shape.y == window_shape.y);

    // Closed: the window button works
    Click(over);
    TEST_Expect("the window button works once the menu closed", win_button_pressed);

    GUI_UnloadSetup(&gui_setup);
    GUI_UnloadState(&gui_state);
    CloseWindow();
    return TEST_FAILURES == 0 ? 0 : 1;
}
