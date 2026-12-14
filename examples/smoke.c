#define IDE_SYNTAX_HL 0
#define IMPLEMENT_ALL 1
#define STB_TRUETYPE_IMPLEMENTATION
#include "3rd/stb_truetype.h"
#include "global.h"
#include "gui.h"

// Splash shown as a window when the example starts, until the first click
#define SPLASH_WINDOW_ID 1
static Texture2D splash_texture;
static Texture2D background_texture;
static Rectangle desktop_panel;     // Under the global tabs' strip: the background shows again

// The background covers the screen (cut to its shape, not letterboxed) under
// a translucent blue layer; drawn only in `part`, so the desktop panel shows
// the same pixels as the screen around it
static void DrawBackground(Rectangle part)
{
    float screen_w  = (float)GetScreenWidth();
    float screen_h  = (float)GetScreenHeight();
    float scale     = FloatMax(screen_w / background_texture.width, screen_h / background_texture.height);
    float off_x     = (background_texture.width - screen_w / scale) / 2;
    float off_y     = (background_texture.height - screen_h / scale) / 2;
    Rectangle src   = { off_x + part.x / scale, off_y + part.y / scale, part.width / scale, part.height / scale };
    DrawTexturePro(background_texture, src, part, (Vector2){ 0, 0 }, 0.0f, WHITE);
    DrawRectangleRec(part, (Color){ 20, 40, 110, 90 });
}

static void DesktopBackground(void)
{
    DrawBackground(desktop_panel);
}

static void SplashContents(GUI_Window *window)
{
    GUI_Image(splash_texture, window->workspace);
}

// A window taller inside than outside, with a multiline input that scrolls
// too: the wheel over the focused input scrolls the input, elsewhere the window.
// Its last row is a dropdown: scrolled down, its list follows the button.
#define INPUT_WINDOW_ID 2
static char text_window[256] = "Focus me, then use the wheel\nline 2\nline 3\nline 4\n"
                               "line 5\nline 6\nline 7\nline 8\nline 9\nline 10";
static int  scroll_menu_owner;
static int  scroll_menu_value = 0;
static const GUI_MenuItem scroll_menu_elements[] = {
    { .value = 0, .label = "Bottom of a scrolled window" }, { .value = 1, .label = "One" }, { .value = 2, .label = "Two" },
};
static GUI_MenuItems scroll_menu_items = { &scroll_menu_value, 3, scroll_menu_elements };

static void ScrollMenuContents(void)
{
    Rectangle final_shape;
    GUI_BeginOverlay(false, true);
    // Repaint the button as opened: the overlay is drawn after the window,
    // so the window's workspace does not cut it
    GUI_Button(GUI_MakeBox(GUI_GridAt(0, 0)), GUI_MenuItemGetSelected(&scroll_menu_items)->label, NULL);
    GUI_ButtonMenuContents(0, 0, 1, GUI_OverlayColors(), &scroll_menu_items, &final_shape);
    GUI_EndOverlay(final_shape);
}

static void InputWindowContents(GUI_Window *window)
{
    (void)window;
    GUI_GridForY(30);
    GUI_Input(GUI_MakeBox(GUI_GridBetween(0, 0, 0, 3)), text_window, text_window, sizeof(text_window), EGUI_Input_Multi);
    for (int i = 0; i < 4; i++)     // The 4 rows of the input
        GUI_GridNextY();
    for (int i = 0; i < 8; i++)
        GUI_Text(GUI_MakeBox(GUI_GridNextY()), "Window content");
    // GUI_GridAt, not GUI_GridNextY: the list starts on the row after the
    // button, counted from the grid as GUI_ButtonMenu finds it
    GUI_ButtonMenu(GUI_MakeBox(GUI_GridAt(0, 0)), &scroll_menu_owner,
        GUI_MenuItemGetSelected(&scroll_menu_items)->label, NULL, ScrollMenuContents);
    GUI_GridNextY();
}

// A second window taller inside than outside, over the first one: the wheel
// scrolls only the window on top, and the controls of the covered window do
// not take the mouse
#define BUTTONS_WINDOW_ID 3
static int buttons_pressed = 0;

