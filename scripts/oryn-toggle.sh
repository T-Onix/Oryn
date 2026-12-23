#!/bin/bash
# Oryn Toggle Script

ACTION="$1"
ARG="$2"

case "${XDG_DATA_HOME:-}" in
    /*) DATA_HOME="$XDG_DATA_HOME" ;;
    *) DATA_HOME="$HOME/.local/share" ;;
esac
case "${XDG_CONFIG_HOME:-}" in
    /*) CONFIG_HOME="$XDG_CONFIG_HOME" ;;
    *) CONFIG_HOME="$HOME/.config" ;;
esac

DATA_DIR="$DATA_HOME/oryn"
CONFIG_FILE="$CONFIG_HOME/oryn/config.conf"

if [ -n "${XDG_RUNTIME_DIR:-}" ] && [ -d "$XDG_RUNTIME_DIR" ] && [ -w "$XDG_RUNTIME_DIR" ]; then
    LOG_FILE="$XDG_RUNTIME_DIR/oryn-toggle.log"
else
    case "${XDG_STATE_HOME:-}" in
        /*) STATE_HOME="$XDG_STATE_HOME" ;;
        *) STATE_HOME="$HOME/.local/state" ;;
    esac
    LOG_DIR="$STATE_HOME/oryn"
    if mkdir -p "$LOG_DIR" 2>/dev/null && [ -w "$LOG_DIR" ]; then
        LOG_FILE="$LOG_DIR/oryn-toggle.log"
    else
        LOG_FILE="${TMPDIR:-/tmp}/oryn-toggle-$(id -u).log"
    fi
fi

SELF="$0"
if command -v readlink >/dev/null 2>&1; then
    RESOLVED=$(readlink -f "$SELF" 2>/dev/null || true)
    [ -n "$RESOLVED" ] && SELF="$RESOLVED"
fi
SCRIPT_DIR=$(CDPATH= cd -- "$(dirname -- "$SELF")" 2>/dev/null && pwd)
SCRIPT_SHARE=""
SCRIPT_ASSETS=""
if [ -n "$SCRIPT_DIR" ]; then
    if [ -d "$SCRIPT_DIR/../share/oryn" ]; then
        SCRIPT_SHARE=$(CDPATH= cd -- "$SCRIPT_DIR/../share/oryn" 2>/dev/null && pwd)
    fi
    if [ -d "$SCRIPT_DIR/../assets" ]; then
        SCRIPT_ASSETS=$(CDPATH= cd -- "$SCRIPT_DIR/../assets" 2>/dev/null && pwd)
    fi
fi

if [ -z "$ACTION" ]; then
    echo "Usage: oryn-toggle {visibility|expand|play|next|prev|set-position|set-theme}"
    exit 1
fi

get_data_dirs() {
    printf '%s\n' "$DATA_DIR"
    [ -n "$SCRIPT_SHARE" ] && printf '%s\n' "$SCRIPT_SHARE"
    [ -n "$SCRIPT_ASSETS" ] && printf '%s\n' "$SCRIPT_ASSETS"
    printf '%s\n' "/usr/local/share/oryn"
    printf '%s\n' "/usr/share/oryn"
}

list_themes() {
    local dir file
    while IFS= read -r dir; do
        [ -d "$dir/themes" ] || continue
        for file in "$dir/themes"/*.css; do
            [ -f "$file" ] || continue
            basename "$file" .css
        done
    done < <(get_data_dirs) | sort -u
}

find_theme_file() {
    local name="$1" dir
    while IFS= read -r dir; do
        if [ -f "$dir/themes/$name.css" ]; then
            printf '%s\n' "$dir/themes/$name.css"
            return 0
        fi
    done < <(get_data_dirs)
    return 1
}

find_layout_file() {
    local dir
    while IFS= read -r dir; do
        if [ -f "$dir/style-layout.css" ]; then
            printf '%s\n' "$dir/style-layout.css"
            return 0
        fi
        if [ -f "$dir/css/style-layout.css" ]; then
            printf '%s\n' "$dir/css/style-layout.css"
            return 0
        fi
    done < <(get_data_dirs)
    return 1
}

# Function to update config file
update_config() {
    local key="$1"
    local value="$2"

    if [ ! -f "$CONFIG_FILE" ]; then
        echo "Error: Config file not found at $CONFIG_FILE"
        exit 1
    fi

    sed -i "s/^$key = .*/$key = $value/" "$CONFIG_FILE"
}

