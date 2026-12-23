#!/bin/bash
# Oryn Toggle Script

ACTION="$1"
ARG="$2"

CONFIG_FILE="$HOME/.config/oryn/config.conf"
LOG_FILE="/tmp/oryn-toggle.log"

if [ -z "$ACTION" ]; then
    echo "Usage: oryn-toggle {visibility|expand|play|next|prev|set-position|set-theme}"
    exit 1
fi

# Function to update config file
update_config() {
    local key="$1"
    local value="$2"
    
    if [ ! -f "$CONFIG_FILE" ]; then
        echo "Error: Config file not found at $CONFIG_FILE"
        exit 1
    fi
    
    # Update the config file
    sed -i "s/^$key = .*/$key = $value/" "$CONFIG_FILE"
}

set_theme_config() {
    local theme="$1"
    if grep -Eq '^[[:space:]]*theme[[:space:]]*=' "$CONFIG_FILE"; then
        sed -i "s/^[[:space:]]*theme[[:space:]]*=.*/theme = $theme/" "$CONFIG_FILE"
    else
        awk -v t="$theme" 'BEGIN{done=0} /^\[General\][[:space:]]*$/ && !done {print; print "theme = " t; done=1; next} {print}' "$CONFIG_FILE" > "$CONFIG_FILE.tmp" && mv "$CONFIG_FILE.tmp" "$CONFIG_FILE"
    fi
}

# Function to get oryn PID (not this script)
get_oryn_pid() {
    pgrep -x oryn-bin 2>/dev/null | head -n 1 || pgrep -x oryn 2>/dev/null | head -n 1
}