static void ButtonsWindowContents(GUI_Window *window)
{
    (void)window;
    static char label[32];
    GUI_GridForY(30);
    snprintf(label, sizeof(label), "Pressed: %d", buttons_pressed);
    GUI_Text(GUI_MakeBox(GUI_GridNextY()), label);
    for (int i = 0; i < 10; i++)
        if (GUI_Button(GUI_MakeBox(GUI_GridNextY()), "Press me", NULL))
            buttons_pressed++;
}

// Height of the top and bottom bars, outside the windows
#define BAR_H 40.0f

// The demo's looks, switched from the Themes window: the base of the Buttons
// window and the bottom bar's text; the blue of the Scroll window (behind the
// others); the highlight of the front window in the Windows menu. In every
// look (user feedback): Gray desktop tabs and window bar, Red top bar and Tabs
// window, Green Inputs, Abstractica Themes; the logo's purple only on the intro.
typedef struct {
    const char      *name;
    EGUI_ThemeColor base, blue, highlight;
} DemoLook;
static const DemoLook demo_looks[] = {
    { "Editor",  EGUI_ThemeColor_KairosEditor, EGUI_ThemeColor_KairosSky, EGUI_ThemeColor_KairosSky },
    { "Classic", EGUI_ThemeColor_Gray,         EGUI_ThemeColor_Sky,       EGUI_ThemeColor_Green },
};
#ifndef DEMO_LOOK
 #define DEMO_LOOK 0
#endif
static int demo_look = DEMO_LOOK;
#define LOOK demo_looks[demo_look]

// Window manager: the windows front to back (Order) and the selected one
// (Properties), in its own window
#define MANAGER_WINDOW_ID 6

static void ManagerWindowContents(GUI_Window *window)
{
    GUI_GridForY(window->workspace.height);
    GUI_WindowManager(GUI_MakeBox(GUI_GridNextY()));
}

static GUI_WindowOpt GUI_MakeManagerWindow(void)
{
    GUI_WindowOpt opt   = GUI_MakeWindowOpt(MANAGER_WINDOW_ID, ManagerWindowContents);
    opt.title           = "Window manager";
    opt.focused_face    = false;
    opt.shape           = (Rectangle){ 235, 90, 560, 320 };
    return opt;
}

// The Windows menu of the top bar: the open windows front to back (the front
// one in green; a click brings one to the front), then the window manager
static int windows_menu_owner;
static Rectangle windows_menu_shape = { 160, 5, 160, 30 };

static void WindowsMenuContents(void)
{
    GUI_BeginOverlay(false, false);
        // The button again, as opened, and the list under it, wider
        Rectangle list  = { windows_menu_shape.x, windows_menu_shape.y, 300, 30 * (GUI_CountWindows() + 2) };
        GUI_Opt opt     = { .colors = GUI_OverlayColors(), .font = GUI_GetFont() };
        GUI_GridReset(list);
        GUI_GridForY(30);
        GUI_Button(GUI_MakeBoxEx(windows_menu_shape, opt), "Windows", NULL);
        GUI_GridNextY();
        for (int z = 0; z < GUI_CountWindows(); z++) {
            GUI_Window *window  = GUI_GetWindowByZindex(z);
            GUI_Opt item_opt    = opt;
            if (z == 0 && !window->minimized) item_opt.colors = LOOK.highlight;
            const char *label   = TextFormat("%d  %s%s", z + 1, window->title, window->minimized ? " (minimized)" : "");
            if (GUI_Button(GUI_MakeBoxEx(GUI_GridNextY(), item_opt), label, NULL))
                GUI_RestoreWindow(window->id);
        }
        if (GUI_Button(GUI_MakeBoxEx(GUI_GridNextY(), opt), "Reorder and edit windows...", NULL)) {
            GUI_OpenWindowOpt(GUI_MakeManagerWindow());
            GUI_RestoreWindow(MANAGER_WINDOW_ID);
        }
    GUI_EndOverlay(AddRect(list, 0, 30, 0, -30));
}

