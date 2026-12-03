.PHONY: all render open clean venv

# The real u8g2 fonts come from the PlatformIO library checkout
# (run `pio run -e panel-42` once to fetch it).
U8G2_DIR ?= ../.pio/libdeps/panel-42/U8g2_for_Adafruit_GFX/src

CXX = g++
CC = cc
CXXFLAGS = -std=c++14 -I. -I../include -I../lib/EPD_GUI -I$(U8G2_DIR) -Wno-narrowing $(SIM_FLAGS)

FONT_OBJS = u8g2_fonts.o U8g2_for_Adafruit_GFX.o
SRC_DEPS = sim_epd.h ../src/solar_view.h ../lib/EPD_GUI/EPD_utf8_fonts.h ../lib/EPD_GUI/EPD_GUI.h

all: sim42 sim579

u8g2_fonts.o: $(U8G2_DIR)/u8g2_fonts.c
	$(CC) -O1 -c -o $@ $<

U8g2_for_Adafruit_GFX.o: $(U8G2_DIR)/U8g2_for_Adafruit_GFX.cpp Adafruit_GFX.h
	$(CXX) $(CXXFLAGS) -c -o $@ $<

# Both compile the REAL layout headers; only the EPD primitives are stubbed.
sim42: sim42.cpp data_stub.h ../src/screen_42.h $(SRC_DEPS) $(FONT_OBJS)
	$(CXX) $(CXXFLAGS) -o $@ sim42.cpp $(FONT_OBJS)

sim579: sim579.cpp ../src/solar_579.h $(SRC_DEPS) $(FONT_OBJS)
	$(CXX) $(CXXFLAGS) -o $@ sim579.cpp $(FONT_OBJS)

# Resolve a python3 that actually has Pillow: prefer $PYTHON, else python3,
# else fall back to the local venv created by `make venv`.
PYTHON ?= $(shell \
	if python3 -c 'import PIL' >/dev/null 2>&1; then echo python3; \
	elif [ -x .venv/bin/python3 ]; then echo .venv/bin/python3; \
	else echo python3; fi)

render: sim42 sim579
	@$(PYTHON) -c 'import PIL' 2>/dev/null || { \
		echo ""; \
		echo "Pillow is missing for: $(PYTHON)"; \
		echo "Fix with either:"; \
		echo "  pip3 install -r requirements.txt"; \
		echo "  make venv        (creates ./.venv with Pillow)"; \
		echo ""; \
		exit 1; }
	./sim42 sim42.pgm
	$(PYTHON) render.py sim42_preview.png sim42.pgm
	./sim579
	$(PYTHON) render.py sim579_preview.png sim579_day.pgm sim579_export.pgm sim579_night.pgm sim579_grid.pgm sim579_stale.pgm sim579_nodata.pgm

venv:
	python3 -m venv .venv
	.venv/bin/pip install -q -r requirements.txt
	@echo "Created ./.venv - now run: make open"

open: render
	open sim42_preview.png sim579_preview.png

clean:
	rm -rf .venv
	rm -f sim42 sim579 *.o *.pgm sim42_text.txt *_preview.png
