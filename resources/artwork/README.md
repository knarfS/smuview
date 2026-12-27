# SmuView Artwork

All SmuView logos are licensed under [**CC BY-SA 4.0**](https://creativecommons.org/licenses/by-sa/4.0/).
The logo design is based on the [sigrok logo](https://sigrok.org/wiki/Logo) by
Benjamin "wooz" Bois ([CC BY-SA 3.0](https://creativecommons.org/licenses/by-sa/3.0/)).

## `smuview-master.svg`

![SmuView Logo Master](./smuview-master.svg)

The logo master with full detail. Usable from 97 px and up.

### Canvas

512 x 512. Group #artwork carries matrix(1.26089 0 0 1.26089 -151.401 -100.237):
coordinates inside it are design units, outside it canvas units.

### Proportion

Silhouette without ground shadow = 277.4 x 449.7 (1 : 1.62, golden ratio).

Stone body = 180.6 x 363.1 (1 : 2). Keep both when editing.

### Layers (bottom to top)

1. **Ground shadow:** soft, mid and contact ellipses (gradients only)
2. **Stone:** base, top zone, mottling, left face, top-left chip, edges, cracks, rim
3. **Display:** frame, glass, sine trace (engraved strokes)
4. **Dial:** seat, knob, ticks, pointer
5. **Cables:** black (with rim light) and red
6. **Strain reliefs:** black and red
7. **Probes:** black (with rim light) and red
8. **Guides:** hidden; canvas, 1/16 safe area, pixel grids, proportions

### Light

One key light from the top left (about 45 degrees, slightly frontal). Highlights
sit up-left of a form (offset -x,-y), shades and shadows down-right (+x,+y).
Edge pairs: light line on the lit side, dark line on the far side. Back light on
black parts: #cfd8e0, ~40% opacity, offset (+0.6,+0.7) design units. Shadow tint
#14120d / #3a362b, highlight #f1eee5.

### Rules

No filters, clip paths, masks, clones, style sheets or text (QtSvg-safe). Soft
shading = gradients with stop-opacity; blur is baked as three stacked opacity
steps. Repeated stop sets live in stops-NN gradients and are linked with
xlink:href.

### Small Sizes

Derive the 16, 32 and 96 px variants from this master with the grids in the
Guides layer. Hand-tuned variants may simplify detail but keep the silhouette,
the light direction and the colors.

## `smuview-medium.svg`

![SmuView Logo Medium](./smuview-medium.svg)

Medium variant, designed for 96 px (used for 41-96 px)

## `smuview-small.svg`

![SmuView Logo Small](./smuview-small.svg)

Small variant, designed for 32 px (used for 25-40 px).

Display frame, dial, cables and probes sit on whole pixels, the stone outline
stays organic on purpose.

## `smuview-tiny.svg`

![SmuView Logo Tiny](./smuview-tiny.svg)

Tiny variant, designed for the 16 px grid (also used up to 24 px).

Everything is snapped to whole pixels: rectangles on integer coordinates, lines
1 px wide centered on pixel centers (x.5), circle extremes on pixel edges. Light
from the top left; rim light on the black parts at the bottom right.

## `generate-icons.sh`

[`generate-icons.sh`](./generate-icons.sh] builds PNGs, `smuview.ico` and
`smuview.icns` from the four SVGs next to this script. PNGs and the master SVG
are optimized for distribution.

All images are first compiled into `./build` and then installed into `../icons`.

Also generates an overview of the icons into the scripts directory.

## `smuview-overview.png`

![SmuView Logo Overview](./smuview-overview.png)

Overview of all icon resolutions with white and dark background. The overview
file `smuview-overview@2.png` is excluded in `.gitignore` to keep the repository
size reasonable.
