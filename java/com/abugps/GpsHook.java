package com.abugps;

import android.location.Location;
import java.util.Random;

/**
 * طبقة تعديل كائن Location داخل system_server.
 * تُحمَّل عبر InMemoryDexClassLoader مع LSPlant بعد ترجمتها إلى classes.dex.
 */
public final class GpsHook {
    private static final Random RNG = new Random();

    private static volatile boolean enabled = false;
    private static volatile double baseLat = 24.5863312;
    private static volatile double baseLng = 46.7770175;
    private static volatile double baseAlt = 580.0;
    private static volatile double wanderMeters = 3.0;

    public static void updateConfig(boolean isEnabled, double lat, double lng, double alt, double wander) {
        enabled = isEnabled;
        baseLat = lat;
        baseLng = lng;
        baseAlt = alt;
        wanderMeters = Math.max(0.0, Math.min(50.0, wander));
    }

    /**
     * تطبيق الإحداثيات مع انزياح طبيعي (Wander) ومسح علامات الموقع الوهمي.
     */
    public static void rewriteLocation(Location loc) {
        if (!enabled || loc == null) return;

        double deg = wanderMeters / 111111.0;
        double dLat = (RNG.nextDouble() * 2.0 - 1.0) * deg;
        double dLng = (RNG.nextDouble() * 2.0 - 1.0) * deg;

        loc.setProvider("gps");
        loc.setLatitude(baseLat + dLat);
        loc.setLongitude(baseLng + dLng);
        loc.setAltitude(baseAlt);
        loc.setAccuracy(4.0f + RNG.nextFloat() * 7.0f);
        loc.setTime(System.currentTimeMillis());

        try {
            // Android 12+ (API 31+)
            Location.class.getMethod("setMock", boolean.class).invoke(loc, false);
        } catch (Throwable ignored) {}
    }
}
