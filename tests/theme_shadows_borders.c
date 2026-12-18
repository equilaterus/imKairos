// Shadows and the outline around windows can be turned off: GUI_SHADOWS and
// GUI_BORDERS (on by default) set the theme's shadows and borders. With them
// off, the pixels where the shadow and the outline go keep the background.
// Shadows on auto: under floating windows and menus, none under docked ones.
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
static Color        background      = { 100, 100, 100, 255 };
static Rectangle    menu_shape      = { 500, 100, 200, 100 };  // A menu's shadow (GUI_DrawShadow)

static void Contents(GUI_Window *window) { (void)window; }

static void Frame(void)
{
    BeginTextureMode(gui_state.buffer);
    ClearBackground(background);
    GUI_BeginDraw(EGUI_Cursor_Default);
    GUI_ResetStyleDefaults();
        GUI_UpdateAndDrawWindows(GetScreenRect());
        GUI_DrawShadow(menu_shape);
    GUI_EndDraw();
    EndTextureMode();

    BeginDrawing();
        ClearBackground(BLACK);
    EndDrawing();
    TEST_EndFrame();
}

// True when the buffer pixel at `point` is the background
static bool IsBackground(Vector2 point)
{
    Image image     = LoadImageFromTexture(gui_state.buffer.texture);
    ImageFlipVertical(&image);      // Render textures are stored upside down
    Color color     = GetImageColor(image, (int)point.x, (int)point.y);
    UnloadImage(image);
    return color.r == background.r && color.g == background.g && color.b == background.b;
}

int main(void)
{
    InitArtWorkingDirectory();
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(800, 450, "GUI test: shadows and window borders on and off");
    SetTargetFPS(60);

    gui_state           = GUI_MakeStateDefault((Vector2){ 800, 450 });
    GUI_Setup gui_setup = GUI_LoadSetupDefault();
    gui_temp            = GUI_MakeTempDefault();
    GUI_SetContext(&gui_state, &gui_setup, &gui_temp);

    GUI_WindowOpt opt   = GUI_MakeWindowOpt(WIN_ID, Contents);
    opt.shape           = (Rectangle){ 100, 100, 300, 200 };
    GUI_Window *window  = GUI_OpenWindowOpt(opt);
    Frame();
    Rectangle shape     = window->shape;

    Vector2 window_shadow   = { shape.x + shape.width + 6, shape.y + shape.height + 6 };
    Vector2 window_outline  = { shape.x - 1, shape.y + shape.height / 2 };
    Vector2 menu_shadow     = { menu_shape.x - 1, menu_shape.y + menu_shape.height + 1 };

    TEST_Expect("shadows on by default", gui_setup.theme.shadows == (GUI_SHADOWS != 0));
    TEST_Expect("borders on by default", gui_setup.theme.borders == (GUI_BORDERS != 0));
    Frame();
    TEST_Expect("the window's shadow is drawn", !IsBackground(window_shadow));
    TEST_Expect("the window's outline is drawn", !IsBackground(window_outline));
    TEST_Expect("the menu's shadow is drawn", !IsBackground(menu_shadow));

    gui_setup.theme.shadows = false;
    Frame();
    TEST_Expect("no window shadow", IsBackground(window_shadow));
    TEST_Expect("no menu shadow", IsBackground(menu_shadow));
    TEST_Expect("the outline stays without shadows", !IsBackground(window_outline));

    gui_setup.theme.borders = false;
    Frame();
    TEST_Expect("no window outline", IsBackground(window_outline));

    gui_setup.theme.shadows = true;
    Frame();
    TEST_Expect("the shadow comes back", !IsBackground(window_shadow));
    TEST_Expect("no outline with the shadow back", IsBackground(window_outline));

    // Auto: shadows under floating windows and menus, none under docked windows
    gui_setup.theme.shadows = EGUI_Shadows_Auto;
    Frame();
    TEST_Expect("auto: the floating window's shadow", !IsBackground(window_shadow));
    TEST_Expect("auto: the menu's shadow", !IsBackground(menu_shadow));
    GUI_SetDockLayout(EGUI_DockLayout_TwoColumns);
    GUI_DockWindow(WIN_ID, 0);
    Frame();
    shape = window->shape;      // The left column
    Vector2 docked_shadow = { shape.x + shape.width + 6, shape.y + shape.height / 2 };
    TEST_Expect("auto: docked", window->docked);
    TEST_Expect("auto: no shadow under the docked window", IsBackground(docked_shadow));
    TEST_Expect("auto: the menu keeps its shadow", !IsBackground(menu_shadow));
    gui_setup.theme.shadows = EGUI_Shadows_On;
    Frame();
    TEST_Expect("on: the docked window's shadow", !IsBackground(docked_shadow));
    GUI_UndockWindow(WIN_ID);
    gui_setup.theme.shadows = EGUI_Shadows_Auto;
    Frame();
    TEST_Expect("auto: floating again, the shadow comes back", !IsBackground(window_shadow));

    GUI_UnloadSetup(&gui_setup);
    GUI_UnloadState(&gui_state);
    CloseWindow();
    return TEST_FAILURES == 0 ? 0 : 1;
}
