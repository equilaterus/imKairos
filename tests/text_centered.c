// A line of text is centered vertically in buttons and tabs: the capitals,
// from their top to the baseline, leave as many rows above as below (one row
// of rounding), with every font and at scale 1 and 2. The tab strip is as
// tall as a line of text, its border and a margin (GUI_LineControlHeight).
#define IMPLEMENT_ALL
#include "gui.h"
#include "tests/input.h"

static GUI_State    gui_state;
static GUI_Temp     gui_temp;
static int          selected        = 0;
static const GUI_Tab tab_list[]     = { { "HHHH", NULL, NULL }, { "HHH", NULL, NULL } };
static GUI_Tabs     tabs            = { &selected, 2, tab_list, 0, 0 };
static Rectangle    button_shape;
static Rectangle    strip_shape;

static Image Frame(EGUI_Font font)
{
    BeginTextureMode(gui_state.buffer);
    ClearBackground(BLACK);
    GUI_BeginDraw(EGUI_Cursor_Default);
    GUI_ResetStyleDefaults();
    GUI_SetFont(font);
        GUI_Button(GUI_MakeBox(button_shape), "HHHH", NULL);
        GUI_TabStrip(GUI_MakeBox(strip_shape), &tabs);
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

// Rows of `inner` above and below the text: the text is what differs from
// the fill, taken in the middle of the left column of the text
static void InkGaps(Image image, Rectangle inner, float text_x, float text_w, int *above, int *below)
{
    Color fill  = GetImageColor(image, (int)inner.x + 1, (int)(inner.y + inner.height / 2));
    int top     = -1, bottom = -1;
    for (int y = (int)inner.y; y < (int)(inner.y + inner.height); y++) {
        for (int x = (int)text_x; x < (int)(text_x + text_w); x++) {
            Color c = GetImageColor(image, x, y);
            if (c.r != fill.r || c.g != fill.g || c.b != fill.b) {
                if (top < 0) top = y;
                bottom = y;
                break;
            }
        }
    }
    *above = top - (int)inner.y;
    *below = (int)(inner.y + inner.height) - 1 - bottom;
}

int main(void)
{
    InitArtWorkingDirectory();
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(800, 450, "GUI test: centered text");
    SetTargetFPS(60);

    gui_state           = GUI_MakeStateDefault((Vector2){ 800, 450 });
    GUI_Setup gui_setup = GUI_LoadSetupDefault();
    gui_temp            = GUI_MakeTempDefault();
    GUI_SetContext(&gui_state, &gui_setup, &gui_temp);
    TEST_IN.mouse       = (Vector2){ 790, 440 };    // Away from the controls

    float scales[]      = { 1.0f, 2.0f };
    for (int s = 0; s < 2; s++) {
        gui_state.scale = scales[s];
        for (int f = 0; f < EGUI_Font_Count; f++) {
            EGUI_Font font  = (EGUI_Font)f;
            float border    = SnapFloat(GUI_GetFontSetup(font)->border * gui_state.scale);
            float strip_h   = GUI_TabStripHeight(font);
            button_shape    = (Rectangle){ 20, 20, 300, SnapFloat(30 * gui_state.scale) };
            strip_shape     = (Rectangle){ 20, 200, 600, strip_h };
            const char *at  = TextFormat("font %d, scale %.0f", f, scales[s]);
            TEST_Expect(TextFormat("%s: the strip is a line control", at), strip_h == GUI_LineControlHeight(font));

            gui_state.scale = scales[s];
            Image image     = Frame(font);
            int above, below;
            // Button: inside its border
            Rectangle inner = { button_shape.x + border, button_shape.y + border, button_shape.width - border * 2, button_shape.height - border * 2 };
            InkGaps(image, inner, inner.x + border, 30, &above, &below);
            TEST_Expect(TextFormat("%s: button text centered (%d above, %d below)", at, above, below), above >= 0 && abs(above - below) <= 1);
            // Active tab: under its top border, down to the strip's bottom border
            inner = (Rectangle){ strip_shape.x + border, strip_shape.y + border, 30, strip_h - border * 2 };
            InkGaps(image, inner, inner.x + border, 20, &above, &below);
            TEST_Expect(TextFormat("%s: tab text centered (%d above, %d below)", at, above, below), above >= 0 && abs(above - below) <= 1);
            UnloadImage(image);
        }
    }

    GUI_UnloadSetup(&gui_setup);
    GUI_UnloadState(&gui_state);
    CloseWindow();
    return TEST_FAILURES == 0 ? 0 : 1;
}
