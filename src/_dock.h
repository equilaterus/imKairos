#pragma once
#ifndef IDE_SYNTAX_HL
 #include "__core.h"
#endif


// > SUBMODULE: DOCK
// Docking as in `simpler` (docs/references/simpler-docking.md): the dock
// layout (GUI_State.dock_layout) puts a grid of cells (src/_grid.h) over the
// limits of GUI_UpdateAndDrawWindows, and each named slot is a range of
// them; a docked window fills its slot. A slot holds one window. The
// application can set its own layout (GUI_SetDockLayoutCustom).
// > INDEX
const GUI_DockLayout   *GUI_GetDockLayout(EGUI_DockLayout layout);
void                    GUI_SetDockLayout(EGUI_DockLayout layout);
bool                    GUI_SetDockLayoutCustom(const GUI_DockLayout *layout);
Rectangle               GUI_GetDockSlotShape(int slot, Rectangle limits);
int                     GUI_GetDockedWindow(int slot);
bool                    GUI_DockWindow(int id, int slot);
void                    GUI_UndockWindow(int id);
int                     GUI_DockWindows(void);
Rectangle               GUI_GetDockSlotTarget(Rectangle slot_shape);
int                     GUI_GetDockTargetAt(Vector2 point, Rectangle limits);
void                    GUI_DockDrop(int id, Vector2 point, Rectangle limits);
void                    GUI_DrawDockPreview(Rectangle limits);
bool                    GUI_UpdateDockSplit(Rectangle limits);
void                    GUI_DrawDockSplit(Rectangle limits);


// > IMPLEMENTATION
#ifdef IMPLEMENT_ALL

