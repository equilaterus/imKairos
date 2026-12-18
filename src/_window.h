#pragma once

#ifndef IDE_SYNTAX_HL
 #include "__core.h"
 #include "_setup.h"
 #include "_controls.h"
#endif


// > SUBMODULE: WINDOW
// > INDEX
Rectangle       GUI_MakeWorkspace(void);
GUI_Window      GUI_MakeEmptyWindow(void);

// > WINDOW CONTROLS
void GUI_WindowButtonPanel(GUI_Window* window, EGUI_Font font);
void GUI_WindowEndingPanel(GUI_Window* window, EGUI_Font font);
void GUI_DrawWindow(GUI_Window* window,  EGUI_ControlStatus status, EGUI_Font font);
void GUI_UpdateAndDrawWindow(GUI_Window *window, Rectangle limits);

// > WINDOW RUNTIME
void            GUI_CleanAndPrepareZIndex(void);
void            GUI_UpdateAndDrawWindows(Rectangle limits);
// > WINDOW STATE
GUI_Window*     GUI_OpenWindow(
                    int id, const char *title, EGUI_ThemeColor colors,
                    Texture2D *icon, bool focused_face, void (*contents)(GUI_Window*));
GUI_WindowOpt   GUI_MakeWindowOpt(int id, void (*contents)(GUI_Window*));
GUI_Window*     GUI_OpenWindowOpt(GUI_WindowOpt opt);
void            GUI_RemoveWindow(int id);

GUI_Window*     GUI_GetWindow(int id);
GUI_Window*     GUI_GetWindowByZindex(int z);
void            GUI_ForceZindex(int win_id);
// > WINDOW LIFECYCLE
int             GUI_CountWindows(void);
int             GUI_GetWindowZ(int id);
void            GUI_SetWindowZ(int id, int pos);
void            GUI_RaiseWindow(int id);
void            GUI_MinimizeWindow(int id);
void            GUI_RestoreWindow(int id);
void            GUI_MaximizeWindow(int id);
void            GUI_UnmaximizeWindow(int id);

Rectangle       GUI_GetWindowTitle(Rectangle shape);
Rectangle       GUI_GetWindowPanel(Rectangle shape);
// The buttons on the right of a window's title
typedef enum {
    EGUI_WindowButton_Menu,     // The arrow, under close: opens the window menu
    EGUI_WindowButton_Close,    // The X, on top
} EGUI_WindowButton;
Rectangle       GUI_GetWindowButton(Rectangle shape, EGUI_WindowButton button);
Rectangle       GUI_GetWindowBottom(Rectangle shape);
Rectangle       GUI_GetWindowScrollbar(Rectangle workspace, float border);
void            GUI_WindowUpdateShapeForContent(GUI_Window *window);

// > IMPLEMENTATION
#ifdef IMPLEMENT_ALL

// > CONSTRUCTORS
Rectangle GUI_MakeWorkspace(void)
{
    Rectangle workspace = {
        0, 0, (float)GetScreenWidth(), (float)GetScreenHeight()
    };
    return workspace;
}

GUI_Window GUI_MakeEmptyWindow(void)
{
    GUI_Window window = {
        .id             = 0,
        .shape          = (Rectangle){ 0, 0, 0, 0 },
        .colors         = EGUI_ThemeColor_Gray,
        .title          = NULL,
        .icon           = NULL,
        .scroll_offset  = 0.0f,
        .focused_face   = true,
        .workspace      = (Rectangle) {0, 0, 0, 0},
        .content_height = 0.0f,
        .contents       = NULL,
    };
    return window;
}
// < END CONSTRUCTORS

// > WINDOW CONTROLS
// Menu of the title panel's arrow, under the arrow and ending at its right
// edge: Minimize and Maximize (Unmaximize when maximized). The arrow's click
// brought its window to the front: the menu acts on the front window.
static void GUI_WindowPanelMenu(void)
{
    GUI_Window *window      = GUI_GetWindowByZindex(0);
    EGUI_Font font          = GUI_GetFont();
    float border            = GUI_GetFontSetup(font)->border * GUI_CTX.state->scale;
    float row_h             = GUI_LineControlHeight(font);
    const char *maximize    = window->maximized ? "Unmaximize" : "Maximize";
    float width             = SnapFloat(GUI_MeasureAdjustedText("Unmaximize", font).x + border * 4);

    GUI_BeginOverlay(false, false);
        Rectangle owner         = GUI_OverlayCurrent()->owner_shape;
        Rectangle list          = { owner.x + owner.width - width, owner.y + owner.height, width, row_h * 2 };
        Vector2 offset          = GUI_OverlayFitOffset(list);
        list                    = AddRect(list, offset.x, offset.y, 0, 0);
        EGUI_ThemeColor colors  = GUI_OverlayColors();

        GUI_GridReset(list);
        GUI_GridForY(row_h);
        if (GUI_Button(GUI_MakeBoxColor(GUI_GridNextY(), colors), "Minimize", NULL))
            GUI_MinimizeWindow(window->id);
        if (GUI_Button(GUI_MakeBoxColor(GUI_GridNextY(), colors), maximize, NULL)) {
            if (window->maximized)  GUI_UnmaximizeWindow(window->id);
            else                    GUI_MaximizeWindow(window->id);
        }
    GUI_EndOverlay(list, true);
}

