#!/system/bin/sh
MODDIR="${0%/*}"
CNTFILE="$MODDIR/boot_fail_count"
BASE="/data/adb/abu_gps"

i=0
while [ "$(getprop sys.boot_completed 2>/dev/null)" != "1" ]; do
    sleep 3
    i=$((i + 1))
    if [ "$i" -ge 50 ]; then
        # 150 seconds passed without completing boot -> disable hooks for safety
        touch "$MODDIR/disable_hooks"
        exit 0
    fi
done

rm -f "$CNTFILE"
sleep 5
mkdir -p "$BASE"
if [ -f "$BASE/enabled" ] && [ "$(cat "$BASE/enabled" 2>/dev/null)" = "1" ] && [ -f "$BASE/injector.sh" ]; then
    nohup sh "$BASE/injector.sh" >/dev/null 2>&1 &
fi
