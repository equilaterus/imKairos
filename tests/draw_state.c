// GUI_GetDrawState returns the style and grid the next controls draw with, and
// GUI_SetDrawState brings them back after a caller changed them.
#define IMPLEMENT_ALL
#include "gui.h"
#include "tests/input.h"

static GUI_State    gui_state;
static GUI_Temp     gui_temp;
static Rectangle    first_area      = { 40, 40, 300, 200 };
static Rectangle    second_area     = { 400, 100, 200, 100 };

static bool SameRect(Rectangle a, Rectangle b)
{
    return a.x == b.x && a.y == b.y && a.width == b.width && a.height == b.height;
}

int main(void)
{
    InitArtWorkingDirectory();
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(800, 450, "GUI test: get and set the draw state");
    SetTargetFPS(60);

    gui_state           = GUI_MakeStateDefault((Vector2){ 800, 450 });
    GUI_Setup gui_setup = GUI_LoadSetupDefault();
    gui_temp            = GUI_MakeTempDefault();
    GUI_SetContext(&gui_state, &gui_setup, &gui_temp);

    BeginTextureMode(gui_state.buffer);
    GUI_BeginDraw(EGUI_Cursor_Default);
    GUI_ResetStyleDefaults();
        GUI_SetFont(EGUI_Font_ShareTech);
        GUI_SetThemeColors(EGUI_ThemeColor_Red);
        GUI_GridReset(first_area);
        GUI_GridForY(40);
        GUI_DrawState first = GUI_GetDrawState();
        TEST_Expect("get: font", first.opt.font == EGUI_Font_ShareTech);
        TEST_Expect("get: colors", first.opt.colors == EGUI_ThemeColor_Red);
        TEST_Expect("get: grid", SameRect(first.grid.current_workspace, first_area));

        // Another style and grid, then the first ones back
        GUI_SetFont(EGUI_Font_GUI);
        GUI_SetThemeColors(EGUI_ThemeColor_Green);
        GUI_GridReset(second_area);
        GUI_SetDrawState(first);
        TEST_Expect("set: font", GUI_GetFont() == EGUI_Font_ShareTech);
        TEST_Expect("set: colors", GUI_GetThemeColor() == EGUI_ThemeColor_Red);
        TEST_Expect("set: grid", SameRect(gui_temp.grid.current_workspace, first_area));
        TEST_Expect("set: grid rows", gui_temp.grid.vertical_size == first.grid.vertical_size);
    GUI_EndDraw();
    EndTextureMode();

    GUI_UnloadSetup(&gui_setup);
    GUI_UnloadState(&gui_state);
    CloseWindow();
    return TEST_FAILURES == 0 ? 0 : 1;
}
