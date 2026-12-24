# Oryn

Oryn is a music control dock for Wayland desktops. It sits on any edge of your screen, connects to MPRIS-compatible players such as Spotify, VLC, and MPD, and shows album art, track details, and playback controls. When you leave it idle, it can turn into an audio visualizer or a retro dot-matrix display.

It was built and tested on Niri and works on any Wayland compositor that supports GTK4 and wlr-layer-shell, including Hyprland, Sway, river, Wayfire, and labwc. Because Oryn is a layer-shell dock, it exits with a clear message on X11 and on Wayland compositors without layer-shell support (such as GNOME).

## Demo

<img width="960" alt="Oryn demo" src="https://ik.imagekit.io/dgg8it5ir/demo.gif" />

## Screenshots

Horizontal layout:

<img width="449" alt="Oryn horizontal layout" src="https://github.com/user-attachments/assets/0b1bede5-102b-484b-ab23-d7a6f87fe8ac" />

Vertical layout:

<img width="313" alt="Oryn vertical layout" src="https://github.com/user-attachments/assets/432a85ad-a013-400c-9652-2481ff9a93ad" />

Idle audio visualizer:

<img width="361" alt="Oryn audio visualizer" src="https://github.com/user-attachments/assets/02424fab-6da7-40a3-bf45-a69595a299fb" />

Vertical dot-matrix display:

<img width="1366" alt="Oryn dot-matrix display" src="https://github.com/user-attachments/assets/b7bd1bc0-f56f-437c-b938-adc9210e3c83" />

## Features

- 27 built-in themes, including Catppuccin Mocha, Rosé Pine, Tokyo Night, Nord, Dracula, Gruvbox, and Everforest
- Live theme, position, layer, display, and auto-hide changes from the settings panel
- Dock placement on the top, bottom, left, or right edge
- Immediate position changes across all four screen edges without restarting
- Direct MPD next/previous for Oryn controls, avoiding mpd-mpris cover-art stalls
- MPRIS playback controls, album art, live progress, and track info
- Local music fallback that plays audio files from a directory with `mpg123` when no MPRIS player is active
- Built-in settings panel with live theme previews and persistent settings
- Expandable panel with a scrolling track title
- Immersive view with artwork, visualizer, searchable queue, and MPD track switching
- Click outside or press `Esc` to leave immersive view
- Auto-hide after 10 seconds of inactivity, with hover-to-reveal at the dock edge
- Volume slider on double-clicking the album cover
- Audio visualizer idle mode in horizontal layouts
- Dot-matrix idle mode in vertical layouts
- Now-playing notifications
- Configurable layer, exclusive zone, and player preference
- Keybind-friendly commands for visibility, playback, themes, and position
- Low idle usage, around 80-95 MB of RAM and under 0.3% CPU

## Themes

Theme names can be picked in the settings panel or passed to `oryn-toggle set-theme`:

| Theme | Look |
| --- | --- |
| `mystic-portal` | Purple and pink portal with blue depths (default) |
| `nebula` | Deep space with orange stars and teal nebulae |
| `octane` | Pure black and white minimalist |
| `noir-esque` | Dark backdrop with cream and gold accents |
| `emerald-splash` | Dark forest with bright emerald and mint |
| `pink-europa` | Dark silhouettes with a pink and peach sunset |
| `glacier` | Icy white with glacier blue accents |
| `midnight-city` | Dark cityscape with bright blue accents |
| `prismarine-wave` | Turquoise ocean waves |
| `pink-punk` | Soft pink clouds with hot pink accents |
| `love-sick` | Rainy night with hot pink and orange neon |
| `lucid-dreaming` | Dark base with pink, purple, and cyan retro colors |
| `neo-lights` | Dark base with multi-color neon accents |
| `deathstar` | Dark smoky silver and cyan racing look |
| `catppuccin-mocha` | Soft pastel dark theme with blue, cyan, and mauve accents |
| `rose-pine` | Muted dark theme with rose, iris, and foam accents |
| `tokyo-night` | Deep blue night theme with blue, cyan, and purple accents |
| `nord` | Arctic blue-grey palette with frost and aurora accents |
| `dracula` | Dark purple-grey palette with pink, cyan, and green accents |
| `gruvbox` | Warm retro dark palette with orange, yellow, and aqua accents |
| `everforest` | Calm forest green palette with warm cream and earthy accents |
| `one-dark` | Charcoal palette with blue, purple, and green accents |
| `monokai` | Warm charcoal palette with pink, orange, and cyan accents |
| `kanagawa` | Ink-wash dark palette with wave blue and sakura accents |
| `solarized-dark` | Deep teal palette with cyan, blue, and magenta accents |
| `catppuccin-latte` | Light pastel palette with blue, mauve, and pink accents |
| `gruvbox-light` | Warm paper palette with orange, green, and aqua accents |

