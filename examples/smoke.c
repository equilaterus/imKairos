#define IDE_SYNTAX_HL 0
#define IMPLEMENT_ALL 1
#define STB_TRUETYPE_IMPLEMENTATION
#include "3rd/stb_truetype.h"
#include "global.h"
#include "gui.h"
#include "voronoi.h"

// Splash: the ImKairos image over everything when the example starts (not a
// window); it fades out by itself, or at once with a click
#define SPLASH_SHOW_S   2.0f
#define SPLASH_FADE_S   0.6f
static Texture2D splash_texture;

static void DrawSplash(float elapsed)
{
    float alpha = 1.0f - Clamp((elapsed - SPLASH_SHOW_S) / SPLASH_FADE_S, 0.0f, 1.0f);
    if (alpha <= 0.0f || splash_texture.id == 0) return;
    float screen_w  = (float)GetScreenWidth();
    float screen_h  = (float)GetScreenHeight();
    float w         = FloatMin(screen_w * 0.5f, (float)splash_texture.width);
    float h         = w * splash_texture.height / splash_texture.width;
    Rectangle dst   = { SnapFloat((screen_w - w) / 2), SnapFloat((screen_h - h) / 2), SnapFloat(w), SnapFloat(h) };
    DrawRectangle(0, 0, (int)screen_w, (int)screen_h, ColorAlpha(BLACK, 0.5f * alpha));
    DrawTexturePro(splash_texture, GetSourceRec(splash_texture), dst, (Vector2){ 0, 0 }, 0.0f, ColorAlpha(WHITE, alpha));
}

// Background: Broky's Voronoi wallpaper, as big as the monitor, under the GUI
static Texture2D wallpaper;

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
    GUI_EndOverlay(final_shape, true);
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

static int demo_modal;     // The modal's owner (GUI_Modal)

static void ButtonsWindowContents(GUI_Window *window)
{
    static char label[32];
    GUI_GridForY(30);
    snprintf(label, sizeof(label), "Pressed: %d", buttons_pressed);
    GUI_Text(GUI_MakeBox(GUI_GridNextY()), label);
    if (GUI_Button(GUI_MakeBox(GUI_GridNextY()), "Open modal", NULL))
        GUI_ModalOpen(&demo_modal);
    // This window's options (GUI_WindowOpt): fixed for the user, not for the
    // program; the Window manager still moves and closes it
    GUI_Check(GUI_MakeBox(GUI_GridNextY()), &window->no_close,  "No close: on",  "No close: off");
    GUI_Check(GUI_MakeBox(GUI_GridNextY()), &window->no_menu,   "No menu: on",   "No menu: off");
    GUI_Check(GUI_MakeBox(GUI_GridNextY()), &window->no_move,   "No move: on",   "No move: off");
    GUI_Check(GUI_MakeBox(GUI_GridNextY()), &window->no_resize, "No resize: on", "No resize: off");
    GUI_Check(GUI_MakeBox(GUI_GridNextY()), &window->no_title,  "No title: on",  "No title: off");
    for (int i = 0; i < 10; i++)
        if (GUI_Button(GUI_MakeBox(GUI_GridNextY()), "Press me", NULL))
            buttons_pressed++;
}

// Height of the top and bottom bars, outside the windows
#define BAR_H 40.0f

// The demo's own dock layout (GUI_SetDockLayoutCustom, docs/integration.md):
// a grid of 4 columns x 3 rows over the windows' limits; each slot is the
// rectangle of cells from its first cell (x, y) to its last (x_end, y_end),
// both included. Cells count from 0:
//
//            col 0   col 1   col 2   col 3
//          +-------+-----------------------+
//  row 0   |       |                       |
//  row 1   | side  |         main          |
//          |       +-----------------------+
//  row 2   |       |         panel         |
//          +-------+-----------------------+
//
// The slots are numbered in order (0 side, 1 main, 2 panel): GUI_DockWindow
// takes that number.
#define LAYOUT_PATH "tmp/layout.ini"     // "Save layout" and "Load layout"
static const GUI_DockLayout EditorDockLayout = {
    .name       = "Editor",
    .columns    = 4,
    .rows       = 3,
    .slot_count = 3,
    .slots      = {
        // Column 0, every row
        { .id = "side",     .x = 0, .y = 0,     .x_end = 0, .y_end = 2 },
        // Columns 1 to 3, rows 0 and 1
        { .id = "main",     .x = 1, .y = 0,     .x_end = 3, .y_end = 1 },
        // Columns 1 to 3, row 2
        { .id = "panel",    .x = 1, .y = 2,     .x_end = 3, .y_end = 2 },
    },
};