set_theme_config() {
    local theme="$1"
    [ -f "$CONFIG_FILE" ] || return 0
    if grep -Eq '^[[:space:]]*theme[[:space:]]*=' "$CONFIG_FILE"; then
        sed -i "s/^[[:space:]]*theme[[:space:]]*=.*/theme = $theme/" "$CONFIG_FILE"
    else
        awk -v t="$theme" 'BEGIN{done=0} /^\[General\][[:space:]]*$/ && !done {print; print "theme = " t; done=1; next} {print}' "$CONFIG_FILE" > "$CONFIG_FILE.tmp" && mv "$CONFIG_FILE.tmp" "$CONFIG_FILE"
    fi
}

# Function to get oryn PID (not this script)
get_oryn_pid() {
    local uid pid="" commfile comm p
    uid=$(id -u)
    if command -v pgrep >/dev/null 2>&1; then
        pid=$(pgrep -x -u "$uid" oryn 2>/dev/null | head -n 1)
        [ -n "$pid" ] || pid=$(pgrep -x -u "$uid" oryn-bin 2>/dev/null | head -n 1)
    fi
    if [ -z "$pid" ] && command -v pidof >/dev/null 2>&1; then
        for p in $(pidof oryn 2>/dev/null); do
            [ -O "/proc/$p" ] || continue
            pid="$p"
            break
        done
    fi
    if [ -z "$pid" ]; then
        for commfile in /proc/[0-9]*/comm; do
            [ -r "$commfile" ] && [ -O "$commfile" ] || continue
            read -r comm < "$commfile" 2>/dev/null || continue
            case "$comm" in
                oryn|oryn-bin)
                    p=${commfile#/proc/}
                    pid=${p%/comm}
                    break
                    ;;
            esac
        done
    fi
    [ -n "$pid" ] && printf '%s\n' "$pid"
}

resolve_oryn_bin() {
    local pid="${1:-}" exe cmd candidate
    if [ -n "$pid" ] && [ -r "/proc/$pid/exe" ] && command -v readlink >/dev/null 2>&1; then
        exe=$(readlink "/proc/$pid/exe" 2>/dev/null || true)
        case "$exe" in
            *" (deleted)") exe="" ;;
        esac
        if [ -n "$exe" ] && [ -x "$exe" ]; then
            printf '%s\n' "$exe"
            return 0
        fi
    fi
    cmd=$(command -v oryn 2>/dev/null || true)
    if [ -n "$cmd" ] && [ -x "$cmd" ]; then
        printf '%s\n' "$cmd"
        return 0
    fi
    for candidate in \
        "$HOME/.local/bin/oryn" \
        "$SCRIPT_DIR/oryn" \
        "/usr/local/bin/oryn" \
        "/usr/bin/oryn" \
        "/bin/oryn"; do
        if [ -n "$candidate" ] && [ -x "$candidate" ]; then
            printf '%s\n' "$candidate"
            return 0
        fi
    done
    return 1
}

restart_running_oryn() {
    local pid="$1" bin="$2" success_msg="$3" fail_msg="$4"
    kill -TERM "$pid" 2>/dev/null || true
    sleep 0.3
    echo "Using binary: $bin" >> "$LOG_FILE"
    "$bin" --start-hidden >> "$LOG_FILE" 2>&1 &
    sleep 0.3
    if [ -n "$(get_oryn_pid)" ]; then
        echo "✅ $success_msg"
    else
        echo "⚠️  $fail_msg"
        echo "   Check log: $LOG_FILE"
        if [ -f "$LOG_FILE" ]; then
            echo "   Last error:"
            tail -n 5 "$LOG_FILE" | sed 's/^/   /'
        fi
    fi
}

