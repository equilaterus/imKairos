// The settings file (GUI_LoadSettings, task 21-B) overrides the defaults of
// the defines: no file changes nothing, a missing key or an invalid value
// keeps its default, an unknown key is ignored, an unreadable file keeps
// every default; comments at the end of a line are allowed; its
// shadows=false draws no shadow.
#define IDE_SYNTAX_HL 0
#define IMPLEMENT_ALL 1
#define STB_TRUETYPE_IMPLEMENTATION
#include "3rd/stb_truetype.h"
#include "global.h"
#include "gui.h"
#include "tests/input.h"

#define SETTINGS_PATH "bin/tests-linux/settings_ini.ini"

static GUI_State    gui_state;
static GUI_Temp     gui_temp;
static Rectangle    window_shape    = { 100, 50, 400, 300 };     // Over the minimum size

static void Contents(GUI_Window *window) { (void)window; }

static void Frame(void)
{
    BeginTextureMode(gui_state.buffer);
    ClearBackground(GRAY);      // The shadow is black: it shows over gray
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

// A pixel of the shadow, down and to the right of the window, is darker than the background
static bool ShadowDrawn(void)
{
    Frame();
    Image image = LoadImageFromTexture(gui_state.buffer.texture);
    Vector2 p   = { window_shape.x + window_shape.width + 6, window_shape.y + window_shape.height / 2 };
    Color c     = GetImageColor(image, (int)p.x, image.height - 1 - (int)p.y);     // Render textures are upside down
    UnloadImage(image);
    return c.r < GRAY.r;
}

static bool Load(GUI_Setup *setup, const char *text)
{
    SaveFileText(SETTINGS_PATH, (char *)text);
    return GUI_LoadSettings(setup, SETTINGS_PATH);
}

int main(void)
{
    InitArtWorkingDirectory();
    SetTraceLogLevel(LOG_ERROR);
    InitWindow(800, 450, "GUI test: INI files and settings");
    SetTargetFPS(60);

    // The settings
    gui_state           = GUI_MakeStateDefault((Vector2){ 800, 450 });
    GUI_Setup gui_setup = GUI_LoadSetupDefault();
    gui_temp            = GUI_MakeTempDefault();
    GUI_SetContext(&gui_state, &gui_setup, &gui_temp);
    GUI_WindowOpt opt   = GUI_MakeWindowOpt(1, Contents);
    opt.shape           = window_shape;
    GUI_OpenWindowOpt(opt);
    Frame();
    GUI_Setup defaults  = gui_setup;
    TEST_Expect("the default draws the shadow", defaults.theme.shadows && ShadowDrawn());

    TEST_Expect("no file is not an error", GUI_LoadSettings(&gui_setup, "bin/tests-linux/none.ini"));
    TEST_Expect("no file changes nothing", memcmp(&gui_setup, &defaults, sizeof(GUI_Setup)) == 0);

    TEST_Expect("a file is read", Load(&gui_setup,
        "[theme]\nshadows=false   ; no shadows\nborders=false\nbg_alpha=0.5\ncolor_change=0.2\n[dock]\ndocked_behind=false\n"));
    TEST_Expect("shadows", !gui_setup.theme.shadows);
    TEST_Expect("borders", !gui_setup.theme.borders);
    TEST_Expect("bg_alpha", gui_setup.theme.bg_alpha == 0.5f);
    TEST_Expect("color_change", gui_setup.theme.color_change == 0.2f);
    TEST_Expect("docked_behind", !gui_setup.docked_behind);
    TEST_Expect("shadows=false draws no shadow", !ShadowDrawn());

    gui_setup = defaults;
    TEST_Expect("invalid values are read", Load(&gui_setup,
        "[theme]\nshadows=no\nbg_alpha=2\ncolor_change=abc\n[dock]\ndocked_behind=1\n[theme]\nunknown=3\n"));
    TEST_Expect("invalid values keep their defaults", memcmp(&gui_setup, &defaults, sizeof(GUI_Setup)) == 0);

    TEST_Expect("an unreadable file is an error", !Load(&gui_setup, "[theme]\nshadows=false\nnot a pair\n"));
    TEST_Expect("and keeps every default", memcmp(&gui_setup, &defaults, sizeof(GUI_Setup)) == 0);

    TEST_Expect("the sample of the smoke demo is read", GUI_LoadSettings(&gui_setup, "examples/gui.ini"));
    TEST_Expect("its keys are commented: the defaults", memcmp(&gui_setup, &defaults, sizeof(GUI_Setup)) == 0);

    GUI_UnloadSetup(&gui_setup);
    GUI_UnloadState(&gui_state);
    CloseWindow();
    return TEST_FAILURES == 0 ? 0 : 1;
}
