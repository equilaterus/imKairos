#pragma once
#ifndef IDE_SYNTAX_HL
 #include "__core.h"
 #include "_font.h"
 #include "_ini.h"
#endif


// > SUBMODULE: SETUP
// > INDEX

// > CURSORS
GUI_CursorSetup     GUI_LoadCursorSetupForType(EGUI_Cursor cursor);
GUI_CursorSetup*    GUI_GetCursorSetup(void);
// > FONTS
GUI_FontSetup       GUI_LoadFontSetupDefault(EGUI_Font font);
void                GUI_ReloadFontSetupAsset(EGUI_Font font);
GUI_FontSetup*      GUI_GetFontSetup(EGUI_Font font);
GUI_MenuItems       GUI_GetFontMenuItems(int *selected_value);
GUI_MenuItems       GUI_GetTextureFilterMenuItems(int *selected_value);
const char*         GUI_GetTextureFilterLabel(int texture_filter);
void                GUI_ApplyFontTextureFilter(EGUI_Font font);
Font                GUI_GetFontAsset(EGUI_Font font);
EGUI_Font           GUI_GetFont(void);
void                GUI_SetFont(EGUI_Font font);
// > THEME
GUI_ThemeColors     GUI_LoadThemeColorsDefault(EGUI_ThemeColor color);
GUI_ThemeColors     GUI_MakeThemeColors(Color tx_color_0, Color tx_color_1, Color bg_color_0, Color bg_color_1, Color bg_color_2, Color bg_color_3);
// Behind selected text (inputs, GUI_FileEditor): the text color, translucent
Color               GUI_SelectionColor(GUI_ThemeColors colors);
Color               GUI_GenerateThemeColor(float hue, float intensity);
GUI_ThemeColors     GUI_GenerateThemeColors(float hue);
GUI_Theme           GUI_GenerateTheme(void);
GUI_Theme           GUI_GetTheme(void);
GUI_ThemeColors     GUI_GetThemeColors(EGUI_ThemeColor color);
EGUI_ThemeColor     GUI_GetThemeColor(void);
void                GUI_SetThemeColors(EGUI_ThemeColor color);
// > ICONS
GUI_Icons           GUI_LoadIcons(void);
GUI_IconSetup       GUI_MakeIconSetup(GUI_Icons icons);
GUI_Icons*          GUI_GetIcons(void);
Texture2D*          GUI_GetIconTexture(EGUI_Icon icon);
float               GUI_GetIconWidth(void);
float               GUI_GetIconWidthForShape(Rectangle shape, float border);
float               GUI_GetIconSmallWidth(void);
// > COMMON
GUI_Setup           GUI_LoadSetupDefault(void);
GUI_EditorSettings  GUI_MakeEditorSettingsDefault(void);
bool                GUI_LoadSettings(GUI_Setup *setup, GUI_State *state, const char *path);
void                GUI_UnloadSetup(GUI_Setup *setup);

// > IMPLEMENTATION
#ifdef IMPLEMENT_ALL

// > CURSORS
GUI_CursorSetup GUI_LoadCursorSetupForType(EGUI_Cursor cursor)
{
    GUI_CursorSetup setup = { 0 };
    StaticAssert(EGUI_Cursor_Count == 5, update_cursors_here);

    switch (cursor)
    {
        case EGUI_Cursor_AGS:
            setup.texture                   = LoadTexture(BROKY_ICO_ROOT "/cursor.png");
            setup.delta_normalized          = (Vector2){ 0.5f, 0.5f };
            setup.scale                     = 2.0f;
            setup.alpha                     = 1.0f;
            setup.trail_delta_normalized    = (Vector2){ 1.0f, 1.0f };
            setup.additional_cursor         = EGUI_Cursor_None;
            break;

        case EGUI_Cursor_Text:
            setup.texture                   = LoadTexture(BROKY_ICO_ROOT "/pointer_txt.png");
            setup.delta_normalized          = (Vector2){ -1.0f, 0.0f };
            setup.scale                     = 2.0f;
            setup.alpha                     = 0.85f;
            setup.trail_delta_normalized    = (Vector2){ 1.0f, 1.0f };
            setup.additional_cursor         = EGUI_Cursor_Default;
            break;

        case EGUI_Cursor_Resize:
            setup.texture                   = LoadTexture(BROKY_ICO_ROOT "/pointer_resize.png");
            setup.delta_normalized          = (Vector2){ 0.0f, 0.0f };
            setup.scale                     = 2.0f;
            setup.alpha                     = 1.0f;
            setup.trail_delta_normalized    = (Vector2){ 1.0f, 1.0f };
            setup.additional_cursor         = EGUI_Cursor_None;
            break;

        case EGUI_Cursor_Default:
        default:
            setup.texture                   = LoadTexture(BROKY_ICO_ROOT "/pointer.png");
            setup.delta_normalized          = (Vector2){ 0.0f, 0.0f };
            setup.scale                     = 2.0f;
            setup.alpha                     = 1.0f;
            setup.trail_delta_normalized    = (Vector2){ 1.0f, 1.0f };
            setup.additional_cursor         = EGUI_Cursor_None;
            break;

    }

    return setup;
}

