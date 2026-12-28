#include <cstdlib>
#include <cstring>
#include <cstdio>
#include <cctype>
#include <cmath>
#include <unistd.h>
#include <pthread.h>
#include <sys/socket.h>
#include <android/log.h>
#include <jni.h>
#include "zygisk.hpp"

#ifdef HAVE_LSPLANT
#include "lsplant.hpp"
#include "dobby.h"
#endif

#define LOG_TAG "AbuGPS-Zygisk-v2"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, __VA_ARGS__)

static constexpr const char *CONFIG_PATH = "/data/adb/abu_gps/location.json";
static constexpr const char *DISABLE_HOOKS_PATH = "/data/adb/modules/abu_gps_zygisk/disable_hooks";

struct GpsConfig {
    int32_t enabled = 0;
    int32_t hooks_disabled = 0;
    double lat = 24.5863312;
    double lng = 46.7770175;
    double alt = 580.0;
    double wander = 0.0;
};

static bool extract_double(const char *json, const char *key, double *out) {
    char pat[64];
    snprintf(pat, sizeof(pat), "\"%s\"", key);
    const char *p = strstr(json, pat);
    if (!p) return false;
    p = strchr(p + strlen(pat), ':');
    if (!p) return false;
    p++;
    while (*p && isspace(static_cast<unsigned char>(*p))) p++;
    char *end = nullptr;
    double val = strtod(p, &end);
    if (end == p) return false;
    *out = val;
    return true;
}

static bool extract_bool(const char *json, const char *key, int32_t *out) {
    char pat[64];
    snprintf(pat, sizeof(pat), "\"%s\"", key);
    const char *p = strstr(json, pat);
    if (!p) return false;
    p = strchr(p + strlen(pat), ':');
    if (!p) return false;
    p++;
    while (*p && isspace(static_cast<unsigned char>(*p))) p++;
    if (strncmp(p, "true", 4) == 0 || *p == '1') {
        *out = 1;
        return true;
    }
    if (strncmp(p, "false", 5) == 0 || *p == '0') {
        *out = 0;
        return true;
    }
    return false;
}

static GpsConfig read_config_from_disk() {
    GpsConfig cfg{};
    if (access(DISABLE_HOOKS_PATH, F_OK) == 0) {
        cfg.hooks_disabled = 1;
        return cfg;
    }
    FILE *fp = fopen(CONFIG_PATH, "rb");
    if (!fp) return cfg;
    char buf[2048];
    size_t n = fread(buf, 1, sizeof(buf) - 1, fp);
    fclose(fp);
    buf[n] = '\0';
    extract_bool(buf, "enabled", &cfg.enabled);
    extract_double(buf, "lat", &cfg.lat);
    extract_double(buf,
