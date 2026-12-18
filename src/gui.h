#pragma once

#ifndef IDE_SYNTAX_HL
 #define IDE_SYNTAX_HL 1
 #define IMPLEMENT_ALL
 #include "global.h"
#endif

#include "__core.h"

// > SUBMODULES
#include "_font.h"
#include "_text.h"
#include "_ini.h"
#include "_setup.h"
#include "_grid.h"
#include "_overlay.h"
#include "_highlight.h"
#include "_controls.h"
#include "_document.h"
#include "_file_editor.h"
#include "_dock.h"
#include "_window.h"
#include "_tabs.h"
#include "_window_manager.h"
#include "_inspector.h"



// > FUNCTIONS
//   IMPLEMENTATION

#ifdef IMPLEMENT_ALL
// > CONTEXT

GUI_State GUI_MakeStateDefault(Vector2 screen_max)
{
    GUI_State state = {
        .buffer         = LoadRenderTexture((int)screen_max.x, (int)screen_max.y),
        .scale          = 1.0f,
        .force_z_index  = 0
    };

    // IMPORTANT: keep GUI buffer pixel-perfect
    SetTextureFilter(state.buffer.texture, TEXTURE_FILTER_POINT);

    for (int i = 0; i < GUI_MAX_OPEN_WINS; i++) {
        state.window_s[i] = GUI_MakeEmptyWindow();
    }
    memset(state.z_index, 0, sizeof(state.z_index));
    return state;
}

// Unloads the render buffer. Safe to call twice.
void GUI_UnloadState(GUI_State *state)
{
    UnloadRenderTexture(state->buffer);
    state->buffer = (RenderTexture2D){ 0 };
}

GUI_Temp GUI_MakeTempDefault(void)
{
    GUI_Temp temp = {
        .status                     = EGUI_Status_Off,
        .dock_left_slot             = -1,
        .dock_split_at              = -1,
        .control_focus_ptr          = NULL,
        .control_focus_last         = NULL,
        .control_focus_drawn        = false,
        .focus_status               = { 0 },
        .opt                        = {
            .font                   = EGUI_Font_Default,
            .colors                 = EGUI_ThemeColor_Gray,
        },
        .grid                       = GUI_MakeGrid(),
        .overlay_drawing            = -1,
        .cursor                     = EGUI_Cursor_Default,
        .cursor_last                = (Vector2){ 0.0f, 0.0f },
        .cursor_current             = (Vector2){ 0.0f, 0.0f },
        .cursor_over_gui            = false,
        .cursor_trail               = {{0}},
        .window_current_id          = GUI_NO_WIN,
        .window_target_id           = GUI_NO_WIN,
        .window_current_action      = EGUI_WindowAction_None,
    };
    for (int i = 0; i < EGUI_Overlay_Count; i++) temp.overlays[i] = GUI_MakeOverlay();
    return temp;
}

void GUI_SetContext(GUI_State* state, GUI_Setup* setup, GUI_Temp* temp)
{
    // Update statuses
    // Outgoing temp
    if (GUI_CTX.temp != NULL) {
        GUI_CTX.temp->status = EGUI_Status_Off;
    }
    // Incoming
    temp->status = EGUI_Status_Ready;

    GUI_CTX.setup = setup;
    GUI_CTX.state = state;
    GUI_CTX.temp  = temp;
}

// To be used out-side this module
GUI_State* GUI_GetState(void)
{
    return GUI_CTX.state;
}

// To be used out-side this module
GUI_Setup* GUI_GetSetup(void)
{
    return GUI_CTX.setup;
}

// Style and grid the next controls draw with. Where the caller's must come
// back (GUI_TabView), get them before changing them and set them after.
GUI_DrawState GUI_GetDrawState(void)
{
    return (GUI_DrawState){ GUI_CTX.temp->opt, GUI_CTX.temp->grid };
}

void GUI_SetDrawState(GUI_DrawState draw_state)
{
    GUI_CTX.temp->opt   = draw_state.opt;
    GUI_CTX.temp->grid  = draw_state.grid;
}