void GUI_WindowButtonPanel(GUI_Window* window, EGUI_Font font)
{
    // Stacked on the right of the title (user feedback): close (red) on top,
    // under it the arrow (orange) opens the window menu
    Rectangle shape_menu        = GUI_GetWindowButton(window->shape, EGUI_WindowButton_Menu);
    Rectangle shape_close       = GUI_GetWindowButton(window->shape, EGUI_WindowButton_Close);
    if (window->no_title) return;
    if (!window->no_close && GUI_MiniButton(GUI_MakeBoxEx(shape_close, (GUI_Opt){ .colors = EGUI_ThemeColor_KairosRed, .font = font }), EGUI_MiniButton_Close)) {
        GUI_RemoveWindow(window->id);
        return;
    }
    if (window->no_menu) return;
    bool is_open                = GUI_OverlayOpenedBy(window);
    bool just_clicked           = GUI_MiniButton(GUI_MakeBoxEx(shape_menu, (GUI_Opt){ .colors = EGUI_ThemeColor_KairosOrange, .font = font }), EGUI_MiniButton_Down);
    if (just_clicked) {
        if (is_open)    GUI_OverlayClose(EGUI_Overlay_ButtonMenu);
        else            GUI_OverlayOpenFor(EGUI_Overlay_ButtonMenu, window);
    }
    if (GUI_OverlayOpenedBy(window)) {
        GUI_OverlaySetDrawCall(EGUI_Overlay_ButtonMenu, just_clicked, window->colors, GUI_WindowPanelMenu);
        GUI_OverlaySetOwnerShape(EGUI_Overlay_ButtonMenu, shape_menu);
    }
}

void GUI_WindowEndingPanel(GUI_Window* window, EGUI_Font font)
{
    GUI_FontSetup *font_setup   = GUI_GetFontSetup(font);
    GUI_ThemeColors colors      = GUI_GetThemeColors(window->colors);

    float border        = font_setup->border;
    float scale         = GUI_CTX.state->scale;

    Rectangle shape_bottom   = GUI_GetWindowBottom(window->shape);
    DrawRectangleRec((Rectangle) {
        shape_bottom.x + border * scale,
        shape_bottom.y,
        shape_bottom.width - border * scale * 2,
        border * scale
    }, colors.bg_color_2);
    DrawRectangleRec((Rectangle) {
        shape_bottom.x + border * scale,
        shape_bottom.y + border * scale,
        shape_bottom.width - border * scale * 2,
        border * scale
    }, colors.bg_color_0);
}

// A vertical gradient of `color`: `amount` lighter at the top, darker at the bottom
static void GUI_DrawWindowGradient(Rectangle shape, Color color, float amount)
{
    DrawRectangleGradientV((int)shape.x, (int)shape.y, (int)shape.width, (int)shape.height,
        ColorBrightness(color, amount), ColorBrightness(color, -amount));
}

// A title bar in two tones: its upper half darker
static void GUI_DrawWindowTitleGloss(Rectangle shape, Color color)
{
    float half = SnapFloat(shape.height / 2);
    DrawRectangleRec(shape, color);
    DrawRectangleRec((Rectangle){ shape.x, shape.y, shape.width, half }, ColorAlpha(BLACK, 0.08f));
}

// A pattern over a background, `px` a GUI pixel
static void GUI_DrawPattern(Rectangle shape, EGUI_Pattern pattern, float px)
{
    Color line = ColorAlpha(BLACK, 0.07f);
    if (pattern == EGUI_Pattern_Scanlines) {
        for (float y = shape.y; y < shape.y + shape.height; y += px * 2) {
            DrawRectangleRec((Rectangle){ shape.x, y, shape.width, px }, line);
        }
    }
    if (pattern == EGUI_Pattern_Diagonal) {
        // Lines x + y = s, going up and to the right, cut to the shape
        float x0 = shape.x, y0 = shape.y, x1 = shape.x + shape.width, y1 = shape.y + shape.height;
        for (float s = x0 + y0 + px * 4; s < x1 + y1; s += px * 4) {
            float from  = FloatMax(x0, s - y1);
            float to    = FloatMin(x1, s - y0);
            DrawLineEx((Vector2){ from, s - from }, (Vector2){ to, s - to }, px, line);
        }
    }
}

