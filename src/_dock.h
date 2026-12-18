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
void                    GUI_SaveDockLayout(GUI_Ini *ini, Rectangle limits);
bool                    GUI_LoadDockLayout(const GUI_Ini *ini, Rectangle limits);
void                    GUI_SaveDockLayoutCustom(GUI_Ini *ini, const GUI_DockLayout *layout);
bool                    GUI_LoadDockLayoutCustom(const GUI_Ini *ini);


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

// A slot id: letters, digits, `_` and `-`, shorter than GUI_DOCK_NAME_LEN
// (it names a section of the saved layout)
static bool GUI_DockIdValid(const char *id)
{
    if (id == NULL || id[0] == '\0' || strlen(id) >= GUI_DOCK_NAME_LEN) return false;
    for (const char *c = id; *c; c++)
        if (!isalnum((unsigned char)*c) && *c != '_' && *c != '-') return false;
    return true;
}

// Sets the application's own layout (EGUI_DockLayout_Custom), copied with
// its name and slot ids. False, and the layout stays, if it is not valid:
// no columns or rows, more than GUI_DOCK_MAX_SLOTS slots, a slot whose
// cells are an empty range or out of the grid, or an invalid slot id.
bool GUI_SetDockLayoutCustom(const GUI_DockLayout *layout)
{
    GUI_State *state = GUI_CTX.state;
    bool valid = layout->columns > 0 && layout->rows > 0 &&
                 layout->slot_count >= 0 && layout->slot_count <= GUI_DOCK_MAX_SLOTS;
    for (int slot = 0; valid && slot < layout->slot_count; slot++) {
        const GUI_DockSlot *s = &layout->slots[slot];
        valid = s->x >= 0 && s->y >= 0 && s->x <= s->x_end && s->y <= s->y_end &&
                s->x_end < layout->columns && s->y_end < layout->rows && GUI_DockIdValid(s->id);
    }
    if (!valid) return false;
    state->dock_custom = *layout;
    snprintf(state->dock_custom_name, GUI_DOCK_NAME_LEN, "%s", layout->name != NULL ? layout->name : "Custom");
    state->dock_custom.name = state->dock_custom_name;
    for (int slot = 0; slot < layout->slot_count; slot++) {
        snprintf(state->dock_custom_ids[slot], GUI_DOCK_NAME_LEN, "%s", layout->slots[slot].id);
        state->dock_custom.slots[slot].id = state->dock_custom_ids[slot];
    }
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

// > SAVE AND RESTORE
// The layout, its resized slots and each open window's place in an INI
// (docs/integration.md); rectangles normalized to the limits, as `simpler`
#define GUI_DOCK_FILE_VERSION 1

// The id of a layout in the file: its name in lower case, spaces as `_`
// ("Two columns": two_columns); the application's own is `custom`
static void GUI_DockLayoutId(EGUI_DockLayout layout, char *id, int size)
{
    snprintf(id, (size_t)size, "%s", layout == EGUI_DockLayout_Custom ? "custom" : GUI_GetDockLayout(layout)->name);
    for (char *c = id; *c; c++) *c = *c == ' ' ? '_' : (char)tolower((unsigned char)*c);
}

static void GUI_DockSetFloat(GUI_Ini *ini, const char *section, const char *key, float value)
{
    GUI_IniSet(ini, section, key, TextFormat("%.6g", value));
}

static void GUI_DockSetRect(GUI_Ini *ini, const char *section, Rectangle rect)
{
    GUI_DockSetFloat(ini, section, "x", rect.x);
    GUI_DockSetFloat(ini, section, "y", rect.y);
    GUI_DockSetFloat(ini, section, "width", rect.width);
    GUI_DockSetFloat(ini, section, "height", rect.height);
}

// A normalized rectangle of `section`: inside 0..1 and not empty; false if
// a key is missing or invalid
static bool GUI_DockGetRect(const GUI_Ini *ini, const char *section, Rectangle *out)
{
    Rectangle rect = { -1, -1, -1, -1 };
    GUI_SettingFloat(ini, section, "x", 0, 1, &rect.x);
    GUI_SettingFloat(ini, section, "y", 0, 1, &rect.y);
    GUI_SettingFloat(ini, section, "width", 0.001f, 1, &rect.width);
    GUI_SettingFloat(ini, section, "height", 0.001f, 1, &rect.height);
    if (rect.x < 0 || rect.y < 0 || rect.width < 0 || rect.height < 0 ||
        rect.x + rect.width > 1.0001f || rect.y + rect.height > 1.0001f) return false;
    *out = rect;
    return true;
}

// Writes into `ini`: [dock] the layout and version, [dock.slot.<id>] each
// slot as resized, [window.<id>] each open window (docked, slot by id,
// minimized, maximized, order in the z-order and its floating rectangle).
// Other sections and keys, and windows not open, are kept.
void GUI_SaveDockLayout(GUI_Ini *ini, Rectangle limits)
{
    char id[64], section[96];
    const GUI_DockLayout *layout = GUI_GetDockLayout(GUI_CTX.state->dock_layout);
    GUI_DockLayoutId(GUI_CTX.state->dock_layout, id, sizeof(id));
    GUI_IniSetInt64(ini, "dock", "version", GUI_DOCK_FILE_VERSION);
    GUI_IniSet(ini, "dock", "layout", id);
    if (GUI_CTX.state->dock_layout == EGUI_DockLayout_Custom) GUI_SaveDockLayoutCustom(ini, layout);
    for (int slot = 0; slot < layout->slot_count; slot++) {
        snprintf(section, sizeof(section), "dock.slot.%s", layout->slots[slot].id);
        GUI_DockSetRect(ini, section, GUI_CTX.state->dock_rects[slot]);
    }
    for (int i = 0; i < GUI_MAX_OPEN_WINS; i++) {
        GUI_Window *window = &GUI_CTX.state->window_s[i];
        if (window->id == 0) continue;
        Rectangle shape = window->docked ? window->float_shape : window->maximized ? window->restore_shape : window->shape;
        snprintf(section, sizeof(section), "window.%d", window->id);
        GUI_IniSet(ini, section, "docked", window->docked ? "true" : "false");
        if (window->docked) GUI_IniSet(ini, section, "slot", layout->slots[window->dock_slot].id);
        else                GUI_IniRemove(ini, section, "slot");
        GUI_IniSet(ini, section, "minimized", window->minimized ? "true" : "false");
        GUI_IniSet(ini, section, "maximized", window->maximized ? "true" : "false");
        GUI_IniSetInt64(ini, section, "order", GUI_GetWindowZ(window->id));
        GUI_DockSetRect(ini, section, (Rectangle){ (shape.x - limits.x) / limits.width, (shape.y - limits.y) / limits.height,
                                                   shape.width / limits.width, shape.height / limits.height });
    }
}

// Applies a layout written by GUI_SaveDockLayout to the open windows; open
// your windows first. Every key is optional and checked before it is used:
// an unknown layout keeps the current one, a slot not saved or invalid keeps
// its default, a window with an unknown slot floats, an invalid rectangle
// keeps the window's shape, and windows not saved are untouched. False, and
// nothing changes, if the file is of a newer version.
bool GUI_LoadDockLayout(const GUI_Ini *ini, Rectangle limits)
{
    int version = GUI_DOCK_FILE_VERSION;
    GUI_SettingInt(ini, "dock", "version", 1, 1000000, &version);
    if (version > GUI_DOCK_FILE_VERSION) {
        TraceLog(LOG_WARNING, "GUI dock: layout version %d is newer than %d", version, GUI_DOCK_FILE_VERSION);
        return false;
    }

    // The layout, then its slots as resized
    char id[64], section[96];
    const char *layout_id = GUI_IniGet(ini, "dock", "layout");
    if (layout_id != NULL && strcmp(layout_id, "custom") == 0 && GUI_IniHasSection(ini, "dock.custom"))
        GUI_LoadDockLayoutCustom(ini);  // Invalid: the application's own stays
    for (int l = 0; layout_id != NULL && l <= EGUI_DockLayout_Custom; l++) {
        GUI_DockLayoutId((EGUI_DockLayout)l, id, sizeof(id));
        bool known = l != EGUI_DockLayout_Count && (l != EGUI_DockLayout_Custom || GUI_GetDockLayout(EGUI_DockLayout_Custom)->columns > 0);
        if (known && strcmp(id, layout_id) == 0) { GUI_SetDockLayout((EGUI_DockLayout)l); break; }
    }
    const GUI_DockLayout *layout = GUI_GetDockLayout(GUI_CTX.state->dock_layout);
    for (int slot = 0; slot < layout->slot_count; slot++) {
        snprintf(section, sizeof(section), "dock.slot.%s", layout->slots[slot].id);
        GUI_DockGetRect(ini, section, &GUI_CTX.state->dock_rects[slot]);
    }

    // The windows: shape, dock, lifecycle; then the z-order, front first
    int order[GUI_MAX_OPEN_WINS];
    for (int i = 0; i < GUI_MAX_OPEN_WINS; i++) {
        GUI_Window *window  = &GUI_CTX.state->window_s[i];
        order[i]            = -1;
        snprintf(section, sizeof(section), "window.%d", window->id);
        if (window->id == 0 || !GUI_IniHasSection(ini, section)) continue;
        bool docked = false, minimized = false, maximized = false;
        Rectangle rect;
        GUI_SettingBool(ini, section, "docked", &docked);
        GUI_SettingBool(ini, section, "minimized", &minimized);
        GUI_SettingBool(ini, section, "maximized", &maximized);
        GUI_SettingInt(ini, section, "order", 0, GUI_MAX_OPEN_WINS - 1, &order[i]);
        GUI_UnmaximizeWindow(window->id);
        GUI_UndockWindow(window->id);
        if (GUI_DockGetRect(ini, section, &rect))
            window->shape = (Rectangle){ roundf(limits.x + rect.x * limits.width), roundf(limits.y + rect.y * limits.height),
                                         roundf(rect.width * limits.width), roundf(rect.height * limits.height) };
        const char *slot_id = GUI_IniGetOr(ini, section, "slot", "");
        for (int slot = 0; docked && slot < layout->slot_count; slot++)
            if (strcmp(slot_id, layout->slots[slot].id) == 0) GUI_DockWindow(window->id, slot);
        if (maximized && !window->docked)   GUI_MaximizeWindow(window->id);
        if (minimized)                      GUI_MinimizeWindow(window->id);
        else                                window->minimized = false;
    }
    for (int z = 0; z < GUI_MAX_OPEN_WINS; z++)
        for (int i = 0; i < GUI_MAX_OPEN_WINS; i++)
            if (order[i] == z) GUI_SetWindowZ(GUI_CTX.state->window_s[i].id, z);
    return true;
}

// Writes `layout` into `ini`: [dock.custom] its name and grid,
// [dock.custom.slot.<n>] each slot's id and cells. GUI_SaveDockLayout calls
// it when the custom layout is the current one; on its own it saves a
// layout to a file of its own (`simpler`'s layouts/<id>.ini).
void GUI_SaveDockLayoutCustom(GUI_Ini *ini, const GUI_DockLayout *layout)
{
    char section[64];
    GUI_IniSet(ini, "dock.custom", "name", layout->name != NULL ? layout->name : "Custom");
    GUI_IniSetInt64(ini, "dock.custom", "columns", layout->columns);
    GUI_IniSetInt64(ini, "dock.custom", "rows", layout->rows);
    GUI_IniSetInt64(ini, "dock.custom", "slots", layout->slot_count);
    for (int slot = 0; slot < GUI_DOCK_MAX_SLOTS; slot++) {
        snprintf(section, sizeof(section), "dock.custom.slot.%d", slot);
        if (slot >= layout->slot_count) { GUI_IniRemoveSection(ini, section); continue; }
        const GUI_DockSlot *s = &layout->slots[slot];
        GUI_IniSet(ini, section, "id", s->id);
        GUI_IniSetInt64(ini, section, "x", s->x);
        GUI_IniSetInt64(ini, section, "y", s->y);
        GUI_IniSetInt64(ini, section, "x_end", s->x_end);
        GUI_IniSetInt64(ini, section, "y_end", s->y_end);
    }
}

// Reads the layout GUI_SaveDockLayoutCustom wrote and sets it
// (GUI_SetDockLayoutCustom). False, and nothing changes, if a value is
// missing or the layout is not valid.
bool GUI_LoadDockLayoutCustom(const GUI_Ini *ini)
{
    char section[64];
    GUI_DockLayout layout = { .name = GUI_IniGetOr(ini, "dock.custom", "name", "Custom"), .slot_count = -1 };
    GUI_SettingInt(ini, "dock.custom", "columns", 1, 1000, &layout.columns);
    GUI_SettingInt(ini, "dock.custom", "rows", 1, 1000, &layout.rows);
    GUI_SettingInt(ini, "dock.custom", "slots", 0, GUI_DOCK_MAX_SLOTS, &layout.slot_count);
    for (int slot = 0; slot < layout.slot_count; slot++) {
        GUI_DockSlot *s = &layout.slots[slot];
        *s = (GUI_DockSlot){ .x = -1, .y = -1, .x_end = -1, .y_end = -1 };
        snprintf(section, sizeof(section), "dock.custom.slot.%d", slot);
        s->id = GUI_IniGet(ini, section, "id");
        GUI_SettingInt(ini, section, "x", 0, 999, &s->x);
        GUI_SettingInt(ini, section, "y", 0, 999, &s->y);
        GUI_SettingInt(ini, section, "x_end", 0, 999, &s->x_end);
        GUI_SettingInt(ini, section, "y_end", 0, 999, &s->y_end);
    }
    bool valid = GUI_SetDockLayoutCustom(&layout);
    if (!valid) TraceLog(LOG_WARNING, "GUI dock: the saved custom layout is not valid");
    return valid;
}

#endif
// < END SUBMODULE: DOCK
