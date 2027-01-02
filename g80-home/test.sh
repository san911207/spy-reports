#!/usr/bin/env bash
# test.sh - drives the real app without a car; pictures go to build/shots. Exit 0 = all pass.
set -euo pipefail
D="$(cd "$(dirname "$0")" && pwd)"
"$D/build.sh" host
B="$D/build/host"; W="$D/build/shots"
rm -rf "$W"; mkdir -p "$W/save/videos"
export G80_APP_DIR="$B" G80_DATA_DIR="$W/save" G80_LOG_DIR="$W/log" MYG80_TIME=1798823340 TZ=UTC ASAN_OPTIONS=detect_leaks=0
run() { mkdir -p "$W/$1"; printf '%s\n' "${@:3}" > "$W/$1/script"; G80_PARKED="$2" G80_HEADLESS="$W/$1" G80_SCRIPT="$W/$1/script" "$B/myg80"; echo "ok  $1"; }
run empty 1 'tap 660 150' 'expect-title theater' 'shot theater_empty' quit
touch "$W/save/videos/가족여행 2026.mp4" "$W/save/videos/Jeju Drive.mp4" "$W/save/videos/Concert Live.m4v" "$W/save/videos/notes.txt"
run home 1 'shot light' 'tap 1060 450' 'shot dark' 'tap 1060 450' quit
run theater 1 'tap 660 150' 'expect-title theater' 'key jog press 1' 'shot theater' 'key push press' 'shot toast' 'key back press' 'expect-title home' quit
touch "$W/save/videos/$(printf '\xb0\xa1\xc1\xb7').mp4"     # a Korean name as the unit gives it (cp949)
run cp949 1 'tap 660 150' 'key jog press 9' 'shot cp949' quit
run fire 1 'tap 1060 150' 'expect-title fireplace' 'wait 2400' 'shot fire1' 'wait 700' 'shot fire2' 'parked 0' 'expect-title home' 'shot left_park' quit
run sketch 1 'tap 660 450' 'expect-title sketchpad' 'tap 390 579' 'down 300 360' 'move 400 200' 'move 520 180' 'move 640 220' 'move 760 340' 'up 760 340' \
    'tap 190 579' 'down 320 400' 'move 500 430' 'move 760 400' 'up 760 400' 'shot sketch' 'tap 1130 579' 'shot cleared' quit
# locked: driving (0) and unknown (?) open nothing
for st in 0 '?'; do n=locked; [ "$st" = 0 ] || n=unknown
    run $n "$st" 'tap 660 150' 'tap 1060 150' 'tap 660 450' 'shot locked' quit
    if grep -qE 'theater|fireplace|sketchpad' "$W/$n/proto.txt"; then echo "FAIL: opened while $n"; exit 1; fi
done
run back 1 'key back press' quit; grep -q back-unhandled "$W/back/proto.txt"
run many 1 'key jog press 50' 'key jog press -50' 'key down press' 'key up press' 'key push press' 'key jog press 99' 'key push press' quit
cmp -s "$W/fire/fire1.png" "$W/fire/fire2.png" && { echo "FAIL: fire does not move"; exit 1; }
cmp -s "$W/home/light.png" "$W/home/dark.png" && { echo "FAIL: theme"; exit 1; }
echo "all passed"
