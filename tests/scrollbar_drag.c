// One scrollbar for windows, multiline inputs and GUI_FileEditor (16-D): the
// same drawing (GUI_DrawScrollbar) and the same drag (GUI_ScrollbarDrag). A
// press on the track starts it; while held the thumb's middle follows the
// mouse, also outside the track; releasing ends it. Dragging a multiline
// input's scrollbar keeps its caret and selection; dragging a window's does
// not move the window. Under another window, a press does not start it.
#define IDE_SYNTAX_HL 0
#define IMPLEMENT_ALL 1
#define STB_TRUETYPE_IMPLEMENTATION
#include "3rd/stb_truetype.h"
#include "global.h"
#include "gui.h"
#include "tests/input.h"

#define WIN_TALL    1
#define WIN_INPUT   2
#define WIN_EDITOR  3
#define DOC_PATH    "bin/tests-linux/scrollbar_drag.txt"

static GUI_State    gui_state;
static GUI_Temp     gui_temp;
static GUI_Document doc;
static char         lines[512];
static Rectangle    lines_shape;

// Taller than the window, so it scrolls
static void TallContents(GUI_Window *window)
{
    (void)window;
    GUI_GridForY(1000);
    GUI_Text(GUI_MakeBox(GUI_GridNextY()), "Tall");
}

static void InputContents(GUI_Window *window)
{
    (void)window;
    GUI_GridForY(150);
    lines_shape = GUI_GridNextY();
    GUI_Input(GUI_MakeBox(lines_shape), lines, lines, sizeof(lines), EGUI_Input_Multi);
}

static void EditorContents(GUI_Window *window)
{
    (void)window;
    GUI_GridForY(150);
    GUI_FileEditor(GUI_MakeBox(GUI_GridNextY()), &doc);
}

static void Frame(void)
{
    BeginTextureMode(gui_state.buffer);
    ClearBackground(BLACK);
    GUI_BeginDraw(EGUI_Cursor_Default);
    GUI_ResetStyleDefaults();
        GUI_UpdateAndDrawWindows(GetScreenRect());
    GUI_EndDraw();
    EndTextureMode();
    BeginDrawing();
        ClearBackground(BLACK);
    EndDrawing();
    TEST_EndFrame();
}

// Press at `from`, drag to `to`, release
static void Drag(Vector2 from, Vector2 to)
{
    TEST_IN.mouse = from;   Frame();
    TEST_Click(from);       Frame();
    TEST_Drag(to);          Frame();
    TEST_Drag(to);          Frame();
    TEST_Release();         Frame();
}

int main(void)
{
    InitArtWorkingDirectory();
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(800, 450, "GUI test: scrollbar drag");
    SetTargetFPS(60);

    gui_state           = GUI_MakeStateDefault((Vector2){ 800, 450 });
    GUI_Setup gui_setup = GUI_LoadSetupDefault();
    gui_temp            = GUI_MakeTempDefault();
    GUI_SetContext(&gui_state, &gui_setup, &gui_temp);
    float border        = GUI_GetFontSetup(gui_setup.font)->border * gui_state.scale;

    // A window: its scrollbar, right of the workspace
    GUI_WindowOpt opt   = GUI_MakeWindowOpt(WIN_TALL, TallContents);
    opt.shape           = (Rectangle){ 20, 20, 300, 250 };
    GUI_Window *tall    = GUI_OpenWindowOpt(opt);
    Frame();
    Frame();
    Rectangle bar       = GUI_GetWindowScrollbar(tall->workspace, border);
    Rectangle shape     = tall->shape;
    Vector2 top         = { bar.x + bar.width / 2, bar.y + 5 };
    Drag(top, (Vector2){ top.x, bar.y + bar.height / 2 });
    float middle        = tall->scroll_offset;
    TEST_Expect("window: dragging the thumb scrolls", middle > 0);
    TEST_Expect("window: the window does not move", tall->shape.x == shape.x && tall->shape.y == shape.y);
    Drag(top, (Vector2){ top.x, bar.y + bar.height + 100 });
    TEST_Expect("window: past the track, the end", tall->scroll_offset == tall->content_height - tall->workspace.height);
    Drag((Vector2){ top.x, bar.y + bar.height / 2 }, (Vector2){ top.x, bar.y - 100 });
    TEST_Expect("window: past the top, the start", tall->scroll_offset == 0);
    TEST_IN.mouse = (Vector2){ top.x, bar.y + bar.height / 2 };
    Frame();
    TEST_Expect("window: released, the mouse moves freely", tall->scroll_offset == 0);

    // A multiline input: the caret and the selection stay
    for (int i = 0; i < 30; i++) strcat(lines, "line\n");
    opt                 = GUI_MakeWindowOpt(WIN_INPUT, InputContents);
    opt.shape           = (Rectangle){ 400, 20, 300, 250 };
    GUI_OpenWindowOpt(opt);
    Frame();
    TEST_Click((Vector2){ lines_shape.x + 20, lines_shape.y + 10 });  Frame();
    TEST_Release();                                                   Frame();
    gui_temp.focus_status.select_anchor = 0;
    gui_temp.focus_status.blink_cursor  = 7;
    Frame();
    Rectangle input_bar = { lines_shape.x + lines_shape.width - border * 4, lines_shape.y + border, border * 3, lines_shape.height - border * 2 };
    Vector2 input_top   = { input_bar.x + input_bar.width / 2, input_bar.y + 5 };
    Drag(input_top, (Vector2){ input_top.x, input_bar.y + input_bar.height / 2 });
    TEST_Expect("input: dragging the thumb scrolls", gui_temp.focus_status.scroll_y > 0);
    TEST_Expect("input: the caret and the selection stay",
        gui_temp.focus_status.select_anchor == 0 && gui_temp.focus_status.blink_cursor == 7);
    TEST_Expect("input: it keeps the focus", GUI_IsFocused(lines));

    // A file editor: both scrollbars
    char error[256];
    SaveFileText(DOC_PATH, (char *)TextFormat("%s%s%s", lines, lines, lines));
    TEST_Expect("open", GUI_DocOpen(&doc, DOC_PATH, error, sizeof(error)));
    opt                 = GUI_MakeWindowOpt(WIN_EDITOR, EditorContents);
    opt.shape           = (Rectangle){ 200, 150, 400, 250 };
    GUI_Window *editor  = GUI_OpenWindowOpt(opt);
    Frame();
    Frame();
    Rectangle ws        = editor->workspace;
    Rectangle box       = { ws.x, ws.y, ws.width, 150 };
    float     bar_w     = border * 3;
    Vector2   vbar_top  = { box.x + box.width - border - bar_w / 2, box.y + border + 5 };
    Drag(vbar_top, (Vector2){ vbar_top.x, box.y + box.height / 2 });
    TEST_Expect("file editor: the vertical scrollbar drags", doc.scroll_y > 0);
    GUI_RemoveWindow(WIN_EDITOR);
    Frame();
    GUI_DocClose(&doc);

    // Under the front window, the back window's scrollbar does not take a press
    GUI_RaiseWindow(WIN_INPUT);
    GUI_GetWindow(WIN_INPUT)->shape = (Rectangle){ 10, 10, 400, 300 };
    Frame();
    Frame();
    tall->scroll_offset = 0;
    Drag(top, (Vector2){ top.x, bar.y + bar.height / 2 });
    TEST_Expect("covered: the window under another does not scroll", tall->scroll_offset == 0);

    GUI_UnloadSetup(&gui_setup);
    GUI_UnloadState(&gui_state);
    CloseWindow();
    return TEST_FAILURES == 0 ? 0 : 1;
}
