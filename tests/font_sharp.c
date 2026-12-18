// Sharp text (task 11-D): the pixel fonts (Unifont and raylib's font) draw
// with the point filter at whole multiples of their size, so a GUI scale like
// 1.5 keeps their pixels square and solid. ShareTech (a vector font) keeps
// scaling its atlas until 11-B.
#define IMPLEMENT_ALL
#include "gui.h"
#include "tests/input.h"

static GUI_State    gui_state;
static GUI_Temp     gui_temp;
static GUI_Setup    gui_setup;

// Draws `text` in white on black and counts the pixels that are neither: the
// gray of a texture stretched by the bilinear filter
static int GrayPixels(EGUI_Font font, const char *text)
{
    BeginTextureMode(gui_state.buffer);
        ClearBackground(BLACK);
        GUI_DrawAdjustedTextEx(text, (Vector2){ 10, 10 }, WHITE, gui_state.scale, font);
    EndTextureMode();

    Image image     = LoadImageFromTexture(gui_state.buffer.texture);
    Color *pixels   = (Color *)image.data;
    int gray        = 0;
    for (int i = 0; i < image.width * image.height; i++) {
        if (pixels[i].r != 0 && pixels[i].r != 255) gray++;
    }
    UnloadImage(image);

    BeginDrawing();
        ClearBackground(BLACK);
    EndDrawing();
    return gray;
}

int main(void)
{
    InitArtWorkingDirectory();
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(800, 450, "GUI test: sharp text");
    SetTargetFPS(60);

    gui_state   = GUI_MakeStateDefault((Vector2){ 800, 450 });
    gui_setup   = GUI_LoadSetupDefault();
    gui_temp    = GUI_MakeTempDefault();
    GUI_SetContext(&gui_state, &gui_setup, &gui_temp);

    GUI_FontSetup *unifont  = GUI_GetFontSetup(EGUI_Font_Default);
    GUI_FontSetup *raylib   = GUI_GetFontSetup(EGUI_Font_GUI);
    TEST_Expect("Unifont is a pixel font with the point filter", unifont->pixel_font && unifont->texture_filter == TEXTURE_FILTER_POINT);
    TEST_Expect("raylib's font too", raylib->pixel_font && raylib->texture_filter == TEXTURE_FILTER_POINT);
    TEST_Expect("ShareTech is not", !GUI_GetFontSetup(EGUI_Font_ShareTech)->pixel_font);

    // Unifont is 16 px; raylib's font is 10 px drawn at 2x
    gui_state.scale = 1.5f;
    TEST_Expect("at scale 1.5 Unifont draws at 2x (32 px)", GUI_MeasureText("A", EGUI_Font_Default, gui_state.scale).y == 32.0f);
    TEST_Expect("and its pixels stay solid", GrayPixels(EGUI_Font_Default, "Sharp text Hg") == 0);
    gui_state.scale = 1.25f;
    TEST_Expect("at scale 1.25 Unifont draws at 1x (16 px)", GUI_MeasureText("A", EGUI_Font_Default, gui_state.scale).y == 16.0f);
    TEST_Expect("at scale 1.25 raylib's font draws at 3x (30 px)", GUI_MeasureText("A", EGUI_Font_GUI, gui_state.scale).y == 30.0f);
    TEST_Expect("and its pixels stay solid", GrayPixels(EGUI_Font_GUI, "Sharp text Hg") == 0);
    gui_state.scale = 1.0f;
    TEST_Expect("at scale 1 Unifont keeps 16 px", GUI_MeasureText("A", EGUI_Font_Default, gui_state.scale).y == 16.0f);

    GUI_UnloadSetup(&gui_setup);
    GUI_UnloadState(&gui_state);
    CloseWindow();
    return TEST_FAILURES == 0 ? 0 : 1;
}
