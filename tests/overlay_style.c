// An overlay (a GUI_ButtonMenu list) draws with the style where it was opened,
// not with the one the caller set after the button; with or without its grid.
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
};
static GUI_MenuItems items          = { &selected, 2, elements };
static Rectangle    menu_shape      = { 40, 40, 300, ROW_H };
static bool         restore_grid    = true;
static EGUI_Font        overlay_font;
static EGUI_ThemeColor  overlay_colors;

static void MenuContents(void)
{
    Rectangle final_shape;
    GUI_BeginOverlay(false, restore_grid);
    overlay_font    = GUI_GetFont();
    overlay_colors  = GUI_GetThemeColor();
    GUI_ButtonMenuContents(0, 0, 1, GUI_OverlayColors(), &items, &final_shape);
    GUI_EndOverlay(final_shape, true);
}

static void Frame(void)
{
    BeginTextureMode(gui_state.buffer);
    ClearBackground(BLACK);
    GUI_BeginDraw(EGUI_Cursor_Default);
    GUI_ResetStyleDefaults();
        GUI_SetFont(EGUI_Font_ShareTech);
        GUI_SetThemeColors(EGUI_ThemeColor_Red);
        GUI_GridReset(menu_shape);
        GUI_GridForY(ROW_H);
        GUI_ButtonMenu(GUI_MakeBox(menu_shape), &menu_owner, "Menu", NULL, MenuContents);
        GUI_SetFont(EGUI_Font_GUI);                 // The caller's style after the button
        GUI_SetThemeColors(EGUI_ThemeColor_Green);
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
    InitWindow(800, 450, "GUI test: an overlay keeps the style where it was opened");
    SetTargetFPS(60);

    gui_state           = GUI_MakeStateDefault((Vector2){ 800, 450 });
    GUI_Setup gui_setup = GUI_LoadSetupDefault();
    gui_temp            = GUI_MakeTempDefault();
    GUI_SetContext(&gui_state, &gui_setup, &gui_temp);
    Frame();

    Vector2 over_menu   = { 100, 60 };

    Click(over_menu);
    Frame();
    TEST_Expect("menu open", GUI_OverlayOpenedBy(&menu_owner));
    TEST_Expect("font where it was opened", overlay_font == EGUI_Font_ShareTech);
    TEST_Expect("colors where it was opened", overlay_colors == EGUI_ThemeColor_Red);

    // On the screen's grid: still the style where it was opened
    restore_grid        = false;
    overlay_font        = EGUI_Font_Default;
    overlay_colors      = EGUI_ThemeColor_Gray;
    Frame();
    TEST_Expect("menu open on the screen's grid", GUI_OverlayOpenedBy(&menu_owner));
    TEST_Expect("font without its grid", overlay_font == EGUI_Font_ShareTech);
    TEST_Expect("colors without its grid", overlay_colors == EGUI_ThemeColor_Red);

    GUI_UnloadSetup(&gui_setup);
    GUI_UnloadState(&gui_state);
    CloseWindow();
    return TEST_FAILURES == 0 ? 0 : 1;
}
