// The built-in palettes follow the ImKairos art: every theme, the new ones
// (Purple, Orange, Blue) included, has readable text on its panel, control and
// focus colors, and a button drawn in a theme fills with its control color.
#define IDE_SYNTAX_HL 0
#define IMPLEMENT_ALL 1
#define STB_TRUETYPE_IMPLEMENTATION
#include "3rd/stb_truetype.h"
#include "global.h"
#include "gui.h"
#include "tests/input.h"

static GUI_State    gui_state;
static GUI_Temp     gui_temp;
static Rectangle    button_shape    = { 40, 40, 300, 40 };

static float Channel(unsigned char c)
{
    float v = c / 255.0f;
    return v <= 0.03928f ? v / 12.92f : powf((v + 0.055f) / 1.055f, 2.4f);
}

static float Luminance(Color c)
{
    return 0.2126f * Channel(c.r) + 0.7152f * Channel(c.g) + 0.0722f * Channel(c.b);
}

static float Contrast(Color a, Color b)
{
    float la = Luminance(a), lb = Luminance(b);
    return la > lb ? (la + 0.05f) / (lb + 0.05f) : (lb + 0.05f) / (la + 0.05f);
}

static void Frame(EGUI_ThemeColor colors)
{
    BeginTextureMode(gui_state.buffer);
    ClearBackground(BLACK);
    GUI_BeginDraw(EGUI_Cursor_Default);
    GUI_ResetStyleDefaults();
        GUI_Button(GUI_MakeBoxColor(button_shape, colors), "", NULL);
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
    InitWindow(800, 450, "GUI test: theme palettes");
    SetTargetFPS(60);

    gui_state           = GUI_MakeStateDefault((Vector2){ 800, 450 });
    GUI_Setup gui_setup = GUI_LoadSetupDefault();
    gui_temp            = GUI_MakeTempDefault();
    GUI_SetContext(&gui_state, &gui_setup, &gui_temp);

    TEST_Expect("seven themes", EGUI_ThemeColor_Count == 7);

    for (int i = 0; i < EGUI_ThemeColor_Count; i++) {
        GUI_ThemeColors c = GUI_GetThemeColors((EGUI_ThemeColor)i);
        char name[64];
        snprintf(name, sizeof(name), "theme %d: text on panel", i);
        TEST_Expect(name, Contrast(c.tx_color_0, c.bg_color_1) >= 4.5f);
        snprintf(name, sizeof(name), "theme %d: text on control", i);
        TEST_Expect(name, Contrast(c.tx_color_0, c.bg_color_2) >= 4.5f);
        snprintf(name, sizeof(name), "theme %d: text on focus", i);
        TEST_Expect(name, Contrast(c.tx_color_0, c.bg_color_3) >= 4.5f);
        snprintf(name, sizeof(name), "theme %d: light border over panel", i);
        TEST_Expect(name, Luminance(c.bg_color_0) > Luminance(c.bg_color_1));
        snprintf(name, sizeof(name), "theme %d: control under panel", i);
        TEST_Expect(name, Luminance(c.bg_color_2) < Luminance(c.bg_color_1));
    }

    // A Purple button fills with the Purple control color (render textures
    // are stored upside down)
    Frame(EGUI_ThemeColor_Purple);
    Image image     = LoadImageFromTexture(gui_state.buffer.texture);
    Color fill      = GetImageColor(image, 190, image.height - 1 - 60);
    Color expected  = GUI_GetThemeColors(EGUI_ThemeColor_Purple).bg_color_2;
    UnloadImage(image);
    TEST_Expect("purple button fill",
        fill.r == expected.r && fill.g == expected.g && fill.b == expected.b);

    GUI_UnloadSetup(&gui_setup);
    GUI_UnloadState(&gui_state);
    CloseWindow();
    return TEST_FAILURES == 0 ? 0 : 1;
}
