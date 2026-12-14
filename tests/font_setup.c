// One font for the whole GUI (GUI_Setup.font, Unifont by default): window
// contents, window titles and the controls outside the windows draw with it,
// and changing it changes all of them. A box can still ask for another font.
#define IDE_SYNTAX_HL 0
#define IMPLEMENT_ALL 1
#define STB_TRUETYPE_IMPLEMENTATION
#include "3rd/stb_truetype.h"
#include "global.h"
#include "gui.h"
#include "tests/input.h"

#define WIN_ID 1

static GUI_State    gui_state;
static GUI_Temp     gui_temp;
static GUI_Setup    gui_setup;
static EGUI_Font    inside;
static EGUI_Font    outside;
static EGUI_Font    box_font;

static void Contents(GUI_Window *window)
{
    (void)window;
    inside = GUI_GetFont();
    GUI_Box box     = GUI_MakeBox((Rectangle){ 120, 120, 200, 40 });
    box.opt.font    = EGUI_Font_ShareTech;
    box_font        = box.opt.font;
    GUI_Text(box, "Another font");
}

static void Frame(void)
{
    BeginTextureMode(gui_state.buffer);
    ClearBackground(BLACK);
    GUI_BeginDraw(EGUI_Cursor_Default);
    GUI_ResetStyleDefaults();
        GUI_UpdateAndDrawWindows(GetScreenRect());
        GUI_ResetStyleDefaults();
        outside = GUI_GetFont();
        GUI_Text(GUI_MakeBox((Rectangle){ 10, 400, 200, 40 }), "Outside");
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
    InitWindow(800, 450, "GUI test: one font");
    SetTargetFPS(60);

    gui_state   = GUI_MakeStateDefault((Vector2){ 800, 450 });
    gui_setup   = GUI_LoadSetupDefault();
    gui_temp    = GUI_MakeTempDefault();
    GUI_SetContext(&gui_state, &gui_setup, &gui_temp);

    GUI_Window *window = GUI_OpenWindow(WIN_ID, "Window", EGUI_ThemeColor_Gray, NULL, false, Contents);
    window->shape = (Rectangle){ 100, 40, 400, 300 };
    Frame();
    Frame();
    TEST_Expect("Unifont by default", gui_setup.font == EGUI_Font_Default);
    TEST_Expect("window contents use the setup font", inside == gui_setup.font);
    TEST_Expect("controls outside the windows use it", outside == gui_setup.font);
    float border    = GUI_GetFontSetup(gui_setup.font)->border * gui_state.scale;
    float text_h    = GUI_TextLineHeight(gui_setup.font) + border * 6;
    float buttons_h = GUI_GetIconSmallWidth() * 2 + border * 3;
    TEST_Expect("the title bar fits its text and its two stacked buttons",
        GUI_GetWindowTitle(window->shape).height == SnapFloat(FloatMax(text_h, buttons_h)));

    gui_setup.font = EGUI_Font_GUI;
    Frame();
    TEST_Expect("changing it changes the window contents", inside == EGUI_Font_GUI);
    TEST_Expect("and the controls outside", outside == EGUI_Font_GUI);
    TEST_Expect("a box still picks another font", box_font == EGUI_Font_ShareTech && inside == EGUI_Font_GUI);

    GUI_UnloadSetup(&gui_setup);
    GUI_UnloadState(&gui_state);
    CloseWindow();
    return TEST_FAILURES == 0 ? 0 : 1;
}
