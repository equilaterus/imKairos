// F2 over a button opens the feedback window with its input focused; typing a
// request and pressing Enter saves a collected-*.md file with the request and
// the button, and closes the window. F2 over a window's control names the
// window; Cancel closes without saving.
#define IDE_SYNTAX_HL 0
#define IMPLEMENT_ALL 1
#define STB_TRUETYPE_IMPLEMENTATION
#include "3rd/stb_truetype.h"
#include "global.h"
#include "gui.h"
#include "tests/input.h"

#define DIR     "bin/tests-linux/inspector-feedback"
#define WIN_ID  1

static GUI_State    gui_state;
static GUI_Temp     gui_temp;
static Rectangle    button_shape    = { 40, 40, 200, 40 };
static Vector2      over_button     = { 100, 60 };

static void WindowContents(GUI_Window *window)
{
    (void)window;
    GUI_GridForY(30);
    GUI_Button(GUI_MakeBox(GUI_GridNextY()), "Inside", NULL);
}

static void Frame(void)
{
    BeginTextureMode(gui_state.buffer);
    ClearBackground(BLACK);
    GUI_BeginDraw(EGUI_Cursor_Default);
    GUI_ResetStyleDefaults();
        GUI_UpdateAndDrawWindows((Rectangle){ 0, 0, 800, 450 });
        GUI_Inspector(DIR);
        GUI_ResetStyleDefaults();
        GUI_Button(GUI_MakeBoxColor(button_shape, EGUI_ThemeColor_Red), "Target", NULL);
    GUI_EndDraw();
    EndTextureMode();

    BeginDrawing();
        ClearBackground(BLACK);
    EndDrawing();
    TEST_EndFrame();
}

static int CountFiles(char *last, int size)
{
    FilePathList files = LoadDirectoryFilesEx(DIR, ".md", false);
    if (files.count > 0) snprintf(last, size, "%s", files.paths[files.count - 1]);
    int count = (int)files.count;
    UnloadDirectoryFiles(files);
    return count;
}

int main(void)
{
    InitArtWorkingDirectory();
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(800, 450, "GUI test: feedback inspector");
    SetTargetFPS(60);

    gui_state           = GUI_MakeStateDefault((Vector2){ 800, 450 });
    GUI_Setup gui_setup = GUI_LoadSetupDefault();
    gui_temp            = GUI_MakeTempDefault();
    GUI_SetContext(&gui_state, &gui_setup, &gui_temp);

    // Start from an empty directory
    if (DirectoryExists(DIR)) {
        FilePathList files = LoadDirectoryFiles(DIR);
        for (unsigned int i = 0; i < files.count; i++) remove(files.paths[i]);
        UnloadDirectoryFiles(files);
    }
    char path[512] = "";

    // F2 over the button: the window opens with the input focused
    TEST_IN.mouse = over_button;    Frame();
    Frame();
    TEST_Key(KEY_F2);               Frame();
    Frame();
    TEST_Expect("window opens", GUI_GetWindow(GUI_INSPECTOR_WIN_ID) != NULL);
    TEST_ExpectString("target", gui_temp.inspector.target.label, "Target");
    TEST_ExpectString("target kind", gui_temp.inspector.target.kind, "Button");
    TEST_Expect("input focused", gui_temp.control_focus_ptr == gui_temp.inspector.request);

    TEST_Type("make it yellow");    Frame();
    TEST_Key(KEY_ENTER);            Frame();
    Frame();
    TEST_Expect("window closes", GUI_GetWindow(GUI_INSPECTOR_WIN_ID) == NULL);
    TEST_Expect("one file", CountFiles(path, sizeof(path)) == 1);
    char *text = LoadFileText(path);
    TEST_Expect("file read", text != NULL);
    if (text) {
        TEST_Expect("request saved", strstr(text, "make it yellow") != NULL);
        TEST_Expect("target saved", strstr(text, "- Element: Button") && strstr(text, "- Label: \"Target\""));
        TEST_Expect("outside windows", strstr(text, "- Window: none") != NULL);
        TEST_Expect("pending", strstr(text, "Status: pending") != NULL);
        UnloadFileText(text);
    }

    // F2 over a control inside a window: the window is named; Cancel saves
    // nothing
    GUI_Window *window  = GUI_OpenWindow(WIN_ID, "Host", EGUI_ThemeColor_Gray, NULL, true, WindowContents);
    window->shape       = (Rectangle){ 300, 40, 340, 240 };
    Frame();
    Frame();
    Rectangle inside    = window->workspace;
    TEST_IN.mouse       = (Vector2){ inside.x + 20, inside.y + 15 };
    Frame();
    TEST_Key(KEY_F2);               Frame();
    Frame();
    TEST_ExpectString("inside target", gui_temp.inspector.target.label, "Inside");
    TEST_ExpectString("inside window", gui_temp.inspector.target.window_title, "Host");
    GUI_Window *feedback = GUI_GetWindow(GUI_INSPECTOR_WIN_ID);
    TEST_Expect("window opens again", feedback != NULL);
    if (feedback) {
        // Cancel: the second button of the last row (4 rows of 30)
        Rectangle work  = feedback->workspace;
        TEST_Click((Vector2){ work.x + work.width * 0.75f, work.y + 3 * 30 + 15 });
        Frame();
        Frame();
        Frame();
    }
    TEST_Expect("cancel closes", GUI_GetWindow(GUI_INSPECTOR_WIN_ID) == NULL);
    TEST_Expect("cancel saves nothing", CountFiles(path, sizeof(path)) == 1);

    GUI_UnloadSetup(&gui_setup);
    GUI_UnloadState(&gui_state);
    CloseWindow();
    return TEST_FAILURES == 0 ? 0 : 1;
}
