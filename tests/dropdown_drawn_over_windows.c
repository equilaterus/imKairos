// Overlay layers (see GUI_DrawOverlay): the list of a dropdown
// (GUI_ButtonMenu) opened in a window is drawn with that window, so a window
// in front covers it. A dropdown outside the windows, drawn after
// GUI_UpdateAndDrawWindows as the application should, opens its list over
// every window: its pixels show the red items, not the gray window under it.
#define IDE_SYNTAX_HL 0
#define IMPLEMENT_ALL 1
#define STB_TRUETYPE_IMPLEMENTATION
#include "3rd/stb_truetype.h"
#include "global.h"
#include "gui.h"
#include "tests/input.h"

#define ROW_H 40
#define WIN_BACK 1
#define WIN_FRONT 2

static GUI_State    gui_state;
static GUI_Temp     gui_temp;
static int          menu_owner;
static int          selected        = 0;
static const GUI_MenuItem elements[] = {
    { .value = 0, .label = "Zero" },
    { .value = 1, .label = "A" },
    { .value = 2, .label = "B" },
    { .value = 3, .label = "C" },
};
static GUI_MenuItems items          = { &selected, 4, elements };
static Rectangle    menu_shape      = { 40, 40, 400, ROW_H };      // On the screen
static Rectangle    back_menu_shape;    // Menu inside the back window, as drawn
static int          back_menu_owner;
static bool         back_menu;          // Draw the menu inside the back window

static void MenuContents(void)
{
    Rectangle final_shape;
    GUI_BeginOverlay(false, true);
    GUI_ButtonMenuContents(0, 0, 1, GUI_OverlayColors(), &items, &final_shape);
    GUI_EndOverlay(final_shape, true);
}

static void Contents(GUI_Window *window) { (void)window; }

static void BackContents(GUI_Window *window)
{
    (void)window;
    if (!back_menu) return;
    GUI_GridForY(ROW_H);
    back_menu_shape = GUI_GridAt(0, 0);
    GUI_ButtonMenu(GUI_MakeBoxColor(back_menu_shape, EGUI_ThemeColor_Red), &back_menu_owner, "Menu", NULL, MenuContents);
}

static void Frame(void)
{
    BeginTextureMode(gui_state.buffer);
    ClearBackground(BLACK);
    GUI_BeginDraw(EGUI_Cursor_Default);
    GUI_ResetStyleDefaults();
        GUI_UpdateAndDrawWindows(GetScreenRect());
        GUI_ResetStyleDefaults();
        GUI_GridReset(menu_shape);
        GUI_GridForY(ROW_H);
        GUI_ButtonMenu(GUI_MakeBoxColor(menu_shape, EGUI_ThemeColor_Red), &menu_owner, "Menu", NULL, MenuContents);
    GUI_EndDraw();
    EndTextureMode();

    BeginDrawing();
        ClearBackground(BLACK);
    EndDrawing();
    TEST_EndFrame();
}

static void Click(Vector2 position)     { TEST_Click(position); Frame(); }

// True when the buffer pixel at `point` is reddish (a list item), not gray
static bool IsRed(Vector2 point)
{
    Image image     = LoadImageFromTexture(gui_state.buffer.texture);
    ImageFlipVertical(&image);      // Render textures are stored upside down
    Color color     = GetImageColor(image, (int)point.x, (int)point.y);
    UnloadImage(image);
    return color.r > color.g + 10 && color.r > color.b + 10;
}

// A point of the second list row, right of its short label, inside `window`
static Vector2 ListPointIn(Rectangle list, GUI_Window *window)
{
    Vector2 point = { list.x + list.width - 30, list.y + ROW_H + ROW_H / 2 };
    TEST_Expect("the point is in the list", CheckCollisionPointRec(point, list));
    TEST_Expect("the point is in the front window", CheckCollisionPointRec(point, window->shape));
    return point;
}

int main(void)
{
    InitArtWorkingDirectory();
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(800, 450, "GUI test: dropdowns are drawn over every window");
    SetTargetFPS(60);

    gui_state           = GUI_MakeStateDefault((Vector2){ 800, 450 });
    GUI_Setup gui_setup = GUI_LoadSetupDefault();
    gui_temp            = GUI_MakeTempDefault();
    GUI_SetContext(&gui_state, &gui_setup, &gui_temp);

    // Two windows; the front one is under the list of the screen menu
    GUI_WindowOpt opt   = GUI_MakeWindowOpt(WIN_BACK, BackContents);
    opt.shape           = (Rectangle){ 20, 200, 320, 240 };
    GUI_OpenWindowOpt(opt);
    Frame();
    opt                 = GUI_MakeWindowOpt(WIN_FRONT, Contents);
    opt.shape           = (Rectangle){ 300, 60, 400, 300 };
    GUI_Window *front   = GUI_OpenWindowOpt(opt);
    Frame();
    TEST_Expect("the windows are stacked", gui_state.z_index[0] == WIN_FRONT && gui_state.z_index[1] == WIN_BACK);

    // Screen menu: its list over the front window
    Click((Vector2){ 100, menu_shape.y + ROW_H / 2 });
    Frame();
    TEST_Expect("the screen menu opens", GUI_OverlayOpenedBy(&menu_owner));
    Vector2 point = ListPointIn(gui_temp.overlays[gui_temp.overlay_button_menu].final_shape, front);
    TEST_Expect("the screen menu list is drawn over the windows", IsRed(point));
    Click((Vector2){ 760, 420 });   // Close it
    Frame();

    // Menu in the back window: its list over the front window
    back_menu = true;
    Frame();
    gui_state.force_z_index = WIN_FRONT;
    Frame();
    Click((Vector2){ back_menu_shape.x + 20, back_menu_shape.y + ROW_H / 2 });
    Frame();
    TEST_Expect("the back window menu opens", GUI_OverlayOpenedBy(&back_menu_owner));
    gui_state.force_z_index = WIN_FRONT;    // The click raised the back window
    Frame();
    Frame();
    TEST_Expect("the front window is in front", gui_state.z_index[0] == WIN_FRONT);
    Rectangle list = gui_temp.overlays[gui_temp.overlay_button_menu].final_shape;
    TEST_Expect("the back window list reaches the front window", CheckCollisionRecs(list, front->shape));
    if (CheckCollisionRecs(list, front->shape)) {
        Vector2 back_point = ListPointIn(list, front);
        TEST_Expect("the back window list is covered by the front window", !IsRed(back_point));
    }

    GUI_UnloadSetup(&gui_setup);
    GUI_UnloadState(&gui_state);
    CloseWindow();
    return TEST_FAILURES == 0 ? 0 : 1;
}