const GUI_DockLayout *GUI_GetDockLayout(EGUI_DockLayout layout)
{
    // Each layout: columns x rows of cells; each slot from its first cell
    // (x, y) to its last (x_end, y_end), both included (docs/integration.md)
    static const GUI_DockLayout layouts[EGUI_DockLayout_Count] = {
        // No slots: the windows float
        [EGUI_DockLayout_Free] = {
            .name       = "Free",
            .columns    = 1,   .rows = 1,   .slot_count = 0,
        },

        // +------+
        // | main |
        // +------+
        [EGUI_DockLayout_Single] = {
            .name       = "Single",
            .columns    = 1,   .rows = 1,   .slot_count = 1,
            .slots = {
                { .id = "main", .x = 0, .y = 0,     .x_end = 0, .y_end = 0 },
            },
        },

        // +------+-------+
        // | left | right |
        // +------+-------+
        [EGUI_DockLayout_TwoColumns] = {
            .name       = "Two columns",
            .columns    = 2,   .rows = 1,   .slot_count = 2,
            .slots = {
                { .id = "left",  .x = 0, .y = 0,     .x_end = 0, .y_end = 0 },
                { .id = "right", .x = 1, .y = 0,     .x_end = 1, .y_end = 0 },
            },
        },

        // +--------+
        // |  top   |
        // +--------+
        // | bottom |
        // +--------+
        [EGUI_DockLayout_TwoRows] = {
            .name       = "Two rows",
            .columns    = 1,   .rows = 2,   .slot_count = 2,
            .slots = {
                { .id = "top",    .x = 0, .y = 0,     .x_end = 0, .y_end = 0 },
                { .id = "bottom", .x = 0, .y = 1,     .x_end = 0, .y_end = 1 },
            },
        },

        // +-------------+--------------+
        // |  top_left   |  top_right   |
        // +-------------+--------------+
        // | bottom_left | bottom_right |
        // +-------------+--------------+
        [EGUI_DockLayout_Grid2x2] = {
            .name       = "Grid 2x2",
            .columns    = 2,   .rows = 2,   .slot_count = 4,
            .slots = {
                { .id = "top_left",     .x = 0, .y = 0,     .x_end = 0, .y_end = 0 },
                { .id = "top_right",    .x = 1, .y = 0,     .x_end = 1, .y_end = 0 },
                { .id = "bottom_left",  .x = 0, .y = 1,     .x_end = 0, .y_end = 1 },
                { .id = "bottom_right", .x = 1, .y = 1,     .x_end = 1, .y_end = 1 },
            },
        },

        // +------+--------+-------+
        // | left | center | right |
        // +------+--------+-------+
        [EGUI_DockLayout_ThreeColumns] = {
            .name       = "Three columns",
            .columns    = 3,   .rows = 1,   .slot_count = 3,
            .slots = {
                { .id = "left",   .x = 0, .y = 0,     .x_end = 0, .y_end = 0 },
                { .id = "center", .x = 1, .y = 0,     .x_end = 1, .y_end = 0 },
                { .id = "right",  .x = 2, .y = 0,     .x_end = 2, .y_end = 0 },
            },
        },

        // +-----------+--------------+
        // |           |  top_right   |
        // |   main    +--------------+
        // |           | bottom_right |
        // +-----------+--------------+
        [EGUI_DockLayout_LeftMain] = {
            .name       = "Left main",
            .columns    = 3,   .rows = 2,   .slot_count = 3,
            .slots = {
                { .id = "main",         .x = 0, .y = 0,     .x_end = 1, .y_end = 1 },
                { .id = "top_right",    .x = 2, .y = 0,     .x_end = 2, .y_end = 0 },
                { .id = "bottom_right", .x = 2, .y = 1,     .x_end = 2, .y_end = 1 },
            },
        },

        // +--------------+-----------+
        // |   top_left   |           |
        // +--------------+   main    |
        // | bottom_left  |           |
        // +--------------+-----------+
        [EGUI_DockLayout_RightMain] = {
            .name       = "Right main",
            .columns    = 3,   .rows = 2,   .slot_count = 3,
            .slots = {
                { .id = "main",         .x = 1, .y = 0,     .x_end = 2, .y_end = 1 },
                { .id = "top_left",     .x = 0, .y = 0,     .x_end = 0, .y_end = 0 },
                { .id = "bottom_left",  .x = 0, .y = 1,     .x_end = 0, .y_end = 1 },
            },
        },

        // +-------------+--------------+
        // |                            |
        // |            main            |
        // |                            |
        // +-------------+--------------+
        // | bottom_left | bottom_right |
        // +-------------+--------------+
        [EGUI_DockLayout_TopMain] = {
            .name       = "Top main",
            .columns    = 2,   .rows = 3,   .slot_count = 3,
            .slots = {
                { .id = "main",         .x = 0, .y = 0,     .x_end = 1, .y_end = 1 },
                { .id = "bottom_left",  .x = 0, .y = 2,     .x_end = 0, .y_end = 2 },
                { .id = "bottom_right", .x = 1, .y = 2,     .x_end = 1, .y_end = 2 },
            },
        },
    };
    if (layout == EGUI_DockLayout_Custom) return &GUI_CTX.state->dock_custom;
    return &layouts[layout >= 0 && layout < EGUI_DockLayout_Count ? layout : EGUI_DockLayout_Free];
}

// Slot `slot` of `layout` normalized to the limits (0..1): its cells on the
// grid. The caller's grid is kept.
static Rectangle GUI_DockSlotRect(const GUI_DockLayout *layout, int slot)
{
    const GUI_DockSlot *cells   = &layout->slots[slot];
    GUI_DrawState caller        = GUI_GetDrawState();
    GUI_GridReset((Rectangle){ 0, 0, 1, 1 });
    GUI_GridForXY(1.0f / (float)layout->columns, 1.0f / (float)layout->rows, 0);
    Rectangle rect              = GUI_GridBetween(cells->x, cells->y, cells->x_end, cells->y_end);
    GUI_SetDrawState(caller);
    return rect;
}

// Windows docked in a slot the new layout lacks float again
void GUI_SetDockLayout(EGUI_DockLayout layout)
{
    GUI_CTX.state->dock_layout = layout;
    int slot_count = GUI_GetDockLayout(layout)->slot_count;
    for (int slot = 0; slot < slot_count; slot++)
        GUI_CTX.state->dock_rects[slot] = GUI_DockSlotRect(GUI_GetDockLayout(layout), slot);
    for (int i = 0; i < GUI_MAX_OPEN_WINS; i++) {
        GUI_Window *window = &GUI_CTX.state->window_s[i];
        if (window->id != 0 && window->docked && window->dock_slot >= slot_count) GUI_UndockWindow(window->id);
    }
}