GUI_CursorSetup* GUI_GetCursorSetup(void)
{
    EGUI_Cursor cursor = GUI_CTX.temp->cursor;
    return &GUI_CTX.setup->cursors[cursor];
}
// < CURSORS

// > FONTS
// Loads a raylib font with the printable Latin-1 codepoints (32-126 and
// 160-255) plus U+20AC (€), instead of raylib's 95 ASCII glyphs.
static Font GUI_LoadFontLatin1(const char *path, int font_size)
{
    int codepoints[96 + 95 + 1];
    int count = 0;
    for (int c = 32; c <= 126; c++)  codepoints[count++] = c;
    for (int c = 160; c <= 255; c++) codepoints[count++] = c;
    codepoints[count++] = 0x20AC;
    return LoadFontEx(path, font_size, codepoints, count);
}

static const char *GUI_GetFontAssetPath(EGUI_Font font)
{
    switch (font) {
    case EGUI_Font_ShareTech:
        return BROKY_FNT_ROOT "/ShareTech-Regular.ttf";
    case EGUI_Font_Default:
        return BROKY_FNT_ROOT "/unifont-17.0.01.otf";
    case EGUI_Font_GUI:
    default:
        return NULL;
    }
}

const char* GUI_GetTextureFilterLabel(int texture_filter)
{
    switch (texture_filter) {
    case TEXTURE_FILTER_POINT:
        return "point";
    case TEXTURE_FILTER_TRILINEAR:
        return "trilinear";
    case TEXTURE_FILTER_BILINEAR:
    default:
        return "bilinear";
    }
}

GUI_FontSetup GUI_LoadFontSetupDefault(EGUI_Font font)
{
    StaticAssert(EGUI_Font_Count == 3, update_fonts_here);

    switch (font) {
    case EGUI_Font_GUI: {
        GUI_FontSetup result = {
            .default_height = 36,
            .border         = 2.0f,
            .scale          = 2.0f,
            .pixel_font     = true,
            .delta          = (Vector2){ 6.0f, 6.0f },
            .custom         = { 0 },
            .texture_filter = TEXTURE_FILTER_POINT,
            .atlas          = { 0 },
            .atlas_reload_size = 0,
            .spacing        = 1.0f,
            .blink_size     = (Vector2){ 1.0f, 30.0f },
            .blink_delta    = (Vector2){ 0.0f, 0.0f },
            .blink_alpha    = 0.95f
        };
        return result;
    }
    case EGUI_Font_ShareTech: {
        GUI_FontSetup result = {
            .default_height = 36,
            .border         = 2.0f,
            .scale          = 1.0f,
            .delta          = (Vector2){ 6.0f, 6.0f },
            .custom         = { 0 },
            .texture_filter = TEXTURE_FILTER_BILINEAR,
            .atlas          = { 0 },
            .atlas_reload_size = 32,
            .spacing        = 1.0f,
            .blink_size     = (Vector2){ 1.0f, 30.0f },
            .blink_delta    = (Vector2){ 0.0f, 0.0f },
            .blink_alpha    = 0.95f
        };
        result.atlas = GUI_LoadFontAtlasASCII(BROKY_FNT_ROOT "/ShareTech-Regular.ttf", 32);
        if (result.atlas.texture.id != 0) {
            SetTextureFilter(result.atlas.texture, result.texture_filter);
        }
        return result;
    }
    case EGUI_Font_Default:
    default: {
        GUI_FontSetup result = {
            .default_height = 36,
            .border         = 2.0f,
            .scale          = 1.0f,
            .pixel_font     = true,
            .delta          = (Vector2){ 6.0f, 6.0f },
            .custom         = GUI_LoadFontLatin1(BROKY_FNT_ROOT "/unifont-17.0.01.otf", 16),
            .texture_filter = TEXTURE_FILTER_POINT,
            .atlas          = { 0 },
            .atlas_reload_size = 0,
            .spacing        = 1.0f,
            .blink_size     = (Vector2){ 1.0f, 30.0f },
            .blink_delta    = (Vector2){ 0.0f, 0.0f },
            .blink_alpha    = 0.95f
        };
        if (result.custom.texture.id != 0) {
            SetTextureFilter(result.custom.texture, result.texture_filter);
        }
        return result;
    }
    } // Switch
}
GUI_FontSetup* GUI_GetFontSetup(EGUI_Font font)
{
    Assert(font >= 0 && font < EGUI_Font_Count);
    return &GUI_CTX.setup->fonts[font];
}

