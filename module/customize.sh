#!/system/bin/sh
SKIPUNZIP=0

ui_print "*********************************"
ui_print "   AbuGPS Zygisk Module v1.0.0   "
ui_print "   (APatch / KernelSU / Magisk)  "
ui_print "*********************************"

if [ "$ARCH" != "arm64" ] && [ "$ARCH" != "arm" ]; then
  abort "! المعمارية غير مدعومة: $ARCH (المدعوم: arm64 / arm)"
fi

mkdir -p /data/adb/abu_gps
chmod 0755 /data/adb/abu_gps

if [ ! -f /data/adb/abu_gps/location.json ]; then
  cat > /data/adb/abu_gps/location.json <<'EOF'
{
  "name": "الرياض - حي العزيزية",
  "lat": 24.5863312,
  "lng": 46.7770175,
  "alt": 580.0,
  "wander": 3.0,
  "enabled": false
}
EOF
  chmod 0644 /data/adb/abu_gps/location.json
fi

set_perm_recursive "$MODPATH" 0 0 0755 0644
[ -f "$MODPATH/service.sh" ] && set_perm "$MODPATH/service.sh" 0 0 0755
ui_print "- تم تجهيز ملف الإعدادات: /data/adb/abu_gps/location.json"
ui_print "- أعد تشغيل الجوال بعد التثبيت لتفعيل Zygisk."