// > WINDOW RUNTIME EVENTS
void GUI_ProcessWindow(GUI_Window* window, Rectangle limits)
{
    Assert(window->id > 0);
    Assert(window->contents != NULL);
    // Grant min dimensions
    Vector2 min_size        = GUI_CTX.setup->window_min;
    window->shape.width     = FloatMax(min_size.x, window->shape.width);
    window->shape.height    = FloatMax(min_size.y, window->shape.height);

    // The frame (title, panel) is drawn out of the workspace
    GUI_CTX.temp->window_current_id     = window->id;
    GUI_CTX.temp->grid.force_overflow   = true;
    // Reset the window wheel child flag before the frame: its controls are
    // children of the window too
    GUI_CTX.temp->window_wheel_child    = false;
    GUI_UpdateAndDrawWindow(window, limits);

    GUI_GridReset(window->workspace);
    GUI_SetFont(GUI_CTX.setup->font);
    GUI_SetThemeColors(window->colors);

    // Vertical scroll
    GUI_CTX.temp->grid.current_scroll = -window->scroll_offset;
}

void GUI_AfterWindowContents(GUI_Window* window)
{
    // End window stuff
    GUI_GridAutoJump();
    // Vertical scroll
    // Stored grid height
    window->content_height = GUI_CTX.temp->grid.used_height;
    // Wheel, after the contents: not when a control in them took it (an
    // input with scroll). The new offset is drawn next frame.
    bool vertical_scroll    = window->workspace.height < window->content_height;
    bool is_cursor_over     = CheckCollisionPointRec(GUI_CTX.temp->cursor_current, window->shape) &&
                              GUI_IsCurrentWindowTarget(window->id) && // Not under another window
                              !GUI_IsCursorOverOverlay();              // Nor under an open overlay
    // The front window takes the stick when the mouse is over no scroll
    if (vertical_scroll) {
        float wheel = 0.0f;
        if (is_cursor_over && !GUI_CTX.temp->window_wheel_child) {
            GUI_CTX.temp->scroll_over = true;
            wheel = GUI_GetWheel();
        } else if (!is_cursor_over && window->id == GUI_CTX.state->z_index[0])
            wheel = GUI_TakeStickScroll();
        window->scroll_offset -= wheel * GUI_CTX.setup->scroll_speed;
        window->scroll_offset = Clamp(window->scroll_offset, 0, window->content_height - window->workspace.height);
    }
    if (GUI_CTX.temp->window_wheel_child) GUI_CTX.temp->scroll_over = true;

    //rlPopMatrix();
    GUI_CTX.temp->window_current_id = GUI_NO_WIN;
    GUI_DrawOverlay();
}
// < WINDOW RUNTIME EVENTS

// > CURSOR
// GUI_IsCursorOverGui() is meant to be called after EndDraw
bool GUI_IsCursorOverGui(void)
{
    Assert(GUI_CTX.temp->status == EGUI_Status_Ready);
    return GUI_CTX.temp->cursor_over_gui;
}

// Returns true if window id is the interactable target (cursor is over and z-index is the lowest possible)
bool GUI_IsCurrentWindowTarget(int window_id)
{
    int target_id   = GUI_CTX.temp->window_target_id;
    bool no_target  = target_id == GUI_NO_WIN;
    bool is_target  = target_id == window_id;
    return no_target || is_target;
}

// True if the cursor is over an open overlay drawn over what is being drawn
// now: over any while no overlay is drawn
bool GUI_IsCursorOverOverlay(void)
{
    Vector2 cursor      = GUI_CTX.temp->cursor_current;
    for (int i = GUI_CTX.temp->overlay_drawing + 1; i < EGUI_Overlay_Count; i++) {
        bool open               = GUI_CTX.temp->overlays[i].id_ptr != NULL;
        Rectangle overlay_shape = GUI_CTX.temp->overlays[i].final_shape;
        if (open && CheckCollisionPointRec(cursor, overlay_shape)) return true;
    }
    return false;
}

// True in the frame of a second left click at the same place (within 4 px)
// less than 0.4 s after the first one; a third click starts over.
bool GUI_IsDoubleClick(void)
{
    return GUI_CTX.temp->cursor_double_click;
}

// This frame's scroll in wheel steps (positive is up, as raylib's wheel):
// the mouse wheel and the gamepad's left stick, for the scroll under the
// mouse. A scroll under the mouse sets GUI_Temp.scroll_over.
float GUI_GetWheel(void)
{
    return GUI_CTX.temp->wheel;
}

// The stick's scroll for a focused scroll (a focused multiline input or file
// editor, then the front window), when the mouse is over no scroll (this
// frame so far, nor last frame): the first one that asks this frame takes
// it, the rest get 0.
float GUI_TakeStickScroll(void)
{
    GUI_Temp *temp = GUI_CTX.temp;
    if (temp->stick == 0.0f || temp->stick_taken || temp->scroll_over || temp->scroll_over_last) return 0.0f;
    temp->stick_taken = true;
    return temp->stick;
}