GUI_MenuItems GUI_GetFontMenuItems(int *selected_value)
{
    static GUI_MenuItem elements[] = {
        { EGUI_Font_Default,   "Default",   EGUI_Icon_None },
        { EGUI_Font_GUI,       "GUI",       EGUI_Icon_None },
        { EGUI_Font_ShareTech, "ShareTech", EGUI_Icon_Dog },
    };

    return (GUI_MenuItems) {
        .selected_value = selected_value,
        .count = 3,
        .elements = elements,
    };
}

GUI_MenuItems GUI_GetTextureFilterMenuItems(int *selected_value)
{
    static GUI_MenuItem elements[] = {
        { TEXTURE_FILTER_POINT,      "point",      EGUI_Icon_Null },
        { TEXTURE_FILTER_BILINEAR,   "bilinear",   EGUI_Icon_Null },
        { TEXTURE_FILTER_TRILINEAR,  "trilinear",  EGUI_Icon_Null },
    };

    return (GUI_MenuItems) {
        .selected_value = selected_value,
        .count = 3,
        .elements = elements,
    };
}

void GUI_ApplyFontTextureFilter(EGUI_Font font)
{
    GUI_FontSetup *font_setup = GUI_GetFontSetup(font);

    if (font_setup->atlas.texture.id != 0) {
        SetTextureFilter(font_setup->atlas.texture, font_setup->texture_filter);
    }

    if (font_setup->custom.texture.id != 0) {
        SetTextureFilter(font_setup->custom.texture, font_setup->texture_filter);
    }
}

Font GUI_GetFontAsset(EGUI_Font font)
{
    GUI_Setup *setup = GUI_CTX.setup;
    if (setup->fonts[font].custom.texture.id != 0) {
        return setup->fonts[font].custom;
    }

    return GetFontDefault();
}

EGUI_Font GUI_GetFont(void)
{
    return GUI_CTX.temp->opt.font;
}

void GUI_ReloadFontSetupAsset(EGUI_Font font)
{
    GUI_FontSetup *font_setup   = GUI_GetFontSetup(font);
    const char *asset_path      = GUI_GetFontAssetPath(font);
    bool use_atlas              = font_setup->atlas_reload_size > 0
        || font_setup->atlas.ready
        || font_setup->atlas.texture.id != 0;

    if (use_atlas) {
        int pixel_size = font_setup->atlas_reload_size > 0
            ? font_setup->atlas_reload_size
            : (font_setup->atlas.pixel_size > 0 ? font_setup->atlas.pixel_size : 32);

        if (font_setup->atlas.ready || font_setup->atlas.texture.id != 0) {
            GUI_UnloadFontAtlas(&font_setup->atlas);
        }

        if (asset_path != NULL) {
            font_setup->atlas = GUI_LoadFontAtlasASCII(asset_path, pixel_size);
            font_setup->atlas_reload_size = pixel_size;
            if (font_setup->atlas.texture.id != 0) {
                SetTextureFilter(font_setup->atlas.texture, font_setup->texture_filter);
            }
        }
    }

    if (use_atlas == false) {
        if (font_setup->custom.texture.id != 0) {
            UnloadFont(font_setup->custom);
            font_setup->custom = (Font){ 0 };
        }
        if (asset_path != NULL) {
            int font_size = 16;
            font_setup->custom = GUI_LoadFontLatin1(asset_path, font_size);
            if (font_setup->custom.texture.id != 0) {
                SetTextureFilter(font_setup->custom.texture, font_setup->texture_filter);
            }
        }
    }
}

