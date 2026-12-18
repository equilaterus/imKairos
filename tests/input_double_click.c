// Double-clicking a focused input selects the word under the mouse: letters
// and digits (ASCII or Latin-1) up to a space or a sign. On a space or a sign
// it selects that run of spaces or signs; between a word and something else,
// the word wins. Slow clicks, clicks far apart and a third click only place
// the caret.
#define IMPLEMENT_ALL
#include "gui.h"
#include "tests/input.h"

// h0 o1 l2 a3 ,4 _5 m6 u7 n8 d9 o10 .11 _12 ¿13 q15 u16 é17 ?19; 20 bytes
#define TEXT "hola, mundo. \xC2\xBFqu\xC3\xA9?"
static char         text[32]    = TEXT;
static Rectangle    shape       = { 40, 40, 400, 30 };
static GUI_State    gui_state;
static GUI_Temp     gui_temp;

static void Frame(void)
{
    BeginTextureMode(gui_state.buffer);
    ClearBackground(BLACK);
    GUI_BeginDraw(EGUI_Cursor_Default);
        GUI_Input(GUI_MakeBox(shape), text, text, sizeof(text), EGUI_Input_Text);
    GUI_EndDraw();
    EndTextureMode();

    BeginDrawing();
        ClearBackground(BLACK);
        DrawTextureRec(gui_state.buffer.texture,
            FlipYRec(GetSourceRec(gui_state.buffer.texture)),
            (Vector2){ 0, 0 }, WHITE);
    EndDrawing();
    TEST_EndFrame();
}

// Screen point just right of the caret at byte `offset` (text is not scrolled).
static Vector2 At(int offset)
{
    float border = GUI_GetFontSetup(EGUI_Font_Default)->border;
    return (Vector2){ shape.x + border + GUI_InputCaretX(text, offset, EGUI_Font_Default) + 1, shape.y + 15 };
}

static void Click(Vector2 position)         { TEST_Click(position); Frame(); }
static void DoubleClick(Vector2 position)   { Click(position); Click(position); }

// Lets the double-click time pass.
static void Wait(void)
{
    for (int i = 0; i < 40; i++) Frame();
}

static void ExpectRange(const char *name, int anchor, int caret)
{
    GUI_FocusStatus *status = &gui_temp.focus_status;
    char what[128];
    snprintf(what, sizeof(what), "%s: anchor %d caret %d (expected %d %d)",
        name, status->select_anchor, status->blink_cursor, anchor, caret);
    TEST_Expect(what, status->select_anchor == anchor && status->blink_cursor == caret);
}

int main(void)
{
    InitArtWorkingDirectory();
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(800, 450, "GUI test: input double click");
    SetTargetFPS(60);

    gui_state           = GUI_MakeStateDefault((Vector2){ 800, 450 });
    GUI_Setup gui_setup = GUI_LoadSetupDefault();
    gui_temp            = GUI_MakeTempDefault();
    GUI_SetContext(&gui_state, &gui_setup, &gui_temp);

    // The first click also focuses the input
    DoubleClick(At(7));     ExpectRange("word, from unfocused",     6, 11);
    Wait();
    DoubleClick(At(2));     ExpectRange("first word",               0, 4);
    Wait();
    DoubleClick(At(17));    ExpectRange("word with é",              15, 19);
    Wait();
    DoubleClick(At(13));    ExpectRange("sign ¿ next to a space",   13, 15);
    Wait();
    DoubleClick(At(12));    ExpectRange("dot next to a space",      11, 12);
    Wait();
    DoubleClick(At(4));     ExpectRange("word wins over a comma",   0, 4);
    Wait();
    DoubleClick(At(20));    ExpectRange("end of the text",          19, 20);
    Wait();

    // The selection stays while the button is held
    Click(At(7));
    TEST_Click(At(7));      TEST_Drag(At(7));   Frame();
    Frame();                ExpectRange("held after double click",  6, 11);
    TEST_Release();         Frame();
    Wait();

    // Not a double click
    Click(At(7)); Wait();
    Click(At(7));           ExpectRange("slow clicks",              7, 7);
    Wait();
    Click(At(2));
    Click(At(7));           ExpectRange("clicks far apart",         7, 7);
    Wait();
    DoubleClick(At(7));
    Click(At(7));           ExpectRange("third click",              7, 7);
    Wait();

    // GUI_IsDoubleClick() reports it anywhere, for one frame
    Vector2 outside = { 600, 300 };
    Click(outside);         TEST_Expect("first click is single", !GUI_IsDoubleClick());
    Click(outside);         TEST_Expect("double click outside controls", GUI_IsDoubleClick());
    Frame();                TEST_Expect("only for one frame", !GUI_IsDoubleClick());
    Wait();

    // Nothing to select in an empty input
    text[0] = '\0';
    DoubleClick(At(0));     ExpectRange("empty text",               0, 0);

    GUI_UnloadSetup(&gui_setup);
    GUI_UnloadState(&gui_state);
    CloseWindow();
    return TEST_FAILURES == 0 ? 0 : 1;
}
