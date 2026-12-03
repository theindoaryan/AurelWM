# AurelWM

An elegant, antique-gilded Wayland compositor on [neuswc](https://git.sr.ht/~shrub900/neuswc).
Small on purpose: C99, about 1.4k lines, no D-Bus, no PipeWire, no status bar,
no config parser. Configuration is `config.h` and `theme.h`, then recompile.

Every window wears **gilds**: a thin inner border and a wider outer one, in
muted antique gold. Focused windows glow pale gold; resting ones fade to bronze.

## Install (Alpine)

```sh
sh scripts/alpine-setup.sh
```

That installs dependencies, builds neuwld and neuswc, then AurelWM. Or by hand,
once neuswc is installed:

```sh
bmake
doas bmake install
```

Start from a TTY:

```sh
swc-launch aurelwm
```

If neuswc's pkg-config file is not named `swc`, build with
`bmake SWC_PC=<name>` (see `pkg-config --list-all | grep swc`).

## Keys (Super)

| Keys | Action |
| --- | --- |
| Return / p | terminal (foot) / launcher (bemenu, gilded) |
| j, k | focus next / previous |
| Shift+j, Shift+k | move window down / up the order |
| Shift+Return | promote to master |
| Shift+c | close |
| Shift+Space, Shift+f | toggle floating, fullscreen |
| h, l | shrink / grow master |
| i, o | more / fewer masters |
| t, m, g, f, Space | tile, monocle, grid, float, cycle layouts |
| 1-9, 0 | view tag, view all |
| Shift+1-9 | send window to tag |
| , . (Shift) | focus (send to) other monitor |
| Shift+q | quit |

Mouse: Super+Left moves, Super+Right resizes, Super+Middle toggles floating.
Focus follows the pointer. See `man ./aurelwm.1`.

## Theme

`theme.h` names the palette (`ANTIQUE_GOLD`, `PALE_GOLD`, `BRONZE`, ...) and
the gilds, so changing the look never means touching a raw number.

## Layout of the repo

| File | Role |
| --- | --- |
| `aurelwm.c` | window and screen lifecycle, focus, gilds, main loop |
| `layout.c` | tile, monocle, grid |
| `commands.c` | everything a key or button can do |
| `config.h` | programs, bindings, layouts, rules |
| `theme.h` | palette, gilds, gaps |
| `aurelwm.1` | man page |

## Status

Written against the swc API as shipped by michaelforney/swc and neuswc and
syntax-checked, but not yet run on a real seat. Expect small fixes on first boot.

MIT licensed.
