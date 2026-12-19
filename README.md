# MacBook Touchpad for RenkuOS

[English](README.md) · [한국어](README.ko.md) · [日本語](README.ja.md)

Native raw-coordinate touchpad support for the 2010 MacBook7,1 (USB 05ac:0236).
Single-finger movement, tap to click, physical click, dragging with the
button held, two-finger vertical/horizontal scrolling and a three-finger
horizontal swipe to the previous or next workspace.

## Install

```sh
pkgman add-repo https://pkgman.rainygirl.com/x86_64
pkgman refresh
pkgman install macbook_touchpad
```

Restart afterwards. Skip `add-repo` if the repository is already configured.
Haiku package names cannot contain hyphens, so the install name is
`macbook_touchpad`.

Requires x86_64 RenkuOS `r1~beta6_hrev60072_269_dirty`. `macbook_fnkey` is
installed as a dependency and its keyboard and brightness fixes are kept.
Other Mac models and USB IDs are unchanged.

Or with one command, which picks the repository for the architecture by itself ([how it works](https://github.com/rainygirl/renkuos-rappmarket#install-with-one-command)):

```sh
curl -fsSL https://raw.githubusercontent.com/rainygirl/renkuos-rappmarket/main/install.sh | sh -s -- macbook_touchpad
```

## Three-finger swipe

Move three fingers left or right across the pad to switch workspaces, as
Ctrl+Alt+Left/Right does: fingers to the left go to the next workspace,
fingers to the right to the previous one. Only a clearly horizontal movement
of about 13 mm counts, and one swipe switches once.

To change it, create `~/config/settings/kernel/drivers/macbook_touchpad`:

```
three_finger_swipe off      # no workspace switching
swipe_direction reverse     # fingers to the left: previous workspace
```

Restart afterwards. The swipe has been tested only with synthetic
touch data and in a virtual machine, not yet on a real MacBook7,1
touchpad.

## Remove

```sh
pkgman uninstall macbook_touchpad
```

Restart afterwards. The `macbook_fnkey` USB HID module becomes active again.
Neither installing nor removing restarts the system for you.

## License

MIT, see [LICENSE](LICENSE).

## AI disclosure

Parts of MacBook Touchpad were developed with the assistance of AI coding tools
(OpenAI Codex and Anthropic's Claude). All code has been reviewed and tested by
the author.
