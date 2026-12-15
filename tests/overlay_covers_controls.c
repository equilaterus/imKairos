// An open overlay (a GUI_ButtonMenu list) is drawn over the controls: while
// the mouse is over it, the button under it is not hovered nor pressed, and
// the click selects the menu item. Once it closes, the button works again.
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
static Rectangle    under_shape     = { 40, 80, 300, ROW_H };  // Under the first menu item
static bool         under_pressed;
static bool         under_hovered;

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
        under_hovered = GUI_CheckCollisionCursorControlWin(under_shape);
        under_pressed = GUI_Button(GUI_MakeBox(under_shape), "Under", NULL);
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
    InitWindow(800, 450, "GUI test: an overlay covers the controls");
    SetTargetFPS(60);

    gui_state           = GUI_MakeStateDefault((Vector2){ 800, 450 });
    GUI_Setup gui_setup = GUI_LoadSetupDefault();
    gui_temp            = GUI_MakeTempDefault();
    GUI_SetContext(&gui_state, &gui_setup, &gui_temp);
    Frame();

    Vector2 over_menu   = { 100, 60 };
    Vector2 over_under  = { 100, 100 };

    // Closed: the button works
    TEST_IN.mouse = over_under;     Frame();
    TEST_Expect("hover without overlay", under_hovered);

    // Open the menu: its first item covers the button
    Click(over_menu);
    Frame();
    TEST_Expect("menu open", GUI_OverlayOpenedBy(&menu_owner));
    TEST_Expect("overlay over the button", CheckCollisionPointRec(over_under, gui_temp.overlays[gui_temp.overlay_button_menu].final_shape));
    TEST_IN.mouse = over_under;     Frame();
    TEST_Expect("no hover under the overlay", !under_hovered);

    // The click selects the item, not the button under it
    Click(over_under);
    TEST_Expect("button under the overlay not pressed", !under_pressed);
    TEST_Expect("item selected", selected == 1);
    Frame();
    TEST_Expect("menu closed", !GUI_OverlayOpenedBy(&menu_owner));

    // Closed again: the button works
    Click(over_under);
    TEST_Expect("button pressed once the menu closed", under_pressed);

    GUI_UnloadSetup(&gui_setup);
    GUI_UnloadState(&gui_state);
    CloseWindow();
    return TEST_FAILURES == 0 ? 0 : 1;
}
