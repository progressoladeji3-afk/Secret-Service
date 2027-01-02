LOCAL_PATH := $(call my-dir)

include $(CLEAR_VARS)
LOCAL_MODULE     := SecretService
LOCAL_SRC_FILES  := main.cpp \
                    Mod.cpp \
                    Kit.cpp \
                    Ops.cpp \
                    Team.cpp \
                    Gestures.cpp \
                    Hq.cpp \
                    Compound.cpp \
                    PoolFix.cpp \
                    HqTextures.cpp \
                    Site.cpp \
                    Interior.cpp \
                    Lift.cpp \
                    Gym.cpp \
                    Seats.cpp Sit.cpp \
                    AgentProfile.cpp \
                    SecretServiceHQ.cpp \
                    Menu/Menu.cpp \
                    Menu/CustomUI.cpp \
                    Menu/Draw.cpp \
                    Utils/Log.cpp \
                    Utils/Audio.cpp \
                    Utils/Input.cpp \
                    Utils/Config.cpp \
                    Utils/CleoFunctions.cpp \
                    Utils/Branding.cpp \
                    Utils/RankAccess.cpp \
                    include/mod/logger.cpp \
                    include/mod/config.cpp

LOCAL_LDLIBS     := -llog -ldl
LOCAL_C_INCLUDES := $(LOCAL_PATH) \
                    $(LOCAL_PATH)/include \
                    $(LOCAL_PATH)/include/menuvsl \
                    $(LOCAL_PATH)/Menu \
                    $(LOCAL_PATH)/Utils
LOCAL_CFLAGS     := -O2 -w -s
LOCAL_CPPFLAGS   := -O2 -w -s -std=c++17

include $(BUILD_SHARED_LIBRARY)
