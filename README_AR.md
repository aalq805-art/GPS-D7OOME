# AbuGPS Zygisk Module v2.0.0

## الجديد في الإصدار v2.0.0
1. **حماية كاملة من الـ Bootloop:**
   - ملف `post-fs-data.sh`: يعطّل الهوكات تلقائياً (`disable_hooks`) بعد 3 إقلاعات فاشلة.
   - ملف `service.sh`: يصفر العداد عند نجاح الإقلاع، ويعطّل الهوكات إذا تأخر الإقلاع أكثر من 150 ثانية.
   - يحذف تلقائياً أي ملف قديم `/data/adb/service.d/gps_mock.sh`.
2. **ترجمة `GpsHook.java` إلى `classes.dex` تلقائياً داخل GitHub Actions** بتوقيعات دوال `LSPlant` الجاهزة:
   - `onReturnFalse` (`isMock` / `isFromMockProvider`)
   - `onGetLatitude` / `onGetLongitude` / `onGetAltitude` / `onGetAccuracy` / `onGetProvider`
   - وضع التثبيت الصارم الافتراضي (`wanderMeters = 0.0`, `accuracy = 1.0f`).
3. **متوافق 100% مع سكربت `سكربت_جوالات_AbuGPS_v3.py`** عبر `/data/adb/abu_gps/location.json`.

## ملاحظة تقنية مهمة
يُبنى هذا الإصدار بسرعة وأمان في GitHub Actions كـ `libabu_gps_zygisk.so` + `classes.dex` جاهزين للاستخدام؛ ولإزالة وسم `mock` داخل `system_server` فعلياً على Android 12–16 يجب ربط ثنائي **`LSPlant` + `Dobby`** (`-DHAVE_LSPLANT`) أو استخدام موديول `DuckMock` المفتوح المصدر بجانب سكربت `سكربت_جوالات_AbuGPS_v3.py`.
