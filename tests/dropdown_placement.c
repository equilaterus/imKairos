// A dropdown (GUI_ButtonMenu list) stays on the screen: near the bottom edge
// it opens above its button, near the right edge it shifts left, and inside a
// scrolled window it follows the button. Its items still select on click.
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
};
static GUI_MenuItems items          = { &selected, 3, elements };
static Rectangle    menu_shape;         // Button of the screen menu; none if width is 0
static int          menu_x_end;         // Last grid column of the list
static Rectangle    win_menu_shape;     // Button of the menu inside the window, as drawn
static int          plain_owner;
static Rectangle    plain_shape;        // Overlay opened without GUI_ButtonMenu; none if width is 0

static void MenuContents(void)
{
    Rectangle final_shape;
    GUI_BeginOverlay(false, true);
    GUI_ButtonMenuContents(0, menu_x_end, 1, GUI_OverlayColors(), &items, &final_shape);
    GUI_EndOverlay(final_shape, true);
}

// Taller than the window, with the menu button on row 6
static void WindowContents(GUI_Window *window)
{
    (void)window;
    GUI_GridForY(ROW_H);
    for (int row = 0; row < 20; row++) {
        if (row == 6) {
            win_menu_shape = GUI_GridAt(0, 0);
            GUI_ButtonMenu(GUI_MakeBox(win_menu_shape), &menu_owner, "Menu", NULL, MenuContents);
        }
        GUI_GridNextY();
    }
}

static void Frame(void)
{
    BeginTextureMode(gui_state.buffer);
    ClearBackground(BLACK);
    GUI_BeginDraw(EGUI_Cursor_Default);
    GUI_ResetStyleDefaults();
        if (menu_shape.width > 0) {
            GUI_GridReset(menu_shape);
            GUI_GridForX(menu_shape.width);
            GUI_GridForY(ROW_H);
            GUI_ButtonMenu(GUI_MakeBox(menu_shape), &menu_owner, "Menu", NULL, MenuContents);
        }
        if (plain_shape.width > 0) {
            GUI_GridReset(plain_shape);
            GUI_GridForX(plain_shape.width);
            GUI_GridForY(ROW_H);
            bool just_enabled = !GUI_OverlayOpenedBy(&plain_owner);
            if (just_enabled)
                GUI_OverlayOpenFor(GUI_CTX.temp->overlay_button_menu, &plain_owner);
            GUI_OverlaySetDrawCall(GUI_CTX.temp->overlay_button_menu, just_enabled, EGUI_ThemeColor_Gray, MenuContents);
        }
        GUI_UpdateAndDrawWindows(GetScreenRect());
    GUI_EndDraw();
    EndTextureMode();

    BeginDrawing();
        ClearBackground(BLACK);
    EndDrawing();
    TEST_EndFrame();
}

static void Click(Vector2 position)     { TEST_Click(position); Frame(); }

static Vector2 Center(Rectangle shape)
{
    return (Vector2){ shape.x + shape.width / 2, shape.y + shape.height / 2 };
}

// Opens the menu of `owner`, checks the list against `expected` and selects
// its first item (One: Zero is the selected value)
static void OpenAndSelect(const char *name, Rectangle owner, Rectangle expected)
{
    selected = 0;
    Click(Center(owner));
    Frame();
    Rectangle list = gui_temp.overlays[gui_temp.overlay_button_menu].final_shape;
    TEST_Expect(name, GUI_OverlayOpenedBy(&menu_owner) &&
        list.x == expected.x && list.y == expected.y &&
        list.width == expected.width && list.height == expected.height);
    if (list.x != expected.x || list.y != expected.y || list.width != expected.width || list.height != expected.height)
        printf("  list %.0f %.0f %.0f %.0f, expected %.0f %.0f %.0f %.0f\n",
            list.x, list.y, list.width, list.height, expected.x, expected.y, expected.width, expected.height);
    Click((Vector2){ list.x + 20, list.y + ROW_H / 2 });
    TEST_Expect("the first item selects", selected == 1);
    Frame();
    TEST_Expect("the menu closes", !GUI_OverlayOpenedBy(&menu_owner));
}