// The demo's look (user feedback: Gray with Charcoal): the windows Gray, the
// navigation (top bar, window bar, tabs) Charcoal; the highlight of the front
// window in the Windows menu
typedef struct {
    EGUI_ThemeColor windows, nav, highlight;
} DemoLook;
static const DemoLook LOOK = { EGUI_ThemeColor_Gray, EGUI_ThemeColor_KairosEditor, EGUI_ThemeColor_KairosSky };

// A modal over everything (GUI_Modal): nothing under it takes the
// input until Close; its dropdown opens over it
static int  modal_menu_owner;
static int  modal_menu_value = 0;
static const GUI_MenuItem modal_menu_elements[] = {
    { .value = 0, .label = "Red" }, { .value = 1, .label = "Green" }, { .value = 2, .label = "Blue" },
};
static GUI_MenuItems modal_menu_items = { &modal_menu_value, 3, modal_menu_elements };

static void ModalMenuContents(void)
{
    Rectangle final_shape;
    GUI_BeginOverlay(false, true);
        GUI_ButtonMenuContents(0, 0, 1, GUI_OverlayColors(), &modal_menu_items, &final_shape);
    GUI_EndOverlay(final_shape, true);
}

static void DemoModalContents(void)
{
    GUI_SetThemeColors(LOOK.windows);
    Rectangle screen = GetScreenRect();
    Rectangle dialog = { screen.width / 2 - 170, screen.height / 2 - 45, 340, 90 };
    GUI_DrawShadow(dialog);
    DrawRectangleRec(dialog, GUI_GetThemeColors(LOOK.windows).bg_color_2);
    GUI_GridReset(AddRect(dialog, 10, 10, -20, -20));
    GUI_GridForY(35);
    GUI_Text(GUI_MakeBox(GUI_GridNextY()), "A modal: the rest waits");
    // One row in two columns: the dropdown on the left, Close on the right.
    // GUI_GridAt, not GUI_GridNextX: the list opens on the rows after the
    // button, counted from the grid as it finds it
    GUI_GridForCols(2, 35);
    GUI_ButtonMenu(GUI_MakeBox(GUI_GridAt(0, 0)), &modal_menu_owner,
        GUI_MenuItemGetSelected(&modal_menu_items)->label, NULL, ModalMenuContents);
    if (GUI_Button(GUI_MakeBox(GUI_GridAt(1, 0)), "Close", NULL))
        GUI_ModalClose();
}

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
    opt.colors          = LOOK.windows;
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
    GUI_EndOverlay(AddRect(list, 0, 30, 0, -30), true);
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
static char  text_wrap[512]  = "Long lines wrap by the width of the input: resize the window to see them wrap again.\nA newline still starts a new line.";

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
    // The same, its lines wrapped by the width (EGUI_Input_Wrap)
    GUI_Input(GUI_MakeBox(InputRow("Wrapped", 4)), text_wrap, text_wrap, sizeof(text_wrap), EGUI_Input_Wrap);
}

static GUI_WindowOpt InputsWindowOpt(void)
{
    GUI_WindowOpt opt   = GUI_MakeWindowOpt(INPUTS_WINDOW_ID, InputsWindowContents);
    opt.title           = "Inputs";
    opt.colors          = LOOK.windows;
    opt.focused_face    = false;
    opt.shape           = (Rectangle){ 5, BAR_H, 470, 360 };
    return opt;
}