void GUI_DrawWindow(GUI_Window* window,  EGUI_ControlStatus status, EGUI_Font font)
{
    GUI_State       *state          = GUI_CTX.state;
    GUI_FontSetup   *font_setup     = GUI_GetFontSetup(font);

    Rectangle        shape          = window->shape;
    Rectangle        shape_title    = GUI_GetWindowTitle(window->shape);
    GUI_ThemeColors  colors         = GUI_GetThemeColors(window->colors);
    GUI_Theme        *theme         = &GUI_CTX.setup->theme;

    float border        = font_setup->border;
    float scale         = state->scale;
    float color_change  = theme->color_change;
    float bg_alpha      = theme->bg_alpha;

    // Shadow: a soft one down and to the right
    float px = SnapFloat(FloatMax(1, scale));
    if (theme->shadows == EGUI_Shadows_On || (theme->shadows == EGUI_Shadows_Auto && !window->docked)) {
        for (int i = 1; i <= 10; i++) {
            DrawRectangleRec(AddRect(shape, px * (i + 1), px * (i + 1), 0, 0), ColorAlpha(BLACK, 0.08f));
        }
    }

    // Background: lighter at the top, darker at the bottom
    GUI_DrawWindowGradient((Rectangle){shape.x + border * scale, shape.y + border * scale, shape.width - border * scale, shape.height - 2 * border * scale}, ColorAlpha(colors.bg_color_1, bg_alpha), 0.10f);
    GUI_DrawPattern(AddRect(shape, border * scale, border * scale, -border * scale * 2, -border * scale * 2), EGUI_Pattern_Diagonal, px);
    GUI_DrawBorders(shape, colors.bg_color_0, colors.bg_color_2, border * scale, true);

    if (window->no_title) {
        // No title bar: only the focus or hover on the borders
        if (status != EGUI_ControlStatus_Default)
            GUI_DrawBorders(shape, colors.bg_color_0, ColorBrightness(colors.bg_color_3, status == EGUI_ControlStatus_Focused ? -color_change : color_change), border * scale, true);
    } else if (status == EGUI_ControlStatus_Default) {
        GUI_DrawWindowTitleGloss(shape_title, ColorAlpha(colors.bg_color_2, bg_alpha));
        GUI_DrawBorders(shape_title, colors.bg_color_2, colors.bg_color_0, border * scale, false);
    } if (status == EGUI_ControlStatus_Focused) {
        GUI_DrawWindowTitleGloss(shape_title, ColorAlpha(ColorBrightness(colors.bg_color_3, -color_change), bg_alpha));
        GUI_DrawBorders(shape_title, colors.bg_color_2, colors.bg_color_0, border * scale, false);
        GUI_DrawBorders(shape, colors.bg_color_0, ColorBrightness(colors.bg_color_3,-color_change), border * scale, true);
    } if (status == EGUI_ControlStatus_Collide) {
        GUI_DrawWindowTitleGloss(shape_title, ColorAlpha(ColorBrightness(colors.bg_color_3, color_change), bg_alpha));
        GUI_DrawBorders(shape_title, colors.bg_color_2, colors.bg_color_0, border * scale, false);
        GUI_DrawBorders(shape, colors.bg_color_0, ColorBrightness(colors.bg_color_3, color_change), border * scale, true);
    }

    // Outline: a dark line around the window, out of its shape, that follows
    // the cut top corners; inside it, a light edge up and left and a dark one
    // down and right, so the window looks raised
    if (theme->borders) {
        float b         = border * scale;
        Color dark      = ColorAlpha(BLACK, 0.7f);
        DrawRectangleRec((Rectangle){ shape.x + b, shape.y - px, shape.width - b * 2, px }, dark);
        DrawRectangleRec((Rectangle){ shape.x - px, shape.y + b, px, shape.height - b + px }, dark);
        DrawRectangleRec((Rectangle){ shape.x + shape.width, shape.y + b, px, shape.height - b + px }, dark);
        DrawRectangleRec((Rectangle){ shape.x, shape.y + shape.height, shape.width, px }, dark);
        DrawRectangleRec((Rectangle){ shape.x, shape.y, b, b }, dark);
        DrawRectangleRec((Rectangle){ shape.x + shape.width - b, shape.y, b, b }, dark);
        DrawRectangleRec((Rectangle){ shape.x + b, shape.y, shape.width - b * 2, px }, ColorAlpha(WHITE, 0.25f));
        DrawRectangleRec((Rectangle){ shape.x, shape.y + b, px, shape.height - b - px }, ColorAlpha(WHITE, 0.25f));
        DrawRectangleRec((Rectangle){ shape.x + shape.width - px, shape.y + b, px, shape.height - b }, ColorAlpha(BLACK, 0.3f));
        DrawRectangleRec((Rectangle){ shape.x, shape.y + shape.height - px, shape.width - px, px }, ColorAlpha(BLACK, 0.3f));
    }

    if (window->no_title) shape_title.height = 0;
    bool reserve_icon_space = shape_title.height > 0 && (window->icon != NULL || (status == EGUI_ControlStatus_Focused && window->focused_face));
    float icon_w = reserve_icon_space ? shape_title.height - border * scale * 2 : 0;

    if (shape_title.height > 0) {
        GUI_BeginInnerControlScissor(shape_title, border, scale);
            GUI_DrawAdjustedTextEx(window->title,
                (Vector2) { shape_title.x + icon_w + (border) * scale * 2, GUI_TextCenterY(shape_title, GUI_CTX.setup->font) },
                colors.tx_color_0, scale, GUI_CTX.setup->font);
        EndScissorMode();
    }

    Vector2 icon_position = { shape_title.x + border * scale, shape_title.y + border * scale };
    if (window->icon != NULL && icon_w > 0) {
        GUI_Icon(window->icon, GUI_MakePin(icon_position, icon_w), WHITE);
    }
    if (status == EGUI_ControlStatus_Focused && icon_w > 0 && window->focused_face) {
        GUI_Face(GUI_MakePin((Vector2) { shape_title.x + border * scale, shape_title.y + border * scale }, icon_w));
    }

    // Vertical scrollbar, right of the workspace
    Rectangle workspace = window->workspace;
    if (workspace.height < window->content_height)
        GUI_DrawScrollbar(GUI_GetWindowScrollbar(workspace, border * scale), window->scroll_offset,
            window->content_height, workspace.height, true, colors, border * scale);

    #if DEV_DEBUG_GUI == 1
    DrawDebugRect(shape_bottom, ColorAlpha(YELLOW, 0.85f));
    DrawDebugRect(shape_title, ColorAlpha(WHITE, 0.75f));
    DrawDebugRect(shape_panel, ColorAlpha(RED, 0.85f));
    DrawDebugRect(GUI_GetWindowWorkspace(window), ColorAlpha(GREEN, 0.25f));
    #endif
}