int main(void)
{
    InitArtWorkingDirectory();
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(800, 450, "GUI test: dropdown placement");
    SetTargetFPS(60);

    gui_state           = GUI_MakeStateDefault((Vector2){ 800, 450 });
    GUI_Setup gui_setup = GUI_LoadSetupDefault();
    gui_temp            = GUI_MakeTempDefault();
    GUI_SetContext(&gui_state, &gui_setup, &gui_temp);
    Frame();

    // Room below: it opens below its button
    menu_shape = (Rectangle){ 40, 40, 300, ROW_H };
    menu_x_end = 0;
    OpenAndSelect("below the button", menu_shape, (Rectangle){ 40, 80, 300, 2 * ROW_H });

    // At the bottom edge: above its button
    menu_shape = (Rectangle){ 40, 410, 300, ROW_H };
    OpenAndSelect("above the button at the bottom edge", menu_shape, (Rectangle){ 40, 330, 300, 2 * ROW_H });

    // An overlay opened without GUI_ButtonMenu, replacing an open menu, has
    // no owner: it does not move above the button of that menu
    Click(Center(menu_shape));
    Frame();
    TEST_Expect("the menu opens", GUI_OverlayOpenedBy(&menu_owner));
    plain_shape = (Rectangle){ 40, 410, 300, ROW_H };
    Frame();
    Frame();
    Rectangle plain = gui_temp.overlays[gui_temp.overlay_button_menu].final_shape;
    TEST_Expect("an overlay without owner stays below", GUI_OverlayOpenedBy(&plain_owner) && plain.y == 450);
    if (plain.y != 450)
        printf("  list y %.0f, expected 450\n", plain.y);
    plain_shape = (Rectangle){ 0 };
    GUI_OverlayClose(GUI_CTX.temp->overlay_button_menu);
    Frame();

    // Wider than the room on its right: shifted left to the right edge
    menu_shape = (Rectangle){ 500, 40, 300, ROW_H };
    menu_x_end = 1;
    OpenAndSelect("shifted left at the right edge", menu_shape, (Rectangle){ 200, 80, 600, 2 * ROW_H });

    // Inside a window that scrolls
    menu_shape = (Rectangle){ 0 };
    menu_x_end = 0;
    GUI_Window *window = GUI_OpenWindow(WIN_ID, "Window", EGUI_ThemeColor_Gray, NULL, true, WindowContents);
    window->shape = (Rectangle){ 100, 110, 400, 330 };
    Frame();
    Frame();

    // Near the bottom of the screen: above its button
    Rectangle owner = win_menu_shape;
    TEST_Expect("the button is inside the workspace", owner.y + owner.height <= window->workspace.y + window->workspace.height);
    OpenAndSelect("above the button in the window", owner,
        (Rectangle){ owner.x, owner.y - 2 * ROW_H, owner.width, 2 * ROW_H });

    // Scrolled up until the list fits below: it follows the button
    for (int i = 0; i < 20 && win_menu_shape.y + 3 * ROW_H > 450; i++) {
        TEST_Wheel(Center(window->workspace), -1.0f);
        Frame();
        Frame();    // The new offset is drawn next frame
    }
    owner = win_menu_shape;
    TEST_Expect("the window scrolled", window->scroll_offset > 0.0f);
    OpenAndSelect("below the button in the scrolled window", owner,
        (Rectangle){ owner.x, owner.y + ROW_H, owner.width, 2 * ROW_H });

    GUI_UnloadSetup(&gui_setup);
    GUI_UnloadState(&gui_state);
    CloseWindow();
    return TEST_FAILURES == 0 ? 0 : 1;
}
