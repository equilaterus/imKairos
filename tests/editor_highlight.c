// GUI_Editor of C carries the state from line to line (GUI_HighlightLine): a
// /* */ comment of several lines is green on every line, and the code after
// it is not; a "/*" inside a string or a line comment does not open a comment.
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
static Rectangle    shape   = { 20, 20, 760, 300 };
static char         text[]  =
    "/* first line\n"           // 0
    "   second line\n"          // 1
    "   last line */\n"         // 2
    "int x;\n"                  // 3
    "char *s = \"/*\";\n"       // 4
    "// not /* a block\n"       // 5
    "int y;\n";                 // 6

static Image Draw(void)
{
    for (int frame = 0; frame < 2; frame++) {
        BeginTextureMode(gui_state.buffer);
        ClearBackground(BLANK);
        GUI_BeginDraw(EGUI_Cursor_Default);
        GUI_ResetStyleDefaults();
            GUI_Box box         = GUI_MakeBox(shape);
            box.opt.font        = EGUI_Font_Default;
            box.opt.colors      = EGUI_ThemeColor_KairosEditor;
            GUI_Editor(box, text, text, sizeof(text), EGUI_Input_Multi, EGUI_Lang_C);
        GUI_EndDraw();
        EndTextureMode();
        BeginDrawing();
            ClearBackground(BLACK);
        EndDrawing();
        TEST_EndFrame();
    }
    return LoadImageFromTexture(gui_state.buffer.texture);
}

// Whether line `line` of the input has a pixel of `color`
static bool LineHas(Image image, int line, Color color)
{
    // The middle half of the line, where the text is drawn (GUI_DrawInput)
    GUI_FontSetup *setup = GUI_GetFontSetup(EGUI_Font_Default);
    float line_h    = GUI_InputCaretY("\n", 1, EGUI_Font_Default);
    float top       = shape.y + (setup->border + setup->delta.y) * gui_state.scale + line * line_h;
    for (int y = (int)(top + line_h / 4); y < (int)(top + line_h * 3 / 4); y++)
        for (int x = (int)shape.x; x < (int)(shape.x + shape.width); x++) {
            Color c = GetImageColor(image, x, image.height - 1 - y);    // Render textures are upside down
            if (c.r == color.r && c.g == color.g && c.b == color.b) return true;
        }
    return false;
}

int main(void)
{
    InitArtWorkingDirectory();
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(800, 450, "GUI test: C highlighting of block comments");
    SetTargetFPS(60);

    gui_state   = GUI_MakeStateDefault((Vector2){ 800, 450 });
    gui_setup   = GUI_LoadSetupDefault();
    gui_temp    = GUI_MakeTempDefault();
    GUI_SetContext(&gui_state, &gui_setup, &gui_temp);

    Color tint          = GUI_GetThemeColors(EGUI_ThemeColor_KairosEditor).tx_color_0;
    Color comment       = GUI_SyntaxColor(EGUI_Syntax_Comment, tint);
    Color keyword       = GUI_SyntaxColor(EGUI_Syntax_Keyword, tint);
    Image image         = Draw();
    TEST_Expect("comment: first line green", LineHas(image, 0, comment));
    TEST_Expect("comment: second line green", LineHas(image, 1, comment));
    TEST_Expect("comment: last line green", LineHas(image, 2, comment));
    TEST_Expect("after the comment: a keyword, not a comment",
        LineHas(image, 3, keyword) && !LineHas(image, 3, comment));
    TEST_Expect("\"/*\" in a string opens nothing", !LineHas(image, 4, comment));
    TEST_Expect("line comment green", LineHas(image, 5, comment));
    TEST_Expect("\"/*\" in a line comment opens nothing",
        LineHas(image, 6, keyword) && !LineHas(image, 6, comment));
    UnloadImage(image);

    GUI_UnloadSetup(&gui_setup);
    GUI_UnloadState(&gui_state);
    CloseWindow();
    return TEST_FAILURES == 0 ? 0 : 1;
}
