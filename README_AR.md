# مشروع AbuGPS Zygisk Module (قالب بناء لمدير الروت APatch / KernelSU / Magisk)

هذا المشروع يجهّز لك **موديول Zygisk** يعمل داخل `system_server` فقط (بدون Xposed)، ويقرأ الإحداثيات بصلاحية الروت عبر **Zygisk Companion** من الملف الثابت:
`/data/adb/abu_gps/location.json`

## محتويات المشروع
- `.github/workflows/build.yml`: يبني الموديول تلقائياً على **GitHub Actions** باستخدام Android NDK ويسحب ملف `zygisk.hpp` الرسمي.
- `jni/main.cpp`: كود C++ للموديول مع **Root Companion** يقرأ `enabled, lat, lng, alt, wander` من `/data/adb/abu_gps/location.json`.
- `jni/Android.mk` و `jni/Application.mk`: إعدادات بناء `arm64-v8a` و `armeabi-v7a`.
- `module/`: ملفات تعريف الموديول لـ APatch (`module.prop`, `customize.sh`, `service.sh`).
- `java/com/abugps/GpsHook.java`: كلاس Java لتعديل كائن `Location` وتطبيق `Wander` ومسح علامة `setMock(false)`.

## خطوات البناء والتثبيت
1. أنشئ مستودعاً جديداً (Repository) على **GitHub**.
2. ارفع جميع ملفات هذا المشروع إلى المستودع (بما فيها مجلد `.github`).
3. ادخل إلى تبويب **Actions** ← اختر **Build AbuGPS Zygisk Module** ← اضغط **Run workflow**.
4. بعد انتهاء البناء، حمّل **`AbuGPS-Zygisk-Module.zip`** من قسم **Artifacts**.
5. ثبّت ملف الـ ZIP في **APatch** بعد **Zygisk Next** (أو عبر زر **تثبيت ZIP للروت** داخل **سكربت_جوالات_GPS_v4.py**) ثم أعد تشغيل الجوال.

## ملاحظة تقنية مهمة
هذا المشروع يجهّز **البنية الأساسية الكاملة** (Zygisk + Companion IPC + قراءة `/data/adb/abu_gps/location.json` + بناء تلقائي عبر GitHub Actions).
لتفعيل اعتراض الدوال فعلياً داخل `system_server`، يلزم ربط محرك Hook مثل **LSPlant** في نقطة التكامل داخل `postServerSpecialize` بملف `jni/main.cpp` وتحميل `GpsHook.java` بعد ترجمته إلى `classes.dex`.
