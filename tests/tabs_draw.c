// Themed tabs (GUI_DrawTab, RCT2-like): under every built-in theme and at
// scale 1 and 2, every tab is as tall as the strip; the active one is filled
// with the panel color, open towards the panel; an inactive tab is darker; labels draw text in their tab. As
// windows, a tab leaves its top corner pixels empty, and the panel its
// bottom ones too.
#define IDE_SYNTAX_HL 0
#define IMPLEMENT_ALL 1
#define STB_TRUETYPE_IMPLEMENTATION
#include "3rd/stb_truetype.h"
#include "global.h"
#include "gui.h"
#include "tests/input.h"

static GUI_State    gui_state;
static GUI_Temp     gui_temp;
static EGUI_ThemeColor theme;
static int          selected        = 0;
static const GUI_Tab tab_list[]     = { { "Active", NULL, NULL }, { "Inactive", NULL, NULL } };
static GUI_Tabs     tabs            = { &selected, 2, tab_list, 0, 0 };
static Rectangle    view_shape      = { 20, 20, 600, 300 };

static Image Frame(void)
{
    BeginTextureMode(gui_state.buffer);
    ClearBackground(BLACK);
    GUI_BeginDraw(EGUI_Cursor_Default);
    GUI_ResetStyleDefaults();
        GUI_TabView(GUI_MakeBoxColor(view_shape, theme), &tabs);
    GUI_EndDraw();
    EndTextureMode();

    BeginDrawing();
        ClearBackground(BLACK);
    EndDrawing();
    TEST_EndFrame();
    Image image = LoadImageFromTexture(gui_state.buffer.texture);
    ImageFlipVertical(&image);
    return image;
}

static bool SameColor(Color a, Color b) { return a.r == b.r && a.g == b.g && a.b == b.b; }

int main(void)
{
    InitArtWorkingDirectory();
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(800, 450, "GUI test: themed tabs");
    SetTargetFPS(60);

    gui_state           = GUI_MakeStateDefault((Vector2){ 800, 450 });
    GUI_Setup gui_setup = GUI_LoadSetupDefault();
    gui_temp            = GUI_MakeTempDefault();
    GUI_SetContext(&gui_state, &gui_setup, &gui_temp);
    TEST_IN.mouse       = (Vector2){ 790, 440 };    // Away from the tabs

    float scales[]      = { 1.0f, 2.0f };
    for (int s = 0; s < 2; s++) {
        gui_state.scale = scales[s];
        for (int t = 0; t < EGUI_ThemeColor_Count; t++) {
            theme = (EGUI_ThemeColor)t;
            Frame();
            Image image         = Frame();
            GUI_ThemeColors colors = GUI_GetThemeColors(theme);
            float strip_h       = GUI_TabStripHeight(GUI_GetFont());
            float border        = SnapFloat(GUI_GetFontSetup(GUI_GetFont())->border * gui_state.scale);
            // Measured as GUI_TabStrip lays them out
            float active_w      = SnapFloat(FloatMax(strip_h, GUI_MeasureAdjustedText("Active", GUI_GetFont()).x + border * 6));
            float inactive_x    = view_shape.x + active_w;
            float inactive_w    = SnapFloat(FloatMax(strip_h, GUI_MeasureAdjustedText("Inactive", GUI_GetFont()).x + border * 6));

            char name[96];
            Color active_top    = GetImageColor(image, (int)(view_shape.x + border * 1.5f), (int)(view_shape.y + border * 1.5f));
            Color active_join   = GetImageColor(image, (int)(view_shape.x + active_w / 2), (int)(view_shape.y + strip_h - 1));
            Color inactive_fill = GetImageColor(image, (int)(inactive_x + border * 1.5f), (int)(view_shape.y + strip_h - border * 1.5f));
            Color active_corner = GetImageColor(image, (int)view_shape.x, (int)view_shape.y);
            Color active_corner_r = GetImageColor(image, (int)(view_shape.x + active_w - 1), (int)view_shape.y);
            Color inactive_corner = GetImageColor(image, (int)inactive_x, (int)view_shape.y);
            Color inactive_top  = GetImageColor(image, (int)(inactive_x + inactive_w / 2), (int)(view_shape.y + border / 2));
            float join_y        = view_shape.y + strip_h - border;     // Row where the tab meets the panel
            Color join_left     = GetImageColor(image, (int)view_shape.x, (int)join_y);
            Color join_right    = GetImageColor(image, (int)(view_shape.x + active_w - border), (int)join_y);
            float bottom        = view_shape.y + view_shape.height - 1;
            Color panel_bottom_l = GetImageColor(image, (int)view_shape.x, (int)bottom);
            Color panel_bottom_r = GetImageColor(image, (int)(view_shape.x + view_shape.width - 1), (int)bottom);
            bool label_drawn    = false;
            for (int x = (int)(view_shape.x + border * 2); x < view_shape.x + active_w - border * 2 && !label_drawn; x++)
                for (int y = (int)(view_shape.y + border); y < view_shape.y + strip_h - border && !label_drawn; y++)
                    label_drawn = SameColor(GetImageColor(image, x, y), colors.tx_color_0);
            UnloadImage(image);

            snprintf(name, sizeof(name), "theme %d scale %.0f: active tab filled with the panel color", t, scales[s]);
            TEST_Expect(name, SameColor(active_top, colors.bg_color_1));
            snprintf(name, sizeof(name), "theme %d scale %.0f: active tab open towards the panel", t, scales[s]);
            // The panel's fill, not a pixel of it: its scanlines darken every other row
            TEST_Expect(name, SameColor(active_join, colors.bg_color_1));
            snprintf(name, sizeof(name), "theme %d scale %.0f: inactive tab is as tall as the active one", t, scales[s]);
            TEST_Expect(name, SameColor(inactive_top, colors.bg_color_0));
            snprintf(name, sizeof(name), "theme %d scale %.0f: inactive tab is darker", t, scales[s]);
            TEST_Expect(name, !SameColor(inactive_fill, colors.bg_color_1) &&
                inactive_fill.r + inactive_fill.g + inactive_fill.b < colors.bg_color_1.r + colors.bg_color_1.g + colors.bg_color_1.b);
            snprintf(name, sizeof(name), "theme %d scale %.0f: no top corner pixels, as windows", t, scales[s]);
            TEST_Expect(name, SameColor(active_corner, BLACK) && SameColor(active_corner_r, BLACK) && SameColor(inactive_corner, BLACK));
            snprintf(name, sizeof(name), "theme %d scale %.0f: the active tab's side borders run down to the panel", t, scales[s]);
            TEST_Expect(name, SameColor(join_left, colors.bg_color_0) && SameColor(join_right, colors.bg_color_2));
            snprintf(name, sizeof(name), "theme %d scale %.0f: no bottom corner pixels in the panel", t, scales[s]);
            TEST_Expect(name, SameColor(panel_bottom_l, BLACK) && SameColor(panel_bottom_r, BLACK));
            snprintf(name, sizeof(name), "theme %d scale %.0f: the label is drawn", t, scales[s]);
            TEST_Expect(name, label_drawn);
        }
    }

    GUI_UnloadSetup(&gui_setup);
    GUI_UnloadState(&gui_state);
    CloseWindow();
    return TEST_FAILURES == 0 ? 0 : 1;
}
