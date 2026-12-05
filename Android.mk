LOCAL_PATH := $(call my-dir)

include $(CLEAR_VARS)
LOCAL_CPP_EXTENSION := .cpp .cc
ifeq ($(TARGET_ARCH_ABI), armeabi-v7a)
	LOCAL_MODULE := NoTrainDerailment
else
	LOCAL_MODULE := NoTrainDerailment64
endif
LOCAL_SRC_FILES := main.cpp include/mod/logger.cpp include/mod/config.cpp include/mod/flogger.cpp
LOCAL_CPPFLAGS += -O2 -DNDEBUG -std=c++17
LOCAL_C_INCLUDES += $(LOCAL_PATH)/include
LOCAL_LDLIBS += -llog # logger.cpp needs it
include $(BUILD_SHARED_LIBRARY)