static GUI_WindowOpt ButtonsWindowOpt(void)
{
    GUI_WindowOpt opt   = GUI_MakeWindowOpt(BUTTONS_WINDOW_ID, ButtonsWindowContents);
    opt.title           = "Buttons";
    opt.colors          = LOOK.windows;
    opt.focused_face    = false;
    opt.shape           = (Rectangle){ 300, 120, 340, 240 };
    return opt;
}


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
    GUI_EndOverlay(final_shape, true);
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

static void ThemesWindowContents(GUI_Window *window)
{
    (void)window;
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
    opt.colors          = LOOK.windows;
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
    GUI_TabView(GUI_MakeBoxColor(GUI_GridNextY(), EGUI_ThemeColor_Orange), &win_tabs);   // Orange (user feedback)
}

static GUI_WindowOpt TabsWindowOpt(void)
{
    GUI_WindowOpt opt   = GUI_MakeWindowOpt(TABS_WINDOW_ID, TabsWindowContents);
    opt.title           = "Tabs";
    opt.colors          = LOOK.windows;
    opt.focused_face    = false;
    opt.shape           = (Rectangle){ 420, 110, 360, 260 };
    return opt;
}

// A code editor: a multiline input of C in the dark editor theme, with
// syntax highlighting (GUI_Editor)
#define EDITOR_WINDOW_ID 8
static char editor_text[4096] =
    "#pragma once\n"
    "#ifndef IDE_SYNTAX_HL\n"
    " #include \"__core.h\"\n"
    " #include \"_grid.h\"\n"
    "#endif\n"
    "\n"
    "// > SUBMODULE: OVERLAY\n"
    "// > INDEX\n"
    "GUI_Overlay     GUI_MakeOverlay(void);\n"
    "void            GUI_DrawOverlay(void);\n"
    "bool            GUI_OverlayOpenedBy(const void* owner_id);\n"
    "EGUI_ThemeColor GUI_OverlayColors(void);\n"
    "void            GUI_OverlaySetOwnerShape(EGUI_Overlay_ButtonMenu, Rectangle shape);\n"
    "Vector2         GUI_OverlayFitOffset(Rectangle shape);\n"
    "\n"
    "/* Opened for 2 frames at most:\n"
    "   a comment of several lines */\n"
    "static int frames = 2;\n";

static void EditorWindowContents(GUI_Window *window)
{
    (void)window;
    GUI_GridForXY(0, 0, 0);
    GUI_Box box         = GUI_MakeBox(GUI_GridNextY());
    box.opt.font        = EGUI_Font_Default;     // Unifont: monospaced, the columns line up
    GUI_Editor(box, editor_text, editor_text, sizeof(editor_text), EGUI_Input_Wrap, EGUI_Lang_C);
}

static GUI_WindowOpt EditorWindowOpt(void)
{
    GUI_WindowOpt opt   = GUI_MakeWindowOpt(EDITOR_WINDOW_ID, EditorWindowContents);
    opt.title           = "Editor";
    opt.colors          = EGUI_ThemeColor_KairosEditor;
    opt.focused_face    = false;
    opt.shape           = (Rectangle){ 5, BAR_H, 640, 420 };
    return opt;
}

// A file editor (GUI_FileEditor) of a copy of this file, tmp/smoke-copy.c:
// Save, Undo, Redo, a find bar, and a banner when it changes on disk
#define FILE_WINDOW_ID 9
#define FILE_PATH "tmp/smoke-copy.c"
static GUI_Document file_doc;
static char         file_status[160];

