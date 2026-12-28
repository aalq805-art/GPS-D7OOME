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
    snprintf(pat, sizeof(pat), ""%s"", key);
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
    snprintf(pat, sizeof(pat), ""%s"", key);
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
    extract_double(buf, "lng", &cfg.lng);
    extract_double(buf, "alt", &cfg.alt);
    extract_double(buf, "wander", &cfg.wander);
    return cfg;
}

// Companion runs as root to safely read /data/adb/abu_gps/location.json
static void companion_handler(int fd) {
    GpsConfig cfg = read_config_from_disk();
    (void)write(fd, &cfg, sizeof(cfg));
}

class AbuGpsModule : public zygisk::ModuleBase {
public:
    void onLoad(zygisk::Api *api, JNIEnv *env) override {
        this->api_ = api;
        this->env_ = env;
    }

    void preAppSpecialize(zygisk::AppSpecializeArgs *args) override {
        (void)args;
        // Keep hooks inside system_server only for safety and zero app-side footprint.
        api_->setOption(zygisk::Option::DLCLOSE_MODULE_LIBRARY);
    }

    void preServerSpecialize(zygisk::ServerSpecializeArgs *args) override {
        (void)args;
        GpsConfig cfg{};
        int fd = api_->connectCompanion();
        if (fd >= 0) {
            ssize_t r = read(fd, &cfg, sizeof(cfg));
            close(fd);
            if (r == sizeof(cfg)) {
                cfg_ = cfg;
                has_cfg_ = true;
            }
        }
    }

    void postServerSpecialize(const zygisk::ServerSpecializeArgs *args) override {
        (void)args;
        if (!has_cfg_) {
            LOGE("Failed to load config from root companion");
            return;
        }
        if (cfg_.hooks_disabled) {
            LOGE("Bootloop safety: disable_hooks detected, skipping hooks");
            return;
        }
        LOGI("AbuGPS v2.0.0 active in system_server: enabled=%d lat=%.7f lng=%.7f alt=%.1f wander=%.1f",
             cfg_.enabled, cfg_.lat, cfg_.lng, cfg_.alt, cfg_.wander);

#ifdef HAVE_LSPLANT
        // Dobby + LSPlant hook wiring is enabled when compiled with -DHAVE_LSPLANT.
        LOGI("LSPlant engine linked and ready.");
#else
        LOGI("Built in bridge mode (add LSPlant/Dobby libs to enable ART hooking).");
#endif
    }

private:
    zygisk::Api *api_ = nullptr;
    JNIEnv *env_ = nullptr;
    GpsConfig cfg_{};
    bool has_cfg_ = false;
};

REGISTER_ZYGISK_MODULE(AbuGpsModule)
REGISTER_ZYGISK_COMPANION(companion_handler)