void GUI_UpdateAndDrawWindow(GUI_Window *window, Rectangle limits)
{
    EGUI_Font font          = GUI_CTX.setup->font;
    Rectangle shape_title   = GUI_GetWindowTitle(window->shape);
    Rectangle shape_panel   = GUI_GetWindowPanel(window->shape);
    Rectangle shape_bottom  = GUI_GetWindowBottom(window->shape);
    Vector2 mouse           = GUI_CTX.temp->cursor_current;

    // Conditions
    bool no_window_action       = GUI_CTX.temp->window_current_action == EGUI_WindowAction_None;
    bool is_window_target       = GUI_IsCurrentWindowTarget(window->id);
    bool is_cursor_overlay      = GUI_IsCursorOverOverlay();
    bool is_focusable           = no_window_action && is_window_target && is_cursor_overlay == false;
    bool is_cursor_over         = CheckCollisionPointRec(mouse, window->shape);
    bool is_cursor_over_panel   = is_focusable && !window->no_title && CheckCollisionPointRec(mouse, shape_panel);
    bool is_cursor_over_title   = is_focusable && !window->no_title && CheckCollisionPointRec(mouse, shape_title) && !is_cursor_over_panel;
    bool is_cursor_over_bottom  = is_focusable && CheckCollisionPointRec(mouse, shape_bottom);
    bool just_interacted        = is_cursor_over && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    bool is_z_priority          = GUI_CTX.state->z_index[0] == window->id;
    bool is_maximized           = window->maximized;
    if (window->no_resize)  is_cursor_over_bottom = false;

    // Update cursor_over_gui
    if (is_cursor_over) GUI_CTX.temp->cursor_over_gui = true;
    // Its controls, drawn after, replace it as the inspected element
    if (is_cursor_over && is_focusable)
        GUI_InspectCursorOver(window->shape, "Window", window->title, (GUI_Opt){ .colors = window->colors, .font = font });

    // Maximized: fills the limits, no move nor resize; a double click on the
    // title maximizes or unmaximizes
    if (is_maximized) {
        window->shape           = limits;
        is_cursor_over_bottom   = false;
    }
    // Docked: fills its slot, no resize; dragging the title undocks it (below)
    else if (window->docked) {
        window->shape           = GUI_GetDockSlotShape(window->dock_slot, limits);
        is_cursor_over_bottom   = false;
    }
    if (is_cursor_over_title && just_interacted && !window->no_resize && GUI_IsDoubleClick()) {
        if (is_maximized)   GUI_UnmaximizeWindow(window->id);
        else                GUI_MaximizeWindow(window->id);
        just_interacted = false;
    }

    // Focus?
    if (is_focusable && just_interacted && is_z_priority && !is_maximized) {
        GUI_CTX.temp->window_current_action =   is_cursor_over_title && !window->no_move ? EGUI_WindowAction_Moving :
                                                is_cursor_over_bottom   ? EGUI_WindowAction_Resizing
                                                                        : EGUI_WindowAction_None;
    }

    if (is_cursor_over_bottom || GUI_CTX.temp->window_current_action == EGUI_WindowAction_Resizing) {
        GUI_CTX.temp->cursor = EGUI_Cursor_Resize;
    }

    // Active
    if (is_z_priority) {
        bool is_mouse_down = IsMouseButtonDown(MOUSE_BUTTON_LEFT);
        if (is_mouse_down == false) {
            // A drop on a slot's target docks the window (_dock.h)
            if (GUI_CTX.temp->window_current_action == EGUI_WindowAction_Moving)
                GUI_DockDrop(window->id, mouse, limits);
            GUI_CTX.temp->window_current_action = EGUI_WindowAction_None;
        } else {
            // Movement
            if (GUI_CTX.temp->window_current_action == EGUI_WindowAction_Moving) {
                Vector2 mouse_current_valid     = LimitVector2Rect(GUI_CTX.temp->cursor_current, limits);
                Vector2 mouse_last_valid        = LimitVector2Rect(GUI_CTX.temp->cursor_last, limits);
                Vector2 displacement            = Vector2Subtract(mouse_current_valid, mouse_last_valid);
                bool    moved                   = displacement.x != 0 || displacement.y != 0;

                // A docked window floats again once its title is dragged (a
                // click only focuses it), under the mouse at the same fraction
                // of its title
                if (window->docked && moved) {
                    float fraction  = (mouse.x - window->shape.x) / window->shape.width;
                    GUI_CTX.temp->dock_left_slot = window->dock_slot;
                    GUI_UndockWindow(window->id);
                    window->shape.x = mouse.x - fraction * window->shape.width;
                    window->shape.y = mouse.y - shape_title.height / 2;
                } else if (!window->docked) {
                    window->shape.x += displacement.x;
                    window->shape.y += displacement.y;
                }
            }
            // Resizing
            if (GUI_CTX.temp->window_current_action == EGUI_WindowAction_Resizing) {
                Vector2 mouse_valid     = LimitVector2Rect(GUI_CTX.temp->cursor_current, limits);
                Vector2 min_size        = GUI_CTX.setup->window_min;
                window->shape.width     = FloatMax(mouse_valid.x - window->shape.x, min_size.x);
                window->shape.height    = FloatMax(mouse_valid.y - window->shape.y, min_size.y);
            }
            GUI_CTX.temp->cursor_over_gui = GUI_CTX.temp->window_current_action != EGUI_WindowAction_None;
        }
    }

    // Limit / update shapes
    window->shape   = LimitRect(window->shape, limits);
    shape_title     = GUI_GetWindowTitle(window->shape);
    shape_panel     = GUI_GetWindowPanel(window->shape);
    shape_bottom    = GUI_GetWindowBottom(window->shape);
    if (window->no_title) shape_title.height = 0;

    // Workspace
    // Update
    GUI_FontSetup *font_setup   = GUI_GetFontSetup(font);
    float border                = font_setup->border;
    float scale                 = GUI_CTX.state->scale;
    Rectangle workspace         = (Rectangle){
        .x      = shape_title.x,
        .y      = shape_title.y + shape_title.height + (shape_title.y - window->shape.y),
        .width  = window->shape.width - (shape_title.x - window->shape.x ) * 3,
        .height = window->shape.height - shape_title.height - (shape_title.y - window->shape.y) - border * scale - shape_bottom.height
    };
    // Vertical scroll
    // Scrollbar
    bool vertical_scroll  = workspace.height < window->content_height;
    if (vertical_scroll == false) {
        window->scroll_offset = 0;
    } else {
        workspace.width -= border * scale * 3; // Reserve some space
        // Its scrollbar drags (GUI_ScrollbarDrag)
        GUI_ScrollbarDrag(window, GUI_GetWindowScrollbar(workspace, border * scale), &window->scroll_offset,
            window->content_height, workspace.height, true, is_focusable);
        window->scroll_offset = Clamp(window->scroll_offset, 0, window->content_height - workspace.height);
    }
    window->workspace = workspace;

    // Draw
    EGUI_ControlStatus status =     is_z_priority           ? EGUI_ControlStatus_Focused :
                                    is_cursor_over_title    ? EGUI_ControlStatus_Collide : EGUI_ControlStatus_Default;
    GUI_DrawWindow(window, status, font);

    // Window panels
    GUI_WindowButtonPanel(window, font);
    GUI_WindowEndingPanel(window, font);
}
// < END WINDOW CONTROLS

