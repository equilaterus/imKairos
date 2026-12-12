// The original palettes (Gray, Red, Green, Abstractica) keep their colors; the
// pastel ones come from the hue generator; every Kairos palette (from the
// ImKairos art) has readable text on its panel, control and focus colors, and
// a button drawn in a theme fills with its control color.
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

static bool SameColor(Color a, Color b) { return a.r == b.r && a.g == b.g && a.b == b.b; }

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

    TEST_Expect("fifteen themes", EGUI_ThemeColor_Count == 15);

    // Originals and pastel: generated from a hue, Abstractica by hand
    struct { EGUI_ThemeColor theme; float hue; } generated[] = {
        { EGUI_ThemeColor_Gray, 180.0f }, { EGUI_ThemeColor_Red, 3.0f }, { EGUI_ThemeColor_Green, 97.0f },
        { EGUI_ThemeColor_Purple, 270.0f }, { EGUI_ThemeColor_Orange, 28.0f }, { EGUI_ThemeColor_Sky, 205.0f },
    };
    for (int i = 0; i < 6; i++) {
        GUI_ThemeColors c = GUI_GetThemeColors(generated[i].theme);
        GUI_ThemeColors g = GUI_GenerateThemeColors(generated[i].hue);
        char name[64];
        snprintf(name, sizeof(name), "theme %d: generated from its hue", generated[i].theme);
        TEST_Expect(name, memcmp(&c, &g, sizeof(c)) == 0);
    }
    GUI_ThemeColors abstractica = GUI_GetThemeColors(EGUI_ThemeColor_Abstractica);
    TEST_Expect("abstractica unchanged",
        SameColor(abstractica.tx_color_0, (Color){ 153, 155, 163, 255 }) && SameColor(abstractica.tx_color_1, (Color){ 150, 149, 150, 255 }) &&
        SameColor(abstractica.bg_color_0, (Color){ 65, 67, 72, 255 }) && SameColor(abstractica.bg_color_1, (Color){ 43, 45, 48, 255 }) &&
        SameColor(abstractica.bg_color_2, (Color){ 25, 26, 28, 255 }) && SameColor(abstractica.bg_color_3, (Color){ 29, 25, 30, 255 }));

    // Kairos: readable text, bevels in the order the controls draw them
    for (int i = EGUI_ThemeColor_KairosGray; i < EGUI_ThemeColor_Count; i++) {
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

    // A KairosPurple button fills with its control color (render textures
    // are stored upside down)
    Frame(EGUI_ThemeColor_KairosPurple);
    Image image     = LoadImageFromTexture(gui_state.buffer.texture);
    Color fill      = GetImageColor(image, 190, image.height - 1 - 60);
    Color expected  = GUI_GetThemeColors(EGUI_ThemeColor_KairosPurple).bg_color_2;
    UnloadImage(image);
    TEST_Expect("kairos purple button fill",
        fill.r == expected.r && fill.g == expected.g && fill.b == expected.b);

    GUI_UnloadSetup(&gui_setup);
    GUI_UnloadState(&gui_state);
    CloseWindow();
    return TEST_FAILURES == 0 ? 0 : 1;
}
