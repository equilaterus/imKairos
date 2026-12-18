# Tests

Every change to GUI behavior comes with a test that runs the real GUI.

```sh
sh run/test-linux.sh
```

The script writes every `tests/*.c` into one unity build
(`run/tests-unity.sh` → `bin/tests-linux/all.c`), compiles it once and runs
it as one program: the whole suite takes a few seconds. Arguments run only the
tests whose names contain them (`sh run/test-linux.sh dock tabs_`). A test
draws the GUI frame by frame in a real raylib window and checks the result
(buffer contents, state). It prints `PASS`/`FAIL` per check and returns 1 if
any check failed; the runner prints `== <test>` for each and `FAILED <test>`
for those that failed.

Each test stays a program of its own (`tests/<test>.c` with its `main`), so it
can be read and written alone. In the unity build, `run/tests-unity.sh`
renames, with the test's name, every name that more than one test defines
(found with `ctags`), including `main`, and undefines each test's macros
after it. A test's file-scope variables start as they are written: each test
runs once per program.

The program opens one window for all the tests: `InitWindow` (wrapped) only
sets the title and size when a window is already open, and `CloseWindow` waits
for the end. Tests draw frames as fast as they can: `SetTargetFPS` does
nothing, and `GetTime` / `GetFrameTime` follow a clock of the tests' own,
1/60 s per `TEST_EndFrame`, so timing (double clicks, the caret's blink) is
the same on any machine.

When `gamescope` is available (on the host too, from a flatpak editor through
`flatpak-spawn --host`), the program runs inside `gamescope --backend
headless`: no window shows up and the tests do not take the keyboard or
mouse. gamescope does not return the exit code, so the script reads it from
`bin/tests-linux/all.status`; the output goes to `bin/tests-linux/all.log`.
Without gamescope, or with `TEST_VISIBLE=1`, the window is shown.

## Scripted input

raylib cannot inject typed characters, so the script links each test with
`-Wl,--wrap=` for the raylib input functions the GUI calls (mouse position,
wheel, buttons, `GetCharPressed`, `IsKeyPressed`, `IsKeyPressedRepeat`). `tests/input.h` defines the
replacements: the GUI code, raylib window and rendering stay real, but each
frame reads only the input that the test sets. Moving the real mouse during a
run does not affect it.

The gamepad (`IsGamepadAvailable`, `GetGamepadAxisMovement`) is wrapped:
`TEST_IN.gamepad` connects one and `TEST_IN.stick_y` tilts its left stick;
both stay until changed, so a test that sets them puts them back.

The clipboard (`GetClipboardText`, `SetClipboardText`) is wrapped too: tests
never touch the system clipboard. `TEST_SetClipboard(text)` fills it (`NULL`
makes `GetClipboardText` fail) and `TEST_IN.clipboard` holds what the GUI
copied.

A test script is a list of frames:

```c
TEST_Click(position);   Frame(&gui_state);
TEST_Type("abc");       Frame(&gui_state);
TEST_Key(KEY_HOME);     Frame(&gui_state);
TEST_ExpectString("name", buffer, "expected");
```

`Frame()` (see `tests/input_focus.c`) draws one GUI frame and calls
`TEST_EndFrame()`, which clears the one-frame events. If the GUI starts using
another raylib input function, add it to `WRAP` in `run/test-linux.sh` and to
`tests/input.h`.

## Writing a test

- Write the test first and run it against the current code; a test that
  records a bug must fail before the fix.
- Give controls explicit shapes, so the test knows where to click.
- Keep one scenario per file; name it after the behavior it checks.
