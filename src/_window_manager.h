#pragma once

#ifndef IDE_SYNTAX_HL
 #include "__core.h"
 #include "_setup.h"
 #include "_grid.h"
 #include "_overlay.h"
 #include "_controls.h"
 #include "_window.h"
 #include "_tabs.h"
#endif

// > SUBMODULE: WINDOW MANAGER
// Immediate-mode controls over the open windows, drawn where the caller
// wants; what they keep between frames is in GUI_Temp.

// > INDEX
// Window bar: a tab per open window, in opening order; minimized windows stay
// in it, dimmed. A click restores a window or brings it to the front, or
// minimizes the front one; a right click brings it to the front and opens a
// menu for it (Front, Minimize, Maximize/Unmaximize, Close). Its tabs are
// GUI_Temp.window_bar_tabs.
void            GUI_WindowBar(GUI_Box box);
// Window manager: a tab view with Order (the windows front to back, each with
// Front, Up, Down and Back; a click on a name selects it) and Properties (the
// selected window, with the actions of the window bar's menu). The window it
// is drawn in is not listed: raised by a click, it would move the rows under
// the mouse. Its tabs and selection are in GUI_Temp (window_manager...).
void            GUI_WindowManager(GUI_Box box);

// > IMPLEMENTATION
#ifdef IMPLEMENT_ALL
// Actions on a window, from the window bar's menu and the window manager's
// Properties
typedef enum {
    EGUI_WindowDo_Front,
    EGUI_WindowDo_Minimize,
    EGUI_WindowDo_Maximize,
    EGUI_WindowDo_Close,
    EGUI_WindowDo_Count
} EGUI_WindowDo;

static const char *GUI_WindowDoLabel(GUI_Window *window, EGUI_WindowDo action)
{
    switch (action) {
    case EGUI_WindowDo_Front:       return "Front";
    case EGUI_WindowDo_Minimize:    return window->minimized ? "Restore" : "Minimize";
    case EGUI_WindowDo_Maximize:    return window->maximized ? "Unmaximize" : "Maximize";
    case EGUI_WindowDo_Close:       return "Close";
    default:                        return "";
    }
}

static void GUI_WindowDoAction(GUI_Window *window, EGUI_WindowDo action)
{
    switch (action) {
    case EGUI_WindowDo_Front:
        GUI_RestoreWindow(window->id);
        break;
    case EGUI_WindowDo_Minimize:
        if (window->minimized)  GUI_RestoreWindow(window->id);
        else                    GUI_MinimizeWindow(window->id);
        break;
    case EGUI_WindowDo_Maximize:
        if (window->maximized)  GUI_UnmaximizeWindow(window->id);
        else                    GUI_MaximizeWindow(window->id);
        break;
    case EGUI_WindowDo_Close:
        GUI_RemoveWindow(window->id);
        break;
    default:
        break;
    }
}

// Menu of the window bar: a row per action on the front window, which the
// right click brought there; under its tab (above it near the bottom of the
// screen)
static void GUI_WindowBarMenu(void)
{
    GUI_Window *window      = GUI_GetWindowByZindex(0);
    if (window == NULL) {   // Closed while its menu was open
        GUI_OverlayClose(GUI_CTX.temp->overlay_button_menu);
        return;
    }
    EGUI_Font font          = GUI_GetFont();
    float border            = GUI_GetFontSetup(font)->border * GUI_CTX.state->scale;
    float row_h             = GUI_LineControlHeight(font);
    float width             = SnapFloat(GUI_MeasureAdjustedText("Unmaximize", font).x + border * 4);

    GUI_BeginOverlay(false, false);
        Rectangle owner         = GUI_OverlayCurrent()->owner_shape;
        Rectangle list          = { owner.x, owner.y + owner.height, width, row_h * EGUI_WindowDo_Count };
        Vector2 offset          = GUI_OverlayFitOffset(list);
        list                    = AddRect(list, offset.x, offset.y, 0, 0);
        EGUI_ThemeColor colors  = GUI_OverlayColors();

        GUI_GridReset(list);
        GUI_GridForY(row_h);
        for (int i = 0; i < EGUI_WindowDo_Count; i++) {
            if (GUI_Button(GUI_MakeBoxColor(GUI_GridNextY(), colors), GUI_WindowDoLabel(window, (EGUI_WindowDo)i), NULL))
                GUI_WindowDoAction(window, (EGUI_WindowDo)i);
        }
    GUI_EndOverlay(list, true);
}

