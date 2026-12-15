// A modal (GUI_Modal), drawn after the windows, takes the mouse, the
// wheel and the keyboard: under it a window does not move, raise nor scroll,
// an input loses the focus and the keys, and a button outside the windows is
// not pressed. Its own button is, and it dims what is under it. Once
// its contents close it (GUI_OverlayClose), all of that works again.
#define IDE_SYNTAX_HL 0
#define IMPLEMENT_ALL 1
#define STB_TRUETYPE_IMPLEMENTATION
#include "3rd/stb_truetype.h"
#include "global.h"
#include "gui.h"
#include "tests/input.h"

#define BACK_ID     1
#define FRONT_ID    2

static GUI_State    gui_state;
static GUI_Temp     gui_temp;
static int          modal_owner;
static int          below_presses   = 0;
static int          modal_presses   = 0;
static char         text[64]        = "";
static Rectangle    below_button    = { 600, 400, 150, 30 };
static Rectangle    modal_button    = { 300, 200, 200, 40 };

// An input, and taller than the window, so it scrolls
static void BackContents(GUI_Window *window)
{
    (void)window;
    GUI_GridForY(40);
    GUI_Input(GUI_MakeBox(GUI_GridNextY()), text, text, sizeof(text), EGUI_Input_Text);
    GUI_GridForY(800);
    GUI_GridNextY();
}

static void FrontContents(GUI_Window *window) { (void)window; }

// The second press of its button closes it
static void ModalContents(void)
{
    if (GUI_Button(GUI_MakeBox(modal_button), "Close", NULL)) {
        modal_presses++;
        if (modal_presses > 1) GUI_OverlayClose(GUI_CTX.temp->overlay_modal);
    }
}

static void Frame(void)
{
    BeginTextureMode(gui_state.buffer);
    ClearBackground(BLACK);
    GUI_BeginDraw(EGUI_Cursor_Default);
    GUI_ResetStyleDefaults();
        GUI_UpdateAndDrawWindows(GetScreenRect());
        GUI_ResetStyleDefaults();
        GUI_Modal(&modal_owner, ModalContents);
        if (GUI_Button(GUI_MakeBox(below_button), "Below", NULL)) below_presses++;
    GUI_EndDraw();
    EndTextureMode();

    BeginDrawing();
        ClearBackground(BLACK);
    EndDrawing();
    TEST_EndFrame();
}

static void Click(Vector2 position)     { TEST_Click(position); Frame(); }

static Color PixelAt(Vector2 point)
{
    Image image     = LoadImageFromTexture(gui_state.buffer.texture);
    ImageFlipVertical(&image);      // Render textures are stored upside down
    Color color     = GetImageColor(image, (int)point.x, (int)point.y);
    UnloadImage(image);
    return color;
}

// Drags the title of `window` by (100, 50); true if the window moved
static bool DragTitle(GUI_Window *window)
{
    Rectangle before    = window->shape;
    Vector2 title       = { before.x + 60, before.y + 15 };
    TEST_IN.mouse = title;
    Frame();
    Click(title);
    TEST_Drag((Vector2){ title.x + 100, title.y + 50 });
    Frame();
    Frame();
    TEST_Release();
    Frame();
    return window->shape.x != before.x || window->shape.y != before.y;
}

int main(void)
{
    InitArtWorkingDirectory();
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(800, 450, "GUI test: a modal blocks what is under it");
    SetTargetFPS(60);

    gui_state           = GUI_MakeStateDefault((Vector2){ 800, 450 });
    GUI_Setup gui_setup = GUI_LoadSetupDefault();
    gui_temp            = GUI_MakeTempDefault();
    GUI_SetContext(&gui_state, &gui_setup, &gui_temp);

    // The back window on the left, the front one on the right, overlapping
    GUI_Window *back    = GUI_OpenWindow(BACK_ID, "Back", EGUI_ThemeColor_Gray, NULL, true, BackContents);
    back->shape         = (Rectangle){ 20, 20, 400, 300 };
    GUI_Window *front   = GUI_OpenWindow(FRONT_ID, "Front", EGUI_ThemeColor_Gray, NULL, true, FrontContents);
    front->shape        = (Rectangle){ 300, 60, 300, 250 };
    Frame();
    Frame();
    TEST_Expect("the front window is in front", gui_state.z_index[0] == FRONT_ID);
    TEST_Expect("the back window scrolls", back->content_height > back->workspace.height);

    // The input of the back window takes the keys (and raises it)
    Vector2 input = { back->workspace.x + 40, back->workspace.y + 20 };
    Click(input);
    TEST_Type("ab");    Frame();
    TEST_ExpectString("the input takes the keys", text, "ab");
    TEST_Expect("the back window is raised", gui_state.z_index[0] == BACK_ID);
    Vector2 dim_point   = { back->workspace.x + 200, back->workspace.y + 150 };
    Color before        = PixelAt(dim_point);

    // Open the modal
    GUI_OverlayOpenFor(gui_temp.overlay_modal, &modal_owner);
    Frame();
    Frame();
    TEST_Expect("the input loses the focus", !GUI_IsFocused(text));
    TEST_Type("cd");    Frame();
    TEST_ExpectString("the input does not take the keys", text, "ab");
    Color dimmed        = PixelAt(dim_point);
    TEST_Expect("the modal dims what is under it", dimmed.r + dimmed.g + dimmed.b < before.r + before.g + before.b);

    // Under it: no move, no raise, no wheel, no focus, no button
    TEST_Expect("a window under the modal does not move", !DragTitle(back));
    Click((Vector2){ front->shape.x + front->shape.width - 40, front->shape.y + 120 });
    Frame();
    TEST_Expect("a window under the modal is not raised", gui_state.z_index[0] == BACK_ID);
    TEST_Wheel(dim_point, -1.0f);   Frame();
    TEST_Expect("a window under the modal does not scroll", back->scroll_offset == 0.0f);
    Click(input);
    TEST_Type("ef");    Frame();
    TEST_Expect("an input under the modal takes no focus", !GUI_IsFocused(text));
    TEST_ExpectString("an input under the modal takes no keys", text, "ab");
    Click((Vector2){ below_button.x + 20, below_button.y + 15 });
    Frame();
    TEST_Expect("a button under the modal is not pressed", below_presses == 0);

    // Its own button is pressed
    Click((Vector2){ modal_button.x + 20, modal_button.y + 20 });
    Frame();
    TEST_Expect("the modal's button is pressed", modal_presses == 1);
    TEST_Expect("a click does not close the modal", GUI_OverlayOpenedBy(&modal_owner));

    // Its contents close it: everything takes the input again
    Click((Vector2){ modal_button.x + 20, modal_button.y + 20 });
    Frame();
    TEST_Expect("its contents close it", !GUI_OverlayOpenedBy(&modal_owner));
    Click((Vector2){ below_button.x + 20, below_button.y + 15 });
    Frame();
    TEST_Expect("once closed, the button is pressed", below_presses == 1);
    TEST_Wheel(dim_point, -1.0f);   Frame();
    TEST_Expect("once closed, the window scrolls", back->scroll_offset > 0.0f);
    TEST_Expect("once closed, a window moves", DragTitle(back));

    GUI_UnloadSetup(&gui_setup);
    GUI_UnloadState(&gui_state);
    CloseWindow();
    return TEST_FAILURES == 0 ? 0 : 1;
}
