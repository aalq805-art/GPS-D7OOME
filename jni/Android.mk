LOCAL_PATH := $(call my-dir)

include $(CLEAR_VARS)
LOCAL_MODULE    := abu_gps_zygisk
LOCAL_SRC_FILES := main.cpp
LOCAL_CPP_FEATURES := exceptions
LOCAL_CPPFLAGS  := -std=c++17 -O2 -Wall -Wextra -fvisibility=hidden -ffunction-sections -fdata-sections
LOCAL_LDFLAGS   := -Wl,--gc-sections -Wl,--exclude-libs,ALL
LOCAL_LDLIBS    := -llog
include $(BUILD_SHARED_LIBRARY)
