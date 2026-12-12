// F2 over a tab of a tab view picks the tab, with its label and the view's
// colors; F2 over the view's panel picks the panel, named by its selected tab.
#define IDE_SYNTAX_HL 0
#define IMPLEMENT_ALL 1
#define STB_TRUETYPE_IMPLEMENTATION
#include "3rd/stb_truetype.h"
#include "global.h"
#include "gui.h"
#include "tests/input.h"

#define DIR     "bin/tests-linux/inspector-tabs"

static GUI_State    gui_state;
static GUI_Temp     gui_temp;
static Rectangle    view_shape      = { 0, 40, 500, 300 };
static int          selected        = 1;

static void Contents(void) { }

static const GUI_Tab tab_list[] = { { "Home", NULL, Contents, false }, { "Counters", NULL, Contents, false } };
static GUI_Tabs tabs = { &selected, 2, tab_list, 0, 0, 0, 0, 0 };

static void Frame(void)
{
    BeginTextureMode(gui_state.buffer);
    ClearBackground(BLACK);
    GUI_BeginDraw(EGUI_Cursor_Default);
    GUI_ResetStyleDefaults();
        GUI_TabView(GUI_MakeBoxColor(view_shape, EGUI_ThemeColor_Red), &tabs);
        GUI_UpdateAndDrawWindows((Rectangle){ 0, 0, 800, 450 });
        GUI_Inspector(DIR);
    GUI_EndDraw();
    EndTextureMode();

    BeginDrawing();
        ClearBackground(BLACK);
    EndDrawing();
    TEST_EndFrame();
}

static void PressF2(Vector2 position)
{
    GUI_RemoveWindow(GUI_INSPECTOR_WIN_ID);
    TEST_IN.mouse = position;   Frame();
    Frame();
    TEST_Key(KEY_F2);           Frame();
}

int main(void)
{
    InitArtWorkingDirectory();
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(800, 450, "GUI test: feedback inspector over tabs");
    SetTargetFPS(60);

    gui_state           = GUI_MakeStateDefault((Vector2){ 800, 450 });
    GUI_Setup gui_setup = GUI_LoadSetupDefault();
    gui_temp            = GUI_MakeTempDefault();
    GUI_SetContext(&gui_state, &gui_setup, &gui_temp);
    Frame();

    // The first tab: from x 0, in the strip's middle
    float strip_h       = GUI_TabStripHeight(EGUI_Font_Default);
    PressF2((Vector2){ 10, view_shape.y + strip_h / 2 });
    GUI_InspectTarget *t = &gui_temp.inspector.target;
    TEST_ExpectString("tab kind", t->kind, "Tab");
    TEST_ExpectString("tab label", t->label, "Home");
    TEST_Expect("tab colors", t->opt.colors == EGUI_ThemeColor_Red);

    PressF2((Vector2){ 250, 250 });
    TEST_ExpectString("panel kind", t->kind, "Tab panel");
    TEST_ExpectString("panel label", t->label, "Counters");
    TEST_Expect("panel colors", t->opt.colors == EGUI_ThemeColor_Red);

    GUI_UnloadSetup(&gui_setup);
    GUI_UnloadState(&gui_state);
    CloseWindow();
    return TEST_FAILURES == 0 ? 0 : 1;
}
