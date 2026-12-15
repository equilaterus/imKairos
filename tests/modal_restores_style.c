// GUI_EndModal sets back what GUI_BeginModal and the modal's contents
// changed: the caller's theme, font and grid (where its next row goes), as
// GUI_TabView does.
#define IDE_SYNTAX_HL 0
#define IMPLEMENT_ALL 1
#define STB_TRUETYPE_IMPLEMENTATION
#include "3rd/stb_truetype.h"
#include "global.h"
#include "gui.h"
#include "tests/input.h"

static GUI_State    gui_state;
static GUI_Temp     gui_temp;
static GUI_DrawState before;
static GUI_DrawState after;

static void Frame(void)
{
    BeginTextureMode(gui_state.buffer);
    ClearBackground(BLACK);
    GUI_BeginDraw(EGUI_Cursor_Default);
    GUI_ResetStyleDefaults();
        GUI_UpdateAndDrawWindows(GetScreenRect());
        // The caller's style and grid, one row used
        GUI_SetThemeColors(EGUI_ThemeColor_KairosSky);
        GUI_SetFont(EGUI_Font_ShareTech);
        GUI_GridReset((Rectangle){ 10, 10, 200, 100 });
        GUI_GridForY(20);
        GUI_GridNextY();
        before = GUI_GetDrawState();
        GUI_BeginModal();
            // The contents change all of it
            GUI_SetThemeColors(EGUI_ThemeColor_Gray);
            GUI_SetFont(EGUI_Font_GUI);
            GUI_GridReset((Rectangle){ 300, 200, 100, 50 });
            GUI_GridForY(35);
            GUI_Button(GUI_MakeBox(GUI_GridNextY()), "Close", NULL);
        GUI_EndModal();
        after = GUI_GetDrawState();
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
    InitWindow(800, 450, "GUI test: GUI_EndModal sets back the caller's style");
    SetTargetFPS(60);

    gui_state           = GUI_MakeStateDefault((Vector2){ 800, 450 });
    GUI_Setup gui_setup = GUI_LoadSetupDefault();
    gui_temp            = GUI_MakeTempDefault();
    GUI_SetContext(&gui_state, &gui_setup, &gui_temp);

    Frame();
    Frame();
    TEST_Expect("the theme is set back", after.opt.colors == before.opt.colors);
    TEST_Expect("the font is set back", after.opt.font == before.opt.font);
    Rectangle a = after.grid.current_workspace, b = before.grid.current_workspace;
    TEST_Expect("the grid is set back", a.x == b.x && a.y == b.y && a.width == b.width && a.height == b.height &&
                                        after.grid.vertical_size == before.grid.vertical_size &&
                                        after.grid.vertical_count == before.grid.vertical_count);
    TEST_Expect("the modal is not being drawn after its end", !gui_temp.modal_drawing);

    GUI_UnloadSetup(&gui_setup);
    GUI_UnloadState(&gui_state);
    CloseWindow();
    return TEST_FAILURES == 0 ? 0 : 1;
}
