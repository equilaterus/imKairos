# Themes

`EGUI_ThemeColor` has three families of palettes (`GUI_LoadThemeColorsDefault`
in `src/_setup.h`):

- **Originals**: `Gray`, `Red`, `Green` (pastel, generated from one hue with
  `GUI_GenerateThemeColors`) and `Abstractica` (dark, by hand). Unchanged.
- **Pastel**: `Purple`, `Orange`, `Sky`, generated from a hue as the original
  pastel ones.
- **Kairos**: dark, by hand, in the spirit of `Abstractica`, taken from the
  ImKairos art ([`art/broky/ai/imkairos.png`](../art/broky/ai/imkairos.png)):
  cream text on dark panels with a saturated focus color, as the editor on
  the monitor of the picture.

New values are appended to the enum, so the existing ones keep their numbers.

| Theme          | Family   | From                                   |
|----------------|----------|----------------------------------------|
| `Gray`         | Original | hue 180                                |
| `Red`          | Original | hue 3                                  |
| `Green`        | Original | hue 97                                 |
| `Abstractica`  | Original | by hand                                |
| `Purple`       | Pastel   | hue 270                                |
| `Orange`       | Pastel   | hue 28                                 |
| `Sky`          | Pastel   | hue 205                                |
| `KairosGray`   | Kairos   | the monitor and the keyboard           |
| `KairosRed`    | Kairos   | the mushroom cap                       |
| `KairosGreen`  | Kairos   | the foliage                            |
| `KairosNight`  | Kairos   | the night sky                          |
| `KairosPurple` | Kairos   | the logo and the editor on the monitor |
| `KairosOrange` | Kairos   | the skin and the jacket                |
| `KairosSky`    | Kairos   | the day sky                            |
| `KairosShip`   | Kairos   | the white hull of the ship (dark text) |
| `KairosEditor` | Kairos   | the editor: flat charcoal, the day sky to focus (as a code editor's dark theme) |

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

`tests/theme_palettes.c` checks that the originals keep their colors, that
the pastel ones come from their hue, and that every Kairos palette has text
contrast of at least 4.5:1 on the panel, control and focus colors, a light
border lighter than the panel and a control darker than the panel.

## Smoke demo

The sky leads: `Sky` on the Inputs and Buttons windows, `KairosSky` on the
bars, the Tabs window and the Themes window, over `KairosEditor` (charcoal,
as a code editor's dark theme) as the desktop. `KairosNight` is on the Scroll
window and the tabs inside Tabs; `KairosPurple`, the logo's color, only on the
ImKairos splash.

The **Themes** window lists every theme (its name on a button and a checked
box, drawn in it); it comes to the front when the splash closes.

## Before and after

Every theme: a window with a button, text, a checked box, a focused button
and an input (windows overlap; each one shows its controls on the left).

Before (the four originals):

![Palettes before](images/themes/before-palettes.png)

After (originals and pastel on the first row, Kairos on the second and third):

![Palettes after](images/themes/after-palettes.png)

Smoke demo, splash:

| Before | After |
|--------|-------|
| ![](images/themes/before-demo-splash.png) | ![](images/themes/after-demo-splash.png) |

Smoke demo after the splash closes (the Themes window in front):

| Before | After |
|--------|-------|
| ![](images/themes/before-demo-themes.png) | ![](images/themes/after-demo-themes.png) |

The Themes tab, with the Tabs window enlarged:

![Themes tab](images/themes/after-demo-themes-tab.png)

The screenshots are drawn headless (gamescope) from the GUI buffer, the same
way as the tests.
