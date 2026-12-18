// Bounded text mutations (task 014): insert, erase and replace keep the NUL
// and the buffer capacity, and never cut a multibyte codepoint. The second
// half drives GUI_Input, whose typing, Backspace, Delete and minus sign go
// through the same helpers.
#define IMPLEMENT_ALL
#include "gui.h"
#include "tests/input.h"

// "a" (1 byte), "ñ" (2), "€" (3), "😀" (4)
#define N_TILDE "\xC3\xB1"
#define EURO    "\xE2\x82\xAC"
#define EMOJI   "\xF0\x9F\x98\x80"

static void ExpectInt(const char *name, int actual, int expected)
{
    char label[128];
    snprintf(label, sizeof(label), "%s: %d (expected %d)", name, actual, expected);
    TEST_Expect(label, actual == expected);
}

static void TestHelpers(void)
{
    char buf[8];
    int  at;

    // Start and end
    strcpy(buf, "bc");
    at = GUI_TextInsert(buf, sizeof(buf), 0, "a", 1);
    TEST_ExpectString("insert at start", buf, "abc");
    ExpectInt("insert at start returns", at, 1);
    at = GUI_TextInsert(buf, sizeof(buf), 3, "d", 1);
    TEST_ExpectString("insert at end", buf, "abcd");
    ExpectInt("insert at end returns", at, 4);
    at = GUI_TextErase(buf, sizeof(buf), 0, 1);
    TEST_ExpectString("erase at start", buf, "bcd");
    ExpectInt("erase at start returns", at, 0);
    at = GUI_TextErase(buf, sizeof(buf), 2, 3);
    TEST_ExpectString("erase at end", buf, "bc");
    ExpectInt("erase at end returns", at, 2);
    at = GUI_TextReplace(buf, sizeof(buf), 0, 2, "xyz", 3);
    TEST_ExpectString("replace all", buf, "xyz");
    ExpectInt("replace all returns", at, 3);

    // Full capacity: 7 bytes of text + NUL
    strcpy(buf, "abcdefg");
    at = GUI_TextInsert(buf, sizeof(buf), 3, "X", 1);
    TEST_ExpectString("insert into full buffer", buf, "abcdefg");
    ExpectInt("insert into full buffer returns", at, 3);
    at = GUI_TextReplace(buf, sizeof(buf), 1, 2, "XYZ", 3);
    TEST_ExpectString("replace cuts what does not fit", buf, "aXcdefg");
    ExpectInt("replace cut returns", at, 2);
    strcpy(buf, "abcde");
    at = GUI_TextInsert(buf, sizeof(buf), 5, "xyz", 3);
    TEST_ExpectString("insert fills to capacity", buf, "abcdexy");
    ExpectInt("buffer keeps its NUL", buf[7], '\0');

    // Multibyte: a cut never splits a codepoint
    strcpy(buf, "abcde");
    at = GUI_TextInsert(buf, sizeof(buf), 5, EURO, 3);
    TEST_ExpectString("3-byte codepoint that does not fit is dropped", buf, "abcde");
    ExpectInt("dropped insert returns", at, 5);
    at = GUI_TextInsert(buf, sizeof(buf), 5, N_TILDE EURO, 5);
    TEST_ExpectString("2-byte fits, 3-byte is dropped", buf, "abcde" N_TILDE);
    ExpectInt("partial insert returns", at, 7);

    // Multibyte: ranges inside a codepoint widen to the whole codepoint
    strcpy(buf, "a" EMOJI "b");
    at = GUI_TextErase(buf, sizeof(buf), 2, 3);
    TEST_ExpectString("erase inside 4-byte", buf, "ab");
    ExpectInt("erase inside 4-byte returns", at, 1);
    strcpy(buf, "a" N_TILDE "b");
    at = GUI_TextInsert(buf, sizeof(buf), 2, "X", 1);
    TEST_ExpectString("insert inside 2-byte goes before it", buf, "aX" N_TILDE "b");
    ExpectInt("insert inside 2-byte returns", at, 2);
    strcpy(buf, N_TILDE EURO);
    at = GUI_TextReplace(buf, sizeof(buf), 1, 2, "z", 1);
    TEST_ExpectString("replace inside 2-byte", buf, "z" EURO);
    at = GUI_TextReplace(buf, sizeof(buf), 0, 3, "", 0);
    TEST_ExpectString("erase across codepoints", buf, "");
    ExpectInt("erase across codepoints returns", at, 0);
}

