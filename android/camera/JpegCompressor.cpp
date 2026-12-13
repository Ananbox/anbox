/*
 * Copyright (C) 2011 The Android Open Source Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

/*
 * Contains implementation of a class NV21JpegCompressor that encapsulates a
 * converter between NV21, and JPEG formats.
 */

#define LOG_NDEBUG 0
#define LOG_TAG "EmulatedCamera_JPEG"
#include <cutils/log.h>
#include <dlfcn.h>
#include <errno.h>
#include "JpegCompressor.h"

namespace android {

void* NV21JpegCompressor::mDl = NULL;

typedef void (*InitFunc)(JpegStub* stub, int* strides);
typedef void (*CleanupFunc)(JpegStub* stub);
typedef int (*CompressFunc)(JpegStub* stub, const void* image,
        int width, int height, int quality);
typedef void (*GetCompressedImageFunc)(JpegStub* stub, void* buff);
typedef size_t (*GetCompressedSizeFunc)(JpegStub* stub);

/* The JPEG stub is a separate HAL module: 64-bit guests install it under
 * /system/lib64/hw, 32-bit guests under /system/lib/hw. The module name is
 * also architecture-independent here because both goldfish and ranchu
 * builds produce a goldfish-named stub (see Android.mk). */
static const char* const kJpegLibPaths[] = {
#if defined(__LP64__)
    "/system/lib64/hw/camera.goldfish.jpeg.so",
    "/system/lib/hw/camera.goldfish.jpeg.so",
#else
    "/system/lib/hw/camera.goldfish.jpeg.so",
    "/system/lib64/hw/camera.goldfish.jpeg.so",
#endif
};

static void* resolveSymbol(void* dl, const char* signature) {
    void* res = dlsym(dl, signature);
    if (res == NULL) {
        ALOGE("%s: Unable to resolve '%s': %s", __FUNCTION__, signature, dlerror());
    }
    return res;
}

NV21JpegCompressor::NV21JpegCompressor()
    : mInitFunc(NULL),
      mCleanupFunc(NULL),
      mCompressFunc(NULL),
      mGetCompressedImageFunc(NULL),
      mGetCompressedSizeFunc(NULL),
      mStubInitialized(false)
{
}

NV21JpegCompressor::~NV21JpegCompressor()
{
    if (mStubInitialized && mCleanupFunc != NULL) {
        ((CleanupFunc)mCleanupFunc)(&mStub);
    }
}

status_t NV21JpegCompressor::init()
{
    status_t result = NO_ERROR;

    if (mDl == NULL) {
        for (size_t i = 0; i < sizeof(kJpegLibPaths) / sizeof(kJpegLibPaths[0]); ++i) {
            mDl = dlopen(kJpegLibPaths[i], RTLD_NOW);
            if (mDl != NULL) {
                ALOGV("%s: Loaded JPEG stub from %s", __FUNCTION__, kJpegLibPaths[i]);
                break;
            }
            ALOGW("%s: Unable to dlopen %s: %s", __FUNCTION__, kJpegLibPaths[i], dlerror());
        }
    }
    if (mDl == NULL) {
        ALOGE("%s: No usable camera JPEG stub library found", __FUNCTION__);
        return -ENOENT;
    }

    /* Resolve all entry points before the stub can be used. */
    mInitFunc = resolveSymbol(mDl, "JpegStub_init");
    mCleanupFunc = resolveSymbol(mDl, "JpegStub_cleanup");
    mCompressFunc = resolveSymbol(mDl, "JpegStub_compress");
    mGetCompressedImageFunc = resolveSymbol(mDl, "JpegStub_getCompressedImage");
    mGetCompressedSizeFunc = resolveSymbol(mDl, "JpegStub_getCompressedSize");
    if (mInitFunc == NULL || mCleanupFunc == NULL || mCompressFunc == NULL ||
            mGetCompressedImageFunc == NULL || mGetCompressedSizeFunc == NULL) {
        ALOGE("%s: Camera JPEG stub library is missing entry points", __FUNCTION__);
        result = -ENOENT;
    } else {
        ((InitFunc)mInitFunc)(&mStub, mStrides);
        mStubInitialized = true;
    }

    return result;
}

/****************************************************************************
 * Public API
 ***************************************************************************/

status_t NV21JpegCompressor::compressRawImage(const void* image,
                                              int width,
                                              int height,
                                              int quality)
{
    if (mCompressFunc == NULL || !mStubInitialized) {
        ALOGE("%s: JPEG compressor is not initialized", __FUNCTION__);
        return -EINVAL;
    }

    mStrides[0] = width;
    mStrides[1] = width;
    return (status_t)((CompressFunc)mCompressFunc)(&mStub, image, width, height, quality);
}


size_t NV21JpegCompressor::getCompressedSize()
{
    if (mGetCompressedSizeFunc == NULL || !mStubInitialized) {
        ALOGE("%s: JPEG compressor is not initialized", __FUNCTION__);
        return 0;
    }
    return ((GetCompressedSizeFunc)mGetCompressedSizeFunc)(&mStub);
}

void NV21JpegCompressor::getCompressedImage(void* buff)
{
    if (mGetCompressedImageFunc == NULL || !mStubInitialized) {
        ALOGE("%s: JPEG compressor is not initialized", __FUNCTION__);
        return;
    }
    ((GetCompressedImageFunc)mGetCompressedImageFunc)(&mStub, buff);
}

}; /* namespace android */