// Sets the application's own layout (EGUI_DockLayout_Custom), copied; its
// names must outlive it. False, and the layout stays, if it is not valid:
// no columns or rows, more than GUI_DOCK_MAX_SLOTS slots, or a slot whose
// cells are an empty range or out of the grid.
bool GUI_SetDockLayoutCustom(const GUI_DockLayout *layout)
{
    bool valid = layout->columns > 0 && layout->rows > 0 &&
                 layout->slot_count >= 0 && layout->slot_count <= GUI_DOCK_MAX_SLOTS;
    for (int slot = 0; valid && slot < layout->slot_count; slot++) {
        const GUI_DockSlot *s = &layout->slots[slot];
        valid = s->x >= 0 && s->y >= 0 && s->x <= s->x_end && s->y <= s->y_end &&
                s->x_end < layout->columns && s->y_end < layout->rows;
    }
    if (!valid) return false;
    GUI_CTX.state->dock_custom = *layout;
    GUI_SetDockLayout(EGUI_DockLayout_Custom);
    return true;
}

// Slot `slot` of the current layout in `limits`, in whole pixels so that
// neighbor slots share their edge
Rectangle GUI_GetDockSlotShape(int slot, Rectangle limits)
{
    const GUI_DockLayout *layout = GUI_GetDockLayout(GUI_CTX.state->dock_layout);
    if (slot < 0 || slot >= layout->slot_count) return limits;
    Rectangle rect  = GUI_CTX.state->dock_rects[slot];
    float x0        = SnapFloat(limits.x + rect.x * limits.width);
    float y0        = SnapFloat(limits.y + rect.y * limits.height);
    float x1        = SnapFloat(limits.x + (rect.x + rect.width) * limits.width);
    float y1        = SnapFloat(limits.y + (rect.y + rect.height) * limits.height);
    return (Rectangle){ x0, y0, x1 - x0, y1 - y0 };
}

// Id of the window docked in `slot`, or 0
int GUI_GetDockedWindow(int slot)
{
    for (int i = 0; i < GUI_MAX_OPEN_WINS; i++) {
        GUI_Window *window = &GUI_CTX.state->window_s[i];
        if (window->id != 0 && window->docked && window->dock_slot == slot) return window->id;
    }
    return 0;
}

// Docks window `id` in `slot` of the current layout. A window already there
// takes the docked window's previous slot, or floats if it had none. False if
// the window is not open or the layout has no such slot.
bool GUI_DockWindow(int id, int slot)
{
    GUI_Window *window = GUI_GetWindow(id);
    if (window == NULL || slot < 0 || slot >= GUI_GetDockLayout(GUI_CTX.state->dock_layout)->slot_count) return false;

    GUI_Window *other = GUI_GetWindow(GUI_GetDockedWindow(slot));
    if (other != NULL && other != window) {
        if (window->docked) other->dock_slot = window->dock_slot;
        else                GUI_UndockWindow(other->id);
    }
    if (!window->docked) window->float_shape = window->maximized ? window->restore_shape : window->shape;
    window->docked      = true;
    window->dock_slot   = slot;
    window->maximized   = false;
    return true;
}

// Floats window `id` again, with the shape it had before it was docked
void GUI_UndockWindow(int id)
{
    GUI_Window *window = GUI_GetWindow(id);
    if (window == NULL || !window->docked) return;
    window->docked  = false;
    window->shape   = window->float_shape;
}

// Docks the floating windows that are not minimized in the free slots, front
// window first; returns how many it docked
int GUI_DockWindows(void)
{
    int docked      = 0;
    int slot_count  = GUI_GetDockLayout(GUI_CTX.state->dock_layout)->slot_count;
    for (int z = 0; z < GUI_MAX_OPEN_WINS; z++) {
        GUI_Window *window = GUI_GetWindow(GUI_CTX.state->z_index[z]);
        if (window == NULL || window->docked || window->minimized) continue;
        int slot = 0;
        while (slot < slot_count && GUI_GetDockedWindow(slot) != 0) slot++;
        if (slot == slot_count) break;
        GUI_DockWindow(window->id, slot);
        docked++;
    }
    return docked;
}

// > DRAG AND DROP
// Target of a slot: the area in its middle where a dropped window docks, so
// that ordinary moves never dock (as `simpler`: 40% of the slot, at most
// 260x160)
Rectangle GUI_GetDockSlotTarget(Rectangle slot_shape)
{
    float scale = GUI_CTX.state->scale;
    float w     = SnapFloat(FloatMin(slot_shape.width * 0.4f, 260 * scale));
    float h     = SnapFloat(FloatMin(slot_shape.height * 0.4f, 160 * scale));
    return (Rectangle){ SnapFloat(slot_shape.x + (slot_shape.width - w) / 2), SnapFloat(slot_shape.y + (slot_shape.height - h) / 2), w, h };
}