// > GUI
static char         text_utf8[16]   = "a" N_TILDE "b";
static char         text_del[16]    = N_TILDE "b";
static char         text_full[4]    = "abc";
static char         text_int[4]     = "12";
static Rectangle    shape_utf8      = {  40,  40, 200, 30 };
static Rectangle    shape_del       = {  40,  90, 200, 30 };
static Rectangle    shape_full      = {  40, 140, 200, 30 };
static Rectangle    shape_int       = {  40, 190, 200, 30 };

static void Frame(GUI_State *gui_state)
{
    BeginTextureMode(gui_state->buffer);
    ClearBackground(BLACK);
    GUI_BeginDraw(EGUI_Cursor_Default);
        GUI_Input(GUI_MakeBox(shape_utf8), text_utf8, text_utf8, sizeof(text_utf8), EGUI_Input_Text);
        GUI_Input(GUI_MakeBox(shape_del),  text_del,  text_del,  sizeof(text_del),  EGUI_Input_Text);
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

static void TestInput(void)
{
    GUI_State gui_state = GUI_MakeStateDefault((Vector2){ 800, 450 });
    GUI_Setup gui_setup = GUI_LoadSetupDefault();
    GUI_Temp  gui_temp  = GUI_MakeTempDefault();
    GUI_SetContext(&gui_state, &gui_setup, &gui_temp);

    // Backspace removes whole codepoints
    TEST_Click(RightEnd(shape_utf8));   Frame(&gui_state);
    TEST_Key(KEY_BACKSPACE);            Frame(&gui_state);
    TEST_ExpectString("backspace ASCII", text_utf8, "a" N_TILDE);
    TEST_Key(KEY_BACKSPACE);            Frame(&gui_state);
    TEST_ExpectString("backspace 2-byte", text_utf8, "a");
    TEST_Type("z");                     Frame(&gui_state);
    TEST_ExpectString("type after backspace", text_utf8, "az");

    // Delete removes whole codepoints
    TEST_Click(RightEnd(shape_del));    Frame(&gui_state);
    TEST_Key(KEY_HOME);                 Frame(&gui_state);
    TEST_Key(KEY_DELETE);               Frame(&gui_state);
    TEST_ExpectString("delete 2-byte", text_del, "b");

    // Typing into a full buffer keeps it bounded
    TEST_Click(RightEnd(shape_full));   Frame(&gui_state);
    TEST_Type("d");                     Frame(&gui_state);
    TEST_ExpectString("type into full buffer", text_full, "abc");
    TEST_Key(KEY_BACKSPACE);            Frame(&gui_state);
    TEST_Type("de");                    Frame(&gui_state);
    TEST_ExpectString("type until full", text_full, "abd");

    // Minus sign toggles at the start, only when it fits
    TEST_Click(RightEnd(shape_int));    Frame(&gui_state);
    TEST_Type("3");                     Frame(&gui_state);
    TEST_Type("-");                     Frame(&gui_state);
    TEST_ExpectString("minus into full int", text_int, "123");
    TEST_Key(KEY_BACKSPACE);            Frame(&gui_state);
    TEST_Type("-");                     Frame(&gui_state);
    TEST_ExpectString("add minus", text_int, "-12");
    TEST_Type("-");                     Frame(&gui_state);
    TEST_ExpectString("remove minus", text_int, "12");
    TEST_Type("4");                     Frame(&gui_state);
    TEST_ExpectString("caret follows minus", text_int, "124");

    GUI_UnloadSetup(&gui_setup);
    GUI_UnloadState(&gui_state);
}

int main(void)
{
    TestHelpers();

    InitArtWorkingDirectory();
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(800, 450, "GUI test: text mutations");
    SetTargetFPS(60);
    TestInput();
    CloseWindow();

    return TEST_FAILURES == 0 ? 0 : 1;
}