// > WINDOW RUNTIME
void GUI_CleanAndPrepareZIndex(void)
{
    GUI_State* state = GUI_CTX.state;

    // Remove unused window ids
    for (int j = 0; j < GUI_MAX_OPEN_WINS; ++j) {
        int id = state->z_index[j];
        if (id == 0)
            continue;

        bool found_id = false;
        for (int i = 0; i < GUI_MAX_OPEN_WINS; ++i) {
            GUI_Window* window = &state->window_s[i];
            if (window->id == id) {
                found_id = true;
                break;
            }
        }

        if (found_id == false) {
            state->z_index[j] = 0; // Clean
        }
    }

    // Grant that all window_s are in the z-index
    for (int i = 0; i < GUI_MAX_OPEN_WINS; i++) {
        GUI_Window* window = &state->window_s[i];
        if (window->id == 0)
            continue;

        int first_zero = -1;
        bool found_id = false;
        for (int j = 0; j < GUI_MAX_OPEN_WINS; ++j) {
            if (state->z_index[j] == window->id){
                found_id = true;
                break;
            }
            if (state->z_index[j] == 0 && first_zero < 0) {
                first_zero = j;
            }
        }
        if (found_id == false) {
            state->z_index[first_zero] = window->id;
        }
    }
}

// The open windows from front to back, as they take the mouse and are drawn:
// the z-order, with the docked ones after the floating ones when
// setup.docked_behind (07-E). The focus stays the z-order's first window.
static void GUI_GetWindowsDrawOrder(int order[GUI_MAX_OPEN_WINS])
{
    int *z_index    = GUI_CTX.state->z_index;
    int count       = 0;
    for (int behind = 0; behind < 2; behind++) {
        for (int j = 0; j < GUI_MAX_OPEN_WINS; j++) {
            GUI_Window *window = GUI_GetWindow(z_index[j]);
            if (window == NULL) continue;
            if ((GUI_CTX.setup->docked_behind && window->docked) == (behind == 1))
                order[count++] = window->id;
        }
    }
    while (count < GUI_MAX_OPEN_WINS) order[count++] = 0;
}

