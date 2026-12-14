#pragma once
#ifndef IDE_SYNTAX_HL
 #include "__core.h"
#endif


// > SUBMODULE: DOCK
// Docking as in `simpler` (docs/references/simpler-docking.md): the dock
// layout (GUI_State.dock_layout) splits the limits of GUI_UpdateAndDrawWindows
// into named slots; a docked window fills its slot. A slot holds one window.
// > INDEX
const GUI_DockLayout   *GUI_GetDockLayout(EGUI_DockLayout layout);
void                    GUI_SetDockLayout(EGUI_DockLayout layout);
Rectangle               GUI_GetDockSlotShape(int slot, Rectangle limits);
int                     GUI_GetDockedWindow(int slot);
bool                    GUI_DockWindow(int id, int slot);
void                    GUI_UndockWindow(int id);
int                     GUI_DockWindows(void);


// > IMPLEMENTATION
#ifdef IMPLEMENT_ALL

static GUI_Window *GUI_DockFindWindow(int id)
{
    for (int i = 0; i < GUI_MAX_OPEN_WINS && id != 0; i++) {
        if (GUI_CTX.state->window_s[i].id == id) return &GUI_CTX.state->window_s[i];
    }
    return NULL;
}

const GUI_DockLayout *GUI_GetDockLayout(EGUI_DockLayout layout)
{
    static const GUI_DockLayout layouts[EGUI_DockLayout_Count] = {
        [EGUI_DockLayout_Free]          = { "Free", 0, { { 0 } } },
        [EGUI_DockLayout_Single]        = { "Single", 1, { { "main", { 0, 0, 1, 1 } } } },
        [EGUI_DockLayout_TwoColumns]    = { "Two columns", 2, {
            { "left", { 0, 0, 0.5f, 1 } }, { "right", { 0.5f, 0, 0.5f, 1 } } } },
        [EGUI_DockLayout_TwoRows]       = { "Two rows", 2, {
            { "top", { 0, 0, 1, 0.5f } }, { "bottom", { 0, 0.5f, 1, 0.5f } } } },
        [EGUI_DockLayout_Grid2x2]       = { "Grid 2x2", 4, {
            { "top_left", { 0, 0, 0.5f, 0.5f } }, { "top_right", { 0.5f, 0, 0.5f, 0.5f } },
            { "bottom_left", { 0, 0.5f, 0.5f, 0.5f } }, { "bottom_right", { 0.5f, 0.5f, 0.5f, 0.5f } } } },
        [EGUI_DockLayout_ThreeColumns]  = { "Three columns", 3, {
            { "left", { 0, 0, 1 / 3.0f, 1 } }, { "center", { 1 / 3.0f, 0, 1 / 3.0f, 1 } },
            { "right", { 2 / 3.0f, 0, 1 / 3.0f, 1 } } } },
        [EGUI_DockLayout_LeftMain]      = { "Left main", 3, {
            { "main", { 0, 0, 2 / 3.0f, 1 } }, { "top_right", { 2 / 3.0f, 0, 1 / 3.0f, 0.5f } },
            { "bottom_right", { 2 / 3.0f, 0.5f, 1 / 3.0f, 0.5f } } } },
        [EGUI_DockLayout_TopMain]       = { "Top main", 3, {
            { "main", { 0, 0, 1, 2 / 3.0f } }, { "bottom_left", { 0, 2 / 3.0f, 0.5f, 1 / 3.0f } },
            { "bottom_right", { 0.5f, 2 / 3.0f, 0.5f, 1 / 3.0f } } } },
    };
    return &layouts[layout >= 0 && layout < EGUI_DockLayout_Count ? layout : EGUI_DockLayout_Free];
}

// Windows docked in a slot the new layout lacks float again
void GUI_SetDockLayout(EGUI_DockLayout layout)
{
    GUI_CTX.state->dock_layout = layout;
    int slot_count = GUI_GetDockLayout(layout)->slot_count;
    for (int i = 0; i < GUI_MAX_OPEN_WINS; i++) {
        GUI_Window *window = &GUI_CTX.state->window_s[i];
        if (window->id != 0 && window->docked && window->dock_slot >= slot_count) GUI_UndockWindow(window->id);
    }
}

// Slot `slot` of the current layout in `limits`, in whole pixels so that
// neighbor slots share their edge
Rectangle GUI_GetDockSlotShape(int slot, Rectangle limits)
{
    const GUI_DockLayout *layout = GUI_GetDockLayout(GUI_CTX.state->dock_layout);
    if (slot < 0 || slot >= layout->slot_count) return limits;
    Rectangle rect  = layout->slots[slot].rect;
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
    GUI_Window *window = GUI_DockFindWindow(id);
    if (window == NULL || slot < 0 || slot >= GUI_GetDockLayout(GUI_CTX.state->dock_layout)->slot_count) return false;

    GUI_Window *other = GUI_DockFindWindow(GUI_GetDockedWindow(slot));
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
    GUI_Window *window = GUI_DockFindWindow(id);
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
        GUI_Window *window = GUI_DockFindWindow(GUI_CTX.state->z_index[z]);
        if (window == NULL || window->docked || window->minimized) continue;
        int slot = 0;
        while (slot < slot_count && GUI_GetDockedWindow(slot) != 0) slot++;
        if (slot == slot_count) break;
        GUI_DockWindow(window->id, slot);
        docked++;
    }
    return docked;
}

#endif
// < END SUBMODULE: DOCK