```bash
oryn --help                              # see every installed theme
oryn-toggle set-theme catppuccin-mocha
oryn-toggle set-theme rose-pine
oryn-toggle set-theme tokyo-night
```

Switching themes from the settings panel applies immediately with a live preview. `oryn-toggle set-theme` restarts Oryn with a slide animation to apply the change. You can preview the themes in [THEMES.md](THEMES.md).

## Installation

### Dependencies

Oryn needs GTK4, gtk4-layer-shell, GLib, GdkPixbuf, and PulseAudio development files.

Arch Linux and Manjaro:

```bash
sudo pacman -S base-devel gtk4 gtk4-layer-shell pulseaudio glib-networking librsvg fontconfig
```

Ubuntu and Debian:

```bash
sudo apt install build-essential pkg-config libgtk-4-dev libgtk4-layer-shell-dev libpulse-dev libglib2.0-dev libgdk-pixbuf-2.0-dev glib-networking librsvg2-common fontconfig
```

Fedora:

```bash
sudo dnf install gcc make pkgconf-pkg-config gtk4-devel gtk4-layer-shell-devel pulseaudio-libs-devel glib2-devel gdk-pixbuf2-devel glib-networking librsvg2 fontconfig
```

`mpg123` is optional and only needed if you use local music playback when no MPRIS player is running.

### Install from source with make

```bash
git clone https://github.com/T-Onix/Oryn.git
cd Oryn
make
make install
```

`make install` defaults to `PREFIX=~/.local`: it copies the binary to `~/.local/bin/oryn` and the control script to `~/.local/bin/oryn-toggle`, installs the styles, icons, and themes to `~/.local/share/oryn`, installs the font to `~/.local/share/fonts/oryn`, then runs `fc-cache` when available. Use `make install PREFIX=/usr/local` or another prefix for a different install location; Oryn finds resources relative to the installed executable, then checks `$XDG_DATA_HOME/oryn`, `/usr/local/share/oryn`, and `/usr/share/oryn`.

Make sure `~/.local/bin` is in your `PATH`, then start Oryn:

```bash
oryn
```

Oryn creates `$XDG_CONFIG_HOME/oryn/config.conf` (default `~/.config/oryn/config.conf`) on first run. Resource lookup uses `$XDG_DATA_HOME/oryn` (default `~/.local/share/oryn`) for user themes and icon/CSS overrides. `oryn-toggle` follows the same XDG directories and also checks resource directories relative to the script and executable.

### Manual install

If you prefer not to use the Makefile installer, build the binary and copy the files yourself:

```bash
git clone https://github.com/T-Onix/Oryn.git
cd Oryn
make

mkdir -p ~/.local/bin ~/.local/share/oryn/icons ~/.local/share/oryn/themes ~/.local/share/fonts/oryn
install -m755 oryn ~/.local/bin/oryn
install -m755 scripts/oryn-toggle.sh ~/.local/bin/oryn-toggle
install -m644 assets/css/style.css assets/css/style-layout.css ~/.local/share/oryn/
install -m644 assets/icons/*.svg ~/.local/share/oryn/icons/
install -m644 assets/themes/*.css ~/.local/share/oryn/themes/
install -m644 assets/fonts/VT323-Regular.ttf ~/.local/share/fonts/oryn/
fc-cache -f ~/.local/share/fonts/oryn
```

Then run `oryn`.

### Try it without installing

You can run Oryn straight from the checkout. It reads the local `assets/` files in that case, while still using `~/.config/oryn/config.conf`:

