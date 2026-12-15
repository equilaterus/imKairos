// A click outside an open dropdown (GUI_ButtonMenu list) closes it without
// changing the selected value. The click also reaches the control under the
// mouse: a button outside the list is pressed by that same click.
#define IDE_SYNTAX_HL 0
#define IMPLEMENT_ALL 1
#define STB_TRUETYPE_IMPLEMENTATION
#include "3rd/stb_truetype.h"
#include "global.h"
#include "gui.h"
#include "tests/input.h"

#define ROW_H 40

static GUI_State    gui_state;
static GUI_Temp     gui_temp;
static int          menu_owner;
static int          selected        = 0;
static const GUI_MenuItem elements[] = {
    { .value = 0, .label = "Zero" },
    { .value = 1, .label = "One" },
    { .value = 2, .label = "Two" },
};
static GUI_MenuItems items          = { &selected, 3, elements };
static Rectangle    menu_shape      = { 40, 40, 300, ROW_H };
static Rectangle    other_shape     = { 400, 40, 200, ROW_H };     // Right of the menu and its list
static bool         other_pressed;

static void MenuContents(void)
{
    Rectangle final_shape;
    GUI_BeginOverlay(false, true);
    GUI_ButtonMenuContents(0, 0, 1, GUI_OverlayColors(), &items, &final_shape);
    GUI_EndOverlay(final_shape, true);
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
        other_pressed = GUI_Button(GUI_MakeBox(other_shape), "Other", NULL);
    GUI_EndDraw();
    EndTextureMode();

    BeginDrawing();
        ClearBackground(BLACK);
    EndDrawing();
    TEST_EndFrame();
}

static void Click(Vector2 position)     { TEST_Click(position); Frame(); }

static void Open(void)
{
    Click((Vector2){ 100, menu_shape.y + ROW_H / 2 });
    Frame();
    TEST_Expect("the menu opens", GUI_OverlayOpenedBy(&menu_owner));
}

int main(void)
{
    InitArtWorkingDirectory();
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(800, 450, "GUI test: click outside a dropdown");
    SetTargetFPS(60);

    gui_state           = GUI_MakeStateDefault((Vector2){ 800, 450 });
    GUI_Setup gui_setup = GUI_LoadSetupDefault();
    gui_temp            = GUI_MakeTempDefault();
    GUI_SetContext(&gui_state, &gui_setup, &gui_temp);
    Frame();

    // On empty space: it closes, the value stays
    Open();
    Click((Vector2){ 100, 400 });
    Frame();
    TEST_Expect("a click on empty space closes it", !GUI_OverlayOpenedBy(&menu_owner));
    TEST_Expect("the value stays", selected == 0);

    // On another button: it closes and the button is pressed
    Open();
    Click((Vector2){ other_shape.x + 20, other_shape.y + ROW_H / 2 });
    TEST_Expect("the other button is pressed by the same click", other_pressed);
    Frame();
    TEST_Expect("a click on another button closes it", !GUI_OverlayOpenedBy(&menu_owner));
    TEST_Expect("the value stays", selected == 0);

    GUI_UnloadSetup(&gui_setup);
    GUI_UnloadState(&gui_state);
    CloseWindow();
    return TEST_FAILURES == 0 ? 0 : 1;
}
