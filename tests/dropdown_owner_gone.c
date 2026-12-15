// When the application stops drawing the button of an open dropdown, the
// list closes: it does not stay as an invisible area that covers the button
// under it, and it does not show up open again when the button comes back.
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
static bool         show_menu       = true;
static bool         under_pressed;
static bool         list_drawn;

static void MenuContents(void)
{
    Rectangle final_shape;
    list_drawn = true;
    GUI_BeginOverlay(false, true);
    GUI_ButtonMenuContents(0, 0, 1, GUI_OverlayColors(), &items, &final_shape);
    GUI_EndOverlay(final_shape, true);
}

static void Frame(void)
{
    list_drawn = false;
    BeginTextureMode(gui_state.buffer);
    ClearBackground(BLACK);
    GUI_BeginDraw(EGUI_Cursor_Default);
    GUI_ResetStyleDefaults();
        if (show_menu) {
            GUI_GridReset(menu_shape);
            GUI_GridForY(ROW_H);
            GUI_ButtonMenu(GUI_MakeBox(menu_shape), &menu_owner, "Menu", NULL, MenuContents);
        }
        under_pressed = GUI_Button(GUI_MakeBox(under_shape), "Under", NULL);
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
    InitWindow(800, 450, "GUI test: the owner of a dropdown is gone");
    SetTargetFPS(60);

    gui_state           = GUI_MakeStateDefault((Vector2){ 800, 450 });
    GUI_Setup gui_setup = GUI_LoadSetupDefault();
    gui_temp            = GUI_MakeTempDefault();
    GUI_SetContext(&gui_state, &gui_setup, &gui_temp);
    Frame();

    Vector2 over_menu   = { 100, 60 };
    Vector2 over_under  = { 100, 100 };

    // Open the list: it covers the button under it
    TEST_Click(over_menu);  Frame();
    Frame();
    TEST_Expect("list open", GUI_OverlayOpenedBy(&menu_owner) && list_drawn);

    // The application stops drawing the dropdown
    show_menu = false;      Frame();
    TEST_Expect("list closed", !GUI_OverlayOpenedBy(&menu_owner));
    TEST_Expect("list not drawn", !list_drawn);
    TEST_Expect("no area left over the button", !CheckCollisionPointRec(over_under, gui_temp.overlays[gui_temp.overlay_button_menu].final_shape));
    TEST_Click(over_under); Frame();
    TEST_Expect("the button under it takes the click", under_pressed);

    // The dropdown comes back closed
    show_menu = true;       Frame();
    Frame();
    TEST_Expect("closed when it comes back", !GUI_OverlayOpenedBy(&menu_owner) && !list_drawn);

    GUI_UnloadSetup(&gui_setup);
    GUI_UnloadState(&gui_state);
    CloseWindow();
    return TEST_FAILURES == 0 ? 0 : 1;
}
