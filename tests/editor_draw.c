// GUI_Editor draws its text line by line, span by span, in the colors of its
// language. With a pixel font (Unifont, the editor's), the spans land where
// the whole line draws each character: highlighted C covers the same pixels
// as the same text in one color, on every line. An editor of plain text
// (EGUI_Lang_Text) draws as a multiline input. (A smooth font such as
// ShareTech can land a span 1 px off: task 20-C.)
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
static Rectangle    shape   = { 100, 100, 600, 120 };
static char         text[]  = "int main(void) { return 42; }\n// second line: \"WiWm\"\nx = MAX(a, b) * 2;";

// The control drawn with `lang` (-1: GUI_Input), as an image
static Image Draw(int lang)
{
    for (int frame = 0; frame < 2; frame++) {
        BeginTextureMode(gui_state.buffer);
        ClearBackground(BLANK);
        GUI_BeginDraw(EGUI_Cursor_Default);
        GUI_ResetStyleDefaults();
            GUI_Box box     = GUI_MakeBox(shape);
            box.opt.font    = EGUI_Font_Default;
            box.opt.colors  = EGUI_ThemeColor_KairosEditor;
            if (lang < 0)   GUI_Input(box, text, text, sizeof(text), EGUI_Input_Multi);
            else            GUI_Editor(box, text, text, sizeof(text), EGUI_Input_Multi, (EGUI_Lang)lang);
        GUI_EndDraw();
        EndTextureMode();
        BeginDrawing();
            ClearBackground(BLACK);
        EndDrawing();
        TEST_EndFrame();
    }
    return LoadImageFromTexture(gui_state.buffer.texture);
}

static Color Pixel(Image image, int x, int y)
{
    return GetImageColor(image, x, image.height - 1 - y);   // Render textures are upside down
}

static bool SameColor(Color a, Color b)
{
    return a.r == b.r && a.g == b.g && a.b == b.b && a.a == b.a;
}

// Whether `a` and `b` draw the same pixels; with `shape_only`, whether they
// draw text on the same pixels, in any color (the background is `bg`)
static bool SamePixels(Image a, Image b, bool shape_only)
{
    Color bg = Pixel(a, (int)shape.x + 4, (int)(shape.y + shape.height) - 4);
    for (int y = (int)shape.y; y < (int)(shape.y + shape.height); y++)
        for (int x = (int)shape.x; x < (int)(shape.x + shape.width); x++) {
            Color ca = Pixel(a, x, y), cb = Pixel(b, x, y);
            bool same = shape_only ? SameColor(ca, bg) == SameColor(cb, bg) : SameColor(ca, cb);
            if (!same) return false;
        }
    return true;
}

static bool Has(Image image, Color color)
{
    for (int y = (int)shape.y; y < (int)(shape.y + shape.height); y++)
        for (int x = (int)shape.x; x < (int)(shape.x + shape.width); x++)
            if (SameColor(Pixel(image, x, y), color)) return true;
    return false;
}

int main(void)
{
    InitArtWorkingDirectory();
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(800, 450, "GUI test: editor drawing");
    SetTargetFPS(60);

    gui_state   = GUI_MakeStateDefault((Vector2){ 800, 450 });
    gui_setup   = GUI_LoadSetupDefault();
    gui_temp    = GUI_MakeTempDefault();
    GUI_SetContext(&gui_state, &gui_setup, &gui_temp);

    Color tint  = GUI_GetThemeColors(EGUI_ThemeColor_KairosEditor).tx_color_0;
    Image input = Draw(-1);
    Image plain = Draw(EGUI_Lang_Text);
    Image code  = Draw(EGUI_Lang_C);
    TEST_Expect("plain text draws as the input", SamePixels(input, plain, false));
    TEST_Expect("the input is in one color", !Has(input, GUI_SyntaxColor(EGUI_Syntax_Keyword, tint)));
    TEST_Expect("C spans land where the whole text draws", SamePixels(plain, code, true));
    TEST_Expect("C keywords are drawn in their color", Has(code, GUI_SyntaxColor(EGUI_Syntax_Keyword, tint)));
    TEST_Expect("C comments are drawn in their color", Has(code, GUI_SyntaxColor(EGUI_Syntax_Comment, tint)));
    TEST_Expect("C numbers are drawn in their color", Has(code, GUI_SyntaxColor(EGUI_Syntax_Number, tint)));
    UnloadImage(input);
    UnloadImage(plain);
    UnloadImage(code);
    TEST_ExpectString("the text is not changed", text,
        "int main(void) { return 42; }\n// second line: \"WiWm\"\nx = MAX(a, b) * 2;");

    GUI_UnloadSetup(&gui_setup);
    GUI_UnloadState(&gui_state);
    CloseWindow();
    return TEST_FAILURES == 0 ? 0 : 1;
}
