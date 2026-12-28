#!/system/bin/sh
MODDIR="${0%/*}"
CNTFILE="$MODDIR/boot_fail_count"

# Clean leftover conflicting old GPS script if present
rm -f /data/adb/service.d/gps_mock.sh 2>/dev/null || true

COUNT=0
if [ -f "$CNTFILE" ]; then
    COUNT="$(cat "$CNTFILE" 2>/dev/null)"
    [ -n "$COUNT" ] || COUNT=0
fi
COUNT=$((COUNT + 1))
echo "$COUNT" > "$CNTFILE"

if [ "$COUNT" -ge 3 ]; then
    touch "$MODDIR/disable_hooks"
fi