void GUI_SetFont(EGUI_Font font)
{
    GUI_CTX.temp->opt.font = font;
}
// < FONTS

float GUI_CalcDefaultHeightScaled(EGUI_Font font)
{
    GUI_Setup* setup = GUI_CTX.setup;
    GUI_State* state = GUI_CTX.state;
    return setup->fonts[font].default_height * state->scale;
}

// > THEME
// Gray, Red, Green and Abstractica are the original palettes. The pastel
// ones are generated from a hue; the Kairos ones are taken from the ImKairos
// art (art/broky/ai/imkairos.png), see docs/themes.md.
// Order: text, dim text, light border, panel, control (darker than the panel,
// also the dark border), focus.
GUI_ThemeColors GUI_LoadThemeColorsDefault(EGUI_ThemeColor color)
{
    StaticAssert(EGUI_ThemeColor_Count == 16, update_theme_colors_here);

    switch (color) {
    case EGUI_ThemeColor_Red:
        return GUI_GenerateThemeColors(3.0f);
    case EGUI_ThemeColor_Green:
        return GUI_GenerateThemeColors(97.0f);
    case EGUI_ThemeColor_Abstractica:
        return GUI_MakeThemeColors(
            MakeColor(153, 155, 163), MakeColor(150, 149, 150),
            MakeColor(65,67,72), MakeColor(43,45,48), MakeColor(25,26,28), MakeColor(29,25,30));
    case EGUI_ThemeColor_Purple:
        return GUI_GenerateThemeColors(270.0f);
    case EGUI_ThemeColor_Orange:
        return GUI_GenerateThemeColors(28.0f);
    case EGUI_ThemeColor_Sky:
        return GUI_GenerateThemeColors(205.0f);
    case EGUI_ThemeColor_KairosGray:    // The monitor and the keyboard
        return GUI_MakeThemeColors(
            MakeColor(238, 230, 214), MakeColor(168, 159, 146),
            MakeColor(140, 132, 120), MakeColor(84, 78, 72), MakeColor(56, 52, 48), MakeColor(74, 62, 52));
    case EGUI_ThemeColor_KairosRed:     // The mushroom cap
        return GUI_MakeThemeColors(
            MakeColor(243, 226, 207), MakeColor(194, 154, 134),
            MakeColor(184, 92, 70), MakeColor(92, 40, 36), MakeColor(60, 26, 24), MakeColor(140, 40, 30));
    case EGUI_ThemeColor_KairosGreen:   // The foliage
        return GUI_MakeThemeColors(
            MakeColor(236, 234, 204), MakeColor(168, 174, 126),
            MakeColor(128, 146, 66), MakeColor(56, 68, 36), MakeColor(36, 44, 22), MakeColor(76, 96, 30));
    case EGUI_ThemeColor_KairosNight:   // The night sky
        return GUI_MakeThemeColors(
            MakeColor(220, 218, 232), MakeColor(142, 137, 166),
            MakeColor(70, 86, 124), MakeColor(30, 38, 62), MakeColor(20, 26, 44), MakeColor(44, 62, 110));
    case EGUI_ThemeColor_KairosPurple:  // The logo and the editor on the monitor
        return GUI_MakeThemeColors(
            MakeColor(237, 230, 250), MakeColor(180, 163, 214),
            MakeColor(150, 116, 214), MakeColor(74, 56, 104), MakeColor(48, 36, 70), MakeColor(66, 36, 120));
    case EGUI_ThemeColor_KairosOrange:  // The skin and the jacket
        return GUI_MakeThemeColors(
            MakeColor(255, 240, 214), MakeColor(217, 180, 138),
            MakeColor(226, 150, 100), MakeColor(112, 62, 38), MakeColor(76, 42, 26), MakeColor(156, 80, 44));
    case EGUI_ThemeColor_KairosSky:     // The sky at dusk: a muted steel blue
        return GUI_MakeThemeColors(
            MakeColor(226, 232, 240), MakeColor(150, 164, 182),
            MakeColor(124, 146, 174), MakeColor(64, 78, 98), MakeColor(46, 56, 72), MakeColor(74, 98, 132));
    case EGUI_ThemeColor_KairosShip:    // The white hull of the ship, dark text
        return GUI_MakeThemeColors(
            MakeColor(36, 34, 40), MakeColor(96, 92, 100),
            MakeColor(250, 248, 244), MakeColor(214, 210, 202), MakeColor(186, 182, 174), MakeColor(150, 164, 190));
    case EGUI_ThemeColor_KairosEditor:  // The editor: flat charcoal, a darker charcoal to focus
        return GUI_MakeThemeColors(
            MakeColor(212, 212, 212), MakeColor(150, 150, 150),
            MakeColor(66, 68, 74), MakeColor(37, 37, 40), MakeColor(28, 28, 30), MakeColor(18, 18, 20));
    case EGUI_ThemeColor_Gray:
    default:
        return GUI_GenerateThemeColors(180.0f);
    }
}

