#pragma once
#ifndef IDE_SYNTAX_HL
 #define IDE_SYNTAX_HL 1
 #define IMPLEMENT_ALL
 #include "global.h"
#endif
#include <stdint.h>
#include <errno.h>


#define GUI_MAX_TRAIL       30
#define GUI_MIN_WIN_RECT    (Rectangle){ 0, 0, 320.f, 240.f }
#define GUI_MAX_OPEN_WINS   256
#define GUI_MAX_TEXTBOXES   256
#define GUI_SCROLL_SPEED    16
// The gamepad's left stick scrolls as the wheel: wheel steps per second fully
// tilted (0: off), past a dead zone
#ifndef GUI_GAMEPAD_SCROLL
 #define GUI_GAMEPAD_SCROLL 12.0f
#endif
#define GUI_GAMEPAD_DEADZONE 0.2f
#define GUI_NO_WIN          (-1)

// Shadows (windows, menus) and the outline around windows: on unless the
// application defines them as 0 before including the GUI. They are the
// defaults of the theme's shadows and borders. GUI_SHADOWS can also be 2
// (EGUI_Shadows_Auto): shadows under floating windows, none under docked ones.
#ifndef GUI_SHADOWS
 #define GUI_SHADOWS        1
#endif
#ifndef GUI_MODAL_DIM
 #define GUI_MODAL_DIM      0.5f    // Alpha of the black backdrop of GUI_Modal
#endif
#ifndef GUI_BORDERS
 #define GUI_BORDERS        1
#endif
// Docked windows: 1, always behind the floating ones, as a desktop (a click
// on a docked window gives it the focus, floating windows stay over it); 0,
// in the z-order with the floating ones (a click raises either). The
// default of setup.docked_behind.
#ifndef GUI_DOCKED_BEHIND
 #define GUI_DOCKED_BEHIND  1
#endif


// > ENUMS
//
typedef enum {
    EGUI_Status_Off,
    EGUI_Status_Ready,
    EGUI_Status_Drawing
} EGUI_Status;

typedef enum {
    EGUI_ControlStatus_Default,
    EGUI_ControlStatus_Collide,
    EGUI_ControlStatus_Focused
} EGUI_ControlStatus;

typedef enum {
    EGUI_Input_Text,      // editable ASCII text
    EGUI_Input_Int,       // integer numeric input
    EGUI_Input_Float,     // floating numeric input
    EGUI_Input_Multi      // editable text with explicit lines: Enter inserts a newline
} EGUI_InputType;

/*
EXAMPLE: Enum order matters
typedef enum {
    EGUI_Focus_Available,
    EGUI_Focus_CanOverride,
    EGUI_Focus_Granted
} EGUI_Focus;

// NOTE: define a function near the type instead of using it everywhere.
//       Now, we know that the order matters for this Enum.
bool FocusOverridable(EGUI_Focus focus)
{
    return focus <= EGUI_Focus_CanOverride;
}
*/

//
// BEGIN SUBMODULES >>>>>>>
//

// > TYPES
//   SUBMODULE: SETUP
typedef struct {
    Texture2D None;
    Texture2D New;
    Texture2D Open;
    Texture2D Save;
    Texture2D Setup;
    Texture2D Error;
    Texture2D Face;
    Texture2D Dog;
    Texture2D Close;
    Texture2D CloseSmall;
    Texture2D MinimizeSmall;
    Texture2D Layouts;
} GUI_Icons;

typedef struct {
    float       icon_size;
    float       icon_size_sm;
    Vector2     icon_delta;
    GUI_Icons   icons;
} GUI_IconSetup;

typedef struct {
    Color tx_color_0;
    Color tx_color_1;
    Color bg_color_0;
    Color bg_color_1;
    Color bg_color_2;
    Color bg_color_3;
} GUI_ThemeColors;

typedef enum {
    EGUI_ThemeColor_Gray,
    EGUI_ThemeColor_Red,
    EGUI_ThemeColor_Green,
    EGUI_ThemeColor_Abstractica,
    // Pastel, generated from one hue as Gray, Red and Green
    EGUI_ThemeColor_Purple,
    EGUI_ThemeColor_Orange,
    EGUI_ThemeColor_Sky,
    // Dark as Abstractica, from the ImKairos art (docs/themes.md)
    EGUI_ThemeColor_KairosGray,
    EGUI_ThemeColor_KairosRed,
    EGUI_ThemeColor_KairosGreen,
    EGUI_ThemeColor_KairosNight,
    EGUI_ThemeColor_KairosPurple,
    EGUI_ThemeColor_KairosOrange,
    EGUI_ThemeColor_KairosSky,
    EGUI_ThemeColor_KairosShip,
    EGUI_ThemeColor_KairosEditor,
    EGUI_ThemeColor_Count
} EGUI_ThemeColor;

