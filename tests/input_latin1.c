// Text inputs accept printable Latin-1 and € and store them as UTF-8
// (task 014b). A codepoint that does not fit is dropped whole; control
// characters and codepoints outside the set are ignored.
#define IMPLEMENT_ALL
#include "gui.h"
#include "tests/input.h"

#define N_TILDE "\xC3\xB1"
#define EURO    "\xE2\x82\xAC"

static char         text_free[16]   = "a";
static char         text_full[5]    = "abc";    // room for one more byte
static char         text_int[8]     = "1";
static Rectangle    shape_free      = { 40,  40, 200, 30 };
static Rectangle    shape_full      = { 40,  90, 200, 30 };
static Rectangle    shape_int       = { 40, 140, 200, 30 };

static void Frame(GUI_State *gui_state)
{
    BeginTextureMode(gui_state->buffer);
    ClearBackground(BLACK);
    GUI_BeginDraw(EGUI_Cursor_Default);
        GUI_Input(GUI_MakeBox(shape_free), text_free, text_free, sizeof(text_free), EGUI_Input_Text);
        GUI_Input(GUI_MakeBox(shape_full), text_full, text_full, sizeof(text_full), EGUI_Input_Text);
        GUI_Input(GUI_MakeBox(shape_int),  text_int,  text_int,  sizeof(text_int),  EGUI_Input_Int);
    GUI_EndDraw();
    EndTextureMode();

    BeginDrawing();
        ClearBackground(BLACK);
        DrawTextureRec(gui_state->buffer.texture,
            FlipYRec(GetSourceRec(gui_state->buffer.texture)),
            (Vector2){ 0, 0 }, WHITE);
    EndDrawing();
    TEST_EndFrame();
}

static Vector2 RightEnd(Rectangle shape)
{
    return (Vector2){ shape.x + shape.width - 4, shape.y + shape.height / 2 };
}

int main(void)
{
    InitArtWorkingDirectory();
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(800, 450, "GUI test: input Latin-1");
    SetTargetFPS(60);

    GUI_State gui_state = GUI_MakeStateDefault((Vector2){ 800, 450 });
    GUI_Setup gui_setup = GUI_LoadSetupDefault();
    GUI_Temp  gui_temp  = GUI_MakeTempDefault();
    GUI_SetContext(&gui_state, &gui_setup, &gui_temp);

    // With free space: 2- and 3-byte codepoints go in as UTF-8
    TEST_Click(RightEnd(shape_free));   Frame(&gui_state);
    TEST_TypeCodepoint(0xF1);           Frame(&gui_state);
    TEST_ExpectString("type n tilde", text_free, "a" N_TILDE);
    TEST_TypeCodepoint(0x20AC);         Frame(&gui_state);
    TEST_ExpectString("type euro", text_free, "a" N_TILDE EURO);
    TEST_TypeCodepoint(0xBF);
    TEST_TypeCodepoint('x');            Frame(&gui_state);
    TEST_ExpectString("type inverted question mark and ASCII", text_free, "a" N_TILDE EURO "\xC2\xBF" "x");
    TEST_Key(KEY_BACKSPACE);            Frame(&gui_state);
    TEST_Key(KEY_BACKSPACE);            Frame(&gui_state);
    TEST_ExpectString("backspace removes typed codepoint", text_free, "a" N_TILDE EURO);

    // Outside the set: ignored
    TEST_TypeCodepoint(0x100);
    TEST_TypeCodepoint(0x85);
    TEST_TypeCodepoint(0x7F);
    TEST_TypeCodepoint(0x1F600);        Frame(&gui_state);
    TEST_ExpectString("ignore codepoints outside the set", text_free, "a" N_TILDE EURO);

    // Full buffer: a codepoint that does not fit is dropped whole
    TEST_Click(RightEnd(shape_full));   Frame(&gui_state);
    TEST_TypeCodepoint(0xF1);           Frame(&gui_state);
    TEST_ExpectString("2-byte codepoint into 1 free byte", text_full, "abc");
    TEST_TypeCodepoint('d');            Frame(&gui_state);
    TEST_ExpectString("ASCII still fits", text_full, "abcd");
    TEST_Key(KEY_BACKSPACE);            Frame(&gui_state);
    TEST_Key(KEY_BACKSPACE);            Frame(&gui_state);
    TEST_TypeCodepoint(0x20AC);         Frame(&gui_state);
    TEST_ExpectString("3-byte codepoint into 2 free bytes", text_full, "ab");
    TEST_TypeCodepoint(0xF1);           Frame(&gui_state);
    TEST_ExpectString("2-byte codepoint into 2 free bytes", text_full, "ab" N_TILDE);

    // Numeric inputs keep accepting only their characters
    TEST_Click(RightEnd(shape_int));    Frame(&gui_state);
    TEST_TypeCodepoint(0xF1);
    TEST_TypeCodepoint('2');            Frame(&gui_state);
    TEST_ExpectString("int ignores Latin-1", text_int, "12");

    GUI_UnloadSetup(&gui_setup);
    GUI_UnloadState(&gui_state);
    CloseWindow();
    return TEST_FAILURES == 0 ? 0 : 1;
}