GUI_ThemeColors GUI_MakeThemeColors(Color tx_color_0, Color tx_color_1,
    Color bg_color_0, Color bg_color_1, Color bg_color_2, Color bg_color_3)
{
    GUI_ThemeColors colors = {
        .tx_color_0 = tx_color_0,
        .tx_color_1 = tx_color_1,
        .bg_color_0 = bg_color_0,
        .bg_color_1 = bg_color_1,
        .bg_color_2 = bg_color_2,
        .bg_color_3 = bg_color_3
    };
    return colors;
}

// The text color at 25%: seen on any theme's background, under its text
Color GUI_SelectionColor(GUI_ThemeColors colors)
{
    return ColorAlpha(colors.tx_color_0, 0.25f);
}

// Generates a color with a specified hue and interpolated saturation and value.
// Parameters:
//   hue: Hue value in degrees (e.g., 180.0f for cyan).
//   intensity: Interpolation factor [0.0, 1.25] controlling saturation and value .
// Returns:
//   A Raylib Color struct with RGB values (0-255) and full alpha (255).
Color GUI_GenerateThemeColor(float hue, float intensity) {
    // Normalize hue
    hue = fmodf(hue, 360.0f);
    if (hue < 0.0f) hue += 360.0f;

    // Clamp intensity
    if (intensity < 0.0f)  intensity = 0.0f;
    if (intensity > 1.25f) intensity = 1.25f;

    // Interpolation
    float saturation    = 0.13f + intensity * (0.24f - 0.13f); // 0.13 → 0.24
    float value         = 0.89f - intensity * (0.89f - 0.33f); // 0.89 → 0.33

    return ColorFromHSV(hue, saturation, value);
}

GUI_ThemeColors GUI_GenerateThemeColors(float hue)
{
    GUI_ThemeColors colors = {
        .tx_color_0 = GUI_GenerateThemeColor(hue, 0.0f),
        .tx_color_1 = GUI_GenerateThemeColor(hue, 1.15f), // darker than bg_color_3
        .bg_color_0 = GUI_GenerateThemeColor(hue, 0.25f),
        .bg_color_1 = GUI_GenerateThemeColor(hue, 0.5f),
        .bg_color_2 = GUI_GenerateThemeColor(hue, 0.75f),
        .bg_color_3 = GUI_GenerateThemeColor(hue, 1.0f)
    };
    return colors;
}

GUI_Theme GUI_GenerateTheme(void)
{
    GUI_Theme theme = {
        .bg_alpha       = 1.0f,
        .color_change   = 0.05f,
        .shadows        = GUI_SHADOWS,
        .borders        = GUI_BORDERS
    };

    for (int i = 0; i < EGUI_ThemeColor_Count; i++) {
        theme.colors[i] = GUI_LoadThemeColorsDefault((EGUI_ThemeColor)i);
    }

    return theme;
}
GUI_Theme GUI_GetTheme(void)
{
    return GUI_CTX.setup->theme;
}
GUI_ThemeColors GUI_GetThemeColors(EGUI_ThemeColor color)
{
    Assert(color >= 0 && color < EGUI_ThemeColor_Count);
    return GUI_CTX.setup->theme.colors[color];
}

