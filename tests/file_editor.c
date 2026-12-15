// GUI_FileEditor (_file_editor.h): a click places the caret on the cell
// under it and typing goes there; the gutter shows line numbers (the
// caret's brighter) and a click there selects the line; keys move and
// repeat while held; Ctrl+End scrolls to the caret; the wheel scrolls;
// GUI_SetFocus gives it the keyboard; a change on disk reloads the shown
// document within a second; doc.zoom sizes the text alone.
#define IDE_SYNTAX_HL 0
#define IMPLEMENT_ALL 1
#define STB_TRUETYPE_IMPLEMENTATION
#include "3rd/stb_truetype.h"
#include "global.h"
#include "gui.h"
#include "tests/input.h"

#define DIR "bin/tests-linux/files"

static GUI_State    gui_state;
static GUI_Temp     gui_temp;
static GUI_Setup    gui_setup;
static GUI_Document doc;
static Rectangle    shape   = { 20, 20, 600, 300 };
static EGUI_DocDisk disk;

static void Frame(void)
{
    BeginTextureMode(gui_state.buffer);
    ClearBackground(BLANK);
    GUI_BeginDraw(EGUI_Cursor_Default);
    GUI_ResetStyleDefaults();
        GUI_Box box     = GUI_MakeBox(shape);
        box.opt.font    = EGUI_Font_Default;
        box.opt.colors  = EGUI_ThemeColor_KairosEditor;
        EGUI_DocDisk found = GUI_FileEditor(box, &doc);
        if (found != EGUI_DocDisk_Same) disk = found;
    GUI_EndDraw();
    EndTextureMode();
    BeginDrawing();
        ClearBackground(BLACK);
    EndDrawing();
    TEST_EndFrame();
}

// Just right of the caret's place before `column` on `line`, as
// GUI_FileEditor lays them out (a click goes to the nearest place)
static Vector2 cell;
static Rectangle text_area;
static Vector2 At(int column, int line)
{
    return (Vector2){ text_area.x + column * cell.x + 2, text_area.y + (line + 0.5f) * cell.y };
}

// Whether the rectangle has a pixel of `color` (render textures are upside down)
static bool Has(Image image, Rectangle area, Color color)
{
    for (int y = (int)area.y; y < (int)(area.y + area.height); y++)
        for (int x = (int)area.x; x < (int)(area.x + area.width); x++) {
            Color c = GetImageColor(image, x, image.height - 1 - y);
            if (c.r == color.r && c.g == color.g && c.b == color.b) return true;
        }
    return false;
}

