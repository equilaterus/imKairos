// A dropdown (GUI_ButtonMenu) in a modal (GUI_Modal) opens over the modal,
// in the overlay after the modal's: the modal stays open, an item picks
// its value and a button of the modal under the list is not pressed. A click
// outside the list closes the dropdown, not the modal. A modal the
// application stops drawing closes, as a dropdown whose owner is not drawn
// (GUI_Modal is its owner).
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
static int          modal_presses   = 0;
static int          modal_owner;
static bool         draw_owner      = true;    // False: the application stops drawing the modal
static const GUI_MenuItem elements[] = {
    { .value = 0, .label = "Zero" },
    { .value = 1, .label = "One" },
    { .value = 2, .label = "Two" },
};
static GUI_MenuItems items          = { &selected, 3, elements };
static Rectangle    menu_shape      = { 200, 100, 300, ROW_H };
// Under the list's second row
static Rectangle    modal_button    = { 200, 100 + 2 * ROW_H, 300, ROW_H };

static void MenuContents(void)
{
    Rectangle final_shape;
    GUI_BeginOverlay(false, true);
        GUI_ButtonMenuContents(0, 0, 1, GUI_OverlayColors(), &items, &final_shape);
    GUI_EndOverlay(final_shape, true);
}

static void WindowContents(GUI_Window *window) { (void)window; }

static void ModalContents(void)
{
    if (GUI_Button(GUI_MakeBox(modal_button), "Modal button", NULL)) modal_presses++;
    GUI_GridReset(menu_shape);
    GUI_GridForY(ROW_H);
    GUI_ButtonMenu(GUI_MakeBox(menu_shape), &menu_owner, "Menu", NULL, MenuContents);
}

static void Frame(void)
{
    BeginTextureMode(gui_state.buffer);
    ClearBackground(BLACK);
    GUI_BeginDraw(EGUI_Cursor_Default);
    GUI_ResetStyleDefaults();
        GUI_UpdateAndDrawWindows(GetScreenRect());
        GUI_ResetStyleDefaults();
        if (draw_owner) GUI_Modal(&modal_owner, ModalContents);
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
    InitWindow(800, 450, "GUI test: a dropdown in a modal");
    SetTargetFPS(60);

    gui_state           = GUI_MakeStateDefault((Vector2){ 800, 450 });
    GUI_Setup gui_setup = GUI_LoadSetupDefault();
    gui_temp            = GUI_MakeTempDefault();
    GUI_SetContext(&gui_state, &gui_setup, &gui_temp);

    // A window under the modal and its dropdown
    GUI_Window *window = GUI_OpenWindow(1, "Window", EGUI_ThemeColor_Gray, NULL, true, WindowContents);
    window->shape = (Rectangle){ 20, 20, 700, 400 };
    GUI_OverlayOpenFor(gui_temp.overlay_modal, &modal_owner);
    Frame();
    Frame();
    TEST_Expect("the modal is open", GUI_OverlayOpenedBy(&modal_owner));

    // Open the dropdown
    Click((Vector2){ menu_shape.x + 40, menu_shape.y + ROW_H / 2 });
    Frame();
    TEST_Expect("the dropdown opens", GUI_OverlayOpenedBy(&menu_owner));
    TEST_Expect("the modal stays open", GUI_OverlayOpenedBy(&modal_owner));
    Rectangle list = gui_temp.overlays[gui_temp.overlay_button_menu].final_shape;
    Vector2 item   = { modal_button.x + modal_button.width - 30, modal_button.y + ROW_H / 2 };
    TEST_Expect("the list covers the modal's button", CheckCollisionPointRec(item, list));

    // Pick the item over the modal's button
    Click(item);
    Frame();
    TEST_Expect("the item picks its value", selected != 0);
    TEST_Expect("the modal's button under the list is not pressed", modal_presses == 0);
    TEST_Expect("the dropdown closes", !GUI_OverlayOpenedBy(&menu_owner));
    TEST_Expect("the modal stays open after the pick", GUI_OverlayOpenedBy(&modal_owner));

    // Closed list: the modal's button is pressed there
    Click(item);
    Frame();
    TEST_Expect("the modal's button is pressed", modal_presses == 1);

    // Open again; a click outside the list closes the dropdown, not the modal
    Click((Vector2){ menu_shape.x + 40, menu_shape.y + ROW_H / 2 });
    Frame();
    TEST_Expect("the dropdown opens again", GUI_OverlayOpenedBy(&menu_owner));
    Click((Vector2){ 700, 400 });
    Frame();
    TEST_Expect("a click outside closes the dropdown", !GUI_OverlayOpenedBy(&menu_owner));
    TEST_Expect("the modal stays open after the click outside", GUI_OverlayOpenedBy(&modal_owner));
    TEST_Expect("the window under it is not raised by the click", window->shape.x == 20);

    // The application stops drawing it: GUI_EndDraw closes it, as a dropdown
    draw_owner = false;
    Frame();
    TEST_Expect("a modal not drawn closes", !GUI_OverlayOpenedBy(&modal_owner));

    GUI_UnloadSetup(&gui_setup);
    GUI_UnloadState(&gui_state);
    CloseWindow();
    return TEST_FAILURES == 0 ? 0 : 1;
}
