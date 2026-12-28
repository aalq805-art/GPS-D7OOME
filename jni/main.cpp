#include <cstdlib>
#include <cstring>
#include <cstdio>
#include <cctype>
#include <cmath>
#include <unistd.h>
#include <sys/socket.h>
#include <android/log.h>
#include <jni.h>
#include "zygisk.hpp"

#define LOG_TAG "AbuGPS-Zygisk"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, __VA_ARGS__)

static constexpr const char *CONFIG_PATH = "/data/adb/abu_gps/location.json";

struct GpsConfig {
    int32_t enabled = 0;
    double lat = 0.0;
    double lng = 0.0;
    double alt = 580.0;
    double wander = 3.0;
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
// without fighting SELinux/DAC restrictions inside system_server.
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
        // Close module inside normal apps; only operate inside system_server.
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
        LOGI("Loaded config: enabled=%d lat=%.7f lng=%.7f alt=%.1f wander=%.1f",
             cfg_.enabled, cfg_.lat, cfg_.lng, cfg_.alt, cfg_.wander);

        // Hook integration point:
        // Attach LSPlant / Dobby + InMemoryDexClassLoader here to load GpsHook
        // (compiled from java/com/abugps/GpsHook.java) inside system_server.
        // Whenever LocationManagerService delivers a Location, apply (lat, lng, alt, wander)
        // and clear isMock / isFromMockProvider flags.
    }

private:
    zygisk::Api *api_ = nullptr;
    JNIEnv *env_ = nullptr;
    GpsConfig cfg_{};
    bool has_cfg_ = false;
};

REGISTER_ZYGISK_MODULE(AbuGpsModule)
REGISTER_ZYGISK_COMPANION(companion_handler)