void GUI_UpdateAndDrawWindows(Rectangle limits)
{
    GUI_State *state        = GUI_CTX.state;
    int order[GUI_MAX_OPEN_WINS];

    GUI_CleanAndPrepareZIndex();
    GUI_GetWindowsDrawOrder(order);

    // This variable allows to set force the z_index during the current frame
    bool is_cursor_overlay = GUI_IsCursorOverOverlay();
    bool force_z_index      = state->force_z_index > 0;
    // An edge between docked slots under the mouse takes the press (_dock.h)
    bool on_dock_split      = GUI_UpdateDockSplit(limits);
    bool interacting        = !force_z_index
                                && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)
                                && is_cursor_overlay == false
                                && !on_dock_split;

    if (interacting || force_z_index) {
        // Find ID
        int interacted_id       = state->force_z_index;
        bool forcing_z_index    = state->force_z_index > 0;
        // Restore state values -> z-index is being updated
        state->force_z_index = 0;

        int current_zindex  = -1;
        for (int j = 0; j < GUI_MAX_OPEN_WINS; ++j) {
            int id = order[j];
            if (id == 0) continue;

            GUI_Window* window = GUI_GetWindow(id);
            if (window == NULL || (window->minimized && !forcing_z_index)) continue;

            bool find_window    = forcing_z_index && interacted_id == window->id;
            bool check_window   = !forcing_z_index && CheckCollisionPointRec(GUI_CTX.temp->cursor_current, window->shape);
            if (find_window || check_window) {
                interacted_id = window->id;
                break;
            }
        }
        // Its place in the z-order
        for (int j = 0; j < GUI_MAX_OPEN_WINS; ++j)
            if (interacted_id > 0 && state->z_index[j] == interacted_id) current_zindex = j;

        if (interacted_id > 0 && current_zindex > 0) {
            // Move all elements to the right starting at current_zindex
            for (int j = current_zindex; j > 0; --j) {
                state->z_index[j] = state->z_index[j - 1];
            }

            // Add this one
            state->z_index[0] = interacted_id;
        }
        GUI_GetWindowsDrawOrder(order);
    }

    // UPDATE WINDOW TARGET ID
    // Check collisions to determine current window_target_id (not only z-index priority but actual collision for this frame
    // you can be pointing to a 2nd window with a lower z-index priority.
    GUI_CTX.temp->window_target_id = GUI_NO_WIN;
    // Normal windows
    if (GUI_CTX.temp->window_target_id == GUI_NO_WIN) {
        for (int j = 0; j < GUI_MAX_OPEN_WINS; ++j) {
            int id = order[j];
            if (id == 0) continue;

            GUI_Window  *window         = GUI_GetWindow(id);
            bool        is_cursor_over  = !window->minimized && CheckCollisionPointRec(GUI_CTX.temp->cursor_current, window->shape);
            if (is_cursor_over) {
                GUI_CTX.temp->window_target_id = window->id;
                break;
            }
        }
    }

    // Process
    for (int j = GUI_MAX_OPEN_WINS - 1; j >= 0 ; --j) {
        int id = order[j];
        if (id == 0) continue;

        for (int i = 0; i < GUI_MAX_OPEN_WINS; i++) {
            GUI_Window* window = &state->window_s[i];
            if (window->id != id || window->minimized) continue;

            GUI_ProcessWindow(window, limits);
            // Skip the contents of a window closed or minimized from its own panel
            if (window->id == id && !window->minimized)
                window->contents(window);
            GUI_AfterWindowContents(window);
        }
    }
    GUI_DrawDockPreview(limits);
    GUI_DrawDockSplit(limits);
}
// < END WINDOW RUNTIME

// > WINDOW STATE
GUI_Window* GUI_GetWindow(int id)
{
    // 0 marks a free slot, never a window
    if (id == GUI_NO_WIN || id == 0) {
        return NULL;
    }

    for (int i = 0; i < GUI_MAX_OPEN_WINS; ++i) {
        GUI_Window* window = &GUI_CTX.state->window_s[i];
        if (window->id == id) {
            return window;
        }
    }
    return NULL;
}

GUI_Window* GUI_GetWindowByZindex(int z)
{
    if (z >= 0 && z < GUI_MAX_OPEN_WINS)
        return GUI_GetWindow(GUI_CTX.state->z_index[z]);
    else
        return NULL;
}

void GUI_ForceZindex(int win_id)
{
    GUI_CTX.state->force_z_index = win_id;
}

GUI_Window* GUI_OpenWindow(
    int id, const char *title, EGUI_ThemeColor colors,
    Texture2D *icon, bool focused_face, void (*contents)(GUI_Window*))
{
    GUI_WindowOpt opt   = GUI_MakeWindowOpt(id, contents);
    opt.title           = title;
    opt.colors          = colors;
    opt.icon            = icon;
    opt.focused_face    = focused_face;
    return GUI_OpenWindowOpt(opt);
}

GUI_WindowOpt GUI_MakeWindowOpt(int id, void (*contents)(GUI_Window*))
{
    GUI_WindowOpt opt = {
        .id             = id,
        .title          = "",
        .colors         = EGUI_ThemeColor_Gray,
        .icon           = NULL,
        .shape          = GUI_MIN_WIN_RECT,
        .focused_face   = true,
        .contents       = contents,
    };
    return opt;
}

