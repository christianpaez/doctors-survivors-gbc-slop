GBDK_HOME ?= /home/antigravity/tools/gbdk
LCC = $(GBDK_HOME)/bin/lcc

# -Wm-yc: CGB+DMG dual compatible cartridge header
# -Wm-yn: Internal cartridge title (max 15 chars uppercase)
CFLAGS = -Wa-l -Wl-m -Wl-j -Wm-yc -Wm-yn"DOCSURV"

TARGET = build/doctor_survivors.gbc
SRCS = src/main.c src/input.c src/player.c src/enemies.c src/weapons.c src/powerups.c src/map.c src/hud.c src/sfx.c src/assets.c
HDRS = src/assets.h src/input.h src/player.h src/enemies.h src/weapons.h src/powerups.h src/map.h src/hud.h src/sfx.h

.PHONY: all clean assets

all: $(TARGET)

assets:
	python3 gen_assets.py

src/assets.h src/assets.c: gen_assets.py
	python3 gen_assets.py

$(TARGET): $(SRCS) $(HDRS)
	@mkdir -p build
	$(LCC) $(CFLAGS) -o $(TARGET) $(SRCS)
	@ls -lh $(TARGET)

clean:
	rm -rf build
