# Feedback inspector

Point at something in the running GUI, press **F2**, write what to change,
and an agent applies it later when you say `process-feedback`.

![Feedback window](images/inspector/feedback-window.png)

## Use

1. Run the app (`sh run/run-linux.sh` for the smoke demo).
2. Put the mouse over a button, text, input, check or window and press F2.
   A `Feedback` window opens under it, with the input focused.
3. Write the request ("make it yellow") and press Enter or Save. Cancel or
   the close button drops it.
4. Tell the agent `process-feedback` (see `AGENTS.md`).

F2 again over another element moves the window there with an empty request.

## The file

Save writes `<dir>/collected-<YYYYMMDD-HHMMSS>-<n>.md`; the smoke demo uses
`tmp/docs` (ignored by git):

```md
# Feedback collected-20261211-234411-1

Status: pending

## Request

make it yellow

## Target

- Element: Button
- Label: "Target"
- Window: none (drawn outside windows)
- Shape: x 40, y 40, w 200, h 40 (GUI pixels, scale 1.00)
- Colors: EGUI_ThemeColor 1
- Font: EGUI_Font 0
- Working directory: /home/user/source/gui
```

`Element` is `Button`, `Text`, `Input` (the label is its text), `Check`,
`Tab`, `Tab panel` (the label is its selected tab), `Window` (the label is
its title) or `Control` (any other control: icon buttons, floats). `Window` names the window the element is drawn in.
`Status` is updated by the agent: `done (#PR)` or `not done (reason)`.

## In an application

```c
GUI_BeginDraw(EGUI_Cursor_Default);
    GUI_UpdateAndDrawWindows(limits);
    GUI_Inspector("tmp/docs");      // Once per frame
    // ... controls outside windows
GUI_EndDraw();
```

How it works (`src/_inspector.h`): the base control macros call
`GUI_InspectCursorOver` with the kind and label of the control when
the mouse is over them, so the last one drawn under it (the innermost) is
recorded each frame; `GUI_BeginDraw` keeps last frame's record, which F2
picks. The window uses the colors of the picked element and the id
`GUI_INSPECTOR_WIN_ID`; its own controls are never recorded.

Tested by `tests/inspector_feedback.c`.