// A pattern of fine lines over a background
typedef enum {
    EGUI_Pattern_Diagonal,      // Diagonal lines (window backgrounds)
    EGUI_Pattern_Scanlines,     // Horizontal lines, every other pixel (tab panels)
} EGUI_Pattern;

// Shadows of windows and menus (GUI_SHADOWS)
typedef enum {
    EGUI_Shadows_Off,           // No shadows
    EGUI_Shadows_On,            // Under every window and menu
    EGUI_Shadows_Auto,          // Under floating windows and menus, not docked windows
} EGUI_Shadows;

typedef struct {
    GUI_ThemeColors     colors[EGUI_ThemeColor_Count];
    float               bg_alpha;
    float               color_change;
    EGUI_Shadows        shadows;        // Shadows of windows and menus (GUI_SHADOWS)
    bool                borders;        // The outline around windows (GUI_BORDERS)
} GUI_Theme;

typedef enum {
    EGUI_Icon_Null = 0,
    EGUI_Icon_None,
    EGUI_Icon_New,
    EGUI_Icon_Open,
    EGUI_Icon_Save,
    EGUI_Icon_Setup,
    EGUI_Icon_Error,
    EGUI_Icon_Face,
    EGUI_Icon_Dog,
    EGUI_Icon_Close,
    EGUI_Icon_CloseSmall,
    EGUI_Icon_MinimizeSmall,
    EGUI_Icon_Layouts,
    EGUI_Icon_Count
} EGUI_Icon;

typedef enum {
    EGUI_Font_Default,
    EGUI_Font_GUI,
    EGUI_Font_ShareTech,
    EGUI_Font_Count
} EGUI_Font;

typedef struct {
    Rectangle   src;
    float       advance;
    float       bearing_x;
    float       bearing_y;
    float       bearing_x2;
    float       bearing_y2;
} GUI_FontGlyph;

#define GUI_FONT_ATLAS_GLYPHS 128

typedef struct {
    bool            ready;
    Texture2D       texture;
    int             pixel_size;
    int             atlas_width;
    int             atlas_height;
    int             line_height;
    int             ascent;
    int             descent;
    GUI_FontGlyph   glyphs[GUI_FONT_ATLAS_GLYPHS];
} GUI_FontAtlas;

typedef struct {
    float           default_height;
    float           border;

    float           scale;
    bool            pixel_font;        // Drawn at whole multiples of its size, so its pixels stay square
    Vector2         delta;             // Delta adjustment
    Font            custom;
    int             texture_filter;
    GUI_FontAtlas   atlas;
    int             atlas_reload_size;
    float           spacing;
    Vector2         blink_size;        // Size of the blinking cursor
    Vector2         blink_delta;      // Blink adjustment
    float           blink_alpha;
} GUI_FontSetup;

typedef enum {
    EGUI_Cursor_None,
    EGUI_Cursor_Default,
    EGUI_Cursor_AGS,
    EGUI_Cursor_Text,
    EGUI_Cursor_Resize,
    EGUI_Cursor_Count,
} EGUI_Cursor;

typedef struct {
    Texture2D       texture;
    Vector2         delta_normalized;
    float           scale;
    float           alpha;
    Vector2         trail_delta_normalized;
    EGUI_Cursor     additional_cursor;
} GUI_CursorSetup;

// An INI document (_ini.h): every line it read, in order
typedef enum {
    EGUI_IniLine_Blank,
    EGUI_IniLine_Comment,
    EGUI_IniLine_Section,
    EGUI_IniLine_Pair
} EGUI_IniLine;

typedef struct {
    EGUI_IniLine    type;
    char            *section;   // Section this line belongs to ("" before the first header)
    char            *key;       // Pair only
    char            *value;     // Pair only
    char            *text;      // Comment text, or section name for headers
    char            *comment;   // Pair or header: the comment at its end, with the spaces before it, or NULL
} GUI_IniLine;

typedef struct {
    GUI_IniLine     *lines;
    int             count;
    int             cap;
} GUI_Ini;

// The settings of GUI_Document and GUI_FileEditor (GUI_DOC_* defines,
// [editor] in the settings file)
typedef struct {
    int                 tab_width;      // Columns of a tab (GUI_DOC_TAB_WIDTH)
    double              undo_coalesce;  // Typing within this many seconds is one undo step (GUI_DOC_COALESCE_S)
    double              disk_poll;      // GUI_FileEditor checks the disk this often, in seconds (GUI_DOC_POLL_S)
    int                 max_file_mib;   // The largest file opened (GUI_DOC_MAX_BYTES)
} GUI_EditorSettings;