EGUI_ThemeColor GUI_GetThemeColor(void)
{
    return GUI_CTX.temp->opt.colors;
}

void GUI_SetThemeColors(EGUI_ThemeColor color)
{
    GUI_CTX.temp->opt.colors = color;
}
// < THEME

// > ICONS
GUI_Icons GUI_LoadIcons(void)
{
    GUI_Icons icons = {
        .None           = (Texture2D){0},
        .New            = LoadTexture(BROKY_ICO_ROOT "/new.png"),
        .Open           = LoadTexture(BROKY_ICO_ROOT "/open.png"),
        .Save           = LoadTexture(BROKY_ICO_ROOT "/save.png"),
        .Setup          = LoadTexture(BROKY_ICO_ROOT "/setup.png"),
        .Error          = LoadTexture(BROKY_ICO_ROOT "/error.png"),
        .Face           = LoadTexture(BROKY_ICO_ROOT "/face.png"),
        .Dog            = LoadTexture(BROKY_ICO_ROOT "/dog.png"),
        .Close          = LoadTexture(BROKY_ICO_ROOT "/close.png"),
        .CloseSmall     = LoadTexture(BROKY_ICO_ROOT "/close-sm.png"),
        .MinimizeSmall  = LoadTexture(BROKY_ICO_ROOT "/minimize-sm.png"),
        .Layouts        = LoadTexture(BROKY_ICO_ROOT "/layouts.png"),
    };
    return icons;
}

GUI_IconSetup GUI_MakeIconSetup(GUI_Icons icons)
{
    GUI_IconSetup setup = {
        .icon_size      = 32,
        .icon_size_sm   = 16,
        .icon_delta     = (Vector2){ 0, 0 },
        .icons          = icons
    };
    return setup;
}

GUI_Icons* GUI_GetIcons(void)
{
    return &GUI_CTX.setup->icons.icons;
}

Texture2D* GUI_GetIconTexture(EGUI_Icon icon)
{
    GUI_Icons *icons = GUI_GetIcons();

    switch (icon) {
    case EGUI_Icon_Null:           return NULL;
    case EGUI_Icon_New:            return &icons->New;
    case EGUI_Icon_Open:           return &icons->Open;
    case EGUI_Icon_Save:           return &icons->Save;
    case EGUI_Icon_Setup:          return &icons->Setup;
    case EGUI_Icon_Error:          return &icons->Error;
    case EGUI_Icon_Face:           return &icons->Face;
    case EGUI_Icon_Dog:            return &icons->Dog;
    case EGUI_Icon_Close:          return &icons->Close;
    case EGUI_Icon_CloseSmall:     return &icons->CloseSmall;
    case EGUI_Icon_MinimizeSmall:  return &icons->MinimizeSmall;
    case EGUI_Icon_Layouts:        return &icons->Layouts;
    case EGUI_Icon_None:
    default:                       return &icons->None;
    }
}

float GUI_GetIconWidth(void)
{
    return GUI_CTX.setup->icons.icon_size * GUI_CTX.state->scale;
}

float GUI_GetIconWidthForShape(Rectangle shape, float border)
{
    return shape.height - border * 2 * GUI_CTX.state->scale;
}

float GUI_GetIconSmallWidth(void)
{
    return GUI_CTX.setup->icons.icon_size_sm * GUI_CTX.state->scale;
}
// < ICONS

// > COMMON
GUI_EditorSettings GUI_MakeEditorSettingsDefault(void)
{
    return (GUI_EditorSettings){
        .tab_width      = GUI_DOC_TAB_WIDTH,
        .undo_coalesce  = GUI_DOC_COALESCE_S,
        .disk_poll      = GUI_DOC_POLL_S,
        .max_file_mib   = (int)(GUI_DOC_MAX_BYTES / (1024 * 1024))
    };
}