void GUI_WindowBar(GUI_Box box)
{
    // A tab per open window, in opening order. The tabs keep their scroll
    // between frames; their list and selection are this frame's
    GUI_Tabs *tabs          = &GUI_CTX.temp->window_bar_tabs;
    int *ids                = GUI_CTX.state->open_list;
    GUI_Tab list[GUI_MAX_OPEN_WINS];
    int count               = 0;
    int selected            = -1;   // The front window, none if minimized
    while (count < GUI_MAX_OPEN_WINS && ids[count] != 0) {
        GUI_Window *window  = GUI_GetWindow(ids[count]);
        list[count]         = (GUI_Tab){ window->title, window->icon, NULL, window->minimized };
        if (!window->minimized && GUI_GetWindowZ(window->id) == 0) selected = count;
        count++;
    }
    if (count == 0) {
        if (GUI_OverlayOpenedBy(tabs)) GUI_OverlayClose(GUI_CTX.temp->overlay_button_menu);
        return;
    }

    tabs->selected  = &selected;
    tabs->count     = count;
    tabs->tabs      = list;
    int front       = selected;
    GUI_TabStrip(box, tabs);
    tabs->shown     = front;    // The strip scrolls to the front window when it changes

    if (tabs->clicked >= 0) {
        int id = ids[tabs->clicked];
        if (GUI_GetWindow(id)->minimized)       GUI_RestoreWindow(id);
        else if (GUI_GetWindowZ(id) == 0)       GUI_MinimizeWindow(id);
        else                                    GUI_RaiseWindow(id);
    }

    bool right_clicked = tabs->right_clicked >= 0;
    if (right_clicked) {
        GUI_RestoreWindow(ids[tabs->right_clicked]);     // To the front: the menu acts on it
        GUI_OverlayOpenFor(GUI_CTX.temp->overlay_button_menu, tabs);
    }
    if (GUI_OverlayOpenedBy(tabs)) {
        // Under the front window's tab
        Rectangle tab = { box.shape.x - tabs->scroll, box.shape.y, 0, box.shape.height };
        for (int k = 0; k < count; k++) {
            tab.width = GUI_TabWidth(&list[k], box.shape.height, box.opt.font);
            if (ids[k] == GUI_CTX.state->z_index[0]) break;
            tab.x += tab.width;
        }
        GUI_OverlaySetDrawCall(GUI_CTX.temp->overlay_button_menu, right_clicked, box.opt.colors, GUI_WindowBarMenu);
        GUI_OverlaySetOwnerShape(GUI_CTX.temp->overlay_button_menu, tab);
    }
}

// The windows front to back but the one the manager is drawn in; returns their count
static int GUI_WindowManagerList(int *ids)
{
    int listed = 0;
    for (int z = 0; z < GUI_CountWindows(); z++) {
        int id = GUI_CTX.state->z_index[z];
        if (id != GUI_CTX.temp->window_current_id) ids[listed++] = id;
    }
    return listed;
}