typedef struct {
    GUI_Theme           theme;
    GUI_IconSetup       icons;
    GUI_FontSetup       fonts[EGUI_Font_Count];
    GUI_CursorSetup     cursors[EGUI_Cursor_Count];
    EGUI_Font           font;           // The whole GUI's font: windows, titles and outside them
    bool                docked_behind;  // Docked windows behind the floating ones (GUI_DOCKED_BEHIND)
    float               modal_dim;      // Alpha of GUI_Modal's backdrop (GUI_MODAL_DIM)
    float               scroll_speed;   // Pixels a wheel step scrolls (GUI_SCROLL_SPEED)
    float               gamepad_scroll; // Wheel steps per second of the left stick (GUI_GAMEPAD_SCROLL)
    Vector2             window_min;     // The smallest window (GUI_MIN_WIN_RECT's size)
    GUI_EditorSettings  editor;
} GUI_Setup;
// < END SUBMODULE: SETUP

// > TYPES
//   SUBMODULE: CONTROLS
typedef struct {
    EGUI_ThemeColor colors;
    EGUI_Font       font;
} GUI_Opt;

// Feedback inspector (_inspector.h): the control under the mouse
#define GUI_INSPECTOR_WIN_ID    999999
typedef struct {
    bool            found;
    char            kind[32];
    char            label[128];
    char            window_title[64];
    int             window_id;
    Rectangle       shape;
    GUI_Opt         opt;
} GUI_InspectTarget;

typedef struct {
    GUI_InspectTarget cursor_over;      // Innermost control under the mouse this frame
    GUI_InspectTarget cursor_over_last; // The same, last frame: what F2 picks
    GUI_InspectTarget target;           // Picked by F2
    char            request[256];       // What the user wants to change
    char            saved[256];         // Path of the last saved feedback
    bool            closing;            // Saved or cancelled: GUI_Inspector closes the window
    const char      *dir;               // Where GUI_Inspector saves
} GUI_InspectorTemp;

// Called by the controls; defined in _inspector.h
void GUI_InspectCursorOver(Rectangle shape, const char *kind, const char *label, GUI_Opt opt);
void GUI_InspectIfCursorOver(Rectangle shape, const char *kind, const char *label, GUI_Opt opt);

typedef struct {
    Rectangle       shape;
    GUI_Opt         opt;
} GUI_Box;

typedef struct {
    Vector2         position;
    float           height;
} GUI_Pin;

GUI_Box             GUI_MakeBox(Rectangle shape);
GUI_Box             GUI_MakeBoxColor(Rectangle shape, EGUI_ThemeColor color);
GUI_Box             GUI_MakeBoxEx(Rectangle shape, GUI_Opt opt);
GUI_Pin             GUI_MakePin(Vector2 position, float height);

// FORWARD DECLARATIONS
EGUI_Font           GUI_GetFont(void);
EGUI_ThemeColor     GUI_GetThemeColor(void);
GUI_ThemeColors     GUI_GetThemeColors(EGUI_ThemeColor color);

#ifdef IMPLEMENT_ALL
GUI_Box GUI_MakeBox(Rectangle shape)
{
    GUI_Box box = {
        .shape      = shape,
        .opt        = (GUI_Opt) {
            .font   = GUI_GetFont(),
            .colors = GUI_GetThemeColor()
        }
    };
    return box;
}

GUI_Box GUI_MakeBoxColor(Rectangle shape, EGUI_ThemeColor color)
{
    GUI_Box box = {
        .shape      = shape,
        .opt        = (GUI_Opt) {
            .font   = GUI_GetFont(),
            .colors = color
        }
    };
    return box;
}

GUI_Box GUI_MakeBoxEx(Rectangle shape, GUI_Opt opt)
{
    GUI_Box box = {
        .shape      = shape,
        .opt        = opt
    };
    return box;
}

GUI_Pin GUI_MakePin(Vector2 position, float height)
{
    GUI_Pin pin = {
        .position   = position,
        .height     = height
    };
    return pin;
}
#endif
// < END SUBMODULE: CONTROLS

// > TYPES
//   SUBMODULE: HIGHLIGHT
// The language of a text, for syntax highlighting (GUI_Editor)
typedef enum {
    EGUI_Lang_Text,         // One color
    EGUI_Lang_C,
    EGUI_Lang_Cpp,
    EGUI_Lang_Json,
    EGUI_Lang_Markdown,
    EGUI_Lang_Shell,
    EGUI_Lang_Config,       // INI, TOML, YAML, Makefiles...
    EGUI_Lang_Count
} EGUI_Lang;

// The class of a byte of highlighted text; GUI_SyntaxColor gives its color
typedef enum {
    EGUI_Syntax_Text,
    EGUI_Syntax_Keyword,    // Keywords; in C also macros (ALL_CAPS)
    EGUI_Syntax_Type,       // int, void...
    EGUI_Syntax_String,
    EGUI_Syntax_Number,
    EGUI_Syntax_Comment,
    EGUI_Syntax_Preproc,    // C: # and its word; Markdown: a code fence
    EGUI_Syntax_Punct,      // Brackets and separators
    EGUI_Syntax_Heading,    // Markdown heading, INI section
    EGUI_Syntax_Key,        // JSON / INI key, shell variable
    EGUI_Syntax_Function,   // C: a name followed by (
    EGUI_Syntax_Name,       // C: a type by its name (Capitalized)
    EGUI_Syntax_Operator,   // C: = + - * < > ! & | ...
    EGUI_Syntax_Count
} EGUI_Syntax;

