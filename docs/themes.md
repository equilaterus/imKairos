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
| `KairosEditor` | Kairos   | the editor: flat charcoal, a darker charcoal to focus (as a code editor's dark theme) |

## Palette slots

A palette (`GUI_ThemeColors`) has six colors. As drawn today:

The smoke demo's look (user feedback: Gray with Charcoal, over the Voronoi
background): the windows `Gray`; the top bar, window bar and tabs
`KairosEditor`; the front window in the Windows menu `KairosSky`.

The Themes window still draws a row in every theme.

## Shadows and window borders

Shadows (the soft one under windows, the one under menus: `GUI_DrawShadow`)
and the outline around windows (the dark line and the raised edge) can be
turned off. Define them as 0 before including the GUI, or pass them to the
compiler (`-DGUI_SHADOWS=0 -DGUI_BORDERS=0`):

```c
#define GUI_SHADOWS 0   // No shadows
#define GUI_BORDERS 0   // No outline around windows
#include "gui.h"
```

They are the defaults of the theme's `shadows` and `borders`
(`GUI_GenerateTheme`), which can also change while running
(`gui_setup.theme.shadows = EGUI_Shadows_Off`).

Shadows have a third mode, Auto (`EGUI_Shadows_Auto`, `GUI_SHADOWS 2`,
`shadows=auto` in the settings file, at the user's request): floating windows
and menus keep their shadow, docked windows have none. The smoke demo's
"Shadows" button cycles Off, On and Auto. The bevels of controls and title bars
(`GUI_DrawBorders`) stay.
