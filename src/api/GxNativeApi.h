/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The wxl.gxnative service: a full-screen pass run by the renderer itself, by the name of its program, at the point of
   the frame where it is asked for. A consumer keeps a copy of this header (and of GxNative.hpp for the C++ side). */

#ifndef WXL_GXNATIVE_API_H
#define WXL_GXNATIVE_API_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define WXL_GXNATIVE_API_NAME    "wxl.gxnative"
#define WXL_GXNATIVE_API_VERSION 3
#define WXL_GXNATIVE_API_MIN_VERSION 1

#define WXL_GXNATIVE_MAX_PARAM_BYTES 4096u
#define WXL_GXNATIVE_MAX_INPUTS      8u
#define WXL_GXNATIVE_MAX_NAME_BYTES  127u

/* WXL_GxNativePass.flags */
#define WXL_GXNATIVE_READS_SCENE        0x1u
#define WXL_GXNATIVE_READS_DEPTH        0x2u
#define WXL_GXNATIVE_BLEND              0x4u
#define WXL_GXNATIVE_COMPUTE            0x8u
#define WXL_GXNATIVE_READS_LINEAR_DEPTH 0x10u
#define WXL_GXNATIVE_READS_HISTORY      0x20u

/* WXL_GxNativeInput.kind */
#define WXL_GXNATIVE_INPUT_GX_TEXTURE    1u
#define WXL_GXNATIVE_INPUT_FILE          2u
#define WXL_GXNATIVE_INPUT_VOLUME        3u
#define WXL_GXNATIVE_INPUT_SHARED_VOLUME 4u
#define WXL_GXNATIVE_MAX_STRING_BYTES    127u

/* WXL_GxNativeInput.sampler */
#define WXL_GXNATIVE_SAMPLER_LINEAR_CLAMP 0u
#define WXL_GXNATIVE_SAMPLER_POINT_CLAMP  1u
#define WXL_GXNATIVE_SAMPLER_LINEAR_WRAP  2u
#define WXL_GXNATIVE_SAMPLER_POINT_WRAP   3u
#define WXL_GXNATIVE_SAMPLER_STORAGE      4u

/* What Pass returns. */
#define WXL_GXNATIVE_OK           0u
#define WXL_GXNATIVE_UNAVAILABLE  1u
#define WXL_GXNATIVE_WRONG_THREAD 2u
#define WXL_GXNATIVE_NOT_IN_FRAME 3u
#define WXL_GXNATIVE_INVALID      4u

typedef struct WXL_GxNativeInput
{
    uint32_t    kind;
    uint32_t    sampler;
    const void* texture;
    uint32_t    reserved;
} WXL_GxNativeInput;

typedef struct WXL_GxNativePass
{
    uint32_t                 structSize;
    uint32_t                 flags;
    const char*              name;
    const void*              params;
    uint32_t                 paramBytes;
    uint32_t                 inputCount;
    const WXL_GxNativeInput* inputs;
    int32_t                  rect[4];
    const void*              target;
} WXL_GxNativePass;

typedef struct WXL_GxNativeFrame
{
    uint32_t structSize;
    uint32_t available;
    uint32_t inFrame;
    uint32_t width;
    uint32_t height;
    uint32_t frame;
    uint32_t passes;
    uint32_t abi;
} WXL_GxNativeFrame;

typedef struct WXL_GxNativeScene
{
    uint32_t structSize;
    uint32_t world;
    uint32_t clientFrame;
    uint32_t worldsBegun;
    double   seconds;
    float    deltaSeconds;
    float    nearPlane;
    float    view[16];
    float    projection[16];
    float    viewport[6];
    float    camera[3];
    float    reserved0;
    uint32_t width;
    uint32_t height;
} WXL_GxNativeScene;

typedef struct WXL_GxNativeApi
{
    uint32_t structSize;
    uint32_t apiVersion;
    uint32_t(__cdecl* Available)(void);
    uint32_t(__cdecl* Pass)(const WXL_GxNativePass* pass);
    uint32_t(__cdecl* GetFrame)(WXL_GxNativeFrame* out);
    const char*(__cdecl* LastError)(void);
    uint32_t(__cdecl* GetScene)(WXL_GxNativeScene* out);
} WXL_GxNativeApi;

#ifdef __cplusplus
}
#endif

#endif
