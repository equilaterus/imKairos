# Themes

The built-in palettes follow the ImKairos art
([`art/broky/ai/imkairos.png`](../art/broky/ai/imkairos.png)): cream text on
dark panels with a saturated focus color, as the editor on the monitor of the
picture. They are written by hand in `GUI_LoadThemeColorsDefault`
(`src/_setup.h`).

## Palette slots

A palette (`GUI_ThemeColors`) has six colors. As drawn today:

| Slot         | Role                                                         |
|--------------|--------------------------------------------------------------|
| `tx_color_0` | Text.                                                        |
| `tx_color_1` | Dim text (not drawn yet).                                    |
| `bg_color_0` | Light border of the bevels; the lightest background.         |
| `bg_color_1` | Panel: window body, tab panel, active tab, input fill.       |
| `bg_color_2` | Control: button fill, inactive tab, dark border. Darker than the panel (inactive tabs look sunken). |
| `bg_color_3` | Focus: pressed button, checked box, focused window title.    |

`tests/theme_palettes.c` checks the rules a palette must keep: text contrast
of at least 4.5:1 on the panel, control and focus colors; light border
lighter than the panel; control darker than the panel.

## Built-in themes

| Theme         | Taken from                          |
|---------------|-------------------------------------|
| `Gray`        | The monitor and the keyboard        |
| `Red`         | The mushroom cap                    |
| `Green`       | The foliage                         |
| `Abstractica` | The night sky                       |
| `Purple`      | The logo and the editor on the monitor (new) |
| `Orange`      | The canyon and the lantern (new)    |
| `Blue`        | The day sky and the planet (new)    |

New values are appended to `EGUI_ThemeColor`, so the existing ones keep their
numbers. The smoke demo opens its ImKairos window in `Purple`.

## Before and after

Every theme: a window with a button, text, a checked box, a focused button
and an input (windows overlap; each one shows its controls on the left).

Before (four pastel palettes generated from one hue):

![Palettes before](images/themes/before-palettes.png)

After:

![Palettes after](images/themes/after-palettes.png)

Smoke demo, splash:

| Before | After |
|--------|-------|
| ![](images/themes/before-demo-splash.png) | ![](images/themes/after-demo-splash.png) |

Smoke demo, the Themes tab:

| Before | After |
|--------|-------|
| ![](images/themes/before-demo-themes.png) | ![](images/themes/after-demo-themes.png) |

The screenshots are drawn headless (gamescope) from the GUI buffer, the same
way as the tests.
