LOCAL_PATH := $(call my-dir)

include $(CLEAR_VARS)

LOCAL_MODULE := main

SDL_PATH := ../SDL

LOCAL_C_INCLUDES := \
    $(LOCAL_PATH)/$(SDL_PATH) \
    $(LOCAL_PATH)/$(SDL_PATH)/include \
    $(LOCAL_PATH)/game

LOCAL_SRC_FILES := \
    $(SDL_PATH)/src/main/android/SDL_android_main.c \
    game/main.cpp

LOCAL_CPPFLAGS += -std=c++17 -O2 -fexceptions -frtti
LOCAL_CFLAGS += -O2

LOCAL_SHARED_LIBRARIES := SDL2

LOCAL_LDLIBS := -lGLESv3 -lEGL -llog -landroid

include $(BUILD_SHARED_LIBRARY)