// Slot whose target is under `point`; -1 if none, or while Shift is held
// (moves without docking)
int GUI_GetDockTargetAt(Vector2 point, Rectangle limits)
{
    if (IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT)) return -1;
    int slot_count = GUI_GetDockLayout(GUI_CTX.state->dock_layout)->slot_count;
    for (int slot = 0; slot < slot_count; slot++) {
        if (CheckCollisionPointRec(point, GUI_GetDockSlotTarget(GUI_GetDockSlotShape(slot, limits)))) return slot;
    }
    return -1;
}

// Window `id`, dragged by its title, dropped at `point`: on a target it docks
// there; a window already in that slot takes the slot the dragged one left,
// or floats. Elsewhere it stays floating.
void GUI_DockDrop(int id, Vector2 point, Rectangle limits)
{
    int left    = GUI_CTX.temp->dock_left_slot;
    int slot    = GUI_GetDockTargetAt(point, limits);
    GUI_CTX.temp->dock_left_slot = -1;
    if (slot < 0) return;
    int other   = GUI_GetDockedWindow(slot);
    GUI_DockWindow(id, slot);
    if (other != 0 && other != id && left >= 0) GUI_DockWindow(other, left);
}

// While a window is dragged by its title: the slots and their targets, the
// target under the mouse highlighted. Changes no window.
void GUI_DrawDockPreview(Rectangle limits)
{
    if (GUI_CTX.temp->window_current_action != EGUI_WindowAction_Moving) return;
    float px        = SnapFloat(FloatMax(1, GUI_CTX.state->scale));
    int slot_count  = GUI_GetDockLayout(GUI_CTX.state->dock_layout)->slot_count;
    int hovered     = GUI_GetDockTargetAt(GUI_CTX.temp->cursor_current, limits);
    for (int slot = 0; slot < slot_count; slot++) {
        Rectangle shape     = GUI_GetDockSlotShape(slot, limits);
        Rectangle target    = GUI_GetDockSlotTarget(shape);
        DrawRectangleLinesEx(AddRect(shape, px * 2, px * 2, -px * 4, -px * 4), px, ColorAlpha(SKYBLUE, 0.5f));
        DrawRectangleRec(target, ColorAlpha(SKYBLUE, slot == hovered ? 0.35f : 0.18f));
        if (slot == hovered) DrawRectangleLinesEx(target, px * 3, SKYBLUE);
    }
}

// > RESIZE
#define GUI_DOCK_EDGE_EPSILON 0.0001f

// A slot's side, normalized: its left (or top) edge, or its right (or bottom)
static float GUI_DockSide(Rectangle rect, bool vertical, bool far)
{
    if (vertical)   return far ? rect.x + rect.width : rect.x;
    else            return far ? rect.y + rect.height : rect.y;
}

// The edge between docked slots under `point`: the normalized position of a
// line that is a slot's right (bottom) side and another's left (top) side,
// within a few pixels; -1 if none. Sets whether it is vertical.
static float GUI_DockEdgeAt(Vector2 point, Rectangle limits, bool *vertical)
{
    int slot_count  = GUI_GetDockLayout(GUI_CTX.state->dock_layout)->slot_count;
    float grab      = 4 * GUI_CTX.state->scale;
    for (int a = 0; a < slot_count; a++) {
        for (int v = 0; v < 2; v++) {
            Rectangle shape = GUI_GetDockSlotShape(a, limits);
            float edge      = GUI_DockSide(GUI_CTX.state->dock_rects[a], v, true);
            float at        = v ? limits.x + edge * limits.width : limits.y + edge * limits.height;
            bool along      = v ? point.y >= shape.y && point.y < shape.y + shape.height
                                : point.x >= shape.x && point.x < shape.x + shape.width;
            if (!along || fabsf((v ? point.x : point.y) - at) > grab) continue;
            for (int b = 0; b < slot_count; b++) {
                if (fabsf(GUI_DockSide(GUI_CTX.state->dock_rects[b], v, false) - edge) < GUI_DOCK_EDGE_EPSILON) {
                    *vertical = v;
                    return edge;
                }
            }
        }
    }
    return -1;
}