GUI_Setup GUI_LoadSetupDefault(void)
{
    GUI_Setup setup = {
        .theme      = GUI_GenerateTheme(),
        .icons      = GUI_MakeIconSetup(GUI_LoadIcons()),
        .font       = EGUI_Font_Default,    // Unifont: Latin-1, € and UTF-8 text
        .docked_behind = GUI_DOCKED_BEHIND,
        .modal_dim  = GUI_MODAL_DIM,
        .scroll_speed = GUI_SCROLL_SPEED,
        .gamepad_scroll = GUI_GAMEPAD_SCROLL,
        .window_min = { GUI_MIN_WIN_RECT.width, GUI_MIN_WIN_RECT.height },
        .editor     = GUI_MakeEditorSettingsDefault()
    };

    // Fonts
    for (int i = 0; i < EGUI_Font_Count; i++) {
        setup.fonts[i] = GUI_LoadFontSetupDefault((EGUI_Font)i);
    }

    // Cursors
    // 0 is None
    for (int i = 1; i < EGUI_Cursor_Count; i++) {
        setup.cursors[i] = GUI_LoadCursorSetupForType((EGUI_Cursor)i);
    }
    return setup;
}

// [section] key of a settings file: true or false
static void GUI_SettingBool(const GUI_Ini *ini, const char *section, const char *key, bool *out)
{
    const char *value = GUI_IniGet(ini, section, key);
    if (value == NULL) return;
    if (strcmp(value, "true") == 0)         *out = true;
    else if (strcmp(value, "false") == 0)   *out = false;
    else TraceLog(LOG_WARNING, "GUI settings: [%s] %s=%s is not true or false", section, key, value);
}

// [theme] shadows of a settings file: true, false or auto (EGUI_Shadows)
static void GUI_SettingShadows(const GUI_Ini *ini, EGUI_Shadows *out)
{
    const char *value = GUI_IniGet(ini, "theme", "shadows");
    if (value == NULL) return;
    if (strcmp(value, "true") == 0)         *out = EGUI_Shadows_On;
    else if (strcmp(value, "false") == 0)   *out = EGUI_Shadows_Off;
    else if (strcmp(value, "auto") == 0)    *out = EGUI_Shadows_Auto;
    else TraceLog(LOG_WARNING, "GUI settings: [theme] shadows=%s is not true, false or auto", value);
}

// [section] key of a settings file: a number from `min` to `max`
static void GUI_SettingFloat(const GUI_Ini *ini, const char *section, const char *key, float min, float max, float *out)
{
    const char *value = GUI_IniGet(ini, section, key);
    if (value == NULL) return;
    char *end       = NULL;
    float number    = strtof(value, &end);
    if (end == value || *end != '\0' || number < min || number > max)
        TraceLog(LOG_WARNING, "GUI settings: [%s] %s=%s is not a number from %g to %g", section, key, value, min, max);
    else
        *out = number;
}

// [section] key of a settings file: a whole number from `min` to `max`
static void GUI_SettingInt(const GUI_Ini *ini, const char *section, const char *key, int min, int max, int *out)
{
    int64_t number  = 0;
    const char *value = GUI_IniGet(ini, section, key);
    if (value == NULL) return;
    if (!GUI_IniGetInt64(ini, section, key, &number) || number < min || number > max)
        TraceLog(LOG_WARNING, "GUI settings: [%s] %s=%s is not a whole number from %d to %d", section, key, value, min, max);
    else
        *out = (int)number;
}

// [gui] font: a font by the name its menu shows (GUI_GetFontMenuItems), any case
static void GUI_SettingFont(const GUI_Ini *ini, EGUI_Font *out)
{
    const char *value = GUI_IniGet(ini, "gui", "font");
    if (value == NULL) return;
    GUI_MenuItems fonts = GUI_GetFontMenuItems(NULL);
    char name[64];
    snprintf(name, sizeof(name), "%s", TextToLower(value));
    for (int i = 0; i < fonts.count; i++) {
        if (strcmp(name, TextToLower(fonts.elements[i].label)) != 0) continue;
        *out = (EGUI_Font)fonts.elements[i].value;
        return;
    }
    TraceLog(LOG_WARNING, "GUI settings: [gui] font=%s is not a font", value);
}