// States a line starts in (GUI_HighlightLine)
#define GUI_SYNTAX_NORMAL       0
#define GUI_SYNTAX_IN_COMMENT   1   // C: inside /* */
#define GUI_SYNTAX_IN_FENCE     2   // Markdown: inside ``` ```
// < END SUBMODULE: HIGHLIGHT

// > TYPES
//   SUBMODULE: DOCUMENT
#define GUI_DOC_PATH_MAX    4096
#define GUI_DOC_MAX_BYTES   (2048LL * 1024 * 1024)
#define GUI_DOC_TAB_WIDTH   4
#define GUI_DOC_UNDO_MAX    512
#define GUI_DOC_COALESCE_S  1.0     // Typing within this many seconds is one undo step
#define GUI_DOC_POLL_S      1.0     // GUI_FileEditor checks the disk this often
#define GUI_DOC_FIND_MAX    256

// One change, for undo: `removed` was replaced by `inserted` at `pos`
typedef struct {
    size_t          pos;
    char            *removed;
    size_t          removed_length;
    char            *inserted;
    size_t          inserted_length;
    size_t          cursor_before;
    size_t          anchor_before;
    double          time;
} GUI_DocEdit;

typedef enum {
    EGUI_DocMove_Left,
    EGUI_DocMove_Right,
    EGUI_DocMove_Up,
    EGUI_DocMove_Down,
    EGUI_DocMove_WordLeft,
    EGUI_DocMove_WordRight,
    EGUI_DocMove_LineStart,         // First non-blank, then column 0
    EGUI_DocMove_LineEnd,
    EGUI_DocMove_DocStart,
    EGUI_DocMove_DocEnd,
} EGUI_DocMove;

// What GUI_DocPollDisk found
typedef enum {
    EGUI_DocDisk_Same,              // Nothing new on disk
    EGUI_DocDisk_Reloaded,          // Changed and the document was clean: reloaded
    EGUI_DocDisk_Conflict,          // Changed while the document has unsaved changes
    EGUI_DocDisk_Deleted,           // The file is gone
} EGUI_DocDisk;

// What the mouse drags in a GUI_FileEditor
typedef enum {
    EGUI_DocDrag_None,
    EGUI_DocDrag_Text,
    EGUI_DocDrag_VBar,
    EGUI_DocDrag_HBar,
} EGUI_DocDrag;

// The text of one file being edited (_document.h), owned by the caller.
// GUI_DocOpen fills it, GUI_DocClose frees it.
typedef struct {
    char            path[GUI_DOC_PATH_MAX];
    char            *text;                  // UTF-8, ends with a NUL
    size_t          length;
    size_t          capacity;
    size_t          *lines;                 // Offset where each line starts
    int             line_count;
    int             line_capacity;
    size_t          cursor;                 // The selection runs from `anchor` to `cursor`
    size_t          anchor;
    int             goal_column;            // Column Up/Down keep, -1 if none
    EGUI_Lang       lang;
    bool            crlf;                   // Saved with \r\n
    bool            use_tabs;               // Tab inserts \t (Makefiles, tab-indented files)
    // Undo
    GUI_DocEdit     undo[GUI_DOC_UNDO_MAX];
    int             undo_count;
    GUI_DocEdit     redo[GUI_DOC_UNDO_MAX];
    int             redo_count;
    bool            coalesce;               // The next typed character joins the last edit
    // Saved text and disk
    uint64_t        saved_hash;
    bool            dirty;                  // Differs from the saved text
    uint64_t        version;                // Changes on every edit (caches)
    long            disk_time;              // Modification time of the file (GetFileModTime)
    int             disk_size;
    uint64_t        disk_hash;              // Hash of the file's text as last read or written
    double          disk_polled;            // GetTime() of the last check (GUI_FileEditor)
    bool            conflict;               // Disk changed while dirty
    bool            missing;                // Deleted on disk
    // Syntax state at the start of each line (GUI_DocSyntaxState)
    unsigned char   *line_state;
    uint64_t        line_state_version;
    // View (GUI_FileEditor), kept with the document
    float           scroll_x;
    float           scroll_y;
    bool            ensure_visible;         // Scroll to the caret next frame
    double          blink;                  // GetTime() of the last caret move: steady while typing
    float           zoom;                   // Text size times the GUI's scale (0: 1), for the text only
    EGUI_DocDrag    drag;
    int             max_columns;            // Widest line, for the horizontal scroll
    uint64_t        max_columns_version;
    char            find[GUI_DOC_FIND_MAX]; // F3 finds it; its matches are drawn while show_matches
    bool            find_case;
    bool            show_matches;
} GUI_Document;
// < END SUBMODULE: DOCUMENT

// > TYPES
//   SUBMODULE: WINDOW
#define MAX_WINDOW_TITLE 16

