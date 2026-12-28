#!/usr/bin/env bash
# Captures the documentation images in docs/images.
#
# Runs the real editor + processor (tests/DocShotHost.cpp, target
# AdvancedDelayDocShotHost) on a private Xvfb display, feeds it a
# plucked synth, drives the mouse with xdotool and grabs
# the screen with ImageMagick `import` (stills) and ffmpeg x11grab (GIFs).
#
# Usage: tools/capture_screenshots.sh [build-dir] [out-dir]
# Needs: a build with -DADVANCED_DELAY_BUILD_TESTS=ON (then
#        `cmake --build <build-dir> --target AdvancedDelayDocShotHost`),
#        Xvfb, xdotool, ImageMagick and ffmpeg.
set -euo pipefail
cd "$(dirname "$0")/.."
host="${1:-build}/tests/AdvancedDelayDocShotHost"
out="${2:-docs/images}"
[ -x "$host" ] || { echo "missing $host (build target AdvancedDelayDocShotHost)"; exit 1; }
mkdir -p "$out"
work="$(mktemp -d)"
W=960 H=640

export DISPLAY=:$((90 + RANDOM % 100)) HOME="$work" DOC_SHOT_SECONDS=120
export DOC_SHOT_APPLY="$work/apply.scene"
Xvfb "$DISPLAY" -screen 0 ${W}x${H}x24 -nolisten tcp >/dev/null 2>&1 &
xvfb_pid=$!
host_pid=
trap 'kill $host_pid $xvfb_pid 2>/dev/null || true; rm -rf "$work"' EXIT
sleep 1

park() { xdotool mousemove $((W - 1)) 45; }
start() { "$host" "$1" >/dev/null 2>&1 & host_pid=$!; sleep 4; }
stop() { kill $host_pid; wait $host_pid 2>/dev/null || true; host_pid=; }
apply() { cat > "$work/apply.tmp"; mv "$work/apply.tmp" "$DOC_SHOT_APPLY"; sleep 0.6; }
shot() { park; sleep "${2:-1.5}"; import -window root "$out/$1.png"; echo "  $out/$1.png"; }
record() {
    rec_name=$1
    ffmpeg -loglevel error -y -f x11grab -framerate 12 -video_size ${W}x${H} -t "$2" -i "$DISPLAY" \
        -c:v libx264rgb -crf 0 -preset ultrafast "$work/$1.mkv" &
    rec_pid=$!
    sleep 0.3
}
endrec() {
    wait $rec_pid
    ffmpeg -loglevel error -y -i "$work/$rec_name.mkv" \
        -vf "fps=12,scale=800:-1:flags=lanczos,split[a][b];[a]palettegen=max_colors=96:stats_mode=diff[p];[b][p]paletteuse=dither=none:diff_mode=rectangle" \
        "$out/$rec_name.gif"
    echo "  $out/$rec_name.gif ($(du -h "$out/$rec_name.gif" | cut -f1))"
}
glide() { for i in $(seq 1 "$5"); do xdotool mousemove $(( $1 + ($3 - $1) * i / $5 )) $(( $2 + ($4 - $2) * i / $5 )); sleep 0.05; done; }

click() { xdotool mousemove "$1" "$2"; sleep 0.3; xdotool click 1; }

# Positions in the window at its normal size
ECHO_TAB="436 471" COLOR_TAB="523 471" MINI="934 18" PRESETS="530 18"
FREEZE="58 416" TAIL_REVERSE="158 402"

cat > "$work/main.scene" <<'S'
routing=1
feedback=60
mix=45
high_cut=5000
drive=35
S

echo "capturing:"
start "$work/main.scene"
sleep 5                 # fills the tail
shot plugin-screenshot 1
click $COLOR_TAB;       shot color-tab
click $PRESETS;         shot preset-browser
click $PRESETS
click $ECHO_TAB

# Freeze, turn it round, pick another piece
record freeze-reverse 10
sleep 0.5; click $FREEZE; park; sleep 2.5
click $TAIL_REVERSE; park; sleep 2.5
xdotool mousemove 600 300; sleep 0.3; xdotool mousedown 1
glide 600 300 380 300 25; xdotool mouseup 1; park
endrec
shot frozen 0.5
click $TAIL_REVERSE; click $FREEZE

# Time and feedback in the display
record echo-drag 7
sleep 0.5
xdotool mousemove 116 85; sleep 0.3; xdotool mousedown 1
glide 116 85 190 85 25; sleep 0.8
glide 190 85 190 115 20; sleep 0.8
glide 190 115 116 85 25; xdotool mouseup 1; park
endrec

click $MINI; sleep 1; xdotool mousemove 5 $((H - 5)); sleep 1.5
import -window root "$out/compact-mode.png"
convert "$out/compact-mode.png" -crop ${W}x222+0+0 +repage "$out/compact-mode.png"

echo "done"