// Reads the settings file at `path` over `setup`'s defaults (the defines,
// docs/integration.md) and the scale of `state` (may be NULL): no file
// changes nothing; a missing key or an invalid value keeps its default
// (logged). False if the file cannot be read or parsed: every default stays.
bool GUI_LoadSettings(GUI_Setup *setup, GUI_State *state, const char *path)
{
    GUI_Ini ini;
    char error[512];
    if (!GUI_IniLoadOrEmpty(&ini, path, error, sizeof(error))) {
        TraceLog(LOG_WARNING, "GUI settings: %s", error);
        return false;
    }
    GUI_SettingShadows(&ini, &setup->theme.shadows);
    GUI_SettingBool(&ini, "theme", "borders", &setup->theme.borders);
    GUI_SettingFloat(&ini, "theme", "bg_alpha", 0, 1, &setup->theme.bg_alpha);
    GUI_SettingFloat(&ini, "theme", "color_change", -1, 1, &setup->theme.color_change);
    GUI_SettingBool(&ini, "dock", "docked_behind", &setup->docked_behind);
    GUI_SettingFloat(&ini, "modal", "dim", 0, 1, &setup->modal_dim);
    GUI_SettingFloat(&ini, "scroll", "speed", 1, 1000, &setup->scroll_speed);
    GUI_SettingFloat(&ini, "scroll", "gamepad", 0, 1000, &setup->gamepad_scroll);
    GUI_SettingFloat(&ini, "window", "min_width", 1, 10000, &setup->window_min.x);
    GUI_SettingFloat(&ini, "window", "min_height", 1, 10000, &setup->window_min.y);

    // The editor; its times are doubles
    GUI_EditorSettings *editor  = &setup->editor;
    float undo_coalesce         = (float)editor->undo_coalesce;
    float disk_poll             = (float)editor->disk_poll;
    GUI_SettingInt(&ini, "editor", "tab_width", 1, 16, &editor->tab_width);
    GUI_SettingFloat(&ini, "editor", "undo_coalesce", 0, 60, &undo_coalesce);
    GUI_SettingFloat(&ini, "editor", "disk_poll", 0.1f, 3600, &disk_poll);
    GUI_SettingInt(&ini, "editor", "max_file_mib", 1, 65536, &editor->max_file_mib);
    if (undo_coalesce != (float)editor->undo_coalesce)  editor->undo_coalesce   = undo_coalesce;
    if (disk_poll != (float)editor->disk_poll)          editor->disk_poll       = disk_poll;

    // The setup's choices: the font, the scale, the cursors (factors of each cursor's own)
    GUI_SettingFont(&ini, &setup->font);
    if (state != NULL) GUI_SettingFloat(&ini, "gui", "scale", 0.5f, 8, &state->scale);
    float cursor_scale = 1, cursor_alpha = 1;
    GUI_SettingFloat(&ini, "cursor", "scale", 0.25f, 8, &cursor_scale);
    GUI_SettingFloat(&ini, "cursor", "alpha", 0, 1, &cursor_alpha);
    for (int i = 1; i < EGUI_Cursor_Count; i++) {
        setup->cursors[i].scale *= cursor_scale;
        setup->cursors[i].alpha *= cursor_alpha;
    }
    GUI_IniFree(&ini);
    return true;
}

// Unloads every texture and font the setup holds (see docs/current-behavior.md,
// asset ownership) and empties it. Empty slots are skipped, so a partially
// loaded setup or a second call unloads nothing twice.
void GUI_UnloadSetup(GUI_Setup *setup)
{
    // GUI_Icons is only Texture2D fields, one per EGUI_Icon except Null
    StaticAssert(sizeof(GUI_Icons) == (EGUI_Icon_Count - 1) * sizeof(Texture2D), update_icons_here);
    Texture2D *icons = (Texture2D *)&setup->icons.icons;
    for (int i = 0; i < EGUI_Icon_Count - 1; i++) {
        UnloadTexture(icons[i]);
    }

    for (int i = 0; i < EGUI_Font_Count; i++) {
        GUI_UnloadFontAtlas(&setup->fonts[i].atlas);
        if (setup->fonts[i].custom.texture.id != 0) {
            UnloadFont(setup->fonts[i].custom);
        }
    }

    for (int i = 0; i < EGUI_Cursor_Count; i++) {
        UnloadTexture(setup->cursors[i].texture);
    }

    *setup = (GUI_Setup){ 0 };
}
// < COMMON
#endif