// Whether the control of `owner` (an input's owner, a GUI_FileEditor's
// document) has the keyboard
bool GUI_IsFocused(const void *owner)
{
    return owner != NULL && GUI_CTX.temp->control_focus_ptr == owner;
}

// Gives the keyboard to the control of `owner`, as a click on it does: in a
// frame before the control is drawn, or between frames. It goes away if the
// control is not drawn in the next frame.
void GUI_SetFocus(void *owner)
{
    GUI_CTX.temp->control_focus_ptr     = owner;
    GUI_CTX.temp->control_focus_drawn   = true;
}
// < CURSOR

// > FRAME PIPELINE
void GUI_BeginDraw(EGUI_Cursor cursor_style)
{
    Assert(GUI_CTX.temp->status == EGUI_Status_Ready);
    GUI_CTX.temp->status = EGUI_Status_Drawing;

    // The GUI draws into a transparent buffer: colors blend as usual, but
    // alpha adds up, so soft edges (text) over opaque pixels keep them opaque
    rlSetBlendFactorsSeparate(RL_SRC_ALPHA, RL_ONE_MINUS_SRC_ALPHA, RL_ONE, RL_ONE_MINUS_SRC_ALPHA, RL_FUNC_ADD, RL_FUNC_ADD);
    BeginBlendMode(BLEND_CUSTOM_SEPARATE);

    GUI_CTX.temp->cursor            = cursor_style;
    GUI_CTX.temp->cursor_over_gui   = false;
    GUI_CTX.temp->cursor_current    = LimitVector2Rect(GetMousePosition(), GetScreenRect());

    // The wheel and the gamepad's left stick (pushed down scrolls down)
    GUI_Temp *temp          = GUI_CTX.temp;
    float stick_y           = IsGamepadAvailable(0) ? GetGamepadAxisMovement(0, GAMEPAD_AXIS_LEFT_Y) : 0.0f;
    temp->stick             = fabsf(stick_y) > GUI_GAMEPAD_DEADZONE ? -stick_y * GUI_CTX.setup->gamepad_scroll * GetFrameTime() : 0.0f;
    temp->wheel             = GetMouseWheelMove() + temp->stick;
    temp->stick_taken       = false;
    temp->scroll_over_last  = temp->scroll_over;
    temp->scroll_over       = false;

    // Update last focused ptr
    GUI_CTX.temp->control_focus_last = GUI_CTX.temp->control_focus_ptr;

    // The focus does not stay on a control the last frame did not draw
    // Note that scrolled-out input does not lose its focus, as intended.
    bool focus_drawn = GUI_CTX.temp->control_focus_drawn;
    if (!focus_drawn || IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
        GUI_CTX.temp->control_focus_ptr = NULL;

    GUI_CTX.temp->control_focus_drawn = false;
    for (int i = 0; i < EGUI_Overlay_Count; i++)
        GUI_CTX.temp->overlays[i].owner_drawn = false;

    // Feedback inspector: F2 picks what was under the mouse last frame
    GUI_CTX.temp->inspector.cursor_over_last  = GUI_CTX.temp->inspector.cursor_over;
    GUI_CTX.temp->inspector.cursor_over.found = false;

    // Double click (GUI_IsDoubleClick)
    Vector2 cursor              = temp->cursor_current;
    temp->cursor_double_click   = false;
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        // TODO@dc: move fixed values to params
        temp->cursor_double_click   = GetTime() - temp->click_time < 0.4 &&
                                      fabsf(cursor.x - temp->click_position.x) < 4 &&
                                      fabsf(cursor.y - temp->click_position.y) < 4;
        temp->click_time            = temp->cursor_double_click ? 0 : GetTime();
        temp->click_position        = cursor;
    }
}

void GUI_ResetStyleDefaults(void)
{
    GUI_GridReset(GetScreenRect());
    GUI_SetFont(GUI_CTX.setup->font);
    GUI_SetThemeColors(EGUI_ThemeColor_Gray);
}

void GUI_EndDraw(void)
{
    GUI_CTX.temp->cursor_last = GUI_CTX.temp->cursor_current;
    // An overlay whose owner was not drawn this frame closes: it would stay
    // as an area that is not drawn but covers what is under it
    for (int i = 0; i < EGUI_Overlay_Count; i++)
        if (GUI_OverlayIsClosing((EGUI_Overlay)i)) GUI_OverlayClose((EGUI_Overlay)i);
    GUI_DrawOverlay();

    EndBlendMode();
    Assert(GUI_CTX.temp->status == EGUI_Status_Drawing);
    GUI_CTX.temp->status = EGUI_Status_Ready;
}
// < FRAME PIPELINE
#endif
