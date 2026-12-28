#!/system/bin/sh
ui_print "- Installing AbuGPS Zygisk Module v2.0.0"
mkdir -p /data/adb/abu_gps
chmod 0755 "$MODPATH/post-fs-data.sh" "$MODPATH/service.sh"
chmod 0644 "$MODPATH/module.prop"
rm -f "$MODPATH/disable_hooks" "$MODPATH/boot_fail_count"
if [ -d "$MODPATH/zygisk" ]; then
    chmod 0644 "$MODPATH/zygisk/"*.so 2>/dev/null || true
fi
ui_print "- Ready! Controlled via /data/adb/abu_gps/location.json"
