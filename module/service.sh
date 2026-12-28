#!/system/bin/sh
# ضمان بقاء مجلد الإعدادات موجوداً وبصلاحيات سليمة بعد كل إقلاع
BASE="/data/adb/abu_gps"
mkdir -p "$BASE"
chmod 0755 "$BASE"
if [ -f "$BASE/location.json" ]; then
  chmod 0644 "$BASE/location.json"
fi