// Inputs to try by hand: focus, caret, typing, Backspace/Delete, capacity
#define INPUTS_WINDOW_ID 4
static char  text_empty[64]  = "";
static char  text_ascii[64]  = "hello world";
static char  text_utf8[64]   = "a\xC3\xB1" "b\xE2\x82\xAC" "c";   // "añb€c"
static char  text_small[5]   = "abcd";                               // full: 4 bytes + NUL
static char  text_int[16]    = "42";
static float value_float     = 3.5f;
static char  text_raylib[64] = "WiWm raylib font";
static char  text_share[64]  = "WiWm ShareTech";
static char  text_lines[128] = "first line\nsecond line\n\nfourth";

// A row: label on the left, the input on the right
static Rectangle InputRow(const char *label, int rows)
{
    Rectangle row = rows > 1 ? GUI_GridNextYn(rows) : GUI_GridNextY();
    GUI_Text(GUI_MakeBox((Rectangle){ row.x, row.y, 150, 30 }), label);
    return (Rectangle){ row.x + 155, row.y, row.width - 155, row.height };
}

static void InputsWindowContents(GUI_Window *window)
{
    (void)window;
    GUI_GridForY(35);
    GUI_Input(GUI_MakeBox(InputRow("Text (empty)", 1)), text_empty, text_empty, sizeof(text_empty), EGUI_Input_Text);
    GUI_Input(GUI_MakeBox(InputRow("Text (ASCII)", 1)), text_ascii, text_ascii, sizeof(text_ascii), EGUI_Input_Text);
    GUI_Input(GUI_MakeBox(InputRow("Text (UTF-8)", 1)), text_utf8, text_utf8, sizeof(text_utf8), EGUI_Input_Text);
    GUI_Input(GUI_MakeBox(InputRow("Text (max 4)", 1)), text_small, text_small, sizeof(text_small), EGUI_Input_Text);
    GUI_Input(GUI_MakeBox(InputRow("Int", 1)), text_int, text_int, sizeof(text_int), EGUI_Input_Int);
    GUI_Float(GUI_MakeBox(InputRow("Float", 1)), &value_float, -100.0f, 100.0f);

    // The same input with the other fonts, to compare caret placement
    GUI_Box box_raylib  = GUI_MakeBox(InputRow("Font raylib", 1));
    box_raylib.opt.font = EGUI_Font_GUI;
    GUI_Input(box_raylib, text_raylib, text_raylib, sizeof(text_raylib), EGUI_Input_Text);
    GUI_Box box_share   = GUI_MakeBox(InputRow("Font ShareTech", 1));
    box_share.opt.font  = EGUI_Font_ShareTech;
    GUI_Input(box_share, text_share, text_share, sizeof(text_share), EGUI_Input_Text);

    // Enter inserts a newline
    GUI_Input(GUI_MakeBox(InputRow("Multiline", 3)), text_lines, text_lines, sizeof(text_lines), EGUI_Input_Multi);
}

static GUI_WindowOpt InputsWindowOpt(void)
{
    GUI_WindowOpt opt   = GUI_MakeWindowOpt(INPUTS_WINDOW_ID, InputsWindowContents);
    opt.title           = "Inputs";
    opt.colors          = EGUI_ThemeColor_Green;   // In every look (user feedback)
    opt.focused_face    = false;
    opt.shape           = (Rectangle){ 5, BAR_H, 470, 360 };
    return opt;
}

static GUI_WindowOpt ButtonsWindowOpt(void)
{
    GUI_WindowOpt opt   = GUI_MakeWindowOpt(BUTTONS_WINDOW_ID, ButtonsWindowContents);
    opt.title           = "Buttons";
    opt.colors          = LOOK.base;
    opt.focused_face    = false;
    opt.shape           = (Rectangle){ 300, 120, 340, 240 };
    return opt;
}

// Global tabs: the desktop under the windows, drawn before them, so the
// windows float over it. Each tab counts the frames its contents run: only
// the selected tab runs.
static int desktop_selected = 0;
static int desktop_runs[3];
static char desktop_label[64];

