# dwm, set up like my i3

dwm 6.8 with the keys, colours and bar of my [i3 config](https://github.com/IliasPp/i3).

| File | What it is |
| --- | --- |
| `config.h` | Keys, colours, fonts, rules. **Edit this one.** |
| `autostart.sh` | Programs started at login. No rebuild needed. |
| `i3like.c`, `i3like.h` | The i3 behaviour that stock dwm lacks |
| `dwm.c` | Upstream, with small hooks into `i3like.c` |
| `i3status.conf` | What the bar shows |
| `redshift.conf` | Night colours: temperatures and location |
| `bin/` | `dwm-session`, `dwm-status`, `dwm-exit`, `dwm-rebuild`, `dwm-volume` |
| `config.def.h` | Upstream's default config, unused, kept for comparison |

## Install

```sh
sudo pacman -S --needed base-devel libx11 libxft libxinerama xorg-xsetroot \
    xorg-setxkbmap alacritty dmenu i3status i3lock xss-lock feh brightnessctl \
    libpulse dex network-manager-applet redshift cinnamon-settings-daemon
cd ~/.config/dwm
make
sudo make install
```

Then log out and choose **dwm** in ly. i3 stays installed and selectable.
`sudo make uninstall` removes everything again.

The repo belongs in `~/.config/dwm`: `dwm-session` and `dwm-rebuild` look there.

To remove i3 later, keep the parts dwm uses:
`sudo pacman -D --asexplicit i3status i3lock dmenu`, then `sudo pacman -Rs i3-wm`.

## Keys

`Mod` is the Super key.

| Keys | Action |
| --- | --- |
| `Mod+Return`, `Mod+d` | alacritty, dmenu |
| `Mod+Shift+q` | close window |
| `Mod+j k l ;` or arrows | focus left, down, up, right |
| `Mod+Shift+j k l ;` or arrows | move window |
| `Mod+h`, `Mod+v`, `Mod+e` | stack beside master, stack below master, toggle |
| `Mod+w`, `Mod+s` | one window at a time (i3: tabbed, stacking) |
| `Mod+f` | fullscreen |
| `Mod+Shift+space`, `Mod+space` | toggle floating, focus tiled/floating |
| `Mod+r` | resize mode: `j k l ;` or arrows, leave with Return, Escape or `Mod+r` |
| `Mod+1..0`, `Mod+Shift+1..0` | go to / move window to workspace |
| `Mod+Shift+c` | compile and install (i3: reload) |
| `Mod+Shift+r` | restart in place, keeps windows, workspaces and layouts |
| `Mod+Shift+e` | exit, asks first |
| `F5`, `F6`, media keys | brightness, volume, mute |
| `Alt+Shift` | keyboard layout us, gr, de |

On keys i3 left free:

| Keys | Action |
| --- | --- |
| `Mod+n` | redshift off / on |
| `Mod+z` | swap with master |
| `Mod+i`, `Mod+Shift+i` | more / fewer windows in the master area |
| `Mod+-`, `Mod+=` | narrower / wider master |
| `Mod+Tab` | previous workspace |
| `Mod+b` | hide the bar |
| `Mod+,`, `Mod+.` (with Shift: move) | previous / next monitor |
| `Mod+Ctrl+1..0` | show another workspace as well |
| `Mod+Ctrl+Shift+1..0` | put the window on another workspace as well |
| `Mod+Ctrl+Shift+e` | exit without asking |

`man dwm` describes upstream's keys, not these.

## Different from i3

- No nested containers: no `focus parent` (`Mod+a`). `Mod+h` and `Mod+v` change the
  whole workspace, not one split.
- No title bars or tabs. The focused window's title is in the bar.
- Each monitor has its own workspaces 1 to 10.
- Dragging a tiled window with `Mod` makes it float.
- i3status text has no colours.

## Updating dwm

The `upstream` branch holds untouched releases.

```sh
make clean
git checkout upstream
tar xzf dwm-X.Y.tar.gz --strip-components=1
git add -A
git commit -m "Import vanilla dwm X.Y"
git checkout main
git merge upstream
```
