#!/bin/sh
# SPDX-License-Identifier: MIT
set -eu
HERE=$(CDPATH= cd -- "$(dirname "$0")/.." && pwd)
BIN=${1:?path to rebuilt usb_hid}
FILTER=${2:?path to built macbook_touchpad_swipe input filter}
# On the matching x86_64 RenkuOS system, or on a build host with
# PACKAGE set to the build tree's host `package` tool.
PACKAGE=${PACKAGE:-package}
if [ "$(uname -s)" = Haiku ]; then
 package list /boot/system/packages/haiku-*.hpkg | grep -F 'version: r1~beta6_hrev60072_269_dirty-1' >/dev/null
 [ "$(uname -m)" = x86_64 ]
elif [ "$PACKAGE" = package ]; then
 echo "not on RenkuOS: set PACKAGE to the build tree's host package tool" >&2
 exit 2
fi
STAGE=$(mktemp -d /tmp/macbook-touchpad.XXXXXX)
trap 'rm -rf "$STAGE"' EXIT HUP INT TERM
mkdir -p "$STAGE/add-ons/kernel/drivers/bin" "$STAGE/add-ons/input_server/filters" \
 "$STAGE/documentation/packages/macbook-touchpad"
cat "$BIN" > "$STAGE/add-ons/kernel/drivers/bin/usb_hid"
cat "$FILTER" > "$STAGE/add-ons/input_server/filters/macbook_touchpad_swipe"
chmod 755 "$STAGE/add-ons/kernel/drivers/bin/usb_hid" "$STAGE/add-ons/input_server/filters/macbook_touchpad_swipe"
touch "$STAGE/add-ons/kernel/drivers/bin/usb_hid" "$STAGE/add-ons/input_server/filters/macbook_touchpad_swipe"
cp "$HERE/"*.md "$HERE/macbook-touchpad.patch" "$STAGE/documentation/packages/macbook-touchpad/"
cp -R "$HERE/src" "$HERE/tests" "$HERE/package" "$STAGE/documentation/packages/macbook-touchpad/"
cat > "$STAGE/.PackageInfo" <<INFO
name macbook_touchpad
version 0.3.0-1
architecture x86_64
summary "MacBook7,1 raw touchpad movement, scrolling and workspace swipe"
description "Experimental native Wellspring pointer support for MacBook7,1 USB 05ac:0236. Bypasses firmware mouse emulation and retains small movements on both axes. Single-finger movement, tap to click, physical click, dragging with a second contact, two-finger vertical/horizontal scrolling and a three-finger horizontal swipe to the previous/next workspace. Retains macbook_fnkey fixes. Restart after installing or removing."
vendor RENKU
packager "RENKU <renku@localhost>"
licenses { "MIT" }
copyrights { "2008-2011 Michael Lotz" "2026 rainygirl" }
provides { macbook_touchpad = 0.3.0 }
requires { haiku == r1~beta6_hrev60072_269_dirty
 macbook_fnkey == 1.0.0 }
flags { system_package }
INFO
# No file attributes in the package. Copies of installed files would bring
# packagefs's SYS:PACKAGE and SYS:PACKAGE_FILE along (0.2.6-1 had them on
# usb_hid), and nothing here needs a type or an icon.
[ "$(uname -s)" != Haiku ] || find "$STAGE" -exec rmattr -P -p '*' {} + 2>/dev/null || true
mkdir -p "$HERE/dist"
OUT="$HERE/dist/macbook_touchpad-0.3.0-1-x86_64.hpkg"
"$PACKAGE" create -C "$STAGE" "$OUT"
if "$PACKAGE" list -a "$OUT" | grep -q '^ *<'; then
 echo "$OUT has file attributes:" >&2
 "$PACKAGE" list -a "$OUT" | grep -B1 '^ *<' >&2
 rm -f "$OUT"; exit 1
fi
sha256sum "$OUT"