// Dock layouts, as in `simpler` (docs/references/simpler-docking.md): named
// slots on a grid of columns x rows over the windows' limits, each slot a
// range of its cells
#define GUI_DOCK_MAX_SLOTS 4
#define GUI_DOCK_NAME_LEN  32     // The custom layout's name and slot ids, copied into the state

typedef enum {
    EGUI_DockLayout_Free,           // No slots: every window floats
    EGUI_DockLayout_Single,         // main
    EGUI_DockLayout_TwoColumns,     // left, right
    EGUI_DockLayout_TwoRows,        // top, bottom
    EGUI_DockLayout_Grid2x2,        // top_left, top_right, bottom_left, bottom_right
    EGUI_DockLayout_ThreeColumns,   // left, center, right
    EGUI_DockLayout_LeftMain,       // main (left 2/3), top_right, bottom_right
    EGUI_DockLayout_RightMain,      // main (right 2/3), top_left, bottom_left
    EGUI_DockLayout_TopMain,        // main (top 2/3), bottom_left, bottom_right
    EGUI_DockLayout_Count,
    EGUI_DockLayout_Custom          // The application's (GUI_SetDockLayoutCustom), not a built-in one
} EGUI_DockLayout;

typedef struct {
    const char      *id;
    int             x, y;           // Its first cell (column, row)
    int             x_end, y_end;   // Its last cell, included
} GUI_DockSlot;

typedef struct {
    const char      *name;
    int             columns, rows;  // The grid's cells over the limits
    int             slot_count;
    GUI_DockSlot    slots[GUI_DOCK_MAX_SLOTS];
} GUI_DockLayout;

typedef enum {
    EGUI_WindowAction_None,
    EGUI_WindowAction_Moving,
    EGUI_WindowAction_Resizing,
    EGUI_WindowAction_DockSplit     // Dragging the edge between docked slots (_dock.h)
} EGUI_WindowAction;

typedef struct GUI_Window {
    int             id;
    Rectangle       shape;
    // Lifecycle (GUI_MinimizeWindow, GUI_MaximizeWindow): a minimized window
    // keeps `maximized`, so restoring it returns it maximized
    bool            minimized;          // Not drawn, no contents nor input; in the window bar
    bool            maximized;          // Fills the limits of GUI_UpdateAndDrawWindows
    Rectangle       restore_shape;      // Floating shape to return to when unmaximized
    // Docking (_dock.h): a docked window fills its slot of the dock layout
    bool            docked;
    int             dock_slot;          // Index in the layout's slots, when docked
    Rectangle       float_shape;        // Floating shape to return to when undocked
    EGUI_ThemeColor colors;
    const char      *title;
    Texture2D       *icon;
    float           scroll_offset;
    bool            focused_face;
    // Fixed by the user (GUI_WindowOpt): the program still closes, moves,
    // resizes and maximizes it
    bool            no_close;           // No close button
    bool            no_menu;            // No menu arrow (Minimize, Maximize)
    bool            no_move;            // A drag on the title does not move nor undock it
    bool            no_resize;          // No resize from the bottom nor maximize by double click
    bool            no_title;           // No title bar (nor its buttons): the workspace starts at the top
    Rectangle       workspace;
    // Calc fields
    float           content_height; // Automatically stored by GUI_EndWindowContents. Calculated during grid processing.
    // Handlers
    void (*contents) (struct GUI_Window*);
} GUI_Window;

// Options to open a window (GUI_OpenWindowOpt); GUI_MakeWindowOpt fills the defaults
typedef struct {
    int             id;
    const char      *title;
    EGUI_ThemeColor colors;
    Texture2D       *icon;
    Rectangle       shape;          // Initial shape, only when the window is created
    bool            focused_face;
    bool            no_close, no_menu, no_move, no_resize, no_title;  // As in GUI_Window; false by default
    void (*contents) (GUI_Window*);
} GUI_WindowOpt;

// < END SUBMODULE: WINDOW

// > TYPES
//   SUBMODULE: GRID
#define GUI_RESET_COUNT     0
#define GUI_ADD_COUNT       1
#define GUI_ONLY_GET_COUNT  2
#define GUI_NO_SIZE         0.0

typedef struct {
    Rectangle       current_workspace;  // Current available workspace (consumed by GUI_GridNext)
    int             vertical_count;
    float           vertical_size;
    int             horizontal_count;
    float           horizontal_size;
    float           used_height;        // Used to auto calc vertical scroll bar
    float           current_scroll;

    // Window that is being processed right now
    // This is NOT the active window focused by the player.
    bool            force_overflow;
} GUI_GridTemp;
// < END SUBMODULE: GRID

// Style (font and colors) and grid the next controls draw with (GUI_GetDrawState)
typedef struct {
    GUI_Opt         opt;
    GUI_GridTemp    grid;
} GUI_DrawState;

//
// <<<<<<< END SUBMODULES
//


