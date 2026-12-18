# Writing library code

How controls and overlays are written in `src/`. Follow these before adding
your own structure.

## Act where the control returns

The GUI is immediate mode: a control is drawn and answers in the same call.
Do what it asks right there, in the `if` of the control that returned true.

```c
if (GUI_Button(GUI_MakeBoxColor(GUI_GridNextY(), colors), "Minimize", NULL))
    GUI_MinimizeWindow(window->id);
if (GUI_Button(GUI_MakeBoxColor(GUI_GridNextY(), colors), maximize, NULL)) {
    if (window->maximized)  GUI_UnmaximizeWindow(window->id);
    else                    GUI_MaximizeWindow(window->id);
}
```

Do not collect the answer to act later:

- no index or enum of the pressed item (`int done = -1;` and then
  `if (done == 0) ... else if (done == 1) ...`);
- no table of labels and actions to loop over for a handful of buttons;
- no `-1` meaning "nothing pressed".

Each of them adds a state that the immediate-mode call already gives you.

An enum of actions is fine when several places call the same actions: the
window bar's menu and the window manager both offer Front, Minimize,
Maximize and Close (`EGUI_WindowDo` in `src/_window_manager.h`, with a label
and an action for each). Even then, call the action in the `if`:

```c
for (int i = 0; i < EGUI_WindowDo_Count; i++) {
    if (GUI_Button(GUI_MakeBoxColor(GUI_GridNextY(), colors), GUI_WindowDoLabel(window, i), NULL))
        GUI_WindowDoAction(window, i);
}
```

## Lay out with the grid

Place controls with the grid (`src/_grid.h`), not with rectangles computed
by hand: `GUI_GridReset(area)`, then `GUI_GridForY(h)` (or `GUI_GridForX`,
`GUI_GridForCols`), then `GUI_GridNextY()` / `GUI_GridNextX()` for each
control. Compute by hand only the area itself (for an overlay, where it opens
next to its owner).

## Draw from the first frame

An overlay draws all of its contents from the frame it opens. Do not hide
them or draw them disabled on that frame: the click that opened it is over
its owner, not over the overlay, so it presses nothing in it.

## Indent what is inside Begin / End

Code between a begin and its end is indented one level, as raylib's
`BeginTextureMode` / `EndTextureMode`, so the end is easy to find:

```c
GUI_BeginOverlay(false, false);
    Rectangle list = ...;
    GUI_GridReset(list);
    ...
GUI_EndOverlay(list, true);
```

## Reuse before adding

Keep the library small. A request is first a change to what already exists:

- Look for the code that already does it, and extend that. The gamepad
  scroll (16-E) is the wheel plus the stick, read where the wheel was read
  (`GUI_GetWheel`); who takes it stays the wheel's own rule
  (`GUI_Temp.window_wheel_child`). A first version added a second rule and
  five fields of state to scroll the focused control as well; the user
  rejected it.
- Do the literal request, with the smallest change. If a phrase seems to ask
  for more (a new behavior, a new rule, new state), ask before building it,
  or ship the small version and offer the rest.
- New state in `GUI_State` or `GUI_Temp`, a new rule for who takes the input
  or a new mechanism next to an existing one needs the user's yes.
- Watch the size of the change: lines in `src/` well above what the request
  sounds like mean something is being added that was not asked for.
