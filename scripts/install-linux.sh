#!/bin/bash
# Install Spanly for this user: the program in ~/.local/bin, its menu entry and icon (which also
# make spanly:// links open it), and the udev rule that lets it switch tablets into USB accessory
# mode (asks for your password once). Works from the release download or from a build.
#
# Usage: ./install-linux.sh [path/to/spanly]   install and start (default: the release's or build's spanly)
#        ./install-linux.sh --uninstall         quit and remove it (settings in ~/.config/spanly stay)
set -euo pipefail

HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BIN_DIR="$HOME/.local/bin"
APPS="${XDG_DATA_HOME:-$HOME/.local/share}/applications"
ICONS="${XDG_DATA_HOME:-$HOME/.local/share}/icons/hicolor/256x256/apps"
AUTOSTART="${XDG_CONFIG_HOME:-$HOME/.config}/autostart/spanly.desktop"
SERVICE="${XDG_CONFIG_HOME:-$HOME/.config}/systemd/user/spanly.service" # written by Spanly (Open at Login)
RULE=/etc/udev/rules.d/70-spanly.rules

# The first of these files that exists: the release archive's layout, then the repository's.
find_file() {
    for f in "$@"; do
        if [[ -f "$f" ]]; then
            echo "$f"
            return
        fi
    done
    echo "not found: $1 (build Spanly first: cmake --workflow linux-release)" >&2
    exit 1
}

quit_running() {
    if pkill -x spanly 2>/dev/null; then # it quits cleanly on SIGTERM
        for _ in 1 2 3 4 5 6 7 8 9 10; do
            pgrep -x spanly >/dev/null || break
            sleep 0.5
        done
    fi
}

if [[ "${1:-}" == "--uninstall" ]]; then
    quit_running
    systemctl --user stop spanly.service 2>/dev/null || true
    rm -f "$BIN_DIR/spanly" "$APPS/spanly.desktop" "$ICONS/spanly.png" "$AUTOSTART" "$SERVICE"
    systemctl --user daemon-reload 2>/dev/null || true
    update-desktop-database "$APPS" 2>/dev/null || true
    if [[ -f "$RULE" ]]; then
        echo "Removing the udev rule (needs your password)"
        sudo rm -f "$RULE" && sudo udevadm control --reload
    fi
    echo "Spanly removed."
    exit 0
fi

BIN="${1:-$(find_file "$HERE/spanly" "$HERE/../out/build/linux-release/spanly")}"
DESKTOP="$(find_file "$HERE/spanly.desktop" "$HERE/../packaging/linux/spanly.desktop")"
ICON="$(find_file "$HERE/spanly.png" "$HERE/../assets/linux-icon-256.png")"
RULES="$(find_file "$HERE/70-spanly.rules" "$HERE/../packaging/linux/70-spanly.rules")"

quit_running
mkdir -p "$BIN_DIR" "$APPS" "$ICONS"
install -m 755 "$BIN" "$BIN_DIR/spanly"
sed "s|^Exec=.*|Exec=$BIN_DIR/spanly %u|" "$DESKTOP" >"$APPS/spanly.desktop"
install -m 644 "$ICON" "$ICONS/spanly.png"
update-desktop-database "$APPS" 2>/dev/null || true
gtk-update-icon-cache -q "${ICONS%/256x256/apps}" 2>/dev/null || true
xdg-mime default spanly.desktop x-scheme-handler/spanly 2>/dev/null || true

if ! cmp -s "$RULES" "$RULE"; then
    echo "Installing the udev rule for USB accessory mode (needs your password)"
    sudo install -m 644 "$RULES" "$RULE" && sudo udevadm control --reload && sudo udevadm trigger --subsystem-match=usb
fi

nohup "$BIN_DIR/spanly" >/dev/null 2>&1 &
echo "Installed and started $BIN_DIR/spanly: look for its icon in the top bar (on GNOME, the AppIndicator"
echo "extension shows it). It opens at login; turn that off in its menu."
