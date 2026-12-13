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

#ifndef HW_EMULATOR_CAMERA_JPEG_COMPRESSOR_H
#define HW_EMULATOR_CAMERA_JPEG_COMPRESSOR_H

/*
 * Contains declaration of a class NV21JpegCompressor that encapsulates a
 * converter between YV21, and JPEG formats.
 */

#include "JpegStub.h"
#include <utils/threads.h>

namespace android {

/* Encapsulates a converter between YV12, and JPEG formats.
 *
 * The JPEG encoder lives in a separate shared library that is loaded on
 * demand. init() must be called and must return NO_ERROR before any of the
 * compression methods may be used.
 */
class NV21JpegCompressor
{
public:
    /* Constructs JpegCompressor instance. No library loading is done here. */
    NV21JpegCompressor();
    /* Destructs JpegCompressor instance. */
    ~NV21JpegCompressor();

    /****************************************************************************
     * Public API
     ***************************************************************************/

public:
    /* Loads the JPEG stub library and initializes the encoder.
     * Tries the 64-bit and 32-bit library paths in architecture-appropriate
     * order so the module works in both 32-bit and 64-bit guests.
     * Return:
     *  NO_ERROR on success, or an appropriate error status. Callers must
     *  check this before calling compressRawImage().
     */
    status_t init();

    /* Compresses raw NV21 image into a JPEG.
     * The compressed image will be saved in mStream member of this class. Use
     * getCompressedSize method to obtain buffer size of the compressed image,
     * and getCompressedImage to copy out the compressed image.
     * Param:
     *  image - Raw NV21 image.
     *  width, height - Image dimensions.
     *  quality - JPEG quality.
     * Return:
     *  NO_ERROR on success, or an appropriate error status.
     *
     */
    status_t compressRawImage(const void* image,
                              int width,
                              int height,
                              int quality);

    /* Get size of the compressed JPEG buffer.
     * This method must be called only after a successful completion of
     * compressRawImage call.
     * Return:
     *  Size of the compressed JPEG buffer.
     */
    size_t getCompressedSize();

    /* Copies out compressed JPEG buffer.
     * This method must be called only after a successful completion of
     * compressRawImage call.
     * Param:
     *  buff - Buffer where to copy the JPEG. Must be large enough to contain the
     *      entire image.
     */
    void getCompressedImage(void* buff);

    /****************************************************************************
     * Class data
     ***************************************************************************/

protected:
    /* Strides for Y (the first element), and UV (the second one) panes. */
    int                     mStrides[2];

private:
    // Library handle, shared by all instances.
    static void* mDl;
    // Resolved entry points, valid only after a successful init().
    void* mInitFunc;
    void* mCleanupFunc;
    void* mCompressFunc;
    void* mGetCompressedImageFunc;
    void* mGetCompressedSizeFunc;
    bool mStubInitialized;
    JpegStub mStub;
};

}; /* namespace android */

#endif  /* HW_EMULATOR_CAMERA_JPEG_COMPRESSOR_H */