static void DesktopCountersLine(void)
{
    snprintf(desktop_label, sizeof(desktop_label), "Runs: Home %d, Counters %d, About %d",
        desktop_runs[0], desktop_runs[1], desktop_runs[2]);
    GUI_Text(GUI_MakeBox(GUI_GridNextY()), desktop_label);
}

static void DesktopHome(void)
{
    DesktopBackground();
    desktop_runs[0]++;
    GUI_GridForY(30);
    GUI_Text(GUI_MakeBox(GUI_GridNextY()), "Global tabs: the windows float over them");
    DesktopCountersLine();
}

static void DesktopCounters(void)
{
    DesktopBackground();
    desktop_runs[1]++;
    GUI_GridForY(30);
    DesktopCountersLine();
    if (GUI_Button(GUI_MakeBox(GUI_GridNextY()), "Reset", NULL))
        desktop_runs[0] = desktop_runs[1] = desktop_runs[2] = 0;
}

static void DesktopAbout(void)
{
    DesktopBackground();
    desktop_runs[2]++;
    GUI_GridForY(30);
    GUI_Text(GUI_MakeBox(GUI_GridNextY()), "Broky GUI smoke demo");
    DesktopCountersLine();
}

static GUI_Tab desktop_tab_list[3];
static GUI_Tabs desktop_tabs = { &desktop_selected, 3, desktop_tab_list, 0, 0 };

// A window with tabs: more than fit (the wheel scrolls the strip), a long tab
// (the window scrolls), an input and a dropdown (switching tabs drops their
// focus and closes the list)
#define TABS_WINDOW_ID 5
static int  win_tab_selected = 0;
static char win_tab_text[64] = "Type, then switch tabs";
static int  win_menu_owner;
static int  win_menu_value = 0;
static const GUI_MenuItem win_menu_elements[] = {
    { .value = 0, .label = "Zero" }, { .value = 1, .label = "One" }, { .value = 2, .label = "Two" },
};
static GUI_MenuItems win_menu_items = { &win_menu_value, 3, win_menu_elements };

static void WinMenuContents(void)
{
    Rectangle final_shape;
    GUI_BeginOverlay(false, true);
    GUI_ButtonMenuContents(0, 0, 1, GUI_OverlayColors(), &win_menu_items, &final_shape);
    GUI_EndOverlay(final_shape);
}

static void WinTabGeneral(void)
{
    GUI_GridForY(30);
    GUI_Text(GUI_MakeBox(GUI_GridNextY()), "Wheel over the tabs to scroll them");
}

static void WinTabLong(void)
{
    GUI_GridForY(30);
    for (int i = 0; i < 15; i++)
        GUI_Text(GUI_MakeBox(GUI_GridNextY()), "A long tab: the window scrolls");
}

static void WinTabInput(void)
{
    GUI_GridForY(30);
    GUI_Input(GUI_MakeBox(GUI_GridNextY()), win_tab_text, win_tab_text, sizeof(win_tab_text), EGUI_Input_Text);
}

static void WinTabMenu(void)
{
    GUI_GridForY(30);
    // GUI_GridAt, not GUI_GridNextY: the list starts on the row after the
    // button, counted from the grid as GUI_ButtonMenu finds it
    GUI_ButtonMenu(GUI_MakeBox(GUI_GridAt(0, 0)), &win_menu_owner,
        GUI_MenuItemGetSelected(&win_menu_items)->label, NULL, WinMenuContents);
    GUI_GridNextY();
}

// A tab view in each built-in theme (box.opt.colors), one under the other
static int  theme_selected[EGUI_ThemeColor_Count];
static GUI_Tabs theme_tabs[EGUI_ThemeColor_Count];

static void ThemeTabContents(void)
{
    GUI_GridForY(30);
    GUI_Text(GUI_MakeBox(GUI_GridNextY()), "Themed panel");
    GUI_Button(GUI_MakeBox(GUI_GridNextY()), "Button", NULL);
}

static const GUI_Tab theme_tab_list[] = {
    { "One", NULL, ThemeTabContents }, { "Two", NULL, ThemeTabContents }, { "Three", NULL, ThemeTabContents },
};

