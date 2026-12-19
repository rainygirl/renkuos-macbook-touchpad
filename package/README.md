# Build

Use a separate RenkuOS source checkout at
`e66eeecd57a93afd573c15cdf78d788e68d6c09d` with the sibling
`macbook-fnkey/macbook71-function-keys.patch` applied first (also bundled as
`package/prerequisites/macbook71-function-keys.patch`). Then apply
`macbook-touchpad.patch`. Build `jam -q -j3 usb_hid i2c_hid macbook_touchpad_swipe`
in the configured x86_64 build directory. This also retains the previous
function-key changes.

Run `sh package/build.sh /path/to/usb_hid /path/to/macbook_touchpad_swipe`
on the matching x86_64 RenkuOS system, or on the build host with
`PACKAGE=<build dir>/objects/linux/<host arch>/release/tools/package/package`
(the build tree's own host `package`; it then skips the RenkuOS version
check, so use binaries built from the pinned commit). The package is a system package with newer file timestamps,
an exact base-system dependency and a dependency on macbook_fnkey 1.0.0.
Removing it restores the preceding USB HID module. Future macbook_fnkey
builds that replace USB HID must be coordinated with this package.

Host tests:

```sh
c++ -std=c++11 -Wall -Wextra -Werror -fsanitize=address,undefined \
  tests/test_motion.cpp -o /tmp/macbook-touchpad-test
/tmp/macbook-touchpad-test
c++ -std=c++11 -Wall -Wextra -Werror -fsanitize=address,undefined \
  tests/test_swipe.cpp -o /tmp/macbook-touchpad-swipe
/tmp/macbook-touchpad-swipe
python3 tests/test_descriptor.py
python3 tests/test_scroll_policy.py
```

`tests/vm/` holds a harness for a RenkuOS x86_64 machine or VM: it loads
the installed filter the way input_server does, feeds it the swipe's mouse
messages and checks that app_server really switches workspaces. Build it in
the patched tree (see its Jamfile) and run it there. No VM can produce the
touchpad's three-finger reports themselves.

Do not overwrite a manual non-packaged USB HID override without identifying
and backing it up. Such an override takes precedence over packaged files.

The build script now produces 0.3.0-1 in `dist/`. `dist/0.2.1/` and
`dist/0.2.2/` hold older release checksums; the top-level `dist/repo*`
files describe the historical 0.1.0 release. Rebuild `usb_hid`
before packaging, then install the new hpkg and reboot the target.

0.2.1 reverses scrolling for every USB HID mouse on MacBook7,1. The shared
handler also compiles into i2c_hid, which is build-checked but not packaged
for this USB-only target. Copy MouseProtocolHandler.* to hid_shared, and
HIDDevice.* / MacBookTouchpad.h to usb_hid when using the source snapshots.

0.3.0 adds the three-finger swipe. The driver presses HID buttons 15/16 for
one report; the `macbook_touchpad_swipe` input_server filter
(MacBookTouchpadSwipeFilter.cpp and WorkspaceSwipe.h, in
src/add-ons/input_server/filters/macbook_touchpad_swipe with the Jamfile in
the patch) removes them from mouse messages and switches workspaces as
Haiku's switch_workspace filter does for Ctrl+Alt+Left/Right. Settings are
read with load_driver_settings("macbook_touchpad") when the touchpad opens.
