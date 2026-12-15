// A dropdown (GUI_ButtonMenu list) selects its last and its first item: the
// click changes the selected value once (GUI_ButtonMenuContents reports one
// change) and closes the list. The list leaves out the selected item.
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
    { .value = 3, .label = "Three" },
    { .value = 4, .label = "Four" },
};
static GUI_MenuItems items          = { &selected, 5, elements };
static Rectangle    menu_shape      = { 40, 40, 300, ROW_H };
static int          changes;            // Times GUI_ButtonMenuContents reported a change

static void MenuContents(void)
{
    Rectangle final_shape;
    GUI_BeginOverlay(false, true);
    if (GUI_ButtonMenuContents(0, 0, 1, GUI_OverlayColors(), &items, &final_shape))
        changes++;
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
    GUI_EndDraw();
    EndTextureMode();

    BeginDrawing();
        ClearBackground(BLACK);
    EndDrawing();
    TEST_EndFrame();
}

static void Click(Vector2 position)     { TEST_Click(position); Frame(); }

// Opens the menu and clicks the list row `row` (0 is the first row)
static void SelectRow(const char *name, int row, int expected)
{
    changes = 0;
    Click((Vector2){ 100, menu_shape.y + ROW_H / 2 });
    Frame();
    Rectangle list = gui_temp.overlays[gui_temp.overlay_button_menu].final_shape;
    TEST_Expect("the menu opens", GUI_OverlayOpenedBy(&menu_owner));
    TEST_Expect("the list has every item but the selected one", list.height == 4 * ROW_H);
    Click((Vector2){ 100, list.y + row * ROW_H + ROW_H / 2 });
    Frame();
    Frame();
    TEST_Expect(name, selected == expected);
    TEST_Expect("the value changes once", changes == 1);
    TEST_Expect("the menu closes", !GUI_OverlayOpenedBy(&menu_owner));
}

int main(void)
{
    InitArtWorkingDirectory();
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(800, 450, "GUI test: dropdown selects its first and last items");
    SetTargetFPS(60);

    gui_state           = GUI_MakeStateDefault((Vector2){ 800, 450 });
    GUI_Setup gui_setup = GUI_LoadSetupDefault();
    gui_temp            = GUI_MakeTempDefault();
    GUI_SetContext(&gui_state, &gui_setup, &gui_temp);
    Frame();

    // Zero is selected: the list is One, Two, Three, Four
    SelectRow("the last item selects", 3, 4);

    // Four is selected: the list is Zero, One, Two, Three
    SelectRow("the first item selects", 0, 0);

    GUI_UnloadSetup(&gui_setup);
    GUI_UnloadState(&gui_state);
    CloseWindow();
    return TEST_FAILURES == 0 ? 0 : 1;
}