static const char *theme_names[] = {
    "Gray", "Red", "Green", "Abstractica", "Purple (pastel)", "Orange (pastel)", "Sky (pastel)",
    "KairosGray", "KairosRed", "KairosGreen", "KairosNight", "KairosPurple", "KairosOrange", "KairosSky", "KairosShip", "KairosEditor",
};

static void WinTabThemes(void)
{
    StaticAssert(sizeof(theme_names) / sizeof(theme_names[0]) == EGUI_ThemeColor_Count, name_every_theme);
    GUI_GridForY(30);
    for (int i = 0; i < EGUI_ThemeColor_Count; i++) {
        GUI_Text(GUI_MakeBox(GUI_GridNextY()), theme_names[i]);
        if (theme_tabs[i].tabs == NULL)
            theme_tabs[i] = (GUI_Tabs){ &theme_selected[i], 3, theme_tab_list, 0, 0 };
        GUI_TabView(GUI_MakeBoxColor(AddRect(GUI_GridNextYn(4), 0, 0, 0, -10), (EGUI_ThemeColor)i), &theme_tabs[i]);
    }
}

// Every theme at a glance: a row per theme, its name on a button and a
// checked box, drawn in that theme. Open at start, in front of the others.
#define THEMES_WINDOW_ID 7
static bool themes_checked[EGUI_ThemeColor_Count];

// Recolors the open windows after the look changes
static void ApplyLook(void)
{
    GUI_Window *buttons = GUI_GetWindow(BUTTONS_WINDOW_ID);
    if (buttons) buttons->colors = LOOK.base;
    GUI_Window *scroll = GUI_GetWindow(INPUT_WINDOW_ID);
    if (scroll) scroll->colors = LOOK.blue;
}

static void ThemesWindowContents(GUI_Window *window)
{
    (void)window;
    GUI_GridForCols(1, 30);
    if (GUI_Button(GUI_MakeBox(GUI_GridNextX()), TextFormat("Look: %s (click to switch)", LOOK.name), NULL)) {
        demo_look = (demo_look + 1) % (int)(sizeof(demo_looks) / sizeof(demo_looks[0]));
        ApplyLook();
    }
    for (int i = 0; i < EGUI_ThemeColor_Count; i++) {
        themes_checked[i] = true;
        GUI_GridForCols(3, 30);
        GUI_Button(GUI_MakeBoxColor(GUI_GridNextXn(2), (EGUI_ThemeColor)i), theme_names[i], NULL);
        GUI_Check(GUI_MakeBoxColor(GUI_GridNextX(), (EGUI_ThemeColor)i), &themes_checked[i], "On", "Off");
    }
}

static GUI_WindowOpt ThemesWindowOpt(void)
{
    GUI_WindowOpt opt   = GUI_MakeWindowOpt(THEMES_WINDOW_ID, ThemesWindowContents);
    opt.title           = "Themes";
    opt.colors          = EGUI_ThemeColor_Abstractica;     // In every look (user feedback)
    opt.focused_face    = false;
    opt.shape           = (Rectangle){ 420, BAR_H, 370, 340 };
    return opt;
}

static GUI_Tab win_tab_list[8];
static GUI_Tabs win_tabs = { &win_tab_selected, 8, win_tab_list, 0, 0 };

static void TabsWindowContents(GUI_Window *window)
{
    GUI_GridForY(window->workspace.height);
    // The window's first element: its tabs, in another color
    GUI_TabView(GUI_MakeBoxColor(GUI_GridNextY(), EGUI_ThemeColor_Red), &win_tabs);
}

static GUI_WindowOpt TabsWindowOpt(void)
{
    GUI_WindowOpt opt   = GUI_MakeWindowOpt(TABS_WINDOW_ID, TabsWindowContents);
    opt.title           = "Tabs";
    opt.colors          = EGUI_ThemeColor_Red;     // In every look (user feedback)
    opt.focused_face    = false;
    opt.shape           = (Rectangle){ 420, 110, 360, 260 };
    return opt;
}

// Pixel probe (see the bottom bar)
static int   probe_x, probe_y;
static Color probe_color = BLACK;

