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

The smoke demo's looks (switched with the Look button of the Themes window;
user feedback: Gray with Charcoal, one theme for the windows and the other
for the navigation, over the Voronoi background):

| Look                       | Windows        | Top bar, window bar, tabs | Front window in the Windows menu |
|----------------------------|----------------|---------------------------|----------------------------------|
| Charcoal + Gray (default)  | `KairosEditor` | `Gray`                    | `KairosSky`                      |
| Gray + Charcoal            | `Gray`         | `KairosEditor`            | `KairosSky`                      |

The Themes window still draws a row in every theme.

## Before and after

Every theme: a window with a button, text, a checked box, a focused button
and an input (windows overlap; each one shows its controls on the left).

Before (the four originals):

![Palettes before](images/themes/before-palettes.png)

After (originals and pastel on the first row, Kairos on the second and third):

![Palettes after](images/themes/after-palettes.png)

Smoke demo before (the intro, then the Themes tab):

![](images/themes/before-demo-splash.png)
![](images/themes/before-demo-themes.png)

The Themes tab, with the Tabs window enlarged:

![Themes tab](images/themes/after-demo-themes-tab.png)

The screenshots are drawn headless (gamescope) from the GUI buffer, the same
way as the tests.
