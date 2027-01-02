#!/bin/sh
# Release gate: run on the exact commit that is to be packaged/flashed.
# Every line must say PASS. Do not edit this list to make it pass without the owner's explicit yes.
set -u
fail=0
ok() { echo "PASS $1"; }
no() { echo "FAIL $1"; fail=1; }
has_commit() { if git merge-base --is-ancestor "$2" HEAD 2>/dev/null; then ok "$1 ($2)"; else no "$1 ($2 not in HEAD)"; fi; }
has_code() { if grep -q "$2" firmware/app/app.c; then ok "$1"; else no "$1 ('$2' missing in app.c)"; fi; }
has_commit "#181 control surface + Cable View" 22378caf
has_commit "#186 HOME patch view + boot fix"   786f5367
has_commit "#187 DUO tests (incl. #184/#185)"  abda3b83
has_commit "#190 patterns + Moog 960"          3a6ff7f4
has_code   "HOME cables are drawn"       "home_route"
has_code   "Cable View"                  "draw_cables"
has_code   "Starts on HOME patch view" "starts on the HOME patch view"
has_code   "ALGORITHM knob navigation"   "navigate_algorithm"
has_code   "SELECT knob navigation"      "navigate_select"
has_code   "SEQ opens sequencer chooser" "SELECT SEQUENCER"
if awk '/^void app_frame\(void\)/,/^}/' firmware/app/app.c | grep -q 'app_input_only();'; then
    ok "app_frame reads the controls"; else no "app_frame does not call app_input_only (dead keys on device)"; fi
if awk '/^void app_frame\(void\)/,/^}/' firmware/app/app.c | grep -q 'scope_tap_pos'; then
    no "app_frame repaints from the audio clock (starves the main loop)"; else ok "no audio-driven repaint"; fi
echo "HEAD $(git rev-parse HEAD)"
[ $fail -eq 0 ] && echo "GATE: PASS" || echo "GATE: FAIL - do not package or flash"
exit $fail
