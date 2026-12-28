package com.abugps;

import android.location.Location;
import android.os.SystemClock;
import java.lang.reflect.Method;
import java.util.Random;

/**
 * طبقة التثبيت الصارم لـ Location داخل system_server / العملية المستهدفة.
 * تُترجم إلى classes.dex وتُحمَّل عبر InMemoryDexClassLoader مع LSPlant.
 */
public final class GpsHook {
    private static final Random RNG = new Random();

    public static volatile boolean enabled = false;
    public static volatile double baseLat = 24.5863312;
    public static volatile double baseLng = 46.7770175;
    public static volatile double baseAlt = 580.0;
    public static volatile double wanderMeters = 0.0;

    // Backup methods populated by LSPlant::Hook on native side
    public Method backupMethod;

    public static void updateConfig(boolean isEnabled, double lat, double lng, double alt, double wander) {
        enabled = isEnabled;
        baseLat = lat;
        baseLng = lng;
        baseAlt = alt;
        wanderMeters = Math.max(0.0, Math.min(50.0, wander));
    }

    public static double currentLat() {
        if (wanderMeters <= 0.0001) return baseLat;
        double deg = wanderMeters / 111111.0;
        return baseLat + (RNG.nextDouble() * 2.0 - 1.0) * deg;
    }

    public static double currentLng() {
        if (wanderMeters <= 0.0001) return baseLng;
        double deg = wanderMeters / 111111.0;
        return baseLng + (RNG.nextDouble() * 2.0 - 1.0) * deg;
    }

    /**
     * تعديل كائن Location مباشرةً وإزالة علامة mock.
     */
    public static void rewriteLocation(Location loc) {
        if (!enabled || loc == null) return;
        loc.setProvider("gps");
        loc.setLatitude(currentLat());
        loc.setLongitude(currentLng());
        loc.setAltitude(baseAlt);
        loc.setAccuracy(1.0f);
        loc.setTime(System.currentTimeMillis());
        try {
            loc.setElapsedRealtimeNanos(SystemClock.elapsedRealtimeNanos());
        } catch (Throwable ignored) {}
        try {
            Location.class.getMethod("setMock", boolean.class).invoke(loc, false);
        } catch (Throwable ignored) {}
        try {
            Location.class.getMethod("setIsFromMockProvider", boolean.class).invoke(loc, false);
        } catch (Throwable ignored) {}
    }

    // --- LSPlant callback signatures: public Object <name>(Object[] args) ---

    public Object onReturnFalse(Object[] args) throws Throwable {
        if (enabled) return Boolean.FALSE;
        return backupMethod != null ? backupMethod.invoke(args[0], slice(args)) : Boolean.FALSE;
    }

    public Object onGetLatitude(Object[] args) throws Throwable {
        if (enabled) return Double.valueOf(currentLat());
        return backupMethod != null ? backupMethod.invoke(args[0], slice(args)) : Double.valueOf(0.0);
    }

    public Object onGetLongitude(Object[] args) throws Throwable {
        if (enabled) return Double.valueOf(currentLng());
        return backupMethod != null ? backupMethod.invoke(args[0], slice(args)) : Double.valueOf(0.0);
    }

    public Object onGetAltitude(Object[] args) throws Throwable {
        if (enabled) return Double.valueOf(baseAlt);
        return backupMethod != null ? backupMethod.invoke(args[0], slice(args)) : Double.valueOf(0.0);
    }

    public Object onGetAccuracy(Object[] args) throws Throwable {
        if (enabled) return Float.valueOf(1.0f);
        return backupMethod != null ? backupMethod.invoke(args[0], slice(args)) : Float.valueOf(10.0f);
    }

    public Object onGetProvider(Object[] args) throws Throwable {
        if (enabled) return "gps";
        return backupMethod != null ? backupMethod.invoke(args[0], slice(args)) : "gps";
    }

    private static Object[] slice(Object[] args) {
        if (args == null || args.length <= 1) return new Object[0];
        Object[] out = new Object[args.length - 1];
        System.arraycopy(args, 1, out, 0, out.length);
        return out;
    }
}
