// The GUI draws into a transparent buffer (cleared BLANK) that the app then
// draws over the screen. Soft text edges (ShareTech, a smooth font) drawn
// over an opaque panel must leave the buffer opaque: if their blending lowers
// its alpha, the screen under the buffer shows through the edges and the text
// looks thin and dirty.
#define IDE_SYNTAX_HL 0
#define IMPLEMENT_ALL 1
#define STB_TRUETYPE_IMPLEMENTATION
#include "3rd/stb_truetype.h"
#include "global.h"
#include "gui.h"
#include "tests/input.h"

static GUI_State    gui_state;
static GUI_Temp     gui_temp;
static GUI_Setup    gui_setup;
static Rectangle    panel   = { 100, 100, 300, 60 };

static void Frame(void)
{
    BeginTextureMode(gui_state.buffer);
    ClearBackground(BLANK);
    GUI_BeginDraw(EGUI_Cursor_Default);
    GUI_ResetStyleDefaults();
        DrawRectangleRec(panel, (Color){ 120, 150, 150, 255 });
        GUI_Box box     = GUI_MakeBox(panel);
        box.opt.font    = EGUI_Font_ShareTech;
        GUI_Text(box, "Window content WiWm");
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
    InitWindow(800, 450, "GUI test: text keeps the buffer opaque");
    SetTargetFPS(60);

    gui_state   = GUI_MakeStateDefault((Vector2){ 800, 450 });
    gui_setup   = GUI_LoadSetupDefault();
    gui_temp    = GUI_MakeTempDefault();
    GUI_SetContext(&gui_state, &gui_setup, &gui_temp);

    Frame();
    Frame();

    // The lowest alpha of the buffer over the panel, and whether text was drawn
    // (some pixel differs from the panel's color)
    Image image     = LoadImageFromTexture(gui_state.buffer.texture);
    int lowest      = 255;
    bool text_drawn = false;
    for (int y = (int)panel.y; y < (int)(panel.y + panel.height); y++) {
        for (int x = (int)panel.x; x < (int)(panel.x + panel.width); x++) {
            Color c = GetImageColor(image, x, image.height - 1 - y);    // Render textures are upside down
            if (c.a < lowest) lowest = c.a;
            if (c.r != 120 || c.g != 150 || c.b != 150) text_drawn = true;
        }
    }
    UnloadImage(image);
    TEST_Expect("the text is drawn", text_drawn);
    TEST_Expect("soft text edges keep the buffer opaque", lowest == 255);

    GUI_UnloadSetup(&gui_setup);
    GUI_UnloadState(&gui_state);
    CloseWindow();
    return TEST_FAILURES == 0 ? 0 : 1;
}
