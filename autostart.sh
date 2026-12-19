#!/bin/sh
# Run once per login by dwm-session (the exec lines of ~/.config/i3/config).
# Edits take effect at the next login; no rebuild needed.

# Keyboard layouts: toggle with Alt+Shift
setxkbmap -layout us,gr,de -option grp:alt_shift_toggle

# Wallpaper. --no-fehbg stops feh from writing ~/.fehbg
feh --no-fehbg --bg-fill "$HOME/Pictures/Wallpapers/1721933991304099.jpg" &

# GTK theme, icons, cursor and fonts from Cinnamon's settings
/usr/lib/cinnamon-settings-daemon/csd-xsettings &

# Warmer colours at night
redshift -c "${XDG_CONFIG_HOME:-$HOME/.config}/dwm/redshift.conf" &

# Lock the screen before suspend
xss-lock --transfer-sleep-lock -- i3lock --nofork &

# Bar text
dwm-status &

# Tray
nm-applet &

# XDG autostart entries
dex --autostart --environment dwm &