// > TYPES
//

typedef struct {
    int value;
    const char *label;
    EGUI_Icon icon;
} GUI_MenuItem;

typedef struct {
    // TODO@dc: review int?
    int *selected_value;
    int count;
    const GUI_MenuItem *elements;
} GUI_MenuItems;

const GUI_MenuItem *GUI_MenuItemGetSelected(GUI_MenuItems *items);

#ifdef IMPLEMENT_ALL
const GUI_MenuItem *GUI_MenuItemGetSelected(GUI_MenuItems *items)
{
    Assert(items != NULL);
    Assert(items->selected_value != NULL);
    Assert(items->count > 0);
    Assert(items->elements != NULL);

    for (int i = 0; i < items->count; i++) {
        if (items->elements[i].value == *items->selected_value) {
            return &items->elements[i];
        }
    }

    return &items->elements[0];
}
#endif

// The overlays open at once, one owner each, drawn in this order (a later one
// is over an earlier one): a dropdown in the modal is over it. An application
// adds its own before EGUI_Overlay_Count.
typedef enum {
    EGUI_Overlay_Modal,             // GUI_Modal
    EGUI_Overlay_ButtonMenu,        // GUI_ButtonMenu, the window menus
    EGUI_Overlay_Count
} EGUI_Overlay;

typedef struct {
    const void      *id_ptr;            // Control Owner. A unique pointer representing the control owner
    GUI_DrawState   draw_state;         // Style and grid when the overlay draw was queued
    EGUI_ThemeColor colors;             // Colors when the overlay draw was queued
    bool            just_enabled;       // TRUE if the overlay was JUST ENABLED on this frame
    Rectangle       final_shape;        // Final shape of the overlay
    Rectangle       owner_shape;        // Shape of the control that opened it (GUI_ButtonMenu), to place it
    bool            is_drawing;         // True if *function is being executed
    bool            closing;            // Closes in GUI_EndDraw (the wheel); until then it covers what is under it
    bool            owner_drawn;        // Its owner queued the draw call this frame; GUI_EndDraw closes it if not
    void            (*function)(void);  // Draw function
}  GUI_Overlay;

// Tabs (GUI_TabStrip, GUI_TabView in _tabs.h)
typedef struct {
    const char      *label;             // NULL: icon only
    Texture2D       *icon;              // NULL: label only
    void            (*contents)(void);  // Draws the tab contents; only the selected tab runs
    bool            dimmed;             // Drawn faded (a minimized window in the window bar)
} GUI_Tab;

typedef struct {
    int             *selected;          // Index of the selected tab, owned by the caller
    int             count;
    const GUI_Tab   *tabs;
    float           scroll;             // Horizontal scroll of the strip when the tabs do not fit
    int             shown;              // Tab whose contents ran last; set by GUI_TabView
    float           height;             // Height its contents took last frame: the panel grows to it
    int             clicked;            // Tab clicked this frame (also the selected one), -1 if none; set by GUI_TabStrip
    int             right_clicked;      // Tab right-clicked this frame, -1 if none; set by GUI_TabStrip
} GUI_Tabs;

// Text editing state of the focused input (GUI_Input)
typedef struct {
    void            *last_buffer;                   // Buffer that had the caret last
    float           blink_timer;
    bool            blink_state;
    int             blink_cursor;                   // Caret position
    int             select_anchor;                  // Other end of the selection; equal to blink_cursor when empty
    bool            select_dragging;                // Left button held since it placed the caret
    float           scroll_x;                       // Horizontal scroll, kept between frames (GUI_InputScrollX)
    float           scroll_y;                       // Vertical scroll of a multiline input (GUI_InputScrollY)
    EGUI_InputType  type;                           // Type of the focused input
    float           multi_goal_x;                   // Caret x where Up/Down started (GUI_InputCaretX); none if 0
} GUI_FocusStatus;

// The scroll of an input's text, kept while it is not focused (GUI_State):
// back on its text when it gets the focus again
#define GUI_INPUT_SCROLLS 256
typedef struct {
    const char      *buffer;                        // The input's text: its key
    float           scroll_x;
    float           scroll_y;
    unsigned        used;                           // Last focused (GUI_State.input_scroll_clock); 0 if free
} GUI_InputScroll;