```bash
git clone https://github.com/T-Onix/Oryn.git
cd Oryn
make
./oryn
```

Project layout:

- `src/` - C sources and headers
- `assets/css/` - base styles and layout CSS
- `assets/icons/` - button and volume icons
- `assets/themes/` - built-in theme CSS files
- `assets/fonts/` - bundled VT323 font
- `scripts/` - `oryn-toggle` control script
- `config/` - example `config.conf`

To remove a make install:

```bash
make uninstall
```

That removes the binary, `oryn-toggle`, `~/.local/share/oryn`, and `~/.local/share/fonts/oryn`. Delete `~/.config/oryn` too if you want a clean removal.

## Usage

1. Start a music player that supports MPRIS, such as Spotify, VLC, or MPD with mpDris2.
2. Run `oryn` (or `oryn -s` to run silently in the background).
3. Use the dock controls or `oryn-toggle` to control playback and the window.

Common commands:

```bash
oryn-toggle visibility        # hide or show the dock
oryn-toggle expand            # toggle the expandable track panel
oryn-toggle play              # play or pause
oryn-toggle next              # next track
oryn-toggle prev              # previous track
oryn-toggle set-position left # left, right, top, or bottom
oryn-toggle set-theme tokyo-night
```

### Supported players

Fully supported: Spotify desktop, VLC, and other MPRIS2 players such as Rhythmbox, Audacious, and MPD with mpDris2.

Local fallback: if no MPRIS player is active, Oryn plays audio files from `music_dir` recursively using `command` (default `mpg123`). Leave `music_dir` empty to disable it.

Expanded view has a gear button that opens the settings panel. Choose a theme with live preview and edit the other Oryn settings from one place; changes save to `~/.config/oryn/config.conf` automatically. Edge, layer, display, and auto-hide changes apply immediately.

Limited support: web browsers, which usually expose basic playback controls and less metadata.

## Configuration

Edit `~/.config/oryn/config.conf`:

```conf
# Oryn Configuration File

[General]
# Edge to anchor Oryn to
# Options: right, left, top, bottom
edge = right

# Margin from the screen edge (in pixels)
margin = 10

# Layer to render on
# Options: background, bottom, top, overlay
layer = top

# Exclusive zone: 0 = respect other surfaces, -1 = overlap everything
exclusive_zone = 0

# Auto-hide the dock after 10 seconds of inactivity
# Options: on, off
auto_hide = on

# Optional theme name from the installed themes (also written by the settings panel)
# theme = mystic-portal

[MusicPlayer]
# Comma-separated player preference, first match wins
preference = spotify,vlc,firefox,brave

[LocalMusic]
# Fallback player used when no MPRIS player is active
command = mpg123
music_dir = ~/Music

[Keybinds]
toggle_visibility = Super+Shift+M
toggle_expand = Super+M

[Notifications]
enabled = true
now_playing = true

[Visualizer]
# Horizontal layouts only
enabled = true
idle_timeout = 30

[VerticalDisplay]
# Vertical layouts only
enabled = true
idle_timeout = 5
```

The `layer` and `exclusive_zone` options use the `wlr-layer-shell` protocol, so they work on any compatible Wayland compositor, not just Hyprland.

All settings, including theme, edge, layer, display options, and auto-hide, can be changed from the settings panel and apply immediately. `oryn-toggle` can also switch themes and positions for you; those CLI commands restart Oryn to apply the change.

## Customization

### Custom themes

Themes are plain CSS files that set the variables in `:root` and the visualizer and dot-matrix colors. Built-in themes are in [`assets/themes/`](assets/themes/), and user themes override them in `${XDG_DATA_HOME:-$HOME/.local/share}/oryn/themes/`. To make your own:

```bash
mkdir -p ~/.local/share/oryn/themes
cp ~/.local/share/oryn/themes/mystic-portal.css ~/.local/share/oryn/themes/my-theme.css
```

Edit `~/.local/share/oryn/themes/my-theme.css`, then apply it:

```bash
oryn-toggle set-theme my-theme
```

User themes in `~/.local/share/oryn/themes/` (or `$XDG_DATA_HOME/oryn/themes/` if set) take priority over built-in, `/usr/local/share/oryn/themes/`, and `/usr/share/oryn/themes/` themes.