int main(void)
{
    InitArtWorkingDirectory();

    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    InitWindow(800, 450, "GUI smoke");
    MaximizeWindow();
    SetTargetFPS(60);
    HideCursor();

    Vector2 screen_max = { (float)GetMonitorWidth(0), (float)GetMonitorHeight(0) };

    static GUI_State gui_state;
    static GUI_Setup gui_setup;
    static GUI_Temp  gui_temp;
    gui_state = GUI_MakeStateDefault(screen_max);
    gui_setup = GUI_LoadSetupDefault();
    gui_temp  = GUI_MakeTempDefault();
    GUI_SetContext(&gui_state, &gui_setup, &gui_temp);

    splash_texture = LoadTexture(BROKY_AI_ROOT "/imkairos.png");
    background_texture = LoadTexture(BROKY_AI_ROOT "/background.png");
    GUI_Icons *icons    = GUI_GetIcons();
    desktop_tab_list[0] = (GUI_Tab){ "Home", &icons->Face, DesktopHome };
    desktop_tab_list[1] = (GUI_Tab){ "Counters", NULL, DesktopCounters };
    desktop_tab_list[2] = (GUI_Tab){ "About", &icons->Setup, DesktopAbout };
    win_tab_list[0]     = (GUI_Tab){ "General", NULL, WinTabGeneral };
    win_tab_list[1]     = (GUI_Tab){ "Themes", NULL, WinTabThemes };
    win_tab_list[2]     = (GUI_Tab){ "Long", NULL, WinTabLong };
    win_tab_list[3]     = (GUI_Tab){ "Input", NULL, WinTabInput };
    win_tab_list[4]     = (GUI_Tab){ "Menu", NULL, WinTabMenu };
    win_tab_list[5]     = (GUI_Tab){ NULL, &icons->Dog, WinTabGeneral };
    win_tab_list[6]     = (GUI_Tab){ NULL, &icons->Layouts, WinTabGeneral };
    win_tab_list[7]     = (GUI_Tab){ "Icon and label", &icons->Save, WinTabGeneral };
    GUI_OpenWindowOpt(TabsWindowOpt());
    GUI_OpenWindowOpt(InputsWindowOpt());
    GUI_Window *input_window = GUI_OpenWindow(INPUT_WINDOW_ID, "Scroll", LOOK.blue, NULL, false, InputWindowContents);
    input_window->shape = (Rectangle){ 440, 190, 340, 240 };
    GUI_OpenWindowOpt(ButtonsWindowOpt());
    GUI_OpenWindowOpt(ThemesWindowOpt());
    // Opened last, so it is in front
    GUI_Window *splash = GUI_OpenWindow(SPLASH_WINDOW_ID, "ImKairos", EGUI_ThemeColor_KairosPurple, NULL, true, SplashContents);
    splash->shape = (Rectangle){ 160, BAR_H, 480, 360 };
    bool splash_closing = false;

    while (!WindowShouldClose()) {
        float screen_w = (float)GetScreenWidth();
        float screen_h = (float)GetScreenHeight();
        // The global tabs fill the space between the top and bottom bars;
        // windows stay under their strip, so they never cover the controls
        // drawn outside them
        Rectangle desktop       = { 0, BAR_H, screen_w, screen_h - 2 * BAR_H };

        BeginTextureMode(gui_state.buffer);
        ClearBackground(BLANK);     // Closed windows must not stay drawn
        GUI_BeginDraw(EGUI_Cursor_Default);
            DrawBackground((Rectangle){ 0, 0, screen_w, screen_h });
            // Frame order: the desktop layer (global tabs) under the windows,
            // then the windows, then the controls outside them (drawn over the
            // windows), then GUI_EndDraw draws the overlay they opened over
            // everything
            // The demo's look (LOOK): Editor or Classic
            GUI_ResetStyleDefaults();
            float strip_h           = GUI_TabStripHeight(GUI_GetFont());
            Rectangle window_limits = AddRect(desktop, 0, strip_h, 0, -strip_h);
            desktop_panel           = window_limits;
            GUI_TabView(GUI_MakeBoxColor(desktop, EGUI_ThemeColor_Gray), &desktop_tabs);  // In every look (user feedback)
            GUI_UpdateAndDrawWindows(window_limits);
            // F2 over anything: a window asks what to change and saves it to
            // tmp/docs for an agent ("process-feedback", see AGENTS.md)
            GUI_Inspector("tmp/docs");
            // Close the splash when the first click ends, so a move started
            // on its title bar finishes before the window is removed
            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
                splash_closing = true;
            if (splash_closing && !IsMouseButtonDown(MOUSE_BUTTON_LEFT) && GUI_GetWindow(SPLASH_WINDOW_ID)) {
                GUI_RemoveWindow(SPLASH_WINDOW_ID);
                GUI_RaiseWindow(THEMES_WINDOW_ID);  // Every theme in front, once
            }

            GUI_ResetStyleDefaults();   // Windows leave their font and grid set
            // Top bar: Red (user feedback)
            GUI_SetThemeColors(EGUI_ThemeColor_Red);
            GUI_Button(GUI_MakeBox((Rectangle){ 5, 5, 150, 30 }), "GUI smoke", NULL);
            GUI_ButtonMenu(GUI_MakeBox(windows_menu_shape), &windows_menu_owner, "Windows", NULL, WindowsMenuContents);
            // Open the window in front, or raise it if it is open
            if (GUI_Button(GUI_MakeBox((Rectangle){ 325, 5, 150, 30 }), "Open Buttons", NULL))
                GUI_OpenWindowOpt(ButtonsWindowOpt());
            if (GUI_Button(GUI_MakeBox((Rectangle){ 480, 5, 150, 30 }), "Open Inputs", NULL))
                GUI_OpenWindowOpt(InputsWindowOpt());
            if (GUI_Button(GUI_MakeBox((Rectangle){ 635, 5, 150, 30 }), "Open Tabs", NULL))
                GUI_OpenWindowOpt(TabsWindowOpt());

            // Bottom bar: the window bar on the left (a right click on a tab
            // opens its menu above), Gray (user feedback)
            GUI_SetThemeColors(LOOK.base);
            float bar_strip_h = GUI_TabStripHeight(GUI_GetFont());
            GUI_WindowBar(GUI_MakeBoxColor((Rectangle){ 5, screen_h - BAR_H + (BAR_H - bar_strip_h) / 2,
                screen_w - 375, bar_strip_h }, EGUI_ThemeColor_Gray));

            // Pixel probe: the GUI pixel under the mouse and its color (read
            // from the last frame), as a square and text on the right
            static char probe_text[64];
            snprintf(probe_text, sizeof(probe_text), "GUI %d,%d  rgb %d,%d,%d",
                probe_x, probe_y, probe_color.r, probe_color.g, probe_color.b);
            GUI_Text(GUI_MakeBox((Rectangle){ screen_w - 330, screen_h - BAR_H + 5, 325, 30 }), probe_text);
            DrawRectangleRec((Rectangle){ screen_w - 365, screen_h - BAR_H + 5, 30, 30 }, WHITE);
            DrawRectangleRec((Rectangle){ screen_w - 363, screen_h - BAR_H + 7, 26, 26 }, probe_color);
        GUI_EndDraw();
        EndTextureMode();

        // Read the probed pixel (render textures are stored upside down)
        Vector2 mouse   = GetMousePosition();
        probe_x         = (int)mouse.x;
        probe_y         = (int)mouse.y;
        Image frame     = LoadImageFromTexture(gui_state.buffer.texture);
        if (probe_x >= 0 && probe_y >= 0 && probe_x < frame.width && probe_y < frame.height)
            probe_color = GetImageColor(frame, probe_x, frame.height - 1 - probe_y);
        UnloadImage(frame);

        BeginDrawing();
            ClearBackground(BLACK);
            DrawTextureRec(gui_state.buffer.texture,
                FlipYRec(GetSourceRec(gui_state.buffer.texture)),
                (Vector2){ 0, 0 }, WHITE);
            GUI_DrawCursor();
        EndDrawing();
    }

    UnloadTexture(splash_texture);
    UnloadTexture(background_texture);
    GUI_UnloadSetup(&gui_setup);
    GUI_UnloadState(&gui_state);
    CloseWindow();
    return 0;
}