int main(void)
{
    InitArtWorkingDirectory();
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(800, 450, "GUI test: GUI_FileEditor");
    SetTargetFPS(60);
    gui_state   = GUI_MakeStateDefault((Vector2){ 800, 450 });
    gui_setup   = GUI_LoadSetupDefault();
    gui_temp    = GUI_MakeTempDefault();
    GUI_SetContext(&gui_state, &gui_setup, &gui_temp);

    // 40 lines of C
    char content[2048] = "";
    for (int i = 0; i < 40; i++) strcat(content, TextFormat("int line_%02d = %d;\n", i, i));
    const char *path = DIR "/editor.c";
    char error[128];
    MakeDirectory(DIR);
    SaveFileText(path, content);
    TEST_Expect("open", GUI_DocOpen(&doc, path, error, sizeof(error)));

    float scale     = gui_state.scale;
    float border    = SnapFloat(GUI_GetFontSetup(EGUI_Font_Default)->border * scale);
    cell            = (Vector2){
        GUI_MeasureText("00", EGUI_Font_Default, scale).x - GUI_MeasureText("0", EGUI_Font_Default, scale).x,
        GUI_InputCaretY("\n", 1, EGUI_Font_Default)
    };
    float gutter    = SnapFloat(5 * cell.x);
    text_area       = (Rectangle){ shape.x + border + gutter, shape.y + border, 0, 0 };
    Frame();

    // Click and type
    TEST_Click(At(4, 2));                       Frame();
    TEST_Expect("the click puts the caret at line 2, column 4",
        GUI_DocLineOf(&doc, doc.cursor) == 2 && GUI_DocColumnOf(&doc, doc.cursor) == 4);
    TEST_Type("X");                             Frame();
    TEST_Expect("typed at the caret", strncmp(doc.text + GUI_DocLineStart(&doc, 2), "int Xline_02", 12) == 0);
    TEST_Expect("dirty", doc.dirty);

    // Line numbers: the caret's line in the text color, the others dimmed
    Image image = LoadImageFromTexture(gui_state.buffer.texture);
    GUI_ThemeColors colors = GUI_GetThemeColors(EGUI_ThemeColor_KairosEditor);
    Rectangle number_1 = { shape.x + border, text_area.y + 1 * cell.y, gutter, cell.y };
    Rectangle number_2 = { shape.x + border, text_area.y + 2 * cell.y, gutter, cell.y };
    TEST_Expect("a line number, dimmed", Has(image, number_1, colors.tx_color_1) && !Has(image, number_1, colors.tx_color_0));
    TEST_Expect("the caret's line number, bright", Has(image, number_2, colors.tx_color_0));
    UnloadImage(image);

    // The gutter selects a line
    TEST_Click((Vector2){ shape.x + border + cell.x, At(0, 5).y });    Frame();
    char *line = GUI_DocCopySelection(&doc);
    TEST_ExpectString("a click in the gutter selects the line", line, "int line_05 = 5;\n");
    free(line);
    // Seen: the cell of its new line (no glyph) well apart from the background
    Image selected  = LoadImageFromTexture(gui_state.buffer.texture);
    Vector2 nl      = At((int)strlen("int line_05 = 5;"), 5);
    Color   sel     = GetImageColor(selected, (int)(nl.x + cell.x / 2), selected.height - 1 - (int)nl.y);
    TEST_Expect("the selection stands out from the background",
        abs((int)sel.r - (int)colors.bg_color_1.r) >= 30 && abs((int)sel.g - (int)colors.bg_color_1.g) >= 30);
    UnloadImage(selected);

    // Keys, and keys held repeat
    TEST_Key(KEY_HOME);                         Frame();
    TEST_KeyRepeat(KEY_RIGHT);                  Frame();
    TEST_KeyRepeat(KEY_RIGHT);                  Frame();
    TEST_Expect("Right held repeats (from the next line: the selected line ends there)",
        doc.cursor == GUI_DocLineStart(&doc, 6) + 2);
    TEST_HoldKey(KEY_LEFT_SHIFT);
    TEST_Key(KEY_END);                          Frame();
    TEST_ReleaseKeys();
    line = GUI_DocCopySelection(&doc);
    TEST_ExpectString("Shift+End selects to the end of the line", line, "t line_06 = 6;");
    free(line);

    // Ctrl+End scrolls to the caret; the wheel scrolls back
    TEST_HoldKey(KEY_LEFT_CONTROL);
    TEST_Key(KEY_END);                          Frame();
    TEST_ReleaseKeys();
    TEST_Expect("Ctrl+End: the end of the text", doc.cursor == doc.length);
    TEST_Expect("scrolled down to it", doc.scroll_y > 0);
    float scrolled = doc.scroll_y;
    TEST_Wheel(At(2, 2), 1);                    Frame();
    TEST_Expect("the wheel scrolls up", doc.scroll_y < scrolled);

    // Undo the typing
    TEST_HoldKey(KEY_LEFT_CONTROL);
    TEST_Key(KEY_Z);                            Frame();
    TEST_ReleaseKeys();
    TEST_ExpectString("Ctrl+Z", doc.text, content);
    TEST_Expect("clean again", !doc.dirty);

    // The caller gives it the keyboard (GUI_SetFocus, GUI_IsFocused)
    TEST_Click((Vector2){ 700, 400 });          Frame();
    TEST_Expect("a click elsewhere takes the keyboard away", !GUI_IsFocused(&doc));
    GUI_SetFocus(&doc);
    TEST_Type("Z");                             Frame();
    TEST_Expect("GUI_SetFocus gives it back", GUI_IsFocused(&doc) && doc.text[doc.cursor - 1] == 'Z');
    TEST_HoldKey(KEY_LEFT_CONTROL);
    TEST_Key(KEY_Z);                            Frame();
    TEST_ReleaseKeys();

    // doc.zoom sizes the cells (and the gutter) as the font at twice the
    // scale, not the border
    doc.zoom        = 2;
    float zoomed_cell_y = GUI_MeasureText("a\na", EGUI_Font_Default, scale * 2).y - GUI_MeasureText("a", EGUI_Font_Default, scale * 2).y;
    TEST_Expect("zoom 2: the cells are larger", zoomed_cell_y > cell.y * 1.5f);
    cell            = (Vector2){
        GUI_MeasureText("00", EGUI_Font_Default, scale * 2).x - GUI_MeasureText("0", EGUI_Font_Default, scale * 2).x,
        zoomed_cell_y
    };
    text_area.x     = shape.x + border + SnapFloat(5 * cell.x);
    TEST_HoldKey(KEY_LEFT_CONTROL);
    TEST_Key(KEY_HOME);                         Frame();
    TEST_ReleaseKeys();
    TEST_Click(At(3, 1));                       Frame();
    TEST_Expect("zoom 2: the click lands on the larger cell, line 1, column 3",
        GUI_DocLineOf(&doc, doc.cursor) == 1 && GUI_DocColumnOf(&doc, doc.cursor) == 3);
    Image zoomed = LoadImageFromTexture(gui_state.buffer.texture);
    TEST_Expect("zoom 2: the caret's line number in the larger row",
        Has(zoomed, (Rectangle){ shape.x + border, text_area.y + cell.y, text_area.x - shape.x - border, cell.y }, colors.tx_color_0));
    UnloadImage(zoomed);
    doc.zoom        = 0;

    // A change on disk, reloaded within a second
    content[0] = 'I';
    SaveFileText(path, content);
    for (int i = 0; i < 61 && disk == EGUI_DocDisk_Same; i++) Frame();
    TEST_Expect("the editor reports the reload", disk == EGUI_DocDisk_Reloaded);
    TEST_Expect("and shows the disk's text", doc.text[0] == 'I');

    GUI_DocClose(&doc);
    remove(path);
    GUI_UnloadSetup(&gui_setup);
    GUI_UnloadState(&gui_state);
    CloseWindow();
    return TEST_FAILURES == 0 ? 0 : 1;
}
