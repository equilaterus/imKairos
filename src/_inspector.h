#pragma once

#ifndef IDE_SYNTAX_HL
 #include "__core.h"
 #include "_setup.h"
 #include "_grid.h"
 #include "_controls.h"
 #include "_window.h"
#endif

#include <time.h>

// > SUBMODULE: FEEDBACK INSPECTOR
// F2 over a control or a window opens a window that asks what to change; Save
// (or Enter) writes the request and what was under the mouse to
// `<dir>/collected-<time>-<n>.md`, for an agent to process later (see
// "process-feedback" in AGENTS.md and docs/inspector.md).

// > INDEX
// Call once per frame, between GUI_BeginDraw and GUI_EndDraw, where windows
// are drawn (GUI_UpdateAndDrawWindows). `dir` is created if missing.
void            GUI_Inspector(const char *dir);
// Records `shape` as the element under the cursor; the base control macros
// call it, the last one drawn (the innermost) wins. Not inside the
// inspector's window.
void            GUI_InspectCursorOver(Rectangle shape, const char *kind, const char *label, GUI_Opt opt);
// The same, for an element that is not a control: if the cursor is over it.
void            GUI_InspectIfCursorOver(Rectangle shape, const char *kind, const char *label, GUI_Opt opt);
// Writes the feedback file; returns false if it could not be written.
bool            GUI_InspectorSave(const char *dir);

#ifdef IMPLEMENT_ALL
void GUI_InspectCursorOver(Rectangle shape, const char *kind, const char *label, GUI_Opt opt)
{
    GUI_Temp *temp = GUI_CTX.temp;
    if (temp->window_current_id == GUI_INSPECTOR_WIN_ID) return;

    GUI_InspectTarget *over     = &temp->inspector.cursor_over;
    GUI_Window *window          = GUI_GetWindow(temp->window_current_id);
    over->found                 = true;
    over->shape                 = shape;
    over->opt                   = opt;
    over->window_id             = window ? window->id : GUI_NO_WIN;
    snprintf(over->kind, sizeof(over->kind), "%s", kind);
    snprintf(over->label, sizeof(over->label), "%s", label ? label : "");
    snprintf(over->window_title, sizeof(over->window_title), "%s", window && window->title ? window->title : "");
}

void GUI_InspectIfCursorOver(Rectangle shape, const char *kind, const char *label, GUI_Opt opt)
{
    if (GUI_CheckCollisionCursorControlWin(shape))
        GUI_InspectCursorOver(shape, kind, label, opt);
}

bool GUI_InspectorSave(const char *dir)
{
    GUI_InspectorTemp *ins  = &GUI_CTX.temp->inspector;
    GUI_InspectTarget *t    = &ins->target;
    if (!DirectoryExists(dir) && MakeDirectory(dir) != 0) return false;

    // A name no other file has: the time and a counter
    char stamp[32];
    time_t now = time(NULL);
    strftime(stamp, sizeof(stamp), "%Y%m%d-%H%M%S", localtime(&now));
    for (int n = 1; ; n++) {
        snprintf(ins->saved, sizeof(ins->saved), "%s/collected-%s-%d.md", dir, stamp, n);
        if (!FileExists(ins->saved)) break;
    }

    char window[96] = "none (drawn outside windows)";
    if (t->window_id != GUI_NO_WIN)
        snprintf(window, sizeof(window), "\"%s\" (id %d)", t->window_title, t->window_id);
    char text[2048];
    snprintf(text, sizeof(text),
        "# Feedback %s\n\n"
        "Status: pending\n\n"
        "## Request\n\n%s\n\n"
        "## Target\n\n"
        "- Element: %s\n"
        "- Label: \"%s\"\n"
        "- Window: %s\n"
        "- Shape: x %.0f, y %.0f, w %.0f, h %.0f (GUI pixels, scale %.2f)\n"
        "- Colors: EGUI_ThemeColor %d\n"
        "- Font: EGUI_Font %d\n"
        "- Working directory: %s\n",
        GetFileNameWithoutExt(ins->saved), ins->request, t->kind, t->label, window,
        t->shape.x, t->shape.y, t->shape.width, t->shape.height, GUI_CTX.state->scale,
        (int)t->opt.colors, (int)t->opt.font, GetWorkingDirectory());
    return SaveFileText(ins->saved, text);
}

static void GUI_InspectorContents(GUI_Window *window)
{
    (void)window;
    GUI_InspectorTemp *ins  = &GUI_CTX.temp->inspector;
    GUI_InspectTarget *t    = &ins->target;
    bool enter              = GUI_CTX.temp->control_focus_ptr == ins->request && IsKeyPressed(KEY_ENTER);

    GUI_GridForCols(1, 30);
    GUI_Text(GUI_MakeBox(GUI_GridNextX()), TextFormat("%s \"%s\"", t->kind, t->label));
    GUI_GridForCols(1, 30);
    GUI_Text(GUI_MakeBox(GUI_GridNextX()), "What do you want to do?");
    GUI_GridForCols(1, 30);
    GUI_Input(GUI_MakeBox(GUI_GridNextX()), ins->request, ins->request, sizeof(ins->request), EGUI_Input_Text);
    GUI_GridForCols(2, 30);
    if (GUI_Button(GUI_MakeBox(GUI_GridNextX()), "Save", NULL) || enter)
        ins->closing = GUI_InspectorSave(ins->dir);
    if (GUI_Button(GUI_MakeBox(GUI_GridNextX()), "Cancel", NULL))
        ins->closing = true;
}

void GUI_Inspector(const char *dir)
{
    GUI_InspectorTemp *ins  = &GUI_CTX.temp->inspector;
    ins->dir                = dir;
    if (ins->closing) {
        GUI_RemoveWindow(GUI_INSPECTOR_WIN_ID);
        ins->closing = false;
    }
    if (!IsKeyPressed(KEY_F2) || !ins->cursor_over_last.found) return;

    // Under the picked element, inside the screen
    ins->target             = ins->cursor_over_last;
    ins->request[0]         = '\0';
    Rectangle t             = ins->target.shape;
    GUI_WindowOpt opt       = GUI_MakeWindowOpt(GUI_INSPECTOR_WIN_ID, GUI_InspectorContents);
    opt.title               = "Feedback";
    opt.colors              = ins->target.opt.colors;
    opt.shape               = (Rectangle){ t.x, t.y + t.height + 4, 420, 240 };
    opt.shape.x             = Clamp(opt.shape.x, 0, FloatMax(0, GetScreenWidth() - opt.shape.width));
    opt.shape.y             = Clamp(opt.shape.y, 0, FloatMax(0, GetScreenHeight() - opt.shape.height));
    GUI_RemoveWindow(GUI_INSPECTOR_WIN_ID);     // Opened again where the new target is
    GUI_OpenWindowOpt(opt);
    // The input takes the keyboard at once
    GUI_CTX.temp->control_focus_ptr     = ins->request;
    GUI_CTX.temp->control_focus_drawn   = true;
}
#endif // IMPLEMENT_ALL
// < END FEEDBACK INSPECTOR