### Theme variables

The main variables are:

- Background colors: `--bg-primary`, `--bg-secondary`, `--bg-album-cover`, `--bg-album-secondary`
- Button colors: `--btn-default*`, `--btn-play*`, `--btn-expand*`
- Progress and slider: `--progress-*`, `--handle-*`
- Text: `--text-primary`, `--text-secondary`, `--text-tertiary`, `--text-muted`
- Borders and shadows: `--border-*`, `--shadow-*`
- Layout: `--border-radius-*`, `--padding-*`

The easiest way to start is to copy an existing theme and change its colors.

## Keybinds

If your compositor does not include `~/.local/bin` in its command `PATH`, use the full path to `oryn-toggle` in keybinds and startup commands.

### Hyprland

Add to `~/.config/hypr/hyprland.conf`:

```conf
# Window controls
bind = SUPER_SHIFT, M, exec, oryn-toggle visibility
bind = SUPER, M, exec, oryn-toggle expand

# Media controls
bind = SUPER, P, exec, oryn-toggle play
bind = SUPER, PERIOD, exec, oryn-toggle next
bind = SUPER, COMMA, exec, oryn-toggle prev

# Themes
bind = SUPER_SHIFT, T, exec, oryn-toggle set-theme tokyo-night
bind = SUPER_CTRL, T, exec, oryn-toggle set-theme catppuccin-mocha

# Position
bind = SUPER_SHIFT, LEFT, exec, oryn-toggle set-position left
bind = SUPER_SHIFT, RIGHT, exec, oryn-toggle set-position right
bind = SUPER_SHIFT, UP, exec, oryn-toggle set-position top
bind = SUPER_SHIFT, DOWN, exec, oryn-toggle set-position bottom
```

Reload with `hyprctl reload`.

### Niri

Add to `~/.config/niri/config.kdl`:

```kdl
binds {
    // Window controls
    MOD+SHIFT+M { spawn-sh "$HOME/.local/bin/oryn-toggle visibility"; }
    MOD+M { spawn-sh "$HOME/.local/bin/oryn-toggle expand"; }

    // Media controls
    MOD+P { spawn-sh "$HOME/.local/bin/oryn-toggle play"; }
    MOD+PERIOD { spawn-sh "$HOME/.local/bin/oryn-toggle next"; }
    MOD+COMMA { spawn-sh "$HOME/.local/bin/oryn-toggle prev"; }

    // Themes
    MOD+SHIFT+T { spawn-sh "$HOME/.local/bin/oryn-toggle set-theme rose-pine"; }

    // Position
    MOD+SHIFT+LEFT { spawn-sh "$HOME/.local/bin/oryn-toggle set-position left"; }
    MOD+SHIFT+RIGHT { spawn-sh "$HOME/.local/bin/oryn-toggle set-position right"; }
    MOD+SHIFT+UP { spawn-sh "$HOME/.local/bin/oryn-toggle set-position top"; }
    MOD+SHIFT+DOWN { spawn-sh "$HOME/.local/bin/oryn-toggle set-position bottom"; }
}
```

Reload with `niri msg action load-config-file`.

### Sway

Add to `~/.config/sway/config`:

```conf
# Window controls
bindsym $mod+Shift+M exec oryn-toggle visibility
bindsym $mod+M exec oryn-toggle expand

# Media controls
bindsym $mod+P exec oryn-toggle play
bindsym $mod+period exec oryn-toggle next
bindsym $mod+comma exec oryn-toggle prev

# Themes
bindsym $mod+Shift+T exec oryn-toggle set-theme tokyo-night

# Position
bindsym $mod+Shift+Left exec oryn-toggle set-position left
bindsym $mod+Shift+Right exec oryn-toggle set-position right
bindsym $mod+Shift+Up exec oryn-toggle set-position top
bindsym $mod+Shift+Down exec oryn-toggle set-position bottom
```

Reload with `swaymsg reload`.

### Auto-start

Hyprland:

```conf
exec-once = oryn
```

Niri:

```kdl
spawn-sh-at-startup "$HOME/.local/bin/oryn"
```

Niri may not include `~/.local/bin` in the startup `PATH`, so use the full path.