# Handle set-theme (change colors with slide animation)
if [ "$ACTION" = "set-theme" ]; then
    if [ "$ARG" = "--help" ] || [ "$ARG" = "-h" ]; then
        echo "Usage: oryn-toggle set-theme <theme-name>"
        echo "Available themes:"
        {
            ls -1 "$HOME/.local/share/oryn/themes/" 2>/dev/null
            ls -1 "/usr/share/oryn/themes/" 2>/dev/null
        } | sed 's/\.css$//' | sort -u | sed 's/^/   /'
        exit 0
    fi
    if [ -z "$ARG" ]; then
        echo "Usage: oryn-toggle set-theme <theme-name>"
        echo "Available themes:"
        # List from both locations
        if [ -d "$HOME/.local/share/oryn/themes" ]; then
            ls -1 "$HOME/.local/share/oryn/themes/" 2>/dev/null | sed 's/.css$//' | sed 's/^/   /'
        fi
        if [ -d "/usr/share/oryn/themes" ]; then
            ls -1 "/usr/share/oryn/themes/" 2>/dev/null | sed 's/.css$//' | sed 's/^/   /'
        fi
        exit 1
    fi
    
    STYLE_FILE="$HOME/.local/share/oryn/style.css"
    LAYOUT_FILE_USER="$HOME/.local/share/oryn/style-layout.css"
    LAYOUT_FILE_SYSTEM="/usr/share/oryn/style-layout.css"
    
    # Check user themes first, then system themes
    THEME_FILE=""
    if [ -f "$HOME/.local/share/oryn/themes/$ARG.css" ]; then
        THEME_FILE="$HOME/.local/share/oryn/themes/$ARG.css"
    elif [ -f "/usr/share/oryn/themes/$ARG.css" ]; then
        THEME_FILE="/usr/share/oryn/themes/$ARG.css"
    fi
    
    # Check if theme exists
    if [ -z "$THEME_FILE" ]; then
        echo "❌ Theme not found: $ARG"
        echo ""
        echo "Available themes:"
        echo "  User themes (~/.local/share/oryn/themes/):"
        if [ -d "$HOME/.local/share/oryn/themes" ]; then
            ls -1 "$HOME/.local/share/oryn/themes/" 2>/dev/null | sed 's/.css$//' | sed 's/^/    /'
        else
            echo "    (none - create custom themes here!)"
        fi
        echo ""
        echo "  System themes (/usr/share/oryn/themes/):"
        if [ -d "/usr/share/oryn/themes" ]; then
            ls -1 "/usr/share/oryn/themes/" 2>/dev/null | sed 's/.css$//' | sed 's/^/    /'
        else
            echo "    (none)"
        fi
        exit 1
    fi
    
    # Find layout file (prefer user, fallback to system)
    LAYOUT_FILE=""
    if [ -f "$LAYOUT_FILE_USER" ]; then
        LAYOUT_FILE="$LAYOUT_FILE_USER"
    elif [ -f "$LAYOUT_FILE_SYSTEM" ]; then
        LAYOUT_FILE="$LAYOUT_FILE_SYSTEM"
    else
        echo "❌ Error: style-layout.css not found"
        exit 1
    fi
    
    # Ensure style.css location exists (for AUR users)
    mkdir -p "$HOME/.local/share/oryn"
    
    # Check if oryn is running
    ORYN_PID=$(get_oryn_pid)
    
    if [ -n "$ORYN_PID" ]; then
        echo "Changing theme to: $ARG"
        
        # 1. Hide current instance
        kill -SIGUSR1 "$ORYN_PID" 2>/dev/null
        
        # 2. Wait for slide-out animation
        sleep 0.4
        
        # 3. Concatenate theme + layout into user's style.css and persist choice
        cat "$THEME_FILE" "$LAYOUT_FILE" > "$STYLE_FILE"
        set_theme_config "$ARG"
        
        # 4. Kill current instance
        kill -TERM "$ORYN_PID" 2>/dev/null
        
        # 5. Wait for process to fully exit
        sleep 0.3
        
        # 6. Find oryn binary
        ORYN_BIN=$(which oryn 2>/dev/null)
        
        if [ -z "$ORYN_BIN" ]; then
            # Try common locations
            if [ -x "$HOME/.local/bin/oryn" ]; then
                ORYN_BIN="$HOME/.local/bin/oryn"
            elif [ -x "/usr/bin/oryn" ]; then
                ORYN_BIN="/usr/bin/oryn"
            else
                echo "❌ Error: Could not find oryn binary"
                exit 1
            fi
        fi
        
        # 7. Restart oryn with --start-hidden (will slide in with new theme)
        "$ORYN_BIN" --start-hidden >> "$LOG_FILE" 2>&1 &
        
        # Give it a moment to start
        sleep 0.3
        
        # Verify it started
        if [ -n "$(get_oryn_pid)" ]; then
            echo "✅ Theme changed to: $ARG"
        else
            echo "⚠️  Theme updated but oryn failed to restart"
            echo "   Check log: $LOG_FILE"
        fi
    else
        # Just update theme if not running
        cat "$THEME_FILE" "$LAYOUT_FILE" > "$STYLE_FILE"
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
    
    # Check if oryn is running
    ORYN_PID=$(get_oryn_pid)
    
    if [ -n "$ORYN_PID" ]; then
        echo "Changing position to: $ARG"
        
        # 1. Hide current instance
        kill -SIGUSR1 "$ORYN_PID" 2>/dev/null
        
        # 2. Wait for slide-out animation
        sleep 0.4
        
        # 3. Update config
        update_config "edge" "$ARG"
        
        # 4. Kill current instance
        kill -TERM "$ORYN_PID" 2>/dev/null
        
        # 5. Wait for process to fully exit
        sleep 0.3
        
        # 6. Find oryn binary
        ORYN_BIN=$(which oryn 2>/dev/null)
        
        if [ -z "$ORYN_BIN" ]; then
            # Try common locations
            if [ -x "$HOME/.local/bin/oryn" ]; then
                ORYN_BIN="$HOME/.local/bin/oryn"
            elif [ -x "/usr/bin/oryn" ]; then
                ORYN_BIN="/usr/bin/oryn"
            else
                echo "❌ Error: Could not find oryn binary"
                echo "   Check that oryn is installed"
                exit 1
            fi
        fi
        
        echo "Using binary: $ORYN_BIN" > "$LOG_FILE"
        
        # 7. Restart oryn with --start-hidden
        # Try different methods
        
        # Method 1: Simple background with full path
        "$ORYN_BIN" --start-hidden >> "$LOG_FILE" 2>&1 &
        RESTART_PID=$!
        
        # Give it a moment to start
        sleep 0.3
        
        # Verify it started
        if [ -n "$(get_oryn_pid)" ]; then
            echo "✅ Position changed to: $ARG"
        else
            echo "⚠️  Config updated but oryn failed to restart"
            echo "   Check log: $LOG_FILE"
            if [ -f "$LOG_FILE" ]; then
                echo "   Last error:"
                tail -n 5 "$LOG_FILE" | sed 's/^/   /'
            fi
        fi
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
