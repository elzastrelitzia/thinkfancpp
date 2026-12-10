#!/usr/bin/env bash
set -euo pipefail

dir="$(cd "$(dirname "$0")" && pwd)"
build_dir="$dir/build"

case "${1:-}" in
  --clean)
    rm -rf "$build_dir"
    exit 0
    ;;
  --uninstall)
    sudo rm -f /usr/local/bin/thinkfancpp /usr/local/bin/thinkfancpp-helper \
      /usr/local/share/polkit-1/actions/com.thinkfancpp.helper.policy \
      /usr/local/share/applications/thinkfancpp.desktop \
      /usr/local/share/icons/hicolor/1280x1280/apps/thinkfancpp.png \
      /usr/local/share/pixmaps/thinkfancpp.png
    sudo rm -f /etc/polkit-1/rules.d/com.thinkfancpp.helper.rules
    sudo gpasswd -d "$USER" thinkfancpp 2>/dev/null || true
    sudo groupdel thinkfancpp 2>/dev/null || true
    sudo pkill -x thinkfancpp 2>/dev/null || true
    sudo pkill -x thinkfancpp-helper 2>/dev/null || true
    sudo systemctl restart polkit
    exit 0
    ;;
  --install)
    cmake -S "$dir" -B "$build_dir" -DBUILD_TESTING=ON
    cmake --build "$build_dir"
    sudo cmake --install "$build_dir" --prefix /usr/local
    sudo groupadd -f thinkfancpp
    sudo usermod -aG thinkfancpp "$USER"
    sudo install -m 0644 "$dir/polkit/com.thinkfancpp.helper.rules" /etc/polkit-1/rules.d/
    sudo systemctl restart polkit
    echo ""
    echo "Log out and log back in (or run 'newgrp thinkfancpp') so the group takes effect."
    echo ""
    exit 0
    ;;
esac

cmake -S "$dir" -B "$build_dir" -DBUILD_TESTING=ON
cmake --build "$build_dir"
exec "$build_dir/thinkfancpp" "$@"
