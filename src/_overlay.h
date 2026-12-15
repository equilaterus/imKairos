#pragma once
#ifndef IDE_SYNTAX_HL
 #include "__core.h"
 #include "_grid.h"
#endif


// > SUBMODULE: OVERLAY
// > INDEX
GUI_Overlay     GUI_MakeOverlay(void);
void            GUI_DrawOverlay(void);
bool            GUI_OverlayOpenedBy(const void* owner_id);
bool            GUI_OverlayWasJustEnabled(void);
EGUI_ThemeColor GUI_OverlayColors(void);
GUI_Overlay*    GUI_OverlayCurrent(void);
void            GUI_OverlayClose(EGUI_Overlay overlay);
void            GUI_OverlayOpenFor(EGUI_Overlay overlay, const void* id);
void            GUI_OverlaySetDrawCall(EGUI_Overlay overlay, bool just_enabled, EGUI_ThemeColor colors, void (*draw_function)(void));
void            GUI_OverlaySetFinalShape(Rectangle shape);
void            GUI_OverlaySetOwnerShape(EGUI_Overlay overlay, Rectangle shape);
Vector2         GUI_OverlayFitOffset(Rectangle shape);
bool            GUI_OverlayIsDrawing(void);
bool            GUI_OverlayIsClosing(EGUI_Overlay overlay);
void            GUI_BeginOverlay(bool force_overflow, bool restore_grid);
void            GUI_EndOverlay(Rectangle final_shape, bool close_on_click);
void            GUI_ModalOpen(const void *owner);
void            GUI_ModalClose(void);
void            GUI_Modal(const void *owner, void (*contents)(void));

// > IMPLEMENTATION
#ifdef IMPLEMENT_ALL
GUI_Overlay GUI_MakeOverlay(void)
{
    GUI_Overlay overlay = {
        .id_ptr             = NULL,
        .draw_state         = { .opt = { .colors = EGUI_ThemeColor_Gray, .font = EGUI_Font_Default }, .grid = GUI_MakeGrid() },
        .colors             = EGUI_ThemeColor_Gray,
        .just_enabled       = false,
        .final_shape        = (Rectangle){0,0,0,0},
        .owner_shape        = (Rectangle){0,0,0,0},
        .is_drawing         = false,
        .closing            = false,
        .owner_drawn        = false,
        .function           = NULL,
    };
    return overlay;
}

// Draws the pending overlays (a dropdown list) now, in the current layer, in
// the order of GUI_Temp.overlays.
// Layers are the drawing order, a design decision:
// - GUI_AfterWindowContents calls it after each window: a dropdown opened in
//   a window is drawn with that window, so a window in front covers it.
// - Controls outside the windows go after GUI_UpdateAndDrawWindows, so they
//   are drawn over the windows (as a top bar); GUI_EndDraw calls it last, so
//   an overlay they open is drawn over everything.
// - The application can call it between its own layers for more of them.
// Controls drawn before GUI_UpdateAndDrawWindows are covered by the windows,
// and so is an overlay they open.
void GUI_DrawOverlay(void)
{
    for (int i = 0; i < EGUI_Overlay_Count; i++) {
        GUI_Overlay *overlay    = &GUI_CTX.temp->overlays[i];
        bool is_enabled         = overlay->function != NULL && overlay->id_ptr != NULL;

        if (is_enabled) {
            // Draw call
            GUI_CTX.temp->overlay_drawing = i;
            overlay->function();
            overlay->function = NULL;
            GUI_CTX.temp->overlay_drawing = -1;

            #if DEV_DEBUG_GUI_OVERLAY == 1
            DrawDebugRect(overlay->final_shape, RED);
            #endif
        }
    }
}

// Whether any overlay is open for `owner_id`
bool GUI_OverlayOpenedBy(const void* owner_id)
{
    for (int i = 0; i < EGUI_Overlay_Count; i++)
        if (GUI_CTX.temp->overlays[i].id_ptr == owner_id) return true;
    return false;
}

// The overlay being drawn (inside its draw function)
GUI_Overlay* GUI_OverlayCurrent(void)
{
    Assert(GUI_CTX.temp->overlay_drawing >= 0);
    return &GUI_CTX.temp->overlays[GUI_CTX.temp->overlay_drawing];
}

bool GUI_OverlayWasJustEnabled(void)
{
    return GUI_OverlayCurrent()->just_enabled;
}

EGUI_ThemeColor GUI_OverlayColors(void)
{
    return GUI_OverlayCurrent()->colors;
}

void GUI_OverlayClose(EGUI_Overlay overlay)
{
    GUI_CTX.temp->overlays[overlay] = GUI_MakeOverlay();
}

// Opens `overlay` for the owner `id`, instead of another owner
void GUI_OverlayOpenFor(EGUI_Overlay overlay, const void* id)
{
    Assert(id != NULL);
    GUI_CTX.temp->overlays[overlay].id_ptr = id;
}

void GUI_OverlaySetDrawCall(EGUI_Overlay overlay, bool just_enabled, EGUI_ThemeColor colors, void (*draw_function)(void))
{
    GUI_Overlay *o  = &GUI_CTX.temp->overlays[overlay];
    o->draw_state   = GUI_GetDrawState();
    o->just_enabled = just_enabled;
    o->colors       = colors;
    o->function     = draw_function;
    o->owner_drawn  = true;
    o->owner_shape  = (Rectangle){0,0,0,0};   // GUI_ButtonMenu sets it after this
}