Sway:

```conf
exec oryn
```

## Troubleshooting

### Oryn exits with a wlr-layer-shell message

Oryn needs a Wayland session whose compositor implements `wlr-layer-shell` (Niri, Hyprland, Sway, river, Wayfire, labwc, and similar). Layer-shell docks cannot run on X11 or on Wayland compositors without that protocol, such as GNOME.

### Black box around Oryn in Hyprland

Add this to `hyprland.conf`:

```conf
layerrule = noblur, oryn
layerrule = noblur, oryn-autohide
layerrule = noblur, oryn-notification
```

### Themes or position changes do not work

1. Make sure Oryn is running.
2. Test the command directly, for example `oryn-toggle set-theme nebula`.
3. Check that the themes exist in `~/.local/share/oryn/themes/`, `$XDG_DATA_HOME/oryn/themes/`, your install prefix's `share/oryn/themes/`, or `/usr/share/oryn/themes/`.
4. If `oryn-toggle` restarts Oryn, check the log at `$XDG_RUNTIME_DIR/oryn-toggle.log` (or `$XDG_STATE_HOME/oryn/oryn-toggle.log`).

### MPD next/previous is slow or hangs when pressed rapidly

`mpd-mpris` extracts embedded cover art synchronously for every track change. Tracks with large embedded images can make its MPRIS `Next` and `Previous` calls block for seconds, so quickly pressing media keys bound to `playerctl` or `swayosd-client --playerctl` queues up and appears to hang.

When MPD is the active player, `oryn-toggle next` and `oryn-toggle prev` (and Oryn's on-screen controls) send `next` and `previous` directly to MPD on `127.0.0.1:6600`, falling back to MPRIS for other players. Bind your media keys to Oryn instead of `playerctl`:

```kdl
XF86AudioNext allow-when-locked=true { spawn-sh "$HOME/.local/bin/oryn-toggle next"; }
XF86AudioPrev allow-when-locked=true { spawn-sh "$HOME/.local/bin/oryn-toggle prev"; }
```

`oryn-toggle next` and `oryn-toggle prev` work with Spotify, VLC, and other MPRIS players too.

### Other issues

Open an issue at [GitHub Issues](https://github.com/T-Onix/Oryn/issues).

## Technical details

- Language: C
- GUI: GTK4
- Layer shell: gtk4-layer-shell
- Audio: PulseAudio
- IPC: D-Bus and MPRIS2
- Memory: about 80-95 MB base, around 100-110 MB with visualizer
- CPU: under 0.3% idle, under 2% with visualizer

### File paths

Local install paths:

- Binary: `~/.local/bin/oryn`
- Toggle script: `~/.local/bin/oryn-toggle`
- Resources: `~/.local/share/oryn/`
- Themes: `~/.local/share/oryn/themes/`
- CSS: `~/.local/share/oryn/style.css`
- Config: `~/.config/oryn/config.conf`

Resources are searched in this order:

1. `$XDG_DATA_HOME/oryn/` (default `~/.local/share/oryn/`)
2. `assets/` next to the executable or in the current checkout directory
3. `<install-prefix>/share/oryn/` relative to the executable
4. `/usr/local/share/oryn/`
5. `/usr/share/oryn/`

`$XDG_CONFIG_HOME` and `$XDG_DATA_HOME` are honored when set to absolute paths. `oryn-toggle` uses `$XDG_RUNTIME_DIR` for its log when available.

## Contributing

Issues and pull requests are welcome. If you make a theme you want to share, open a discussion or issue with the CSS file.

- [GitHub Issues](https://github.com/T-Onix/Oryn/issues)
- [GitHub Discussions](https://github.com/T-Onix/Oryn/discussions)

## License

GNU General Public License v3.0. See [LICENSE](LICENSE).

## Acknowledgments

- Built with [GTK4](https://gtk.org/)
- Uses [gtk4-layer-shell](https://github.com/wmww/gtk-layer-shell)
- Audio through [PulseAudio](https://www.freedesktop.org/wiki/Software/PulseAudio/)
- Inspired by [waybar](https://github.com/Alexays/Waybar)
- Thanks to [HyprWave](https://github.com/shantanubaddar/hyprwave)
