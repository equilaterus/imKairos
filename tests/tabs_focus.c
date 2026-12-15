// Switching tabs (GUI_TabView in a window) leaves nothing to the hidden
// controls: an input being edited loses the focus (typing does not reach it),
// a dropdown open in the old tab closes (its list no longer blocks the mouse)
// and the window scrolls back to the top. Switching by a click or by the
// caller behave the same.
#define IDE_SYNTAX_HL 0
#define IMPLEMENT_ALL 1
#define STB_TRUETYPE_IMPLEMENTATION
#include "3rd/stb_truetype.h"
#include "global.h"
#include "gui.h"
#include "tests/input.h"

#define WIN_ID 1
#define ROW_H 40

static GUI_State    gui_state;
static GUI_Temp     gui_temp;
static char         text[32]        = "abc";
static Rectangle    input_shape;
static int          menu_owner;
static int          menu_value      = 0;
static const GUI_MenuItem menu_elements[] = { { .value = 0, .label = "Zero" }, { .value = 1, .label = "One" }, { .value = 2, .label = "Two" } };
static GUI_MenuItems menu_items     = { &menu_value, 3, menu_elements };
static Rectangle    menu_shape;
static Rectangle    plain_shape;        // A button in the plain tab, where the menu list was
static bool         plain_pressed;
static int          selected        = 0;
static GUI_Window   *window;

static void MenuContents(void)
{
    Rectangle final_shape;
    GUI_BeginOverlay(false, true);
    GUI_ButtonMenuContents(0, 0, 1, GUI_OverlayColors(), &menu_items, &final_shape);
    GUI_EndOverlay(final_shape, true);
}

static void InputTab(void)
{
    GUI_GridForY(ROW_H);
    input_shape = GUI_GridNextY();
    GUI_Input(GUI_MakeBox(input_shape), text, text, sizeof(text), EGUI_Input_Text);
}

static void MenuTab(void)
{
    GUI_GridForY(ROW_H);
    menu_shape = GUI_GridAt(0, 0);     // Not consumed: the list opens on the next row
    GUI_ButtonMenu(GUI_MakeBox(menu_shape), &menu_owner, "Menu", NULL, MenuContents);
    GUI_GridNextY();
}

static void PlainTab(void)
{
    GUI_GridForY(ROW_H);
    GUI_GridNextY();
    plain_shape     = GUI_GridNextY();        // Under the first item of the menu list
    plain_pressed   = GUI_Button(GUI_MakeBox(plain_shape), "Plain", NULL);
    for (int i = 0; i < 20; i++) GUI_GridNextY();     // Taller than the window
}

static const GUI_Tab tab_list[] = { { "Input", NULL, InputTab }, { "Menu", NULL, MenuTab }, { "Plain", NULL, PlainTab } };
static GUI_Tabs     tabs        = { &selected, 3, tab_list, 0, 0 };

static void Contents(GUI_Window *contents_window)
{
    GUI_GridForY(contents_window->workspace.height);
    GUI_TabView(GUI_MakeBox(GUI_GridNextY()), &tabs);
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

static void Click(Vector2 position)     { TEST_Click(position); Frame(); }

static Vector2 Center(Rectangle shape)  { return (Vector2){ shape.x + shape.width / 2, shape.y + shape.height / 2 }; }

int main(void)
{
    InitArtWorkingDirectory();
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(800, 450, "GUI test: switching tabs");
    SetTargetFPS(60);

    gui_state           = GUI_MakeStateDefault((Vector2){ 800, 450 });
    GUI_Setup gui_setup = GUI_LoadSetupDefault();
    gui_temp            = GUI_MakeTempDefault();
    GUI_SetContext(&gui_state, &gui_setup, &gui_temp);

    GUI_WindowOpt opt   = GUI_MakeWindowOpt(WIN_ID, Contents);
    opt.shape           = (Rectangle){ 100, 50, 400, 300 };
    window              = GUI_OpenWindowOpt(opt);
    Frame();
    Frame();

    // Editing the input, then a click on the Plain tab
    Click(Center(input_shape));
    TEST_Type("d");                 Frame();
    TEST_ExpectString("the input takes the typing", text, "abcd");
    float strip_y = window->workspace.y + 10;
    Click((Vector2){ window->workspace.x + 150, strip_y });
    Frame();
    TEST_Expect("the click selects the Plain tab", selected == 2);
    TEST_Expect("the hidden input lost the focus", gui_temp.control_focus_ptr != text);
    TEST_Type("e");                 Frame();
    TEST_ExpectString("typing does not reach the hidden input", text, "abcd");

    // Back to the input by the caller, focus it, then switch by the caller
    selected = 0;                   Frame();
    Click(Center(input_shape));     Frame();
    TEST_Expect("the input has the focus", gui_temp.control_focus_ptr == text);
    selected = 1;                   Frame();
    TEST_Expect("a switch by the caller drops the focus", gui_temp.control_focus_ptr != text);

    // A dropdown open in the Menu tab, then a switch by the caller
    Click(Center(menu_shape));      Frame();
    TEST_Expect("the menu opens", GUI_OverlayOpenedBy(&menu_owner));
    Rectangle list = gui_temp.overlays[gui_temp.overlay_button_menu].final_shape;
    TEST_Expect("the list opens right under the menu button", list.y == menu_shape.y + menu_shape.height);
    selected = 2;                   Frame();
    TEST_Expect("the switch closes the menu", !GUI_OverlayOpenedBy(&menu_owner) && gui_temp.overlays[gui_temp.overlay_button_menu].id_ptr == NULL);
    TEST_Expect("the plain button is where the list was", CheckCollisionPointRec(Center(plain_shape), list));
    Click(Center(plain_shape));
    TEST_Expect("the old list does not block the mouse", plain_pressed);

    // A scrolled tab: a switch scrolls the window back to the top
    for (int i = 0; i < 10; i++) { TEST_Wheel(Center(window->workspace), -1.0f); Frame(); }
    TEST_Expect("the plain tab scrolls the window", window->scroll_offset > 0);
    selected = 0;                   Frame();
    TEST_Expect("a switch scrolls the window to the top", window->scroll_offset == 0);

    GUI_UnloadSetup(&gui_setup);
    GUI_UnloadState(&gui_state);
    CloseWindow();
    return TEST_FAILURES == 0 ? 0 : 1;
}