// Order tab: the windows front to back, each with Front, Up, Down and Back
static void GUI_WindowManagerOrder(void)
{
    GUI_Temp *temp  = GUI_CTX.temp;
    float row_h     = GUI_LineControlHeight(GUI_GetFont());
    int count       = GUI_CountWindows();
    int ids[GUI_MAX_OPEN_WINS];
    int listed      = GUI_WindowManagerList(ids);

    GUI_GridForCols(1, row_h);
    GUI_Text(GUI_MakeBox(GUI_GridNextX()), "Front to back:");
    for (int k = 0; k < listed; k++) {
        GUI_Window *window      = GUI_GetWindow(ids[k]);
        const char *label       = TextFormat("%d  %s%s", k + 1, window->title, window->minimized ? " (minimized)" : "");
        EGUI_ThemeColor colors  = window->id == temp->window_manager_window ? EGUI_ThemeColor_Green : GUI_GetThemeColor();

        // The name on a third of the row, a move on each sixth
        GUI_GridForCols(6, row_h);
        if (GUI_Button(GUI_MakeBoxColor(GUI_GridNextXn(2), colors), label, NULL))
            temp->window_manager_window = window->id;
        if (GUI_Button(GUI_MakeBox(GUI_GridNextX()), "Front", NULL))
            GUI_RestoreWindow(window->id);
        // Up and Down swap places with the listed window above or below
        if (GUI_Button(GUI_MakeBox(GUI_GridNextX()), "Up", NULL) && k > 0)
            GUI_SetWindowZ(window->id, GUI_GetWindowZ(ids[k - 1]));
        if (GUI_Button(GUI_MakeBox(GUI_GridNextX()), "Down", NULL) && k < listed - 1)
            GUI_SetWindowZ(window->id, GUI_GetWindowZ(ids[k + 1]));
        if (GUI_Button(GUI_MakeBox(GUI_GridNextX()), "Back", NULL))
            GUI_SetWindowZ(window->id, count - 1);
    }
}

// Properties tab: the selected window's state and actions
static void GUI_WindowManagerProperties(void)
{
    GUI_Window *window  = GUI_GetWindow(GUI_CTX.temp->window_manager_window);
    float row_h         = GUI_LineControlHeight(GUI_GetFont());

    GUI_GridForCols(1, row_h);
    if (window == NULL) {
        GUI_Text(GUI_MakeBox(GUI_GridNextY()), "No open windows");
        return;
    }
    const char *state   = window->minimized ? (window->maximized ? "Minimized (maximized)" : "Minimized") :
                          window->maximized ? "Maximized" : "Normal";
    Rectangle shape     = window->shape;
    GUI_Text(GUI_MakeBox(GUI_GridNextY()), TextFormat("Window: %s", window->title));
    GUI_Text(GUI_MakeBox(GUI_GridNextY()), TextFormat("State: %s", state));
    GUI_Text(GUI_MakeBox(GUI_GridNextY()), TextFormat("Shape: %d, %d  %d x %d",
        (int)shape.x, (int)shape.y, (int)shape.width, (int)shape.height));

    GUI_GridForCols(EGUI_WindowDo_Count, row_h);
    for (int i = 0; i < EGUI_WindowDo_Count; i++) {
        if (GUI_Button(GUI_MakeBox(GUI_GridNextX()), GUI_WindowDoLabel(window, (EGUI_WindowDo)i), NULL))
            GUI_WindowDoAction(window, (EGUI_WindowDo)i);
    }
}

void GUI_WindowManager(GUI_Box box)
{
    GUI_Temp *temp  = GUI_CTX.temp;
    GUI_Tabs *tabs  = &temp->window_manager_tabs;
    int ids[GUI_MAX_OPEN_WINS];
    int listed      = GUI_WindowManagerList(ids);

    // Properties shows the first listed window when its own is gone
    bool is_listed  = false;
    for (int k = 0; k < listed; k++)
        is_listed |= ids[k] == temp->window_manager_window;
    if (!is_listed)
        temp->window_manager_window = listed > 0 ? ids[0] : 0;

    GUI_Tab list[]  = {
        { .label = "Order",         .contents = GUI_WindowManagerOrder },
        { .label = "Properties",    .contents = GUI_WindowManagerProperties },
    };
    tabs->selected  = &temp->window_manager_tab;
    tabs->count     = 2;
    tabs->tabs      = list;
    GUI_TabView(box, tabs);
}
#endif // IMPLEMENT_ALL
// < END WINDOW MANAGER