static void FileWindowContents(GUI_Window *window)
{
    (void)window;
    char error[128];
    if (file_doc.text == NULL) {
        GUI_GridForY(30);
        GUI_Text(GUI_MakeBox(GUI_GridNextY()), "Cannot open " FILE_PATH);
        return;
    }
    GUI_GridForCols(8, 30);
    if (GUI_Button(GUI_MakeBox(GUI_GridNextX()), "Save", NULL)) {
        if (GUI_DocSave(&file_doc, error, sizeof(error))) snprintf(file_status, sizeof(file_status), "Saved");
        else snprintf(file_status, sizeof(file_status), "%s", error);
    }
    if (GUI_Button(GUI_MakeBox(GUI_GridNextX()), "Undo", NULL)) {
        GUI_DocUndo(&file_doc);
        file_doc.ensure_visible = true;
    }
    if (GUI_Button(GUI_MakeBox(GUI_GridNextX()), "Redo", NULL)) {
        GUI_DocRedo(&file_doc);
        file_doc.ensure_visible = true;
    }
    GUI_Text(GUI_MakeBox(GUI_GridNextXn(5)), TextFormat("%s%s  Ln %d, Col %d  %s  %s", GetFileName(file_doc.path),
        file_doc.dirty ? " *" : "", GUI_DocLineOf(&file_doc, file_doc.cursor) + 1,
        GUI_DocColumnOf(&file_doc, file_doc.cursor) + 1, GUI_LangName(file_doc.lang), file_status));

    // Find: Enter or Next finds the next match, F3 in the editor too
    GUI_GridForCols(8, 30);
    GUI_Text(GUI_MakeBox(GUI_GridNextX()), "Find:");
    GUI_Input(GUI_MakeBox(GUI_GridNextXn(3)), file_doc.find, file_doc.find, sizeof(file_doc.find), EGUI_Input_Text);
    bool find_enter = GUI_IsFocused(file_doc.find) && IsKeyEnterPressed();
    if (GUI_Button(GUI_MakeBox(GUI_GridNextX()), "Prev", NULL))
        file_doc.ensure_visible = GUI_DocFind(&file_doc, file_doc.find, false, file_doc.find_case);
    if (GUI_Button(GUI_MakeBox(GUI_GridNextX()), "Next", NULL) || find_enter)
        file_doc.ensure_visible = GUI_DocFind(&file_doc, file_doc.find, true, file_doc.find_case);
    GUI_Check(GUI_MakeBox(GUI_GridNextX()), &file_doc.find_case, "Aa", "aa");
    GUI_Text(GUI_MakeBox(GUI_GridNextX()), TextFormat("%d found", GUI_DocCountMatches(&file_doc, file_doc.find, file_doc.find_case)));
    file_doc.show_matches = file_doc.find[0] != '\0';

    // Changes on disk: the caller tells the user and settles a conflict
    if (file_doc.conflict) {
        GUI_GridForCols(4, 30);
        GUI_Text(GUI_MakeBoxColor(GUI_GridNextXn(2), EGUI_ThemeColor_Red), "Changed on disk, unsaved changes here");
        if (GUI_Button(GUI_MakeBoxColor(GUI_GridNextX(), EGUI_ThemeColor_Red), "Reload disk", NULL))
            GUI_DocReload(&file_doc);
        if (GUI_Button(GUI_MakeBox(GUI_GridNextX()), "Keep mine", NULL))
            GUI_DocKeepMine(&file_doc);
    } else if (file_doc.missing) {
        GUI_GridForY(30);
        GUI_Text(GUI_MakeBoxColor(GUI_GridNextY(), EGUI_ThemeColor_Red), "Deleted on disk: Save writes it again");
    }

    GUI_GridForXY(0, 0, 0);
    GUI_Box box     = GUI_MakeBox(GUI_GridNextY());
    box.opt.font    = EGUI_Font_Default;    // Unifont: monospaced
    EGUI_DocDisk disk = GUI_FileEditor(box, &file_doc);
    if (disk == EGUI_DocDisk_Reloaded)  snprintf(file_status, sizeof(file_status), "Reloaded from disk");
    if (disk == EGUI_DocDisk_Deleted)   snprintf(file_status, sizeof(file_status), "Deleted on disk");
    // Ctrl+S saves while the editor has the focus
    bool ctrl = IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);
    if (GUI_IsFocused(&file_doc) && ctrl && IsKeyPressed(KEY_S)) {
        if (GUI_DocSave(&file_doc, error, sizeof(error))) snprintf(file_status, sizeof(file_status), "Saved");
        else snprintf(file_status, sizeof(file_status), "%s", error);
    }
}

