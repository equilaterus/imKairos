// The default font (Unifont) loads printable Latin-1 plus € (task 014a):
// ñ and € have their own glyphs instead of drawing as '?', also after
// GUI_ReloadFontSetupAsset. Codepoints outside the set still fall back to '?'.
#define IMPLEMENT_ALL
#include "gui.h"
#include "tests/input.h"

static GUI_State gui_state;
static GUI_Setup gui_setup;
static GUI_Temp  gui_temp;

// Draws `text` with the default font into its own texture and reads it back.
static Image RenderText(const char *text)
{
    RenderTexture2D target = LoadRenderTexture(64, 64);
    BeginTextureMode(target);
        ClearBackground(BLACK);
        GUI_DrawAdjustedTextEx(text, (Vector2){ 0, 0 }, WHITE, 1.0f, EGUI_Font_Default);
    EndTextureMode();
    Image image = LoadImageFromTexture(target.texture);
    UnloadRenderTexture(target);
    return image;
}

static bool SamePixels(Image a, Image b)
{
    int bytes = GetPixelDataSize(a.width, a.height, a.format);
    return a.width == b.width && a.height == b.height && memcmp(a.data, b.data, (size_t)bytes) == 0;
}

static void CheckGlyphs(const char *when)
{
    Font font = GUI_GetFontAsset(EGUI_Font_Default);
    int  fallback = GetGlyphIndex(font, '?');
    char name[96];

    snprintf(name, sizeof(name), "%s: n tilde has its own glyph", when);
    TEST_Expect(name, GetGlyphIndex(font, 0xF1) != fallback);
    snprintf(name, sizeof(name), "%s: euro has its own glyph", when);
    TEST_Expect(name, GetGlyphIndex(font, 0x20AC) != fallback);
    snprintf(name, sizeof(name), "%s: inverted question mark has its own glyph", when);
    TEST_Expect(name, GetGlyphIndex(font, 0xBF) != fallback);
    snprintf(name, sizeof(name), "%s: U+0100 falls back to '?'", when);
    TEST_Expect(name, GetGlyphIndex(font, 0x100) == fallback);
    snprintf(name, sizeof(name), "%s: control U+0085 falls back to '?'", when);
    TEST_Expect(name, GetGlyphIndex(font, 0x85) == fallback);

    // Drawn, ñ and € differ from '?'
    Image question = RenderText("?");
    Image n_tilde  = RenderText("\xC3\xB1");
    Image euro     = RenderText("\xE2\x82\xAC");
    snprintf(name, sizeof(name), "%s: n tilde draws differently from '?'", when);
    TEST_Expect(name, !SamePixels(n_tilde, question));
    snprintf(name, sizeof(name), "%s: euro draws differently from '?'", when);
    TEST_Expect(name, !SamePixels(euro, question));
    UnloadImage(question);
    UnloadImage(n_tilde);
    UnloadImage(euro);
}

int main(void)
{
    InitArtWorkingDirectory();
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(800, 450, "GUI test: Latin-1 font");
    SetTargetFPS(60);

    gui_state = GUI_MakeStateDefault((Vector2){ 800, 450 });
    gui_setup = GUI_LoadSetupDefault();
    gui_temp  = GUI_MakeTempDefault();
    GUI_SetContext(&gui_state, &gui_setup, &gui_temp);

    CheckGlyphs("loaded");
    GUI_ReloadFontSetupAsset(EGUI_Font_Default);
    CheckGlyphs("reloaded");

    GUI_UnloadSetup(&gui_setup);
    GUI_UnloadState(&gui_state);
    CloseWindow();
    return TEST_FAILURES == 0 ? 0 : 1;
}
