// An input with GUI_Opt.highlight draws its text span by span in the colors
// the highlighter gives. With a pixel font (Unifont, the editor's), spans of
// one character in the text color draw the same pixels as the text drawn
// whole: each span lands where the whole line draws it, on every line. A
// highlighter that colors the digits draws them in its color. (A smooth font
// such as ShareTech can land a span 1 px off: task 20-C.)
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
static Rectangle    shape   = { 100, 100, 400, 120 };
static char         text[]  = "Window 42 WiWm\nsecond line: 7";

// Every character on its own span, in the text color
static int HighlightNothing(const char *s, int at, Color *color)
{
    (void)s; (void)at; (void)color;
    return 1;
}

// The digits in red
static int HighlightDigits(const char *s, int at, Color *color)
{
    int n = 0;
    while (s[at + n] >= '0' && s[at + n] <= '9') n++;
    if (n > 0) *color = RED;
    return n > 0 ? n : 1;
}

// The input drawn with `highlight` (NULL: one color), as an image
static Image DrawInput(GUI_Highlight highlight, EGUI_Font font)
{
    for (int frame = 0; frame < 2; frame++) {
        BeginTextureMode(gui_state.buffer);
        ClearBackground(BLANK);
        GUI_BeginDraw(EGUI_Cursor_Default);
        GUI_ResetStyleDefaults();
            GUI_Box box         = GUI_MakeBox(shape);
            box.opt.font        = font;
            box.opt.highlight   = highlight;
            GUI_Input(box, text, text, sizeof(text), EGUI_Input_Multi);
        GUI_EndDraw();
        EndTextureMode();
        BeginDrawing();
            ClearBackground(BLACK);
        EndDrawing();
        TEST_EndFrame();
    }
    return LoadImageFromTexture(gui_state.buffer.texture);
}

static bool SamePixels(Image a, Image b)
{
    for (int y = (int)shape.y; y < (int)(shape.y + shape.height); y++)
        for (int x = (int)shape.x; x < (int)(shape.x + shape.width); x++) {
            Color ca = GetImageColor(a, x, a.height - 1 - y), cb = GetImageColor(b, x, b.height - 1 - y);   // Render textures are upside down
            if (ca.r != cb.r || ca.g != cb.g || ca.b != cb.b || ca.a != cb.a) return false;
        }
    return true;
}

static bool HasRed(Image image)
{
    for (int y = (int)shape.y; y < (int)(shape.y + shape.height); y++)
        for (int x = (int)shape.x; x < (int)(shape.x + shape.width); x++) {
            Color c = GetImageColor(image, x, image.height - 1 - y);
            if (c.r > 200 && c.g < 60 && c.b < 60) return true;
        }
    return false;
}

int main(void)
{
    InitArtWorkingDirectory();
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(800, 450, "GUI test: input syntax highlighting");
    SetTargetFPS(60);

    gui_state   = GUI_MakeStateDefault((Vector2){ 800, 450 });
    gui_setup   = GUI_LoadSetupDefault();
    gui_temp    = GUI_MakeTempDefault();
    GUI_SetContext(&gui_state, &gui_setup, &gui_temp);

    Image plain     = DrawInput(NULL, EGUI_Font_Default);
    Image spans     = DrawInput(HighlightNothing, EGUI_Font_Default);
    TEST_Expect("one-character spans draw as the whole text", SamePixels(plain, spans));
    TEST_Expect("the plain text has no red", !HasRed(plain));
    UnloadImage(plain);
    UnloadImage(spans);
    Image digits = DrawInput(HighlightDigits, EGUI_Font_Default);
    TEST_Expect("the highlighter's color is drawn", HasRed(digits));
    UnloadImage(digits);
    TEST_ExpectString("the text is not changed", text, "Window 42 WiWm\nsecond line: 7");

    GUI_UnloadSetup(&gui_setup);
    GUI_UnloadState(&gui_state);
    CloseWindow();
    return TEST_FAILURES == 0 ? 0 : 1;
}