typedef struct {
    // Globals
    EGUI_Status      status;
    void             *control_focus_ptr;            // Keeps track between frames if there is a focused control
    void             *control_focus_last;           // Focused control at the end of the previous frame
    bool             control_focus_drawn;           // The focused control was drawn this frame; the next GUI_BeginDraw drops the focus if not
    GUI_FocusStatus  focus_status;                  // Caret and blink of the focused input
    GUI_Opt          opt;

    // Submodules
    GUI_GridTemp    grid;
    GUI_Overlay     overlays[EGUI_Overlay_Count];   // Drawn in this order: a later one is over an earlier one
    int             overlay_drawing;                // The EGUI_Overlay being drawn, -1 if none
    // Cursor
    EGUI_Cursor     cursor;
    Vector2         cursor_last;
    Vector2         cursor_current;
    bool            cursor_over_gui;                // True if the pointer is over any of the elements in the GUI
    // Scroll (GUI_GetWheel): this frame's wheel and gamepad left stick, in
    // wheel steps; the stick's part goes to a focused scroll
    // (GUI_TakeStickScroll) when the mouse was over no scroll last frame
    float           wheel;
    float           stick;
    bool            stick_taken;                    // A focused scroll took the stick this frame
    bool            scroll_over;                    // The mouse is over a scroll this frame
    bool            scroll_over_last;               // ... and last frame
    bool            cursor_double_click;            // The left button was double-clicked this frame
    double          click_time;                     // GetTime() of the last single click, 0 after a double click
    Vector2         click_position;                 // Cursor position of the last click
    Vector2         cursor_trail[GUI_MAX_TRAIL];
    // Window
    int                 window_current_id;          // ID of the window that is being processed
    int                 window_target_id;           // Targeted window. SEE: UPDATE WINDOW TARGET ID inside _window.h
    bool                window_wheel_child;         // A child of the current window under the mouse takes the wheel (a multiline input with scroll): the window skips it
    EGUI_WindowAction   window_current_action;
    GUI_Tabs            window_bar_tabs;            // GUI_WindowBar's tabs, kept between frames as any caller's
    GUI_Tabs            window_manager_tabs;        // GUI_WindowManager's tabs: Order and Properties
    int                 window_manager_tab;         // GUI_WindowManager: its selected tab
    int                 window_manager_window;      // GUI_WindowManager: the window shown in Properties
    // Feedback inspector
    GUI_InspectorTemp   inspector;
    // Docking: the slot the dragged window left (it takes a swapped window), -1
    int                 dock_left_slot;
    // Docking: the edge between slots under the mouse or dragged (_dock.h)
    bool                dock_split_vertical;        // A vertical edge: it moves in x
    float               dock_split_at;              // Its normalized position; < 0 none
    bool                dock_splitting;             // Being dragged
} GUI_Temp;

typedef struct {
    RenderTexture2D buffer;
    float           scale;
    int             force_z_index;

    GUI_Window      window_s[GUI_MAX_OPEN_WINS];

    // z_index stores windows indexes or zero as empty.
    int             z_index[GUI_MAX_OPEN_WINS];
    // open_list stores the windows ids in opening order, or zero as empty.
    int             open_list[GUI_MAX_OPEN_WINS];
    // The slots windows dock in (_dock.h); Free (the default) has none
    EGUI_DockLayout dock_layout;
    GUI_DockLayout  dock_custom;        // EGUI_DockLayout_Custom (GUI_SetDockLayoutCustom)
    // Its name and slot ids: dock_custom points to these copies
    char            dock_custom_name[GUI_DOCK_NAME_LEN];
    char            dock_custom_ids[GUI_DOCK_MAX_SLOTS][GUI_DOCK_NAME_LEN];
    // Its slots as the user resized them (GUI_SetDockLayout resets them)
    Rectangle       dock_rects[GUI_DOCK_MAX_SLOTS];
    // Scroll of the inputs while not focused, by text (GUI_Input); the least
    // recently focused entry is reused
    GUI_InputScroll input_scrolls[GUI_INPUT_SCROLLS];
    unsigned        input_scroll_clock;
} GUI_State;


// > STATE CONTEXT
static struct {
    GUI_State*  state;
    GUI_Setup*  setup;
    GUI_Temp*   temp;
} GUI_CTX = { 0 };


// > FUNCTIONS
//   INDEX

// > CONTEXT
GUI_State       GUI_MakeStateDefault(Vector2 screen_max);
void            GUI_UnloadState(GUI_State *state);
GUI_Temp        GUI_MakeTempDefault(void);
void            GUI_SetContext(GUI_State* state, GUI_Setup* setup, GUI_Temp* temp);
GUI_State*      GUI_GetState(void);
GUI_Setup*      GUI_GetSetup(void);
GUI_DrawState   GUI_GetDrawState(void);
void            GUI_SetDrawState(GUI_DrawState draw_state);
// > WINDOW RUNTIME EVENTS
void            GUI_ProcessWindow(GUI_Window* window, Rectangle limits);
void            GUI_AfterWindowContents(GUI_Window* window);
// > CURSOR
bool            GUI_IsCursorOverGui(void);
bool            GUI_IsCurrentWindowTarget(int window_id);
bool            GUI_IsCursorOverOverlay(void);
bool            GUI_IsDoubleClick(void);
float           GUI_GetWheel(void);
float           GUI_TakeStickScroll(void);
bool            GUI_IsFocused(const void *owner);
void            GUI_SetFocus(void *owner);
// > FRAME PIPELINE
void            GUI_BeginDraw(EGUI_Cursor cursor_style);
void            GUI_ResetStyleDefaults(void);
void            GUI_EndDraw(void);
// > CONTROL HELPERS
bool            GUI_CheckCollisionCursorControl(Rectangle shape, GUI_Window *window);
bool            GUI_CheckCollisionCursorControlWin(Rectangle shape);
Rectangle       GUI_ControlShapeCut(Rectangle shape, float border, float scale, bool intersect_window);
void            GUI_BeginControlScissor(void);
void            GUI_BeginInnerControlScissor(Rectangle shape, float border, float scale);

