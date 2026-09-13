#include $(call all-subdir-makefiles)

# Note that symlinking source dirs is a terrible idea which can create a huge mess when trying to open files,
#  esp. when debugging
WRITE_LOCAL_PATH := $(call my-dir)
# Keep the Android build relocatable: this directory is
# syncscribble/android/app/src/main/jni: five levels below syncscribble/ and
# six levels below the repository root, where SDL/ is a sibling of syncscribble/.
include $(WRITE_LOCAL_PATH)/../../../../../../SDL/Android.mk
# Reuse MuPDF's NDK static-library definitions instead of maintaining a copy of
# its version-coupled source lists in Write.
include $(WRITE_LOCAL_PATH)/../../../../../../mupdf/platform/java/Android.mk
# MuPDF's Android makefile uses vendored zlib sources but does not expose them
# as a module for consumers linking mupdf_core directly.
include $(CLEAR_VARS)
LOCAL_MODULE := mupdf_thirdparty_zlib
LOCAL_SRC_FILES := $(patsubst %,$(MUPDF_PATH)/%,$(ZLIB_SRC))
LOCAL_C_INCLUDES := $(patsubst -I%,$(MUPDF_PATH)/%,$(filter -I%,$(ZLIB_CFLAGS) $(ZLIB_BUILD_CFLAGS)))
LOCAL_CFLAGS := $(filter-out -I%,$(ZLIB_CFLAGS) $(ZLIB_BUILD_CFLAGS))
include $(BUILD_STATIC_LIBRARY)
# SDL's Android.mk assigns LOCAL_PATH, so use our saved app path here.
include $(WRITE_LOCAL_PATH)/../../../../../Makefile