void GUI_OverlaySetFinalShape(Rectangle shape)
{
    Assert(GUI_OverlayCurrent()->id_ptr != NULL);
    Rectangle final_shape = (Rectangle) {
        .x      = shape.x,
        .y      = shape.y,
        .width  = shape.width,
        .height = shape.height
    };

    GUI_OverlayCurrent()->final_shape = final_shape;
}

void GUI_OverlaySetOwnerShape(EGUI_Overlay overlay, Rectangle shape)
{
    GUI_CTX.temp->overlays[overlay].owner_shape = shape;
}

// Offset that keeps `shape` (an overlay placed below its owner) on the screen:
// above the owner when it overflows the bottom and fits there (else it stays
// below), and shifted left or right when it overflows a side.
Vector2 GUI_OverlayFitOffset(Rectangle shape)
{
    Rectangle owner     = GUI_OverlayCurrent()->owner_shape;
    Rectangle limits    = GetScreenRect();
    Vector2 offset      = { 0.0f, 0.0f };

    float above_y       = owner.y - shape.height;
    bool overflows      = shape.y + shape.height > limits.y + limits.height;
    bool fits_above     = owner.height > 0 && above_y >= limits.y;
    if (overflows && fits_above) {
        offset.y = above_y - shape.y;
    }

    float right         = limits.x + limits.width;
    if (shape.x + shape.width > right) {
        offset.x = right - (shape.x + shape.width);
    }
    if (shape.x + offset.x < limits.x) {
        offset.x = limits.x - shape.x;
    }
    return offset;
}

bool GUI_OverlayIsDrawing(void)
{
    return GUI_CTX.temp->overlay_drawing >= 0 && GUI_OverlayCurrent()->is_drawing;
}

// An open overlay to close in GUI_EndDraw: closing (the wheel), or its
// owner was not drawn this frame
bool GUI_OverlayIsClosing(EGUI_Overlay overlay)
{
    bool closing        = GUI_CTX.temp->overlays[overlay].closing;
    bool open           = GUI_CTX.temp->overlays[overlay].id_ptr != NULL;
    bool owner_drawn    = GUI_CTX.temp->overlays[overlay].owner_drawn;
    return closing || (open && !owner_drawn);
}

void GUI_BeginOverlay(bool force_overflow, bool restore_grid)
{
    GUI_Overlay *overlay    = GUI_OverlayCurrent();
    // Prepare state: the style where it was opened, and its grid or the screen's
    GUI_SetDrawState(overlay->draw_state);
    if (!restore_grid) {
        GUI_GridResetForScreen();
    }
    GUI_CTX.temp->grid.force_overflow = force_overflow;
    // Begin is drawing
    overlay->is_drawing = true;
}

// close_on_click: a left click closes it (a dropdown); else only its owner
// or its contents close it (GUI_OverlayClose)
void GUI_EndOverlay(Rectangle final_shape, bool close_on_click)
{
    bool interacted     = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    bool interactable   = GUI_OverlayWasJustEnabled() == false;
    bool closed         = GUI_OverlayCurrent()->id_ptr == NULL;     // By its contents
    if (close_on_click && interacted && interactable) {
        GUI_OverlayClose((EGUI_Overlay)GUI_CTX.temp->overlay_drawing);
    } else if (!closed) {
        GUI_OverlaySetFinalShape(final_shape);
        #if DEV_DEBUG_GUI_OVERLAY
            DrawDebugRect(final_shape, RED);
        #endif
    }
    // End drawing
    GUI_OverlayCurrent()->is_drawing = false;
}

// A full-screen modal over everything, on the overlay EGUI_Overlay_Modal:
//   static int owner;                              // Its owner, as a dropdown's
//   if (GUI_Button(...)) GUI_ModalOpen(&owner);    // In the if of a control
//   GUI_Modal(&owner, Contents);                   // Every frame, after GUI_UpdateAndDrawWindows
//   if (GUI_Button(...)) GUI_ModalClose();         // In Contents
// While open, GUI_Modal dims the screen and draws `contents` on the screen's
// grid, in the caller's style; nothing under it takes the mouse, the wheel
// or the keyboard, and a dropdown in it opens over it. It closes with
// GUI_ModalClose, or when GUI_Modal is not called in a frame.
void GUI_ModalOpen(const void *owner)
{
    GUI_OverlayOpenFor(EGUI_Overlay_Modal, owner);
}

void GUI_ModalClose(void)
{
    GUI_OverlayClose(EGUI_Overlay_Modal);
}

void GUI_Modal(const void *owner, void (*contents)(void))
{
    GUI_Temp *temp      = GUI_CTX.temp;
    GUI_Overlay *modal  = &temp->overlays[EGUI_Overlay_Modal];
    if (modal->id_ptr != owner) return;

    // Just opened (no shape yet): a control under it loses the keyboard
    if (modal->final_shape.width == 0) temp->control_focus_ptr = NULL;
    modal->owner_drawn      = true;
    modal->draw_state       = GUI_GetDrawState();   // The caller's style, as a dropdown's
    temp->overlay_drawing   = EGUI_Overlay_Modal;
    GUI_BeginOverlay(false, false);
        DrawRectangleRec(GetScreenRect(), Fade(BLACK, GUI_CTX.setup->modal_dim));
        contents();
    GUI_EndOverlay(GetScreenRect(), false);
    temp->overlay_drawing   = -1;
}
#endif