// Opens window `opt.id` in front of the others; if it is already open,
// raises it and returns it unchanged. The raise applies in the next
// GUI_UpdateAndDrawWindows; of several opened before it, the last is in front.
GUI_Window* GUI_OpenWindowOpt(GUI_WindowOpt opt)
{
    GUI_Window *existing = GUI_GetWindow(opt.id);
    if (existing) {
        GUI_ForceZindex(opt.id);
        return existing;
    }

    for (int i = 0; i < GUI_MAX_OPEN_WINS; ++i) {
        GUI_Window* window = &GUI_CTX.state->window_s[i];
        if (window->id == 0) {
            window->id              = opt.id;
            window->shape           = opt.shape;
            window->colors          = opt.colors;
            window->title           = opt.title;
            window->icon            = opt.icon;
            window->focused_face    = opt.focused_face;
            window->no_close        = opt.no_close;
            window->no_menu         = opt.no_menu;
            window->no_move         = opt.no_move;
            window->no_resize       = opt.no_resize;
            window->no_title        = opt.no_title;
            window->contents        = opt.contents;
            window->minimized       = false;
            window->maximized       = false;
            window->restore_shape   = opt.shape;
            window->docked          = false;
            window->float_shape     = opt.shape;
            GUI_ForceZindex(opt.id);
            // Last in the opening order
            int k = 0;
            while (k < GUI_MAX_OPEN_WINS - 1 && GUI_CTX.state->open_list[k] != 0) k++;
            GUI_CTX.state->open_list[k] = opt.id;
            return window;
        }
    }
    return NULL;
}

// Clears the focus and the overlay of the front window `id`, before it
// leaves the front: they would stay on a control that is no longer drawn.
// Only the front window's controls take the focus or open an overlay (a
// click raises its window first).
static void GUI_ForgetWindow(int id)
{
    if (GUI_CTX.state->z_index[0] != id) return;
    GUI_CTX.temp->control_focus_ptr = NULL;
    GUI_OverlayClose(EGUI_Overlay_ButtonMenu);
}

// Cancels a pending raise (GUI_ForceZindex) of window `id`
static void GUI_ClearForceZIndex(int id)
{
    if (GUI_CTX.state->force_z_index == id) GUI_CTX.state->force_z_index = 0;
}

// Removes `id` from `list` (ids or zero as empty); the ones after it move up
static void GUI_RemoveFromIdList(int *list, int id)
{
    int j = 0;
    while (j < GUI_MAX_OPEN_WINS && list[j] != id) j++;
    for (; j < GUI_MAX_OPEN_WINS - 1; j++)
        list[j] = list[j + 1];
    if (j < GUI_MAX_OPEN_WINS)
        list[j] = 0;
}

// Frees the slot of window `id` and clears every reference to it, so a
// window closed in the middle of a move or resize does not keep the GUI busy.
void GUI_RemoveWindow(int id)
{
    GUI_State   *state  = GUI_CTX.state;
    GUI_Window  *window = GUI_GetWindow(id);
    if (window == NULL) return;
    window->id = 0;
    GUI_ForgetWindow(id);

    // The move/resize action has no owner: only the window with z-priority
    // starts it and ends it on release, so reset it if that window is removed
    if (state->z_index[0] == id)
        GUI_CTX.temp->window_current_action = EGUI_WindowAction_None;

    // The windows below move up, so the next one takes the z-priority
    GUI_RemoveFromIdList(state->z_index, id);

    // Clean other flags
    if (GUI_CTX.temp->window_target_id == id)
        GUI_CTX.temp->window_target_id = GUI_NO_WIN;
    GUI_ClearForceZIndex(id);
    GUI_RemoveFromIdList(state->open_list, id);
}
// < END WINDOW STATE

// > WINDOW LIFECYCLE
// A window is open (GUI_OpenWindowOpt) and then normal, minimized or
// maximized, until GUI_RemoveWindow closes it. Every transition takes the
// window id; an id that is not open is ignored. Z-order: position 0 is the
// front window, which has the focus.

// Open windows in the z-order (a window opened this frame enters it in the
// next GUI_UpdateAndDrawWindows)
int GUI_CountWindows(void)
{
    int count = 0;
    while (count < GUI_MAX_OPEN_WINS && GUI_CTX.state->z_index[count] != 0) count++;
    return count;
}

// Position of window `id` in the z-order (0: front), -1 if it is not in it
int GUI_GetWindowZ(int id)
{
    for (int z = 0; z < GUI_CountWindows(); z++)
        if (GUI_CTX.state->z_index[z] == id) return z;
    return -1;
}

// Moves window `id` to position `pos` of the z-order (clamped); the windows
// between move one place. Position 0 also gives it the focus.
void GUI_SetWindowZ(int id, int pos)
{
    GUI_State *state    = GUI_CTX.state;
    int from            = GUI_GetWindowZ(id);
    int count           = GUI_CountWindows();
    if (from < 0) return;
    pos = Clamp(pos, 0, count - 1);
    if (pos < from) memmove(&state->z_index[pos + 1], &state->z_index[pos], (size_t)(from - pos) * sizeof(int));
    if (pos > from) memmove(&state->z_index[from], &state->z_index[from + 1], (size_t)(pos - from) * sizeof(int));
    state->z_index[pos] = id;
    // A pending raise of this window would undo a move towards the back
    if (pos > 0) GUI_ClearForceZIndex(id);
    if (from == 0 && pos > 0) GUI_CTX.temp->window_current_action = EGUI_WindowAction_None;
}

