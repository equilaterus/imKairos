// The settings file (GUI_LoadSettings, tasks 21-B, 21-C, 21-E) overrides the
// defaults of the defines: no file changes nothing, a missing key or an
// invalid value keeps its default, an unknown key is ignored, an unreadable
// file keeps every default; comments at the end of a line are allowed. Each
// setting changes what it drives: shadows=false draws no shadow, a smaller
// minimum window keeps a small window small, a faster wheel scrolls further,
// a narrower tab indents less; the font, the scale and the cursors' size and
// alpha (factors of each cursor's own) are set.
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

// Rows taller than the window, so it scrolls
static void TallContents(GUI_Window *window)
{
    (void)window;
    GUI_GridForY(30);
    for (int i = 0; i < 40; i++) GUI_Text(GUI_MakeBox(GUI_GridNextY()), "Row");
}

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
    return GUI_LoadSettings(setup, &gui_state, SETTINGS_PATH);
}

// Where the wheel, one step down over `window`, leaves its scroll
static float ScrollOneStep(GUI_Window *window)
{
    window->scroll_offset = 0;
    TEST_Wheel((Vector2){ window->shape.x + 50, window->shape.y + 100 }, -1);
    Frame();
    return window->scroll_offset;
}

// The text a Tab leaves in an empty document
static bool TabIs(const char *expected)
{
    static GUI_Document doc;
    char error[256];
    SaveFileText("bin/tests-linux/settings_ini.txt", "");
    if (!GUI_DocOpen(&doc, "bin/tests-linux/settings_ini.txt", error, sizeof(error))) return false;
    GUI_DocTab(&doc, false);
    bool same = doc.length == strlen(expected) && memcmp(doc.text, expected, doc.length) == 0;
    GUI_DocClose(&doc);
    return same;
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

    TEST_Expect("no file is not an error", GUI_LoadSettings(&gui_setup, &gui_state, "bin/tests-linux/none.ini"));
    TEST_Expect("no file changes nothing", memcmp(&gui_setup, &defaults, sizeof(GUI_Setup)) == 0);

    TEST_Expect("a file is read", Load(&gui_setup,
        "[theme]\nshadows=false   ; no shadows\nborders=false\nbg_alpha=0.5\ncolor_change=0.2\n[dock]\ndocked_behind=false\n"));
    TEST_Expect("shadows", !gui_setup.theme.shadows);
    TEST_Expect("borders", !gui_setup.theme.borders);
    TEST_Expect("bg_alpha", gui_setup.theme.bg_alpha == 0.5f);
    TEST_Expect("color_change", gui_setup.theme.color_change == 0.2f);
    TEST_Expect("docked_behind", !gui_setup.docked_behind);
    TEST_Expect("shadows=false draws no shadow", !ShadowDrawn());
    TEST_Expect("shadows=auto", Load(&gui_setup, "[theme]\nshadows=auto\n") && gui_setup.theme.shadows == EGUI_Shadows_Auto);
    TEST_Expect("shadows=auto draws the floating window's shadow", ShadowDrawn());

    // 21-C: the runtime constants
    gui_setup = defaults;
    GUI_Window *tall    = GUI_OpenWindow(2, "Tall", EGUI_ThemeColor_Gray, NULL, false, TallContents);
    tall->shape         = (Rectangle){ 520, 50, 250, 300 };
    Frame();
    Frame();
    float default_step  = ScrollOneStep(tall);
    TEST_Expect("by default a wheel step scrolls GUI_SCROLL_SPEED", default_step == GUI_SCROLL_SPEED);
    TEST_Expect("and a Tab is GUI_DOC_TAB_WIDTH spaces", TabIs("    "));
    TEST_Expect("the runtime keys are read", Load(&gui_setup,
        "[modal]\ndim=0.25\n"
        "[scroll]\nspeed=48\n"
        "[window]\nmin_width=100\nmin_height=80\n"
        "[editor]\ntab_width=2\nundo_coalesce=0.5\ndisk_poll=5\nmax_file_mib=64\n"));
    TEST_Expect("modal dim", gui_setup.modal_dim == 0.25f);
    TEST_Expect("editor", gui_setup.editor.tab_width == 2 && gui_setup.editor.undo_coalesce == 0.5
        && gui_setup.editor.disk_poll == 5 && gui_setup.editor.max_file_mib == 64);
    TEST_Expect("a faster wheel scrolls further", ScrollOneStep(tall) == 48);
    TEST_Expect("a narrower tab indents less", TabIs("  "));
    GUI_Window *small   = GUI_OpenWindow(3, "Small", EGUI_ThemeColor_Gray, NULL, false, Contents);
    small->shape        = (Rectangle){ 300, 360, 150, 85 };
    Frame();
    TEST_Expect("a smaller minimum window keeps a small window small", small->shape.width == 150 && small->shape.height == 85);
    gui_setup.window_min = defaults.window_min;
    Frame();
    TEST_Expect("the default minimum grows it", small->shape.width == GUI_MIN_WIN_RECT.width);
    GUI_RemoveWindow(3);
    GUI_RemoveWindow(2);
    Frame();

    // 21-E: the setup's choices
    gui_setup = defaults;
    TEST_Expect("the choices are read", Load(&gui_setup,
        "[gui]\nfont=sharetech      ; any case\nscale=1.5\n[cursor]\nscale=0.5\nalpha=0.5\n"));
    TEST_Expect("the font, by its name", gui_setup.font == EGUI_Font_ShareTech);
    TEST_Expect("the scale", gui_state.scale == 1.5f);
    TEST_Expect("the cursors' size, a factor of each one's", gui_setup.cursors[EGUI_Cursor_Default].scale == defaults.cursors[EGUI_Cursor_Default].scale * 0.5f);
    TEST_Expect("the cursors' alpha, a factor of each one's", gui_setup.cursors[EGUI_Cursor_Text].alpha == defaults.cursors[EGUI_Cursor_Text].alpha * 0.5f);
    gui_state.scale = 1;

    gui_setup = defaults;
    TEST_Expect("invalid values are read", Load(&gui_setup,
        "[theme]\nshadows=no\nbg_alpha=2\ncolor_change=abc\n[dock]\ndocked_behind=1\n[theme]\nunknown=3\n"
        "[modal]\ndim=-1\n[scroll]\nspeed=0\n[editor]\ntab_width=2.5\nundo_coalesce=x\nmax_file_mib=0\n"
        "[gui]\nfont=Comic Sans\nscale=0\n[cursor]\nalpha=3\n"));
    TEST_Expect("invalid values keep their defaults", memcmp(&gui_setup, &defaults, sizeof(GUI_Setup)) == 0);
    TEST_Expect("the scale too", gui_state.scale == 1);

    TEST_Expect("an unreadable file is an error", !Load(&gui_setup, "[theme]\nshadows=false\nnot a pair\n"));
    TEST_Expect("and keeps every default", memcmp(&gui_setup, &defaults, sizeof(GUI_Setup)) == 0);

    TEST_Expect("the sample of the smoke demo is read", GUI_LoadSettings(&gui_setup, &gui_state, "examples/gui.ini"));
    TEST_Expect("its keys are commented: the defaults", memcmp(&gui_setup, &defaults, sizeof(GUI_Setup)) == 0);

    GUI_UnloadSetup(&gui_setup);
    GUI_UnloadState(&gui_state);
    CloseWindow();
    return TEST_FAILURES == 0 ? 0 : 1;
}
