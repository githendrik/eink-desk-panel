# Layout Simulators

Render panel layouts on the desktop, without flashing the ESP32.

- `sim42` compiles the **real** `src/screen_42.h` (the whole 4.2" screen).
- `sim579` compiles the **real** `src/solar_579.h` (the 5.79" solar block) and
  redraws the temperatures and pollen/UV row around it at their device
  coordinates, in six solar states.

Only the EPD primitives (`EPD_ShowStringUTF8`, `EPD_DrawLine`,
`EPD_DrawRectangle`, `EPD_DrawCircle`, `EPD_ShowPicture`, `Paint_SetPixel`) and
the Arduino `String` type are stubbed.

## Usage

```bash
cd sim
make open        # build + render + open both previews
make render      # build + write sim42_preview.png and sim579_preview.png
make clean
```

Requires `g++`, Pillow, and the PlatformIO library checkout for the fonts
(`pio run -e panel-42` once fetches it into `../.pio/libdeps`).

If `make` reports that Pillow is missing, either `pip3 install -r
requirements.txt` or `make venv` (creates `./.venv`). Override with
`make open PYTHON=/path/to/python3`.

## Files

| File | Purpose |
|---|---|
| `sim_epd.h` | EPD primitive stubs + framebuffer; text via the real u8g2 renderer |
| `Adafruit_GFX.h` | Minimal `Print` / `Adafruit_GFX` so U8g2_for_Adafruit_GFX builds on the host |
| `sim42.cpp` | 4.2" preview; includes `../src/screen_42.h` |
| `sim579.cpp` | 5.79" solar block preview; includes `../src/solar_579.h` |
| `data_stub.h` | Sample weather, calendar and solar data for `sim42` (edit to test other states) |
| `render.py` | Converts (and stacks) `.pgm` framebuffers into a 2x PNG |

## Accuracy

Text is rendered with the same u8g2 fonts and the same size -> font table
(`lib/EPD_GUI/EPD_utf8_fonts.h`) as the device, so widths and glyphs are
pixel-exact. Filled rectangles and circles mirror the device algorithms.

## Testing other states

Edit `data_stub.h`, e.g. `calendarTotalEvents`, `solar` or the history
generator, or pass a different time of day:

```bash
make -B sim42 SIM_FLAGS=-DSIM_NOW_MIN=1290 && ./sim42   # 21:30, full solar curve
```