static GUI_WindowOpt FileWindowOpt(void)
{
    GUI_WindowOpt opt   = GUI_MakeWindowOpt(FILE_WINDOW_ID, FileWindowContents);
    opt.title           = "File";
    opt.colors          = EGUI_ThemeColor_KairosEditor;
    opt.focused_face    = false;
    opt.shape           = (Rectangle){ 5, BAR_H, 640, 420 };
    return opt;
}

// Places the demo's windows side by side in `area`, rows from the top left,
// each where it first fits without covering the others (cascaded if none
// fits)
static void ArrangeWindows(Rectangle area)
{
    const int ids[]     = { FILE_WINDOW_ID, EDITOR_WINDOW_ID, INPUTS_WINDOW_ID, THEMES_WINDOW_ID, TABS_WINDOW_ID, BUTTONS_WINDOW_ID, INPUT_WINDOW_ID };
    const float gap     = 10;
    Rectangle placed[7];
    int count           = 0;
    for (int i = 0; i < 7; i++) {
        GUI_Window *window = GUI_GetWindow(ids[i]);
        if (window == NULL) continue;
        // Candidates: the area's corner, right of and under every placed window
        Vector2 spots[1 + 2 * 7] = { { area.x + gap, area.y + gap } };
        int spot_count = 1;
        for (int j = 0; j < count; j++) {
            spots[spot_count++] = (Vector2){ placed[j].x + placed[j].width + gap, placed[j].y };
            spots[spot_count++] = (Vector2){ placed[j].x, placed[j].y + placed[j].height + gap };
        }
        Rectangle best  = { area.x + gap + count * 30, area.y + gap + count * 30, window->shape.width, window->shape.height };
        bool found      = false;
        for (int s = 0; s < spot_count; s++) {
            Rectangle r = { spots[s].x, spots[s].y, window->shape.width, window->shape.height };
            bool fits   = r.x + r.width <= area.x + area.width && r.y + r.height <= area.y + area.height;
            for (int j = 0; j < count && fits; j++)
                fits = !CheckCollisionRecs(r, placed[j]);
            if (fits && (!found || r.y < best.y || (r.y == best.y && r.x < best.x))) {
                best    = r;
                found   = true;
            }
        }
        window->shape       = best;
        placed[count++]     = best;
    }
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
    // Trying ShareTech everywhere (user request): 20 px and Latin-1, as Unifont
    GUI_FontSetup *share = &gui_setup.fonts[EGUI_Font_ShareTech];
    GUI_UnloadFontAtlas(&share->atlas);
    share->atlas_reload_size = 0;
    share->custom = GUI_LoadFontLatin1(BROKY_FNT_ROOT "/ShareTech-Regular.ttf", 20);
    SetTextureFilter(share->custom.texture, share->texture_filter);
    gui_setup.font = EGUI_Font_ShareTech;
    // The settings file over the defaults (docs/integration.md, Settings)
    GUI_LoadSettings(&gui_setup, &gui_state, "examples/gui.ini");
    gui_temp  = GUI_MakeTempDefault();
    GUI_SetContext(&gui_state, &gui_setup, &gui_temp);
    // The demo's own layout is known from the start, so a saved layout can
    // load it ("Load layout"); the windows start floating
    GUI_SetDockLayoutCustom(&EditorDockLayout);
    GUI_SetDockLayout(EGUI_DockLayout_Free);

    splash_texture = LoadTexture(BROKY_AI_ROOT "/imkairos.png");
    wallpaper = GenerateVoronoiTexture((int)screen_max.x, (int)screen_max.y);
    GUI_Icons *icons    = GUI_GetIcons();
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
    GUI_Window *input_window = GUI_OpenWindow(INPUT_WINDOW_ID, "Scroll", EGUI_ThemeColor_Abstractica, NULL, false, InputWindowContents);
    input_window->shape = (Rectangle){ 440, 190, 340, 240 };
    GUI_OpenWindowOpt(ButtonsWindowOpt());
    GUI_OpenWindowOpt(ThemesWindowOpt());
    GUI_OpenWindowOpt(EditorWindowOpt());
    // The file editor edits a copy of this file
    char *source = LoadFileText("examples/smoke.c");
    char error[128];
    MakeDirectory("tmp");
    if (source != NULL && SaveFileText(FILE_PATH, source)) GUI_DocOpen(&file_doc, FILE_PATH, error, sizeof(error));
    UnloadFileText(source);
    GUI_OpenWindowOpt(FileWindowOpt());
    bool clicked        = false;    // The first click: the windows stay where the user leaves them
    double splash_start = GetTime();

    while (!WindowShouldClose()) {
        float screen_w = (float)GetScreenWidth();
        float screen_h = (float)GetScreenHeight();
        // Windows stay between the top and bottom bars, so they never cover
        // the controls drawn outside them
        Rectangle window_limits = { 0, BAR_H, screen_w, screen_h - 2 * BAR_H };
        // Until the first click, the windows are placed again whenever the
        // screen changes (the window opens maximized a few frames late)
        static Vector2 arranged_for;
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            // The splash, while still shown, starts to fade (once gone, a
            // click must not bring it back). GetTime is raylib's: seconds
            // since InitWindow.
            double shown = GetTime() - splash_start;
            if (!clicked && shown < SPLASH_SHOW_S) splash_start -= SPLASH_SHOW_S - shown;
            clicked = true;
        }
        if (!clicked && (arranged_for.x != screen_w || arranged_for.y != screen_h)) {
            ArrangeWindows(window_limits);
            arranged_for = (Vector2){ screen_w, screen_h };
        }

        BeginTextureMode(gui_state.buffer);
        ClearBackground(BLANK);     // Closed windows must not stay drawn
        // Tinted as in Broky: the Gray theme's darkest background
        DrawTextureRec(wallpaper, GetSourceRec(wallpaper), (Vector2){ 0, 0 },
            GUI_GetThemeColors(EGUI_ThemeColor_Gray).bg_color_3);
        GUI_BeginDraw(EGUI_Cursor_Default);
            // Frame order: the windows, then the controls outside them (drawn
            // over the windows), then GUI_EndDraw draws the overlay they
            // opened over everything
            GUI_ResetStyleDefaults();
            GUI_UpdateAndDrawWindows(window_limits);
            // F2 over anything: a window asks what to change and saves it to
            // tmp/docs for an agent ("process-feedback", see AGENTS.md)
            GUI_Inspector("tmp/docs");

            GUI_ResetStyleDefaults();   // Windows leave their font and grid set
            // Top bar: the look's navigation
            GUI_SetThemeColors(LOOK.nav);
            GUI_Button(GUI_MakeBox((Rectangle){ 5, 5, 150, 30 }), "GUI smoke", NULL);
            GUI_ButtonMenu(GUI_MakeBox(windows_menu_shape), &windows_menu_owner, "Windows", NULL, WindowsMenuContents);
            // Open the window in front, or raise it if it is open
            if (GUI_Button(GUI_MakeBox((Rectangle){ 325, 5, 150, 30 }), "Open Buttons", NULL))
                GUI_OpenWindowOpt(ButtonsWindowOpt());
            if (GUI_Button(GUI_MakeBox((Rectangle){ 480, 5, 150, 30 }), "Open Inputs", NULL))
                GUI_OpenWindowOpt(InputsWindowOpt());
            if (GUI_Button(GUI_MakeBox((Rectangle){ 635, 5, 150, 30 }), "Open Tabs", NULL))
                GUI_OpenWindowOpt(TabsWindowOpt());
            // Docking: the button cycles the dock layouts, the built-in ones
            // and then the demo's own (EditorDockLayout); the windows go to
            // its slots with "Dock windows" (a title drag floats one again)
            static char layout_label[48];
            snprintf(layout_label, sizeof(layout_label), "Layout: %s", GUI_GetDockLayout(gui_state.dock_layout)->name);
            if (GUI_Button(GUI_MakeBox((Rectangle){ 790, 5, 220, 30 }), layout_label, NULL)) {
                EGUI_DockLayout layout = gui_state.dock_layout;
                if (layout == EGUI_DockLayout_Count - 1)    GUI_SetDockLayoutCustom(&EditorDockLayout);
                else if (layout == EGUI_DockLayout_Custom)  GUI_SetDockLayout(EGUI_DockLayout_Free);
                else                                        GUI_SetDockLayout((EGUI_DockLayout)(layout + 1));
            }
            if (GUI_Button(GUI_MakeBox((Rectangle){ 1015, 5, 150, 30 }), "Dock windows", NULL))
                GUI_DockWindows();
            // The layout and every window's place, saved to and loaded from
            // an INI (GUI_SaveDockLayout, docs/integration.md)
            if (GUI_Button(GUI_MakeBox((Rectangle){ 1170, 5, 150, 30 }), "Save layout", NULL)) {
                GUI_Ini ini;
                char error[256];
                if (GUI_IniLoadOrEmpty(&ini, LAYOUT_PATH, error, sizeof(error))) {
                    GUI_SaveDockLayout(&ini, window_limits);
                    if (!GUI_IniSave(&ini, LAYOUT_PATH)) TraceLog(LOG_WARNING, "Cannot save %s", LAYOUT_PATH);
                    GUI_IniFree(&ini);
                } else TraceLog(LOG_WARNING, "%s", error);
            }
            if (GUI_Button(GUI_MakeBox((Rectangle){ 1325, 5, 150, 30 }), "Load layout", NULL)) {
                GUI_Ini ini;
                char error[256];
                if (GUI_IniLoad(&ini, LAYOUT_PATH, error, sizeof(error))) {
                    GUI_LoadDockLayout(&ini, window_limits);
                    GUI_IniFree(&ini);
                } else TraceLog(LOG_WARNING, "%s", error);
            }
            // Shadows: On, Off, or Auto (floating windows only, user request)
            static const char *shadows_labels[] = { "Shadows: Off", "Shadows: On", "Shadows: Auto" };
            EGUI_Shadows *shadows = &GUI_CTX.setup->theme.shadows;
            if (GUI_Button(GUI_MakeBox((Rectangle){ 1480, 5, 150, 30 }), shadows_labels[*shadows], NULL))
                *shadows = (EGUI_Shadows)((*shadows + 1) % 3);

            // Bottom bar: the window bar on the left (a right click on a tab
            // opens its menu above), Gray (user feedback)
            GUI_SetThemeColors(LOOK.nav);
            float bar_strip_h = GUI_TabStripHeight(GUI_GetFont());
            GUI_WindowBar(GUI_MakeBoxColor((Rectangle){ 5, screen_h - BAR_H + (BAR_H - bar_strip_h) / 2,
                screen_w - 375, bar_strip_h }, LOOK.nav));

            // Pixel probe: the GUI pixel under the mouse and its color (read
            // from the last frame), as a square and text on the right
            static char probe_text[64];
            snprintf(probe_text, sizeof(probe_text), "GUI %d,%d  rgb %d,%d,%d",
                probe_x, probe_y, probe_color.r, probe_color.g, probe_color.b);
            GUI_Text(GUI_MakeBox((Rectangle){ screen_w - 330, screen_h - BAR_H + 5, 325, 30 }), probe_text);
            DrawRectangleRec((Rectangle){ screen_w - 365, screen_h - BAR_H + 5, 30, 30 }, WHITE);
            DrawRectangleRec((Rectangle){ screen_w - 363, screen_h - BAR_H + 7, 26, 26 }, probe_color);

            // Last, over the windows and the bars
            GUI_Modal(&demo_modal, DemoModalContents);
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
            DrawSplash((float)(GetTime() - splash_start));
            GUI_DrawCursor();
        EndDrawing();
    }

    UnloadTexture(splash_texture);
    UnloadTexture(wallpaper);
    if (file_doc.text != NULL) GUI_DocClose(&file_doc);
    GUI_UnloadSetup(&gui_setup);
    GUI_UnloadState(&gui_state);
    CloseWindow();
    return 0;
}