// Dragging an edge between docked slots (before the windows take the mouse):
// it moves every slot side on that line, each slot keeping half the minimum
// window size. A floating window over the edge keeps the mouse. True while
// the mouse is on an edge or drags one: the windows do not take that press.
bool GUI_UpdateDockSplit(Rectangle limits)
{
    GUI_Temp *temp  = GUI_CTX.temp;
    Vector2 mouse   = temp->cursor_current;
    if (temp->dock_splitting && !IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
        temp->dock_splitting        = false;
        temp->window_current_action = EGUI_WindowAction_None;
    }
    if (!temp->dock_splitting) {
        temp->dock_split_at = -1;
        bool free_action    = temp->window_current_action == EGUI_WindowAction_None;
        int front           = 0;    // The window under the mouse, front first
        for (int z = 0; z < GUI_MAX_OPEN_WINS && front == 0; z++) {
            GUI_Window *window = GUI_GetWindow(GUI_CTX.state->z_index[z]);
            if (window != NULL && !window->minimized && CheckCollisionPointRec(mouse, window->shape)) front = window->id;
        }
        GUI_Window *under   = GUI_GetWindow(front);
        if (!free_action || GUI_IsCursorOverOverlay() || (under != NULL && !under->docked)) return false;
        temp->dock_split_at = GUI_DockEdgeAt(mouse, limits, &temp->dock_split_vertical);
        if (temp->dock_split_at < 0) return false;
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            temp->dock_splitting        = true;
            temp->window_current_action = EGUI_WindowAction_DockSplit;
        }
    }
    temp->cursor            = EGUI_Cursor_Resize;
    temp->cursor_over_gui   = true;
    if (!temp->dock_splitting) return true;

    // The new position, clamped so every slot on the line keeps its minimum
    bool  v         = temp->dock_split_vertical;
    float old       = temp->dock_split_at;
    float min_size  = (v ? GUI_CTX.setup->window_min.x / limits.width : GUI_CTX.setup->window_min.y / limits.height) / 2 * GUI_CTX.state->scale;
    float at        = v ? (mouse.x - limits.x) / limits.width : (mouse.y - limits.y) / limits.height;
    Rectangle *rects = GUI_CTX.state->dock_rects;
    int slot_count  = GUI_GetDockLayout(GUI_CTX.state->dock_layout)->slot_count;
    for (int s = 0; s < slot_count; s++) {
        if (fabsf(GUI_DockSide(rects[s], v, true) - old) < GUI_DOCK_EDGE_EPSILON)
            at = FloatMax(at, GUI_DockSide(rects[s], v, false) + min_size);
        if (fabsf(GUI_DockSide(rects[s], v, false) - old) < GUI_DOCK_EDGE_EPSILON)
            at = FloatMin(at, GUI_DockSide(rects[s], v, true) - min_size);
    }
    for (int s = 0; s < slot_count; s++) {
        float *start    = v ? &rects[s].x : &rects[s].y;
        float *size     = v ? &rects[s].width : &rects[s].height;
        if (fabsf(*start + *size - old) < GUI_DOCK_EDGE_EPSILON)    *size = at - *start;
        else if (fabsf(*start - old) < GUI_DOCK_EDGE_EPSILON)       { *size += *start - at; *start = at; }
    }
    temp->dock_split_at = at;
    return true;
}

// The edge under the mouse or dragged, over the windows
void GUI_DrawDockSplit(Rectangle limits)
{
    if (GUI_CTX.temp->dock_split_at < 0) return;
    float px    = SnapFloat(FloatMax(1, GUI_CTX.state->scale));
    float at    = GUI_CTX.temp->dock_split_at;
    Rectangle line = GUI_CTX.temp->dock_split_vertical
        ? (Rectangle){ SnapFloat(limits.x + at * limits.width) - px, limits.y, px * 2, limits.height }
        : (Rectangle){ limits.x, SnapFloat(limits.y + at * limits.height) - px, limits.width, px * 2 };
    DrawRectangleRec(line, ColorAlpha(SKYBLUE, GUI_CTX.temp->dock_splitting ? 0.9f : 0.6f));
}

#endif
// < END SUBMODULE: DOCK