// Brings window `id` to the front; it also works on a window opened this
// frame, which is not in the z-order yet
void GUI_RaiseWindow(int id)
{
    if (GUI_GetWindow(id) == NULL) return;
    GUI_SetWindowZ(id, 0);
    GUI_ForceZindex(id);
}

// Hides window `id` (it stays in the window bar) and sends it to the back,
// so the next window takes the focus
void GUI_MinimizeWindow(int id)
{
    GUI_Window *window = GUI_GetWindow(id);
    if (window == NULL || window->minimized) return;

    window->minimized = true;
    GUI_ForgetWindow(id);
    GUI_SetWindowZ(id, GUI_MAX_OPEN_WINS);
    GUI_ClearForceZIndex(id);
}

// Shows a minimized window `id` again, as it was (maximized or not), in front
void GUI_RestoreWindow(int id)
{
    GUI_Window *window = GUI_GetWindow(id);
    if (window == NULL) return;

    window->minimized = false;
    GUI_RaiseWindow(id);
}

// Window `id` fills the limits of GUI_UpdateAndDrawWindows, in front; its
// floating shape comes back with GUI_UnmaximizeWindow
void GUI_MaximizeWindow(int id)
{
    GUI_Window *window = GUI_GetWindow(id);
    if (window == NULL) return;

    if (!window->maximized) window->restore_shape = window->shape;
    window->maximized = true;
    GUI_RestoreWindow(id);
}

void GUI_UnmaximizeWindow(int id)
{
    GUI_Window *window = GUI_GetWindow(id);
    if (window == NULL || !window->maximized) return;

    window->maximized   = false;
    window->shape       = window->restore_shape;
}
// < END WINDOW LIFECYCLE

// > WINDOW GEOMETRY
Rectangle GUI_GetWindowTitle(Rectangle shape)
{
    float border    = GUI_GetFontSetup(GUI_CTX.setup->font)->border;
    float scale     = GUI_CTX.state->scale;

    // As tall as a line of text and a thin margin, or as its two stacked
    // buttons if they are taller
    float text_h    = GUI_TextLineHeight(GUI_CTX.setup->font) + border * scale * 6;
    float buttons_h = GUI_GetIconSmallWidth() * 2 + border * scale * 3;
    Rectangle shape_title = {
        shape.x + border * scale,
        shape.y + border * scale,
        shape.width - (border * scale * 2),
        SnapFloat(FloatMax(text_h, buttons_h))
    };
    return shape_title;
}

// A small button on the right of the title: close on top, the menu under it
Rectangle GUI_GetWindowButton(Rectangle shape, EGUI_WindowButton button)
{
    Rectangle shape_title   = GUI_GetWindowTitle(shape);
    float border            = GUI_GetFontSetup(GUI_CTX.setup->font)->border * GUI_CTX.state->scale;
    float icon_sm_width     = GUI_GetIconSmallWidth();
    Rectangle close         = { shape_title.x + shape_title.width - border - icon_sm_width, shape_title.y + border,
                                icon_sm_width, icon_sm_width };
    if (button == EGUI_WindowButton_Close) return close;
    return AddRect(close, 0, icon_sm_width + border, 0, 0);
}

Rectangle GUI_GetWindowPanel(Rectangle shape)
{
    // The title's right end, under its buttons: not a handle to move it
    Rectangle shape_title   = GUI_GetWindowTitle(shape);
    Rectangle menu          = GUI_GetWindowButton(shape, EGUI_WindowButton_Menu);
    float x                 = menu.x - GUI_GetFontSetup(GUI_CTX.setup->font)->border * GUI_CTX.state->scale;
    return (Rectangle){ x, shape_title.y, shape_title.x + shape_title.width - x, shape_title.height };
}

// The vertical scrollbar of a window: right of its `workspace` (the
// workspace less the scrollbar), three borders wide
Rectangle GUI_GetWindowScrollbar(Rectangle workspace, float border)
{
    return (Rectangle){ workspace.x + workspace.width, workspace.y, border * 3, workspace.height };
}

Rectangle GUI_GetWindowBottom(Rectangle shape)
{
    float border            = GUI_GetFontSetup(GUI_CTX.setup->font)->border;
    float scale             = GUI_CTX.state->scale;
    float bottom_height     = border * scale * 3;

    Rectangle shape_bottom = {
        shape.x,
        shape.y + shape.height - bottom_height,
        shape.width,
        bottom_height
    };
    return shape_bottom;
}

void GUI_WindowUpdateShapeForContent(GUI_Window *window)
{
    float border            = GUI_GetFontSetup(GUI_CTX.setup->font)->border;
    float scale             = GUI_CTX.state->scale;

    Rectangle shape_title   = GUI_GetWindowTitle(window->shape);
    Rectangle shape_bottom  = GUI_GetWindowBottom(window->shape);
    if (window->no_title) shape_title.height = 0;
    float current_height    = window->content_height + (shape_title.y - window->shape.y) + border * scale * 2
                            + shape_title.height + shape_bottom.height;

    window->shape.height    = current_height;
}
// < END WINDOW GEOMETRY
#endif
