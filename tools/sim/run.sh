#!/bin/bash
# Drives the Rockbox simulator with the simulated iPair and saves screenshots.
# run.sh <simulator build dir> <outdir> <env> <lang> "<steps>"
# env: PLAB_FAKE_*, DARK=1, FONT=<name without .fnt>; lang: vi, en or the name of a .lng file
# steps: key names, "s:name" = screenshot, "w0.5" = wait, "h:Return" = hold, "Down*3" = 3 times
B=$(realpath "$1"); O=$2; EN=$3; LG=$4; ST=$5; D=$((RANDOM%8000+100)); W=$(mktemp -d)
[ "$LG" = vi ] && LG=vietnamese; [ "$LG" = en ] && LG=english
O=$(realpath -m $O); mkdir -p $O; cp -al $B/simdisk $W/simdisk; C=$W/simdisk/.rockbox
rm -rf $C/config.cfg $C/rocks/apps/ipair.cfg $C/rocks/apps/Bluetooth.rock $C/fonts/ipair
cp $B/apps/plugins/ipair.rock $C/rocks/apps/Bluetooth.rock
{ [ $LG = english ] || echo "lang: /.rockbox/langs/$LG.lng"; for e in $EN; do case $e in FONT=*) echo "font: /.rockbox/fonts/${e#FONT=}.fnt";; esac; done; } > $C/config.cfg
[[ "$EN" = *DARK=1* ]] && echo 1 > $C/rocks/apps/ipair.cfg
cd $W; Xvfb :$D -screen 0 1000x900x24 >/dev/null 2>&1 & X=$!; sleep 0.5
export DISPLAY=:$D SDL_AUDIODRIVER=dummy; env $EN $B/rockboxui --nobackground --root $W/simdisk >$W/log 2>&1 & P=$!
sleep 4; WID=$(xdotool search --onlyvisible --name . | head -1); xdotool windowfocus $WID 2>/dev/null
for s in $ST; do case $s in
 w*) sleep ${s#w};;
 s:*) rm -f simdisk/*.bmp; xdotool key F5; sleep 0.5; f=$(ls simdisk/*.bmp 2>/dev/null | head -1); [ -n "$f" ] && convert "$f" $O/${s#s:}.png || echo "no dump ${s#s:}";;
 h:*) xdotool keydown ${s#h:}; sleep 0.9; xdotool keyup ${s#h:}; sleep 0.2;;
 *\**) k=${s%\**}; n=${s#*\*}; for ((i=0;i<n;i++)); do xdotool keydown $k; sleep 0.03; xdotool keyup $k; sleep 0.09; done; sleep 0.15;;
 *) xdotool keydown $s; sleep 0.06; xdotool keyup $s; sleep 0.25;; esac; done
kill $P $X 2>/dev/null; wait 2>/dev/null; [ -n "$LOG" ] && cp $W/log $LOG; rm -rf $W