# Handle set-theme (change colors with slide animation)
if [ "$ACTION" = "set-theme" ]; then
    if [ "$ARG" = "--help" ] || [ "$ARG" = "-h" ]; then
        echo "Usage: oryn-toggle set-theme <theme-name>"
        echo "Available themes:"
        list_themes | sed 's/^/   /'
        exit 0
    fi
    if [ -z "$ARG" ]; then
        echo "Usage: oryn-toggle set-theme <theme-name>"
        echo "Available themes:"
        list_themes | sed 's/^/   /'
        exit 1
    fi
    case "$ARG" in
        */*|.*|*..*)
            echo "❌ Invalid theme name: $ARG"
            exit 1
            ;;
    esac

    STYLE_FILE="$DATA_DIR/style.css"

    THEME_FILE=$(find_theme_file "$ARG") || THEME_FILE=""
    if [ -z "$THEME_FILE" ]; then
        echo "❌ Theme not found: $ARG"
        echo ""
        echo "Available themes:"
        list_themes | sed 's/^/    /'
        exit 1
    fi

    LAYOUT_FILE=$(find_layout_file) || LAYOUT_FILE=""
    if [ -z "$LAYOUT_FILE" ]; then
        echo "❌ Error: style-layout.css not found"
        exit 1
    fi

    mkdir -p "$DATA_DIR"

    # Check if oryn is running
    ORYN_PID=$(get_oryn_pid)

    if [ -n "$ORYN_PID" ]; then
        ORYN_BIN=$(resolve_oryn_bin "$ORYN_PID") || ORYN_BIN=""
        if [ -z "$ORYN_BIN" ]; then
            echo "❌ Error: Could not find oryn binary"
            exit 1
        fi

        echo "Changing theme to: $ARG"

        # 1. Hide current instance
        kill -SIGUSR1 "$ORYN_PID" 2>/dev/null || true

        # 2. Wait for slide-out animation
        sleep 0.4

        # 3. Concatenate theme + layout into user's style.css and persist choice
        if ! cat "$THEME_FILE" "$LAYOUT_FILE" > "$STYLE_FILE"; then
            echo "❌ Error: Could not write $STYLE_FILE"
            exit 1
        fi
        set_theme_config "$ARG"

        # 4. Restart with --start-hidden (will slide in with new theme)
        restart_running_oryn "$ORYN_PID" "$ORYN_BIN" \
            "Theme changed to: $ARG" "Theme updated but oryn failed to restart"
    else
        # Just update theme if not running
        if ! cat "$THEME_FILE" "$LAYOUT_FILE" > "$STYLE_FILE"; then
            echo "❌ Error: Could not write $STYLE_FILE"
            exit 1
        fi
        set_theme_config "$ARG"
        echo "✅ Theme updated. Start oryn to see changes."
    fi

    exit 0
fi

# Handle set-position (doesn't require oryn to be running)
if [ "$ACTION" = "set-position" ]; then
    if [ -z "$ARG" ]; then
        echo "Usage: oryn-toggle set-position {left|right|top|bottom}"
        exit 1
    fi

    # Validate position
    case "$ARG" in
        left|right|top|bottom)
            ;;
        *)
            echo "Invalid position: $ARG"
            echo "Valid positions: left, right, top, bottom"
            exit 1
            ;;
    esac

    if [ ! -f "$CONFIG_FILE" ]; then
        echo "Error: Config file not found at $CONFIG_FILE"
        exit 1
    fi

    # Check if oryn is running
    ORYN_PID=$(get_oryn_pid)

    if [ -n "$ORYN_PID" ]; then
        ORYN_BIN=$(resolve_oryn_bin "$ORYN_PID") || ORYN_BIN=""
        if [ -z "$ORYN_BIN" ]; then
            echo "❌ Error: Could not find oryn binary"
            echo "   Check that oryn is installed"
            exit 1
        fi

        echo "Changing position to: $ARG"

        # 1. Hide current instance
        kill -SIGUSR1 "$ORYN_PID" 2>/dev/null || true

        # 2. Wait for slide-out animation
        sleep 0.4

        # 3. Update config
        update_config "edge" "$ARG"

        # 4. Restart with --start-hidden
        restart_running_oryn "$ORYN_PID" "$ORYN_BIN" \
            "Position changed to: $ARG" "Config updated but oryn failed to restart"
    else
        # Just update config if not running
        update_config "edge" "$ARG"
        echo "✅ Config updated. Start oryn to see changes."
    fi

    exit 0
fi

# For all other actions, require oryn to be running
ORYN_PID=$(get_oryn_pid)

if [ -z "$ORYN_PID" ]; then
    echo "Oryn is not running"
    exit 1
fi

# Handle other actions (send signal to specific PID)
case "$ACTION" in
    visibility)
        kill -SIGUSR1 "$ORYN_PID"
        ;;
    expand)
        kill -SIGUSR2 "$ORYN_PID"
        ;;
    play)
        kill -SIGRTMIN "$ORYN_PID"
        ;;
    next)
        kill -SIGRTMIN+1 "$ORYN_PID"
        ;;
    prev)
        kill -SIGRTMIN+2 "$ORYN_PID"
        ;;
    *)
        echo "Invalid action: $ACTION"
        echo "Usage: oryn-toggle {visibility|expand|play|next|prev|set-position|set-theme}"
        exit 1
        ;;
esac