// > FORWARD DECLARATIONS
bool            GUI_OverlayIsDrawing(void);
GUI_Window*     GUI_GetWindow(int id);
int             GUI_GetWindowZ(int id);
void            GUI_SetWindowZ(int id, int pos);
void            GUI_MinimizeWindow(int id);
void            GUI_MaximizeWindow(int id);
void            GUI_UnmaximizeWindow(int id);
// < FROM _SUBMODULES

// > CONTROL HELPERS
bool GUI_CheckCollisionCursorControl(Rectangle shape, GUI_Window *window)
{
    GUI_State *state    = GUI_CTX.state;
    Vector2 cursor      = GUI_CTX.temp->cursor_current;

    // Overlay: under one drawn over this, nothing; its own controls, over every window
    if (GUI_IsCursorOverOverlay()) {
        return false;
    } else if (GUI_OverlayIsDrawing()) {
        return CheckCollisionPointRec(cursor, shape);
    }

    // Outside a window
    int focused_window_id   = state->z_index[0];
    bool outside_window     = window == NULL || focused_window_id == GUI_NO_WIN;
    if (outside_window) {
        // Windows are drawn over the controls outside them
        for (int j = 0; window == NULL && j < GUI_MAX_OPEN_WINS; ++j) {
            GUI_Window *open = GUI_GetWindow(state->z_index[j]);
            if (open != NULL && CheckCollisionPointRec(cursor, open->shape))
                return false;
        }
        return CheckCollisionPointRec(cursor, shape);
    }

    // Inside a window
    Assert(window != NULL);
    bool current_target = GUI_IsCurrentWindowTarget(window->id);
    if (current_target == false) {
        return false;
    }
    // Window
    bool collide_window     = CheckCollisionPointRec(cursor, window->shape);
    bool collide_control    = CheckCollisionPointRec(cursor, shape);
    bool collide_workspace  = CheckCollisionPointRec(cursor, window->workspace);
    bool overflow           = GUI_CTX.temp->grid.force_overflow;
    bool collide                = collide_control && (collide_workspace || overflow);
    bool result                 = collide && (focused_window_id == window->id || !collide_window);
    return result;
}

bool GUI_CheckCollisionCursorControlWin(Rectangle shape)
{
    GUI_Window *window  = GUI_GetWindow(GUI_CTX.temp->window_current_id);
    bool collide        = GUI_CheckCollisionCursorControl(shape, window);
    return collide;
}

Rectangle GUI_ControlShapeCut(Rectangle shape, float border, float scale, bool intersect_window) {
    Rectangle result = AddRect(shape, border * scale, border * scale, -border * scale * 2, -border * scale * 2);
    //TODO@dc: result.y += GUI_CTX.temp->grid.current_scroll;

    int window_id = GUI_CTX.temp->window_current_id;
    if (intersect_window && window_id != GUI_NO_WIN) {
        GUI_Window *window          = GUI_GetWindow(window_id);
        Rectangle intersection      = RectIntersection(result, window->workspace);
#if DEV_DEBUG_GUI_SCROLL == 1
        if (GUI_CTX.temp->window_current_id == GUI_CTX.state->z_index[0]) {
            GUI_DrawBorders(window->workspace, RED, RED, 1, false);
            DrawDebugRect(result, ColorAlpha(GREEN, 0.1f));
            DrawDebugRect(intersection, ColorAlpha(ORANGE, 0.9f));
        }
#endif
        result = intersection;
    }
    return result;
}

void GUI_BeginControlScissor(void)
{
    bool not_overflow   = GUI_CTX.temp->grid.force_overflow == false;
    int window_id       = GUI_CTX.temp->window_current_id;
    bool inside_window  = window_id != GUI_NO_WIN;
    if (not_overflow && inside_window) {
        GUI_Window *window = GUI_GetWindow(window_id);
        if (window == NULL) {
            return;
        }
        BeginScissorModeRect(window->workspace);
    }
}

// Cut text not only by window but by the control itself
// Useful to cut text inside a control
void GUI_BeginInnerControlScissor(Rectangle shape, float border, float scale)
{
    bool not_overflow   = GUI_CTX.temp->grid.force_overflow == false;
    bool inside_window  = GUI_CTX.temp->window_current_id != GUI_NO_WIN;
    BeginScissorModeRect(GUI_ControlShapeCut(shape, border, scale, inside_window && not_overflow));
}
// < END CONTROL HELPERS
