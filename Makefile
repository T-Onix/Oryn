CC ?= cc
CFLAGS = `pkg-config --cflags gtk4 gtk4-layer-shell-0`
LIBS = `pkg-config --libs gtk4 gtk4-layer-shell-0 gio-2.0 gdk-pixbuf-2.0 libpulse` -lm
TARGET = oryn
SRC_DIR = src
SRC = $(SRC_DIR)/main.c $(SRC_DIR)/layout.c $(SRC_DIR)/paths.c $(SRC_DIR)/notification.c $(SRC_DIR)/art.c $(SRC_DIR)/volume.c $(SRC_DIR)/visualizer.c $(SRC_DIR)/vertical_display.c $(SRC_DIR)/morph-animation-system.c
HDR = $(wildcard $(SRC_DIR)/*.h)

# Installation paths
PREFIX ?= $(HOME)/.local
BINDIR = $(PREFIX)/bin
DATADIR = $(PREFIX)/share/oryn
FONTDIR = $(PREFIX)/share/fonts/oryn
ASSET_DIR = assets

all: $(TARGET)

$(TARGET): $(SRC) $(HDR)
	$(CC) $(SRC) -o $(TARGET) $(CFLAGS) $(LIBS)

clean:
	rm -f $(TARGET)

install: $(TARGET)
	@echo "Installing Oryn to $(PREFIX)..."
	install -Dm755 "$(TARGET)" "$(BINDIR)/$(TARGET)"
	install -Dm755 scripts/oryn-toggle.sh "$(BINDIR)/oryn-toggle"
	install -Dm644 "$(ASSET_DIR)/css/style.css" "$(DATADIR)/style.css"
	install -Dm644 "$(ASSET_DIR)/css/style-layout.css" "$(DATADIR)/style-layout.css"
	install -d "$(DATADIR)/icons" "$(DATADIR)/themes" "$(FONTDIR)"
	install -m644 "$(ASSET_DIR)"/icons/*.svg "$(DATADIR)/icons/"
	install -m644 "$(ASSET_DIR)"/themes/*.css "$(DATADIR)/themes/"
	install -m644 "$(ASSET_DIR)/fonts/VT323-Regular.ttf" "$(FONTDIR)/"
	@if command -v fc-cache >/dev/null 2>&1; then fc-cache -f "$(FONTDIR)"; fi
	@echo "Installation complete!"
	@echo "Files installed to: $(DATADIR)"
	@echo "Binary installed to: $(BINDIR)/$(TARGET)"
	@echo ""
	@echo "Run 'oryn' to start"

uninstall:
	@echo "Uninstalling Oryn..."
	rm -f "$(BINDIR)/$(TARGET)"
	rm -f "$(BINDIR)/oryn-toggle"
	rm -rf "$(DATADIR)"
	rm -rf "$(FONTDIR)"
	@echo "Uninstall complete!"

run: $(TARGET)
	./$(TARGET)

.PHONY: all clean install uninstall run
