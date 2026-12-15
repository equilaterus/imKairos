// A dropdown on the last row of a window scrolled to the bottom (as in the
// "Scroll" window of examples/smoke.c): its list touches its button, above it
// near the bottom of the screen, stays on the screen, and its items select.
// The overlay repaints the button, whole even where the workspace cuts it.
#define IDE_SYNTAX_HL 0
#define IMPLEMENT_ALL 1
#define STB_TRUETYPE_IMPLEMENTATION
#include "3rd/stb_truetype.h"
#include "global.h"
#include "gui.h"
#include "tests/input.h"

#define ROW_H 30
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
static Rectangle    menu_shape;         // Button of the menu, as drawn

static void MenuContents(void)
{
    Rectangle final_shape;
    GUI_BeginOverlay(false, true);  // As in examples/smoke.c: the button repainted whole
    GUI_Button(GUI_MakeBox(GUI_GridAt(0, 0)), GUI_MenuItemGetSelected(&items)->label, NULL);
    GUI_ButtonMenuContents(0, 0, 1, GUI_OverlayColors(), &items, &final_shape);
    GUI_EndOverlay(final_shape, true);
}

// Twelve rows of text, then the menu button on the last row
static void WindowContents(GUI_Window *window)
{
    (void)window;
    GUI_GridForY(ROW_H);
    for (int i = 0; i < 12; i++)
        GUI_Text(GUI_MakeBox(GUI_GridNextY()), "Window content");
    menu_shape = GUI_GridAt(0, 0);
    GUI_ButtonMenu(GUI_MakeBox(menu_shape), &menu_owner,
        GUI_MenuItemGetSelected(&items)->label, NULL, MenuContents);
    GUI_GridNextY();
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

static Vector2 Center(Rectangle shape)
{
    return (Vector2){ shape.x + shape.width / 2, shape.y + shape.height / 2 };
}

int main(void)
{
    InitArtWorkingDirectory();
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(800, 450, "GUI test: dropdown at the bottom of a scrolled window");
    SetTargetFPS(60);

    gui_state           = GUI_MakeStateDefault((Vector2){ 800, 450 });
    GUI_Setup gui_setup = GUI_LoadSetupDefault();
    gui_temp            = GUI_MakeTempDefault();
    GUI_SetContext(&gui_state, &gui_setup, &gui_temp);

    GUI_Window *window  = GUI_OpenWindow(WIN_ID, "Scroll", EGUI_ThemeColor_Gray, NULL, true, WindowContents);
    window->shape       = (Rectangle){ 440, 190, 340, 240 };    // As in examples/smoke.c
    Frame();
    Frame();

    // Scroll to the bottom
    for (int i = 0; i < 30; i++) {
        TEST_Wheel(Center(window->workspace), -1.0f);
        Frame();
    }
    Frame();
    TEST_Expect("the window scrolled to the bottom",
        window->scroll_offset > 0 && window->scroll_offset == window->content_height - window->workspace.height);
    Rectangle owner = menu_shape;
    TEST_Expect("the button is inside the workspace",
        owner.y >= window->workspace.y && owner.y + owner.height <= window->workspace.y + window->workspace.height);

    // Open: the list ends on the button's top edge, at its x, on the screen
    Click(Center(owner));
    Frame();
    Rectangle list = gui_temp.overlays[gui_temp.overlay_button_menu].final_shape;
    TEST_Expect("menu open", GUI_OverlayOpenedBy(&menu_owner));
    TEST_Expect("the list is above the button", list.y + list.height == owner.y);
    TEST_Expect("the list is at the button's x", list.x == owner.x && list.width == owner.width);
    TEST_Expect("the list is on the screen", list.y >= 0 && list.y + list.height <= 450);
    printf("  button %.0f %.0f %.0f %.0f, list %.0f %.0f %.0f %.0f\n",
        owner.x, owner.y, owner.width, owner.height, list.x, list.y, list.width, list.height);

    // Its last item (Two: Zero is selected, so the list holds One and Two)
    Click((Vector2){ list.x + 20, list.y + list.height - ROW_H / 2 });
    TEST_Expect("the last item selects", selected == 2);
    Frame();
    TEST_Expect("the menu closes", !GUI_OverlayOpenedBy(&menu_owner));

    // Scrolled up until the workspace cuts the button: the open list still
    // touches it, and the button is repainted whole over the window's edge
    for (int i = 0; i < 30; i++) {
        float bottom = window->workspace.y + window->workspace.height;
        if (menu_shape.y < bottom && menu_shape.y + menu_shape.height > bottom + 4) break;
        TEST_Wheel(Center(window->workspace), 0.2f);
        Frame();
        Frame();    // The new offset is drawn next frame
    }
    owner = menu_shape;
    float bottom = window->workspace.y + window->workspace.height;
    TEST_Expect("the workspace cuts the button", owner.y < bottom && owner.y + owner.height > bottom + 4);
    Click(Center((Rectangle){ owner.x, owner.y, owner.width, bottom - owner.y }));
    Frame();
    list = gui_temp.overlays[gui_temp.overlay_button_menu].final_shape;
    TEST_Expect("menu open with the button cut", GUI_OverlayOpenedBy(&menu_owner));
    TEST_Expect("the list touches the button",
        list.y == owner.y + owner.height || list.y + list.height == owner.y);
    printf("  button %.0f %.0f %.0f %.0f, list %.0f %.0f %.0f %.0f, workspace bottom %.0f\n",
        owner.x, owner.y, owner.width, owner.height, list.x, list.y, list.width, list.height, bottom);
    // Repainted: past the workspace, the button has the same background as inside
    Image image     = LoadImageFromTexture(gui_state.buffer.texture);
    ImageFlipVertical(&image);
    int x           = (int)(owner.x + owner.width - 10);
    Color inside    = GetImageColor(image, x, (int)owner.y + 10);
    Color past      = GetImageColor(image, x, (int)bottom + 2);
    UnloadImage(image);
    TEST_Expect("the button is repainted past the workspace", ColorIsEqual(inside, past));

    GUI_UnloadSetup(&gui_setup);
    GUI_UnloadState(&gui_state);
    CloseWindow();
    return TEST_FAILURES == 0 ? 0 : 1;
}
