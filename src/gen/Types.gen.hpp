// SPDX-License-Identifier: GPL-3.0-or-later
// The client's types the generated functions name. Generated: do not edit. Held to Wow.exe 12340 by tests/stock.

#pragma once

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <type_traits>

#include <malloc.h>

#pragma pack(push, 1)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Winvalid-offsetof"
namespace wxl_modern_m2::gen
{
    namespace Blizzard::File
    {
        struct StreamRecord;
    }

    struct C2Vector;

    struct C2iVector;

    struct C3Spline;

    struct C3Spline_Bezier3;

    struct C3Vector;

    struct C44Matrix;

    struct C4Plane;

    struct C4Quaternion;

    struct C4Vector;

    struct CAaBox;

    struct CAaRect;

    struct CAaSphere;

    struct CAsyncObject;

    struct CAsyncQueue;

    struct CBoundingBox;

    struct CCamera;

    struct CGxApiLight;

    struct CGxAppRenderState;

    struct CGxBatch;

    struct CGxBuf;

    struct CGxCaps;

    struct CGxDevice;

    struct CGxDevice_TextureTarget;

    struct CGxFormat;

    struct CGxGammaRamp;

    struct CGxMatrixStack;

    struct CGxPool;

    struct CGxPushedRenderState;

    struct CGxQuery;

    struct CGxShader;

    struct CGxStateBom;

    struct CGxTex;

    struct CGxTexFlags;

    struct CGxVertexAttrib;

    struct CGxVertexPCT;

    struct CHandleObject;

    struct CImVector;

    struct CM2Cache;

    struct CM2Light;

    struct CM2Lighting;

    struct CM2Model;

    struct CM2ModelCall;

    struct CM2ModelHeap;

    struct CM2Scene;

    struct CM2SceneRender;

    struct CM2SequenceLoad;

    struct CM2SequencePlayBack;

    struct CM2Shared;

    struct CModelBatch;

    struct CModelBatchList;

    struct CParticle2;

    struct CParticle2_Model;

    struct CParticleEmitter2;

    struct CParticleEmitter2_Params;

    struct CParticleEmitter2_SimpleKey;

    struct CParticleMat;

    struct CPlaneParticleEmitter;

    struct CRange;

    struct CRect;

    struct CRibbonEmitter;

    struct CRibbonMat;

    struct CRndSeed;

    struct CShaderEffect;

    struct CSphereParticleEmitter;

    struct CSplineParticleEmitter;

    struct CStatus;

    struct CStatus_STATUSENTRY;

    struct CTexture;

    struct CTextureAtlas;

    struct CiRange;

    struct CiRect;

    struct EmergencyMem;

    struct HASHKEY_STR;

    struct HASHKEY_STRI;

    struct HASHKEY_TEXTUREFILE;

    struct HOBJECT__;

    struct HPROPCONTEXT__;

    struct IOMpqUnit;

    struct M2Array_C2Vector;

    struct M2Array_C3Vector;

    struct M2Array_M2Array_C3Vector;

    struct M2Array_M2Array_M2CompQuat;

    struct M2Array_M2Array_M2SplineKey_C3Vector;

    struct M2Array_M2Array_M2SplineKey_float;

    struct M2Array_M2Array_fixed16;

    struct M2Array_M2Array_float;

    struct M2Array_M2Array_unsignedchar;

    struct M2Array_M2Array_unsignedint;

    struct M2Array_M2Array_unsignedshort;

    struct M2Array_M2Attachment;

    struct M2Array_M2Batch;

    struct M2Array_M2Camera;

    struct M2Array_M2Color;

    struct M2Array_M2CompBone;

    struct M2Array_M2Event;

    struct M2Array_M2Light;

    struct M2Array_M2Loop;

    struct M2Array_M2Material;

    struct M2Array_M2Particle;

    struct M2Array_M2Ribbon;

    struct M2Array_M2Sequence;

    struct M2Array_M2SkinSection;

    struct M2Array_M2SplineKey_C3Vector;

    struct M2Array_M2SplineKey_float;

    struct M2Array_M2Texture;

    struct M2Array_M2TextureTransform;

    struct M2Array_M2TextureWeight;

    struct M2Array_M2Vertex;

    struct M2Array_char;

    struct M2Array_fixed16;

    struct M2Array_float;

    struct M2Array_ubyte4;

    struct M2Array_unsignedchar;

    struct M2Array_unsignedint;

    struct M2Array_unsignedshort;

    struct M2Batch;

    struct M2BatchRange;

    struct M2Bounds;

    struct M2Camera;

    struct M2Color;

    struct M2CompBone;

    struct M2Data;

    struct M2Element;

    struct M2HitRec;

    struct M2Light;

    struct M2Loop;

    struct M2Material;

    struct M2ModelBone;

    struct M2ModelBoneSeq;

    struct M2ModelCamera;

    struct M2ModelColor;

    struct M2ModelLight;

    struct M2ModelOptGeo;

    struct M2ModelParticle;

    struct M2ModelRibbon;

    struct M2ModelTextureTransform;

    struct M2ModelTrack_C3Vector;

    struct M2ModelTrack_C4Quaternion;

    struct M2ModelTrack_float;

    struct M2ModelTrack_unsignedchar;

    struct M2ModelTrack_unsignedshort;

    struct M2PartTrack_C2Vector;

    struct M2PartTrack_C3Vector;

    struct M2PartTrack_fixed16;

    struct M2PartTrack_unsignedshort;

    struct M2Particle;

    struct M2Ribbon;

    struct M2Sequence;

    struct M2SequenceFallback;

    struct M2SkinProfile;

    struct M2SkinSection;

    struct M2SplineKey_C3Vector;

    struct M2SplineKey_float;

    struct M2Texture;

    struct M2TextureWeight;

    struct M2Track_C3Vector;

    struct M2Track_M2CompQuat;

    struct M2Track_M2SplineKey_C3Vector;

    struct M2Track_M2SplineKey_float;

    struct M2Track_fixed16;

    struct M2Track_float;

    struct M2Track_unsignedchar;

    struct M2Track_unsignedshort;

    struct M2TrackBase;

    struct M2Vertex;

    struct M2VertexPNT2;

    struct SArchive;

    struct SEvent;

    struct SFileImpl;

    struct SFileLock;

    struct SSyncObject;

    struct SThread;

    namespace System_SFile
    {
        struct ARCHIVEREC;
    }

    struct TSBaseArray_C2Vector;

    struct TSBaseArray_C3Vector;

    struct TSBaseArray_CGxAppRenderState;

    struct TSBaseArray_CGxPushedRenderState;

    struct TSBaseArray_CGxStateBom;

    struct TSBaseArray_CGxVertexPCT;

    struct TSBaseArray_CImVector;

    struct TSBaseArray_CParticle2;

    struct TSBaseArray_CParticle2_Model;

    struct TSBaseArray_CRibbonMat;

    struct TSBaseArray_CTexture_ptr;

    struct TSBaseArray_EGxRenderState;

    struct TSBaseArray_M2Element;

    struct TSBaseArray_TSExplicitList_CGxShader;

    struct TSBaseArray_float;

    struct TSBaseArray_unsignedchar;

    struct TSBaseArray_unsignedint;

    struct TSBaseArray_unsignedshort;

    struct TSExplicitList_CGxQuery_8;

    struct TSExplicitList_CGxShader_572662307;

    struct TSExplicitList_CGxTex_64;

    struct TSExplicitList_CM2Shared_416;

    struct TSExplicitList_CStatus_STATUSENTRY_8;

    struct TSFixedArray_C2Vector;

    struct TSFixedArray_C3Vector;

    struct TSFixedArray_CGxAppRenderState;

    struct TSFixedArray_CGxPushedRenderState;

    struct TSFixedArray_CGxStateBom;

    struct TSFixedArray_CGxVertexPCT;

    struct TSFixedArray_CImVector;

    struct TSFixedArray_CParticle2;

    struct TSFixedArray_CParticle2_Model;

    struct TSFixedArray_CRibbonMat;

    struct TSFixedArray_CTexture_ptr;

    struct TSFixedArray_EGxRenderState;

    struct TSFixedArray_M2Element;

    struct TSFixedArray_TSExplicitList_CGxShader;

    struct TSFixedArray_float;

    struct TSFixedArray_unsignedchar;

    struct TSFixedArray_unsignedint;

    struct TSFixedArray_unsignedshort;

    struct TSGetLink_CM2SequenceLoad;

    struct TSGetLink_CM2SequencePlayBack;

    struct TSGrowableArray_C2Vector;

    struct TSGrowableArray_C3Vector;

    struct TSGrowableArray_CGxPushedRenderState;

    struct TSGrowableArray_CGxVertexPCT;

    struct TSGrowableArray_CImVector;

    struct TSGrowableArray_CParticle2;

    struct TSGrowableArray_CParticle2_Model;

    struct TSGrowableArray_CRibbonMat;

    struct TSGrowableArray_CTexture_ptr;

    struct TSGrowableArray_EGxRenderState;

    struct TSGrowableArray_M2Element;

    struct TSGrowableArray_TSExplicitList_CGxShader;

    struct TSGrowableArray_float;

    struct TSGrowableArray_unsignedchar;

    struct TSGrowableArray_unsignedint;

    struct TSGrowableArray_unsignedshort;

    struct TSHashObject_CShaderEffect_HASHKEY_STRI;

    struct TSHashObject_CTexture_HASHKEY_TEXTUREFILE;

    struct TSHashTable_CGxShader_HASHKEY_STRI;

    struct TSLink_CAsyncObject;

    struct TSLink_CGxBuf;

    struct TSLink_CGxPool;

    struct TSLink_CGxQuery;

    struct TSLink_CGxShader;

    struct TSLink_CGxTex;

    struct TSLink_CM2SequenceLoad;

    struct TSLink_CM2SequencePlayBack;

    struct TSLink_CM2Shared;

    struct TSLink_CShaderEffect;

    struct TSLink_CStatus_STATUSENTRY;

    struct TSLink_CTexture;

    struct TSLinkedNode_CGxBuf;

    struct TSLinkedNode_CGxPool;

    struct TSLinkedNode_CM2SequenceLoad;

    struct TSLinkedNode_CM2SequencePlayBack;

    struct TSList_CGxQuery_TSGetExplicitLink_CGxQuery;

    struct TSList_CGxShader_TSGetExplicitLink_CGxShader;

    struct TSList_CGxTex_TSGetExplicitLink_CGxTex;

    struct TSList_CM2SequenceLoad_TSGetLink_CM2SequenceLoad;

    struct TSList_CM2SequencePlayBack_TSGetLink_CM2SequencePlayBack;

    struct TSList_CM2Shared_TSGetExplicitLink_CM2Shared;

    struct TSList_CStatus_STATUSENTRY_TSGetExplicitLink_CStatus_STATUSENTRY;

    struct VertexBufDesc;

    struct __std_type_info_data;

    struct type_info;

    struct ubyte4;

    enum CGxFormat_Format
    {
        Fmt_Rgb565 = 0,
        Fmt_ArgbX888 = 1,
        Fmt_Argb8888 = 2,
        Fmt_Argb2101010 = 3,
        Fmt_Ds160 = 4,
        Fmt_Ds24X = 5,
        Fmt_Ds248 = 6,
        Fmt_Ds320 = 7,
        Formats_Last = 8,
    };

    enum CGxMatrixStack_EMatrixFlags
    {
        F_Identity = 1,
    };

    enum EGxApi
    {
        GxApi_OpenGl = 0,
        GxApi_D3d9 = 1,
        GxApi_D3d9Ex = 2,
        GxApi_D3d10 = 3,
        GxApi_D3d11 = 4,
        GxApi_GLL = 5,
        GxApis_Last = 6,
    };

    enum EGxColorFormat
    {
        GxCF_argb = 0,
        GxCF_rgba = 1,
        GxColorFormats_Last = 2,
    };

    enum EGxPoolHintBits
    {
        GxPoolHintBit_Unk0 = 0,
        GxPoolHintBit_Unk1 = 1,
        GxPoolHintBit_Unk2 = 2,
        GxPoolHintBit_Unk3 = 3,
    };

    enum EGxPoolTarget
    {
        GxPoolTarget_Vertex = 0,
        GxPoolTarget_Index = 1,
        GxPoolTargets_Last = 2,
    };

    enum EGxPoolUsage
    {
        GxPoolUsage_Static = 0,
        GxPoolUsage_Dynamic = 1,
        GxPoolUsage_Stream = 2,
        GxPoolUsages_Last = 3,
    };

    enum EGxPrim
    {
        GxPrim_Points = 0,
        GxPrim_Lines = 1,
        GxPrim_LineStrip = 2,
        GxPrim_Triangles = 3,
        GxPrim_TriangleStrip = 4,
        GxPrim_TriangleFan = 5,
        GxPrims_Last = 6,
    };

    enum EGxRenderState
    {
        GxRs_PolygonOffset = 0,
        GxRs_MatDiffuse = 1,
        GxRs_MatEmissive = 2,
        GxRs_MatSpecular = 3,
        GxRs_MatSpecularExp = 4,
        GxRs_NormalizeNormals = 5,
        GxRs_BlendingMode = 6,
        GxRs_AlphaRef = 7,
        GxRs_FogStart = 8,
        GxRs_FogEnd = 9,
        GxRs_FogColor = 10,
        GxRs_Lighting = 11,
        GxRs_Fog = 12,
        GxRs_DepthTest = 13,
        GxRs_DepthFunc = 14,
        GxRs_DepthWrite = 15,
        GxRs_ColorWrite = 16,
        GxRs_Culling = 17,
        GxRs_ClipPlaneMask = 18,
        GxRs_Multisample = 19,
        GxRs_ScissorTest = 20,
        GxRs_Texture0 = 21,
        GxRs_Texture1 = 22,
        GxRs_Texture2 = 23,
        GxRs_Texture3 = 24,
        GxRs_Texture4 = 25,
        GxRs_Texture5 = 26,
        GxRs_Texture6 = 27,
        GxRs_Texture7 = 28,
        GxRs_Texture8 = 29,
        GxRs_Texture9 = 30,
        GxRs_Texture10 = 31,
        GxRs_Texture11 = 32,
        GxRs_Texture12 = 33,
        GxRs_Texture13 = 34,
        GxRs_Texture14 = 35,
        GxRs_Texture15 = 36,
        GxRs_ColorOp0 = 37,
        GxRs_ColorOp1 = 38,
        GxRs_ColorOp2 = 39,
        GxRs_ColorOp3 = 40,
        GxRs_ColorOp4 = 41,
        GxRs_ColorOp5 = 42,
        GxRs_ColorOp6 = 43,
        GxRs_ColorOp7 = 44,
        GxRs_AlphaOp0 = 45,
        GxRs_AlphaOp1 = 46,
        GxRs_AlphaOp2 = 47,
        GxRs_AlphaOp3 = 48,
        GxRs_AlphaOp4 = 49,
        GxRs_AlphaOp5 = 50,
        GxRs_AlphaOp6 = 51,
        GxRs_AlphaOp7 = 52,
        GxRs_TexGen0 = 53,
        GxRs_TexGen1 = 54,
        GxRs_TexGen2 = 55,
        GxRs_TexGen3 = 56,
        GxRs_TexGen4 = 57,
        GxRs_TexGen5 = 58,
        GxRs_TexGen6 = 59,
        GxRs_TexGen7 = 60,
        GxRs_TextureShader0 = 61,
        GxRs_TextureShader1 = 62,
        GxRs_TextureShader2 = 63,
        GxRs_TextureShader3 = 64,
        GxRs_TextureShader4 = 65,
        GxRs_TextureShader5 = 66,
        GxRs_TextureShader6 = 67,
        GxRs_TextureShader7 = 68,
        GxRs_TextureCoord0 = 69,
        GxRs_TextureCoord1 = 70,
        GxRs_TextureCoord2 = 71,
        GxRs_TextureCoord3 = 72,
        GxRs_TextureCoord4 = 73,
        GxRs_TextureCoord5 = 74,
        GxRs_TextureCoord6 = 75,
        GxRs_TextureCoord7 = 76,
        GxRs_VertexShader = 77,
        GxRs_PixelShader = 78,
        GxRs_PointScale = 79,
        GxRs_PointScaleAttenuation = 80,
        GxRs_PointScaleMin = 81,
        GxRs_PointScaleMax = 82,
        GxRs_PointSprite = 83,
        Unk84 = 84,
        GxRs_ColorMaterial = 85,
        GxRenderStates_Last = 86,
    };

    enum EGxShTarget
    {
        GxSh_Vertex = 0,
        GxSh_Hull = 1,
        GxSh_Domain = 2,
        GxSh_Geometry = 3,
        GxSh_Pixel = 4,
        GxSh_Compute = 5,
        GxShTargets_Last = 6,
    };

    enum EGxTexFilter
    {
        GxTex_Nearest = 0,
        GxTex_Linear = 1,
        GxTex_NearestMipNearest = 2,
        GxTex_LinearMipNearest = 3,
        GxTex_LinearMipLinear = 4,
        GxTex_Anisotropic = 5,
        GxTexFilters_Last = 6,
    };

    enum EGxTexFormat
    {
        GxTex_Unknown = 0,
        GxTex_Abgr8888 = 1,
        GxTex_Argb8888 = 2,
        GxTex_Argb4444 = 3,
        GxTex_Argb1555 = 4,
        GxTex_Rgb565 = 5,
        GxTex_Dxt1 = 6,
        GxTex_Dxt3 = 7,
        GxTex_Dxt5 = 8,
        GxTex_Uv88 = 9,
        GxTex_Gr1616F = 10,
        GxTex_R32F = 11,
        GxTex_D24X8 = 12,
        GxTexFormats_Last = 13,
    };

    enum EGxTexGen
    {
        GxTexGen_Disabled = 0,
        GxTexGen_ObjectLinear = 1,
        GxTexGen_EyeLinear = 2,
        GxTexGen_Unk3 = 3,
        GxTexGen_ReflectionMap = 4,
        GxTexGen_Normal = 5,
        GxTexGen_SphereMap = 6,
        GxTexGens_Last = 7,
    };

    enum EGxTexOp
    {
        GxTexOp_Mod = 0,
        GxTexOp_Mod2x = 1,
        GxTexOp_Add = 2,
        GxTexOp_PassThru = 3,
        GxTexOp_Decal = 4,
        GxTexOp_Fade = 5,
        GxTexOps_Last = 6,
    };

    enum EGxTexTarget
    {
        GxTex_2d = 0,
        GxTex_CubeMap = 1,
        GxTex_Rectangle = 2,
        GxTex_NonPow2 = 3,
        GxTexTargets_Last = 4,
    };

    enum EGxVertexAttrib
    {
        GxVA_Position = 0,
        GxVA_BlendWeight = 1,
        GxVA_BlendIndices = 2,
        GxVA_Normal = 3,
        GxVA_Color0 = 4,
        GxVA_Color1 = 5,
        GxVA_TexCoord0 = 6,
        GxVA_TexCoord1 = 7,
        GxVA_TexCoord2 = 8,
        GxVA_TexCoord3 = 9,
        GxVA_TexCoord4 = 10,
        GxVA_TexCoord5 = 11,
        GxVA_TexCoord6 = 12,
        GxVA_TexCoord7 = 13,
        GxVAs_Last = 14,
    };

    enum EGxVertexBufferFormat
    {
        GxVBF_P = 0,
        GxVBF_PN = 1,
        GxVBF_PNC = 2,
        GxVBF_PNT = 3,
        GxVBF_PNCT = 4,
        GxVBF_PNT2 = 5,
        GxVBF_PNCT2 = 6,
        GxVBF_PC = 7,
        GxVBF_PCT = 8,
        GxVBF_PCT2 = 9,
        GxVBF_PT = 10,
        GxVBF_PT2 = 11,
        GxVBF_PBNT2 = 12,
        GxVBF_PNC2T2 = 13,
        GxVertexBufferFormats_Last = 14,
    };

    enum EGxXform
    {
        GxXform_Tex0 = 0,
        GxXform_Tex1 = 1,
        GxXform_Tex2 = 2,
        GxXform_Tex3 = 3,
        GxXform_Tex4 = 4,
        GxXform_Tex5 = 5,
        GxXform_Tex6 = 6,
        GxXform_Tex7 = 7,
        GxXform_World = 8,
        GxXform_Projection = 9,
        GxXform_View = 10,
        GxXforms_Last = 11,
    };

    enum M2LIGHTTYPE
    {
        M2LIGHT_DIRECT = 0,
        M2LIGHT_POINT = 1,
    };

    enum M2PASS
    {
        M2PASS_0 = 0,
        M2PASS_1 = 1,
        M2PASS_2 = 2,
    };

    enum STATUS_TYPE
    {
        STATUS_INFO = 0,
        STATUS_WARNING = 1,
        STATUS_ERROR = 2,
        STATUS_FATAL = 3,
        STATUS_NUMTYPES = 4,
    };

    struct C2Vector
    {
        float x; // 0x000
        float y; // 0x004
    };

    struct C2iVector
    {
        int32_t x; // 0x000
        int32_t y; // 0x004
    };

    struct C3Vector
    {
        float x; // 0x000
        float y; // 0x004
        float z; // 0x008
    };

    struct TSBaseArray_C3Vector
    {
        uint32_t m_alloc; // 0x000
        uint32_t m_count; // 0x004
        C3Vector * m_data; // 0x008
    };

    struct TSFixedArray_C3Vector : TSBaseArray_C3Vector
    {
    };

    struct TSGrowableArray_C3Vector : TSFixedArray_C3Vector
    {
        uint32_t m_chunk; // 0x00C
    };

    struct TSBaseArray_float
    {
        uint32_t m_alloc; // 0x000
        uint32_t m_count; // 0x004
        float * m_data; // 0x008
    };

    struct TSFixedArray_float : TSBaseArray_float
    {
    };

    struct TSGrowableArray_float : TSFixedArray_float
    {
        uint32_t m_chunk; // 0x00C
    };

    struct C3Spline
    {
        void* const* vftable; // 0x000
        float m_length; // 0x004
        C3Vector m_points[25]; // 0x008
        TSGrowableArray_C3Vector m_extraPoints; // 0x134
        uint32_t m_pointCount; // 0x144
        float m_segLength[25]; // 0x148
        TSGrowableArray_float m_extraSegLength; // 0x1AC
        uint32_t m_segCount; // 0x1BC
    };

    struct C3Spline_Bezier3 : C3Spline
    {
    };

    struct C44Matrix
    {
        float a0; // 0x000
        float a1; // 0x004
        float a2; // 0x008
        float a3; // 0x00C
        float b0; // 0x010
        float b1; // 0x014
        float b2; // 0x018
        float b3; // 0x01C
        float c0; // 0x020
        float c1; // 0x024
        float c2; // 0x028
        float c3; // 0x02C
        float d0; // 0x030
        float d1; // 0x034
        float d2; // 0x038
        float d3; // 0x03C
    };

    struct C4Plane
    {
        C3Vector n; // 0x000
        float d; // 0x00C
    };

    struct C4Quaternion
    {
        float x; // 0x000
        float y; // 0x004
        float z; // 0x008
        float w; // 0x00C
    };

    struct C4Vector
    {
        float x; // 0x000
        float y; // 0x004
        float z; // 0x008
        float w; // 0x00C
    };

    struct CAaBox
    {
        C3Vector b; // 0x000
        C3Vector t; // 0x00C
    };

    struct CAaRect
    {
        float minX; // 0x000
        float minY; // 0x004
        float maxX; // 0x008
        float maxY; // 0x00C
    };

    struct CAaSphere
    {
        C3Vector c; // 0x000
        float r; // 0x00C
    };

    struct TSLink_CAsyncObject
    {
        TSLink_CAsyncObject * m_prevLink; // 0x000
        CAsyncObject * m_next; // 0x004
    };

    struct CAsyncObject
    {
        SFileImpl * m_file; // 0x000
        void * m_buffer; // 0x004
        uint32_t m_size; // 0x008
        void * m_userArg; // 0x00C
        void * m_userPostloadCallback; // 0x010
        void * m_userPostUnloadCallback; // 0x014
        CAsyncQueue * m_queue; // 0x018
        uint32_t m_queuedFrame; // 0x01C
        uint8_t m_priority; // 0x020
        int8_t m_isProcessed; // 0x021
        int8_t m_isRead; // 0x022
        int8_t m_isCurrent; // 0x023
        int8_t m_char24; // 0x024
        int8_t m_char25; // 0x025
        uint16_t m_padding; // 0x026
        TSLink_CAsyncObject m_link; // 0x028
    };

    struct CRange
    {
        float m_l; // 0x000
        float m_h; // 0x004
    };

    struct CBoundingBox
    {
        CRange m_x; // 0x000
        CRange m_y; // 0x008
        CRange m_z; // 0x010
    };

    struct CGxApiLight
    {
        C4Vector m_dir; // 0x000
        C3Vector m_ambColor; // 0x010
        C3Vector m_dirColor; // 0x01C
        C3Vector m_specColor; // 0x028
        float m_constantAttenuation; // 0x034
        float m_linearAttenuation; // 0x038
        float m_quadraticAttenuation; // 0x03C
        int32_t m_enable; // 0x040
        uint16_t m_flags; // 0x044
        uint16_t unk_0046; // 0x046
    };

    struct CGxStateBom
    {
        union { int32_t i[3]; uint32_t u[3]; float f[3]; void * p; } m_data; // 0x000
        int32_t m_filler; // 0x00C
    };

    struct CGxAppRenderState
    {
        CGxStateBom m_value; // 0x000
        uint32_t m_stackDepth; // 0x010
        int32_t m_dirty; // 0x014
    };

    struct CGxBatch
    {
        EGxPrim m_primType; // 0x000
        uint32_t m_start; // 0x004
        uint32_t m_count; // 0x008
        uint16_t m_minIndex; // 0x00C
        uint16_t m_maxIndex; // 0x00E
    };

    struct TSLink_CGxBuf
    {
        TSLink_CGxBuf * m_prevLink; // 0x000
        CGxBuf * m_next; // 0x004
    };

    struct TSLinkedNode_CGxBuf
    {
        TSLink_CGxBuf m_link; // 0x000
    };

    struct CGxBuf : TSLinkedNode_CGxBuf
    {
        CGxPool * m_pool; // 0x008
        uint32_t m_itemSize; // 0x00C
        uint32_t m_itemCount; // 0x010
        uint32_t m_size; // 0x014
        uint32_t m_index; // 0x018
        uint8_t m_hasData; // 0x01C
        uint8_t m_valid; // 0x01D
        uint8_t m_dirty; // 0x01E
        uint8_t unk_001F; // 0x01F
    };

    struct CGxCaps
    {
        int32_t m_numTmus; // 0x000
        int32_t m_pixelCenterOnEdge; // 0x004
        int32_t m_texelCenterOnEdge; // 0x008
        int32_t m_numStreams; // 0x00C
        int32_t m_streamOffset; // 0x010
        EGxColorFormat m_colorFormat; // 0x014
        int32_t unk_0018; // 0x018
        uint32_t m_maxIndex; // 0x01C
        int32_t m_generateMipMaps; // 0x020
        int32_t m_texFmt[13]; // 0x024
        int32_t m_texTarget[4]; // 0x058
        uint32_t m_texNonPow2; // 0x068
        uint32_t m_texMaxSize[4]; // 0x06C
        int32_t m_rttFormat[13]; // 0x07C
        uint32_t unk_00B0; // 0x0B0
        int32_t m_shaderTargets[6]; // 0x0B4
        uint32_t m_shaderConstants[6]; // 0x0CC
        int32_t m_texFilterTrilinear; // 0x0E4
        int32_t m_texFilterAnisotropic; // 0x0E8
        uint32_t m_maxTexAnisotropy; // 0x0EC
        int32_t m_depthBias; // 0x0F0
        int32_t m_colorWrite; // 0x0F4
        int32_t m_maxClipPlanes; // 0x0F8
        int32_t m_hwCursor; // 0x0FC
        int32_t m_occlusionQuery; // 0x100
        int32_t m_pointParameters; // 0x104
        float m_pointScaleMax; // 0x108
        int32_t m_pointSprite; // 0x10C
        uint32_t m_blendFactor; // 0x110
        uint32_t unused_0114[5]; // 0x114
        int32_t m_oglRtAlpha; // 0x128
        int32_t m_stereoAvailable; // 0x12C
        int32_t m_shaderAlphaRef; // 0x130
        int32_t unk_0134; // 0x134
        int32_t unk_0138; // 0x138
    };

    struct CGxDevice_TextureTarget
    {
        CGxTex * m_texture; // 0x000
        uint32_t m_plane; // 0x004
        void * m_apiSpecific; // 0x008
    };

    struct CGxFormat
    {
        uint32_t m_apiSpecificModeID; // 0x000
        bool m_hwTnL; // 0x004
        bool m_hwCursor; // 0x005
        int8_t m_fixLag; // 0x006
        int8_t m_window; // 0x007
        bool m_aspect; // 0x008
        uint8_t unused_0009[3]; // 0x009
        int32_t m_maximize; // 0x00C
        CGxFormat_Format m_depthFormat; // 0x010
        C2iVector m_size; // 0x014
        uint32_t m_backBufferCount; // 0x01C
        uint32_t m_multisampleCount; // 0x020
        float m_multisampleQuality; // 0x024
        CGxFormat_Format m_colorFormat; // 0x028
        uint32_t m_refreshRate; // 0x02C
        uint32_t m_vsync; // 0x030
        bool m_stereoEnabled; // 0x034
        uint8_t unused_0035[3]; // 0x035
        int32_t m_fixedFunction[6]; // 0x038
        C2iVector m_pos; // 0x050
    };

    struct CGxGammaRamp
    {
        uint16_t m_red[256]; // 0x000
        uint16_t m_green[256]; // 0x200
        uint16_t m_blue[256]; // 0x400
    };

    struct CGxMatrixStack
    {
        uint32_t m_level; // 0x000
        int8_t m_dirty; // 0x004
        uint8_t unused_0005[3]; // 0x005
        C44Matrix m_mtx[4]; // 0x008
        uint32_t m_flags[4]; // 0x108
    };

    struct CGxVertexAttrib
    {
        EGxVertexAttrib m_attrib; // 0x000
        uint32_t m_type; // 0x004
        uint32_t m_offset; // 0x008
        uint32_t m_bufSize; // 0x00C
    };

    struct CImVector
    {
        uint8_t b; // 0x000
        uint8_t g; // 0x001
        uint8_t r; // 0x002
        uint8_t a; // 0x003
    };

    struct CRect
    {
        float minY; // 0x000
        float minX; // 0x004
        float maxY; // 0x008
        float maxX; // 0x00C
    };

    struct TSBaseArray_unsignedchar
    {
        uint32_t m_alloc; // 0x000
        uint32_t m_count; // 0x004
        unsigned char * m_data; // 0x008
    };

    struct TSFixedArray_unsignedchar : TSBaseArray_unsignedchar
    {
    };

    struct TSGrowableArray_unsignedchar : TSFixedArray_unsignedchar
    {
        uint32_t m_chunk; // 0x00C
    };

    struct EmergencyMem
    {
        TSGrowableArray_unsignedchar m_data; // 0x000
        bool m_lock; // 0x010
        uint8_t unused_0011[3]; // 0x011
    };

    struct TSLink_CGxQuery
    {
        TSLink_CGxQuery * m_prevLink; // 0x000
        CGxQuery * m_next; // 0x004
    };

    struct TSList_CGxQuery_TSGetExplicitLink_CGxQuery
    {
        ptrdiff_t m_linkoffset; // 0x000
        TSLink_CGxQuery m_terminator; // 0x004
    };

    struct TSExplicitList_CGxQuery_8 : TSList_CGxQuery_TSGetExplicitLink_CGxQuery
    {
    };

    struct TSLink_CGxTex
    {
        TSLink_CGxTex * m_prevLink; // 0x000
        CGxTex * m_next; // 0x004
    };

    struct TSList_CGxTex_TSGetExplicitLink_CGxTex
    {
        ptrdiff_t m_linkoffset; // 0x000
        TSLink_CGxTex m_terminator; // 0x004
    };

    struct TSExplicitList_CGxTex_64 : TSList_CGxTex_TSGetExplicitLink_CGxTex
    {
    };

    struct TSBaseArray_CGxAppRenderState
    {
        uint32_t m_alloc; // 0x000
        uint32_t m_count; // 0x004
        CGxAppRenderState * m_data; // 0x008
    };

    struct TSFixedArray_CGxAppRenderState : TSBaseArray_CGxAppRenderState
    {
    };

    struct TSBaseArray_CGxStateBom
    {
        uint32_t m_alloc; // 0x000
        uint32_t m_count; // 0x004
        CGxStateBom * m_data; // 0x008
    };

    struct TSFixedArray_CGxStateBom : TSBaseArray_CGxStateBom
    {
    };

    struct TSBaseArray_C2Vector
    {
        uint32_t m_alloc; // 0x000
        uint32_t m_count; // 0x004
        C2Vector * m_data; // 0x008
    };

    struct TSFixedArray_C2Vector : TSBaseArray_C2Vector
    {
    };

    struct TSGrowableArray_C2Vector : TSFixedArray_C2Vector
    {
        uint32_t m_chunk; // 0x00C
    };

    struct TSBaseArray_CGxPushedRenderState
    {
        uint32_t m_alloc; // 0x000
        uint32_t m_count; // 0x004
        CGxPushedRenderState * m_data; // 0x008
    };

    struct TSFixedArray_CGxPushedRenderState : TSBaseArray_CGxPushedRenderState
    {
    };

    struct TSGrowableArray_CGxPushedRenderState : TSFixedArray_CGxPushedRenderState
    {
        uint32_t m_chunk; // 0x00C
    };

    struct TSBaseArray_CImVector
    {
        uint32_t m_alloc; // 0x000
        uint32_t m_count; // 0x004
        CImVector * m_data; // 0x008
    };

    struct TSFixedArray_CImVector : TSBaseArray_CImVector
    {
    };

    struct TSGrowableArray_CImVector : TSFixedArray_CImVector
    {
        uint32_t m_chunk; // 0x00C
    };

    struct TSBaseArray_EGxRenderState
    {
        uint32_t m_alloc; // 0x000
        uint32_t m_count; // 0x004
        EGxRenderState * m_data; // 0x008
    };

    struct TSFixedArray_EGxRenderState : TSBaseArray_EGxRenderState
    {
    };

    struct TSGrowableArray_EGxRenderState : TSFixedArray_EGxRenderState
    {
        uint32_t m_chunk; // 0x00C
    };

    struct TSBaseArray_unsignedint
    {
        uint32_t m_alloc; // 0x000
        uint32_t m_count; // 0x004
        unsigned int * m_data; // 0x008
    };

    struct TSFixedArray_unsignedint : TSBaseArray_unsignedint
    {
    };

    struct TSGrowableArray_unsignedint : TSFixedArray_unsignedint
    {
        uint32_t m_chunk; // 0x00C
    };

    struct TSBaseArray_unsignedshort
    {
        uint32_t m_alloc; // 0x000
        uint32_t m_count; // 0x004
        unsigned short * m_data; // 0x008
    };

    struct TSFixedArray_unsignedshort : TSBaseArray_unsignedshort
    {
    };

    struct TSGrowableArray_unsignedshort : TSFixedArray_unsignedshort
    {
        uint32_t m_chunk; // 0x00C
    };

    struct TSLink_CGxShader
    {
        TSLink_CGxShader * m_prevLink; // 0x000
        CGxShader * m_next; // 0x004
    };

    struct TSList_CGxShader_TSGetExplicitLink_CGxShader
    {
        ptrdiff_t m_linkoffset; // 0x000
        TSLink_CGxShader m_terminator; // 0x004
    };

    struct TSExplicitList_CGxShader_572662307 : TSList_CGxShader_TSGetExplicitLink_CGxShader
    {
    };

    struct TSBaseArray_TSExplicitList_CGxShader
    {
        uint32_t m_alloc; // 0x000
        uint32_t m_count; // 0x004
        TSExplicitList_CGxShader_572662307 * m_data; // 0x008
    };

    struct TSFixedArray_TSExplicitList_CGxShader : TSBaseArray_TSExplicitList_CGxShader
    {
    };

    struct TSGrowableArray_TSExplicitList_CGxShader : TSFixedArray_TSExplicitList_CGxShader
    {
        uint32_t m_chunk; // 0x00C
    };

    struct TSHashTable_CGxShader_HASHKEY_STRI
    {
        void* const* vftable; // 0x000
        TSExplicitList_CGxShader_572662307 m_fulllist; // 0x004
        uint32_t m_fullnessIndicator; // 0x010
        TSGrowableArray_TSExplicitList_CGxShader m_slotlistarray; // 0x014
        uint32_t m_slotmask; // 0x024
    };

    struct CGxDevice
    {
        void* const* vftable; // 0x000
        TSGrowableArray_CGxPushedRenderState m_pushedStates; // 0x004
        TSGrowableArray_unsignedint m_stackOffsets; // 0x014
        TSGrowableArray_EGxRenderState m_dirtyStates; // 0x024
        EGxPrim m_primType; // 0x034
        int32_t m_indexLocked; // 0x038
        int32_t m_vertexLocked; // 0x03C
        int32_t m_inBeginEnd; // 0x040
        C3Vector m_primVertex; // 0x044
        C2Vector m_primTexCoord[8]; // 0x050
        C3Vector m_primNormal; // 0x090
        CImVector m_primColor; // 0x09C
        TSGrowableArray_C3Vector m_primVertexArray; // 0x0A0
        TSGrowableArray_C2Vector m_primTexCoordArray[8]; // 0x0B0
        TSGrowableArray_C3Vector m_primNormalArray; // 0x130
        TSGrowableArray_CImVector m_primColorArray; // 0x140
        TSGrowableArray_unsignedshort m_primIndexArray; // 0x150
        uint32_t m_primMask; // 0x160
        CRect m_defWindowRect; // 0x164
        CRect m_curWindowRect; // 0x174
        uint8_t m_deviceRestoredCallbacks[0x10];
        uint8_t m_textureRecreationCallbacks[0x10];
        uint8_t m_stereoChangedCallbacks[0x10];
        EGxApi m_api; // 0x1B4
        uint32_t m_cpuFeatures; // 0x1B8
        CGxFormat m_format; // 0x1BC
        CGxCaps m_caps; // 0x214
        uint32_t m_baseMipLevel; // 0x350
        CGxGammaRamp m_gammaRamp; // 0x354
        CGxGammaRamp m_systemGammaRamp; // 0x954
        void* m_windowProc; // 0xF54
        int32_t m_context; // 0xF58
        int32_t m_intF5C; // 0xF5C
        int32_t m_windowVisible; // 0xF60
        int32_t m_windowFocus; // 0xF64
        int32_t m_frameCount; // 0xF68
        int32_t m_viewportDirty; // 0xF6C
        CBoundingBox m_viewport; // 0xF70
        C44Matrix m_projection; // 0xF88
        C44Matrix m_projNative; // 0xFC8
        CGxMatrixStack m_xforms[11]; // 0x1008
        CGxMatrixStack m_texGen[8]; // 0x1C10
        uint32_t m_clipPlaneMask; // 0x24D0
        C4Plane m_clipPlane[6]; // 0x24D4
        int32_t m_scissorRectDirty; // 0x2534
        CRect m_scissorRect; // 0x2538
        CGxApiLight m_lights[4]; // 0x2548
        TSHashTable_CGxShader_HASHKEY_STRI m_shaderList[6]; // 0x2668
        uint32_t m_appMasterEnables; // 0x2758
        uint32_t m_hwMasterEnables; // 0x275C
        uint8_t m_poolList[0xC];
        uint8_t m_bufList[0xC];
        CGxBuf * m_bufLocked[2]; // 0x2778
        CGxPool * m_vertexPool; // 0x2780
        CGxPool * m_indexPool; // 0x2784
        CGxBuf * m_streamBufs[2]; // 0x2788
        CGxVertexAttrib m_primVertexFormatAttrib[14]; // 0x2790
        CGxBuf * m_primVertexFormatBuf[14]; // 0x2870
        uint32_t m_primVertexMask; // 0x28A8
        uint32_t m_primVertexDirty; // 0x28AC
        EGxVertexBufferFormat m_primVertexFormat; // 0x28B0
        CGxBuf * m_primVertexBuf; // 0x28B4
        uint32_t m_primVertexSize; // 0x28B8
        CGxBuf * m_primIndexBuf; // 0x28BC
        int32_t m_primIndexDirty; // 0x28C0
        EmergencyMem m_emergencyMem[2]; // 0x28C4
        TSFixedArray_CGxAppRenderState m_appRenderStates; // 0x28EC
        TSFixedArray_CGxStateBom m_hwRenderStates; // 0x28F8
        TSExplicitList_CGxTex_64 m_textures; // 0x2904
        CGxDevice_TextureTarget m_textureTarget[2]; // 0x2910
        TSExplicitList_CGxQuery_8 m_queryList; // 0x2928
        int32_t m_scrShotClick; // 0x2934
        uint32_t m_scrShotWidth; // 0x2938
        uint32_t m_scrShotHeight; // 0x293C
        TSGrowableArray_CImVector m_scrShotPixels; // 0x2940
        int32_t m_cursorVisible; // 0x2950
        int32_t m_hwCursor; // 0x2954
        uint32_t m_cursorHotspotX; // 0x2958
        uint32_t m_cursorHotspotY; // 0x295C
        uint32_t m_cursor[1024]; // 0x2960
        CGxTex * m_cursorTexture; // 0x3960
        float m_cursorDepth; // 0x3964
    };

    struct TSLink_CGxPool
    {
        TSLink_CGxPool * m_prevLink; // 0x000
        CGxPool * m_next; // 0x004
    };

    struct TSLinkedNode_CGxPool
    {
        TSLink_CGxPool m_link; // 0x000
    };

    struct CGxPool : TSLinkedNode_CGxPool
    {
        EGxPoolTarget m_target; // 0x008
        EGxPoolUsage m_usage; // 0x00C
        int32_t m_size; // 0x010
        void * m_apiSpecific; // 0x014
        void * m_mem; // 0x018
        int32_t m_offset; // 0x01C
        uint8_t m_bufList[0xC];
        EGxPoolHintBits m_hint; // 0x02C
        const char * m_name; // 0x030
    };

    struct CGxTexFlags
    {
        uint32_t m_filter : 3; // 0x000
        uint32_t m_wrapU : 1;
        uint32_t m_wrapV : 1;
        uint32_t m_forceMipTracking : 1;
        uint32_t m_generateMipMaps : 1;
        uint32_t m_renderTarget : 1;
        uint32_t m_bit8 : 1; // 0x001
        uint32_t m_maxAnisotropy : 5;
        uint32_t m_bit14 : 1;
        uint32_t m_bit15 : 1;
        uint32_t m_unk16 : 15; // 0x002
        uint32_t m_bit31 : 1; // 0x003
    };

    struct CiRect
    {
        int32_t minY; // 0x000
        int32_t minX; // 0x004
        int32_t maxY; // 0x008
        int32_t maxX; // 0x00C
    };

    struct CGxTex
    {
        CiRect m_updateRect; // 0x000
        int16_t m_updatePlaneMin; // 0x010
        int16_t m_updatePlaneMax; // 0x012
        uint32_t m_width; // 0x014
        uint32_t m_height; // 0x018
        uint32_t m_depth; // 0x01C
        EGxTexTarget m_target; // 0x020
        EGxTexFormat m_format; // 0x024
        EGxTexFormat m_dataFormat; // 0x028
        CGxTexFlags m_flags; // 0x02C
        void * m_userArg; // 0x030
        void* m_userFunc; // 0x034
        void * m_apiSpecificData; // 0x038
        void * m_apiSpecificData2; // 0x03C
        TSLink_CGxTex m_link; // 0x040
        TSLink_CGxTex m_link2; // 0x048
        uint32_t m_lastUsedFrame; // 0x050
        uint32_t unused_0054; // 0x054
        int8_t m_char58; // 0x058
        int8_t m_char59; // 0x059
        int8_t m_needsUpdate; // 0x05A
        int8_t m_needsCreation; // 0x05B
        int8_t m_needsFlagUpdate; // 0x05C
        int8_t m_char5D; // 0x05D
        uint16_t m_pad; // 0x05E
    };

    struct CHandleObject
    {
        void* const* vftable; // 0x000
        int32_t m_refcount; // 0x004
    };

    struct HPROPCONTEXT__
    {
        int32_t m_unused; // 0x000
    };

    struct SSyncObject
    {
        uint8_t m_opaqueData[0x4];
    };

    struct SEvent : SSyncObject
    {
    };

    struct SThread : SSyncObject
    {
    };

    struct TSLink_CM2Shared
    {
        TSLink_CM2Shared * m_prevLink; // 0x000
        CM2Shared * m_next; // 0x004
    };

    struct TSList_CM2Shared_TSGetExplicitLink_CM2Shared
    {
        ptrdiff_t m_linkoffset; // 0x000
        TSLink_CM2Shared m_terminator; // 0x004
    };

    struct TSExplicitList_CM2Shared_416 : TSList_CM2Shared_TSGetExplicitLink_CM2Shared
    {
    };

    struct CM2Cache
    {
        int32_t m_initialized; // 0x000
        uint32_t m_flags; // 0x004
        CM2Shared * m_freeList; // 0x008
        CM2Shared ** m_freeListTail; // 0x00C
        CM2Shared * m_shared[1021]; // 0x010
        SThread m_thread; // 0x1004
        SEvent m_threadStart; // 0x1008
        SEvent m_threadDone; // 0x100C
        uint8_t m_propContext[0x4];
        void* m_threadFunc; // 0x1014
        void * m_threadParam; // 0x1018
        char unused_101C[64]; // 0x101C
        char unused_105C[64]; // 0x105C
        uint32_t m_updateTime; // 0x109C
        TSExplicitList_CM2Shared_416 m_sharedUpdateList; // 0x10A0
    };

    struct CM2Light
    {
        CM2Scene * m_scene; // 0x000
        uint32_t m_stamp; // 0x004
        M2LIGHTTYPE m_type; // 0x008
        C3Vector m_pos; // 0x00C
        C3Vector m_viewPos; // 0x018
        C3Vector m_dir; // 0x024
        C3Vector m_ambColor; // 0x030
        C3Vector m_dirColor; // 0x03C
        C3Vector m_specColor; // 0x048
        float m_constantAttenuation; // 0x054
        float m_linearAttenuation; // 0x058
        float m_quadraticAttenuation; // 0x05C
        uint32_t m_visible; // 0x060
        CM2Light ** m_lightPrev; // 0x064
        CM2Light * m_lightNext; // 0x068
    };

    struct CM2Lighting
    {
        CM2Scene * m_scene; // 0x000
        CAaSphere m_sphere4; // 0x004
        uint32_t m_flags; // 0x014
        C3Vector m_vector18; // 0x018
        C3Vector m_vector24; // 0x024
        C3Vector m_vector30; // 0x030
        C3Vector m_vector3C; // 0x03C
        C3Vector m_vector48; // 0x048
        C3Vector m_sunAmbient; // 0x054
        C3Vector m_sunDiffuse; // 0x060
        C3Vector m_sunSpecular; // 0x06C
        C3Vector m_sunDir; // 0x078
        CM2Light * m_lights[4]; // 0x084
        float m_lightDist[4]; // 0x094
        uint32_t m_lightCount; // 0x0A4
        float m_fogStart; // 0x0A8
        float m_fogEnd; // 0x0AC
        float m_fogScale; // 0x0B0
        float m_fogDensity; // 0x0B4
        C3Vector m_fogColor; // 0x0B8
        C4Plane m_liquidPlane; // 0x0C4
    };

    struct CM2Model
    {
        uint32_t m_refCount; // 0x000
        uint32_t m_flags; // 0x004
        CM2Model ** m_scenePrev; // 0x008
        CM2Model * m_sceneNext; // 0x00C
        uint32_t m_fFlags; // 0x010
        uint16_t m_animListHead; // 0x014
        uint16_t unused_0016; // 0x016
        CM2Model ** m_callbackPrev; // 0x018
        CM2Model * m_callbackNext; // 0x01C
        void* m_loadedCallback; // 0x020
        void * m_loadedArg; // 0x024
        CM2Scene * m_scene; // 0x028
        CM2Shared * m_shared; // 0x02C
        CM2Model * m_model30; // 0x030
        CM2ModelCall * m_modelCallList; // 0x034
        CM2ModelCall ** m_modelCallTail; // 0x038
        uint32_t m_frameStamp; // 0x03C
        CM2Model ** m_animatePrev; // 0x040
        CM2Model * m_animateNext; // 0x044
        CM2Model * m_attachParent; // 0x048
        M2ModelTrack_unsignedchar * m_attachments; // 0x04C
        uint32_t m_attachmentId; // 0x050
        uint32_t m_attachmentIndex; // 0x054
        CM2Model * m_attachList; // 0x058
        CM2Model ** m_attachPrev; // 0x05C
        CM2Model * m_attachNext; // 0x060
        uint32_t m_lastAnimTime; // 0x064
        CM2Model ** m_drawPrev; // 0x068
        CM2Model * m_drawNext; // 0x06C
        int32_t * m_loops; // 0x070
        uint32_t m_loopOrigin; // 0x074
        void * m_sequenceCallback; // 0x078
        uint32_t unused_007C; // 0x07C
        uint64_t m_sequenceCallbackParam; // 0x080
        float m_scaleSq; // 0x088
        uint32_t m_lastEmitterTime; // 0x08C
        uint32_t m_uint90; // 0x090
        M2ModelBone * m_bones; // 0x094
        C44Matrix * m_boneMatrices; // 0x098
        uint32_t * m_skinSections; // 0x09C
        M2ModelColor * m_colors; // 0x0A0
        CTexture ** m_textures; // 0x0A4
        M2ModelTrack_float * m_textureWeights; // 0x0A8
        M2ModelTextureTransform * m_textureTransforms; // 0x0AC
        C44Matrix * m_textureMatrices; // 0x0B0
        C44Matrix m_worldTransform; // 0x0B4
        C44Matrix m_matrixF4; // 0x0F4
        C44Matrix m_frameOfReferenceMatrix; // 0x134
        void * m_frameOfReference; // 0x174
        float m_fadeAlpha; // 0x178
        float m_baseAlpha; // 0x17C
        float m_diffuseTintR; // 0x180
        float m_diffuseTintG; // 0x184
        float m_diffuseTintB; // 0x188
        float m_emissiveTintR; // 0x18C
        float m_emissiveTintG; // 0x190
        float m_emissiveTintB; // 0x194
        float m_effectiveAlpha; // 0x198
        float m_alpha; // 0x19C
        C3Vector m_diffuseColor; // 0x1A0
        C3Vector m_emissiveColor; // 0x1AC
        float unk_01B8; // 0x1B8
        void* m_drawCallback; // 0x1BC
        void * m_drawArg; // 0x1C0
        void * m_eventCallback; // 0x1C4
        uint64_t m_eventCallbackParam; // 0x1C8
        M2ModelLight * m_lights; // 0x1D0
        CM2Lighting m_lighting; // 0x1D4
        CM2Lighting * m_currentLighting; // 0x2A8
        void* m_lightingCallback; // 0x2AC
        void * m_lightingArg; // 0x2B0
        M2ModelCamera * m_cameras; // 0x2B4
        M2ModelRibbon * m_ribbons; // 0x2B8
        CRibbonEmitter ** m_ribbonEmitters; // 0x2BC
        M2ModelParticle * m_particles; // 0x2C0
        CParticleEmitter2 ** m_particleEmitters; // 0x2C4
        CM2Model ** m_particlePrev; // 0x2C8
        CM2Model * m_particleNext; // 0x2CC
        M2ModelOptGeo * m_optGeo; // 0x2D0
        uint32_t m_hitTestMode; // 0x2D4
        CM2Model ** m_hitTestPrev; // 0x2D8
        CM2Model * m_hitTestNext; // 0x2DC
        void * m_hitTestOwner; // 0x2E0
        uint32_t m_hitTestGroup; // 0x2E4
        uint32_t m_handle; // 0x2E8
        uint32_t unused_02EC; // 0x2EC
    };

    struct CM2ModelCall
    {
        uint32_t m_type; // 0x000
        CM2ModelCall * m_next; // 0x004
        uint32_t m_time; // 0x008
        uintptr_t m_args[17]; // 0x00C
    };

    struct CM2ModelHeap
    {
        uint32_t m_heapId; // 0x000
    };

    struct M2HitRec
    {
        CM2Model * m_model; // 0x000
        float m_tNear; // 0x004
        float m_tFar; // 0x008
        uint32_t m_priority; // 0x00C
    };

    struct TSBaseArray_M2Element
    {
        uint32_t m_alloc; // 0x000
        uint32_t m_count; // 0x004
        M2Element * m_data; // 0x008
    };

    struct TSFixedArray_M2Element : TSBaseArray_M2Element
    {
    };

    struct TSGrowableArray_M2Element : TSFixedArray_M2Element
    {
        uint32_t m_chunk; // 0x00C
    };

    struct CM2Scene
    {
        int32_t m_refCount; // 0x000
        CM2Cache * m_cache; // 0x004
        CM2Model * m_modelList; // 0x008
        uint32_t m_time; // 0x00C
        uint32_t m_timeDelta; // 0x010
        uint32_t m_frameStamp; // 0x014
        float m_float18; // 0x018
        uint32_t m_flags; // 0x01C
        CM2Light * m_lightList; // 0x020
        CM2Light ** m_lightGrid; // 0x024
        CM2Model * m_animateList; // 0x028
        CM2Model * m_drawList; // 0x02C
        CM2Model * m_particleList; // 0x030
        TSGrowableArray_M2Element m_elements; // 0x034
        TSGrowableArray_unsignedint m_doodadElements; // 0x044
        TSGrowableArray_unsignedint m_passElements[3]; // 0x054
        C44Matrix m_view; // 0x084
        C44Matrix m_viewInv; // 0x0C4
        void* m_projectTextureCallback; // 0x104
        void * m_projectTextureParam; // 0x108
        void* m_projectPositionCallback; // 0x10C
        void * m_projectPositionParam; // 0x110
        CM2Model * m_hitTestList; // 0x114
        M2HitRec * m_hitRecs; // 0x118
        uint32_t * m_hitOrder; // 0x11C
        uint32_t m_hitCapacity; // 0x120
        C3Vector * m_hitVerts; // 0x124
        uint32_t m_hitVertCapacity; // 0x128
        M2HitRec m_lastHit; // 0x12C
        void * m_lastHitOwner; // 0x13C
        uint32_t m_liquidTypeId; // 0x140
        uint32_t m_passMask; // 0x144
    };

    struct M2Material
    {
        uint16_t m_flags; // 0x000
        uint16_t m_blendMode; // 0x002
    };

    struct CM2SceneRender
    {
        C44Matrix m_matrix; // 0x000
        CM2Scene * m_scene; // 0x040
        CM2Cache * m_cache; // 0x044
        M2Data * m_data; // 0x048
        M2PASS m_pass; // 0x04C
        M2Element * m_curElement; // 0x050
        M2Element * m_prevElement; // 0x054
        int32_t m_curType; // 0x058
        int32_t m_prevType; // 0x05C
        CM2Model * m_curModel; // 0x060
        CM2Model * m_prevModel; // 0x064
        CM2Shared * m_curShared; // 0x068
        CM2Shared * m_prevShared; // 0x06C
        CM2Lighting * m_curLighting; // 0x070
        CM2Lighting * m_prevLighting; // 0x074
        int32_t m_curLocalLighting; // 0x078
        int32_t m_prevLocalLighting; // 0x07C
        uint32_t m_curFogMode; // 0x080
        uint32_t m_prevFogMode; // 0x084
        M2Batch * m_curBatch; // 0x088
        M2Batch * m_prevBatch; // 0x08C
        M2SkinSection * m_curSkinSection; // 0x090
        M2SkinSection * m_prevSkinSection; // 0x094
        M2Material * m_curMaterial; // 0x098
        M2Material * m_prevMaterial; // 0x09C
        CShaderEffect * m_particleEffect; // 0x0A0
        CShaderEffect * m_particleUnlitEffect; // 0x0A4
        CShaderEffect * m_projectedModModEffect; // 0x0A8
        CShaderEffect * m_projectedModModUnlitEffect; // 0x0AC
        CShaderEffect * m_projectedModAddEffect; // 0x0B0
        CShaderEffect * m_projectedModAddUnlitEffect; // 0x0B4
        M2Material m_defaultMaterial; // 0x0B8
    };

    struct TSLink_CM2SequenceLoad
    {
        TSLink_CM2SequenceLoad * m_prevLink; // 0x000
        CM2SequenceLoad * m_next; // 0x004
    };

    struct TSLinkedNode_CM2SequenceLoad
    {
        TSLink_CM2SequenceLoad m_link; // 0x000
    };

    struct TSLink_CM2SequencePlayBack
    {
        TSLink_CM2SequencePlayBack * m_prevLink; // 0x000
        CM2SequencePlayBack * m_next; // 0x004
    };

    struct TSList_CM2SequencePlayBack_TSGetLink_CM2SequencePlayBack
    {
        ptrdiff_t m_linkoffset; // 0x000
        TSLink_CM2SequencePlayBack m_terminator; // 0x004
    };

    struct CM2SequenceLoad : TSLinkedNode_CM2SequenceLoad
    {
        CAsyncObject * m_asyncObject; // 0x008
        CM2Shared * m_shared; // 0x00C
        uint16_t m_sequenceIndex; // 0x010
        uint16_t m_sequenceBufferIndex; // 0x012
        TSList_CM2SequencePlayBack_TSGetLink_CM2SequencePlayBack m_playbacks; // 0x014
    };

    struct M2SequenceFallback
    {
        uint16_t m_id; // 0x000
        uint16_t m_mode; // 0x002
    };

    struct TSLinkedNode_CM2SequencePlayBack
    {
        TSLink_CM2SequencePlayBack m_link; // 0x000
    };

    struct CM2SequencePlayBack : TSLinkedNode_CM2SequencePlayBack
    {
        CM2Model * m_model; // 0x008
        uint16_t m_boneIndex; // 0x00C
        uint16_t m_flags; // 0x00E
        uint32_t m_time; // 0x010
        float m_speed; // 0x014
        M2SequenceFallback m_fallback; // 0x018
    };

    struct TSList_CM2SequenceLoad_TSGetLink_CM2SequenceLoad
    {
        ptrdiff_t m_linkoffset; // 0x000
        TSLink_CM2SequenceLoad m_terminator; // 0x004
    };

    struct CM2Shared
    {
        uint32_t m_refCount; // 0x000
        CM2Cache * m_cache; // 0x004
        uint32_t m_flags; // 0x008
        CAsyncObject * m_asyncObject; // 0x00C
        CM2Model * m_callbackList; // 0x010
        CM2Model ** m_callbackListTail; // 0x014
        TSList_CM2SequenceLoad_TSGetLink_CM2SequenceLoad m_sequenceLoads; // 0x018
        uint32_t m_lowPrioritySequenceCapacity; // 0x024
        uint8_t ** m_lowPrioritySequenceBuffers; // 0x028
        uint32_t m_lowPrioritySequenceCount; // 0x02C
        CM2Shared ** m_freePrev; // 0x030
        CM2Shared * m_freeNext; // 0x034
        uint32_t m_freeTime; // 0x038
        char m_fileName[260]; // 0x03C
        char * m_fileNameWithoutPath; // 0x140
        CM2Shared ** m_previous; // 0x144
        CM2Shared * m_next; // 0x148
        uint32_t m_fileNameHash; // 0x14C
        M2Data * m_data; // 0x150
        CAaBox m_boundingBox; // 0x154
        uint32_t m_fileSize; // 0x16C
        M2SkinProfile * m_skinData; // 0x170
        CTexture ** m_textures; // 0x174
        CGxPool * m_indexPool; // 0x178
        CGxBuf * m_indexBuf; // 0x17C
        CGxPool * m_vertexPool; // 0x180
        CGxBuf * m_vertexBuf; // 0x184
        CShaderEffect ** m_effects; // 0x188
        M2SkinSection * m_skinSections; // 0x18C
        uint32_t m_instances; // 0x190
        uint32_t m_maxInstances; // 0x194
        uint16_t m_billboardBoneCount; // 0x198
        uint8_t _pad_19A[0x2];
        uint32_t m_lastUsedTime; // 0x19C
        TSLink_CM2Shared m_updateLink; // 0x1A0
    };

    struct CModelBatch
    {
        CM2Model * m_model; // 0x000
        uint32_t m_batchIndex; // 0x004
        uint32_t m_count; // 0x008
    };

    struct CModelBatchList
    {
        CModelBatch * m_batches; // 0x000
        uint32_t m_count; // 0x004
        uint32_t m_maxCount; // 0x008
    };

    struct CParticleEmitter2_Params
    {
        uint32_t m_hasModel; // 0x000
        float m_emissionRate; // 0x004
        float m_emissionRateVariation; // 0x008
        float m_life; // 0x00C
        float m_lifeVariation; // 0x010
        float m_tailLength; // 0x014
        float m_speed; // 0x018
        float m_gravity; // 0x01C
        float m_variation; // 0x020
        float m_zsource; // 0x024
        float m_initialSpin; // 0x028
        float m_initialSpinVariation; // 0x02C
        float m_spin; // 0x030
        float m_spinVariation; // 0x034
        uint32_t m_materialBlend; // 0x038
        uint32_t m_materialFlags; // 0x03C
        const M2PartTrack_C3Vector * m_colorTrack; // 0x040
        const M2PartTrack_fixed16 * m_alphaTrack; // 0x044
        const M2PartTrack_C2Vector * m_scaleTrack; // 0x048
        float m_scaleVariationX; // 0x04C
        float m_scaleVariationY; // 0x050
        const M2PartTrack_unsignedshort * m_headCellTrack; // 0x054
        const M2PartTrack_unsignedshort * m_tailCellTrack; // 0x058
        C3Vector m_replacementColors[3]; // 0x05C
        float m_simpleMidTime; // 0x080
        CParticleEmitter2_SimpleKey * m_simpleKeys; // 0x084
    };

    struct CRndSeed
    {
        uint32_t rndacc; // 0x000
        uint32_t rndvls; // 0x004
    };

    struct TSBaseArray_CParticle2
    {
        uint32_t m_alloc; // 0x000
        uint32_t m_count; // 0x004
        CParticle2 * m_data; // 0x008
    };

    struct TSFixedArray_CParticle2 : TSBaseArray_CParticle2
    {
    };

    struct TSGrowableArray_CParticle2 : TSFixedArray_CParticle2
    {
        uint32_t m_chunk; // 0x00C
    };

    struct TSBaseArray_CParticle2_Model
    {
        uint32_t m_alloc; // 0x000
        uint32_t m_count; // 0x004
        CParticle2_Model * m_data; // 0x008
    };

    struct TSFixedArray_CParticle2_Model : TSBaseArray_CParticle2_Model
    {
    };

    struct TSGrowableArray_CParticle2_Model : TSFixedArray_CParticle2_Model
    {
        uint32_t m_chunk; // 0x00C
    };

    struct CParticleEmitter2
    {
        void* const* vftable; // 0x000
        int32_t m_refCount; // 0x004
        float m_emitAccumulator; // 0x008
        uint32_t m_textureCellShift; // 0x00C
        float m_textureCellWidth; // 0x010
        float m_textureCellHeight; // 0x014
        uint32_t m_priorityPlane; // 0x018
        uint32_t m_renderedParticles; // 0x01C
        int32_t m_emitterType; // 0x020
        CRndSeed m_random; // 0x024
        TSGrowableArray_CParticle2 m_particles; // 0x02C
        TSGrowableArray_CParticle2_Model m_particleModels; // 0x03C
        TSGrowableArray_unsignedint m_liveList; // 0x04C
        TSGrowableArray_unsignedint m_freeList; // 0x05C
        uint32_t m_childEmitterCount; // 0x06C
        CParticleEmitter2 * m_childEmitters[4]; // 0x070
        CM2Model * m_model; // 0x080
        CM2Scene * m_scene; // 0x084
        CM2Model * m_childModel; // 0x088
        uint32_t m_vertsPerParticle; // 0x08C
        uint32_t m_indicesPerParticle; // 0x090
        uint32_t unused_0094; // 0x094
        CParticleEmitter2_Params m_params; // 0x098
        uint32_t m_textureRows; // 0x120
        uint32_t m_textureCols; // 0x124
        CTexture * m_texture; // 0x128
        uint32_t unused_012C; // 0x12C
        float m_alphaScale; // 0x130
        uint32_t m_flags; // 0x134
        uint32_t m_batchFlags; // 0x138
        float m_twinkleFPS; // 0x13C
        float m_twinkleOnOff; // 0x140
        float m_twinkleScaleBase; // 0x144
        float m_twinkleScaleSpan; // 0x148
        float m_ivelScale; // 0x14C
        float m_tumbleBaseX; // 0x150
        float m_tumbleSpanX; // 0x154
        float m_tumbleBaseY; // 0x158
        float m_tumbleSpanY; // 0x15C
        float m_tumbleBaseZ; // 0x160
        float m_tumbleSpanZ; // 0x164
        float m_drag; // 0x168
        float m_windVectorX; // 0x16C
        float m_windVectorY; // 0x170
        float m_windVectorZ; // 0x174
        float m_windTime; // 0x178
        float m_followIntercept; // 0x17C
        float m_followSlope; // 0x180
        C44Matrix m_xform; // 0x184
        C3Vector m_viewPos; // 0x1C4
        C3Vector m_parentPosition; // 0x1D0
        float m_ivelTimer; // 0x1DC
        C3Vector m_parentVelocity; // 0x1E0
        float m_xformScale; // 0x1EC
        uint32_t unused_01F0; // 0x1F0
        C3Vector m_followOffset; // 0x1F4
        C3Vector m_burstOffset; // 0x200
        C3Vector m_billboardAxis; // 0x20C
        CAaBox m_worldBounds; // 0x218
        uint32_t unused_0230; // 0x230
    };

    struct CParticleMat
    {
        uint32_t m_blendMode; // 0x000
        uint32_t m_flags; // 0x004
    };

    struct CPlaneParticleEmitter : CParticleEmitter2
    {
        float m_width; // 0x234
        float m_height; // 0x238
        float m_latitude; // 0x23C
        float m_longitude; // 0x240
    };

    struct TSBaseArray_CGxVertexPCT
    {
        uint32_t m_alloc; // 0x000
        uint32_t m_count; // 0x004
        CGxVertexPCT * m_data; // 0x008
    };

    struct TSFixedArray_CGxVertexPCT : TSBaseArray_CGxVertexPCT
    {
    };

    struct TSGrowableArray_CGxVertexPCT : TSFixedArray_CGxVertexPCT
    {
        uint32_t m_chunk; // 0x00C
    };

    struct TSBaseArray_CRibbonMat
    {
        uint32_t m_alloc; // 0x000
        uint32_t m_count; // 0x004
        CRibbonMat * m_data; // 0x008
    };

    struct TSFixedArray_CRibbonMat : TSBaseArray_CRibbonMat
    {
    };

    struct TSGrowableArray_CRibbonMat : TSFixedArray_CRibbonMat
    {
        uint32_t m_chunk; // 0x00C
    };

    struct TSBaseArray_CTexture_ptr
    {
        uint32_t m_alloc; // 0x000
        uint32_t m_count; // 0x004
        CTexture ** m_data; // 0x008
    };

    struct TSFixedArray_CTexture_ptr : TSBaseArray_CTexture_ptr
    {
    };

    struct TSGrowableArray_CTexture_ptr : TSFixedArray_CTexture_ptr
    {
        uint32_t m_chunk; // 0x00C
    };

    struct CRibbonEmitter
    {
        int32_t m_refCount; // 0x000
        TSGrowableArray_float m_edgeAges; // 0x004
        uint32_t m_writePos; // 0x014
        uint32_t m_readPos; // 0x018
        float m_edgeFraction; // 0x01C
        C3Vector m_prevPos; // 0x020
        C3Vector m_localPos; // 0x02C
        TSGrowableArray_CGxVertexPCT m_vertices; // 0x038
        TSGrowableArray_unsignedshort m_indices; // 0x048
        float m_invEdgeLifetime; // 0x058
        float m_texCellU; // 0x05C
        float m_texCellV; // 0x060
        float m_invTexCellU; // 0x064
        float m_invTexCellV; // 0x068
        CAaRect m_texSlotCoords; // 0x06C
        C3Vector m_prevUp; // 0x07C
        C3Vector m_currUp; // 0x088
        C3Vector m_prevDir; // 0x094
        C3Vector m_currDir; // 0x0A0
        C3Vector m_startTangent; // 0x0AC
        C3Vector m_endTangent; // 0x0B8
        C3Vector m_startBelow; // 0x0C4
        C3Vector m_endBelow; // 0x0D0
        C3Vector m_startAbove; // 0x0DC
        C3Vector m_endAbove; // 0x0E8
        CAaBox m_worldBounds; // 0x0F4
        float m_edgesPerSec; // 0x10C
        float m_edgeLifetime; // 0x110
        TSGrowableArray_CRibbonMat m_materials; // 0x114
        TSGrowableArray_CTexture_ptr m_textures; // 0x124
        TSGrowableArray_unsignedint m_textureTypes; // 0x134
        CImVector m_color; // 0x144
        CAaRect m_texCoords; // 0x148
        uint32_t m_rows; // 0x158
        uint32_t m_cols; // 0x15C
        uint32_t m_flags; // 0x160
        C3Vector m_currPos; // 0x164
        uint32_t m_texSlot; // 0x170
        float m_above; // 0x174
        float m_below; // 0x178
        float m_gravity; // 0x17C
    };

    struct CRibbonMat
    {
        uint32_t m_lit : 1; // 0x000
        uint32_t m_fogged : 1;
        uint32_t m_depthTest : 1;
        uint32_t m_depthWrite : 1;
        uint32_t m_cull : 1;
        uint32_t m_blendMode; // 0x004
    };

    struct HASHKEY_STR
    {
        char * m_str; // 0x000
    };

    struct HASHKEY_STRI : HASHKEY_STR
    {
    };

    struct TSLink_CShaderEffect
    {
        TSLink_CShaderEffect * m_prevLink; // 0x000
        CShaderEffect * m_next; // 0x004
    };

    struct TSHashObject_CShaderEffect_HASHKEY_STRI
    {
        uint32_t m_hashval; // 0x000
        TSLink_CShaderEffect m_linktoslot; // 0x004
        TSLink_CShaderEffect m_linktofull; // 0x00C
        HASHKEY_STRI m_key; // 0x014
    };

    struct CShaderEffect : TSHashObject_CShaderEffect_HASHKEY_STRI
    {
        uint32_t m_fixedFuncPassCount; // 0x018
        EGxTexOp m_colorOps[2]; // 0x01C
        EGxTexOp m_alphaOps[2]; // 0x024
        CGxShader * m_vertexShaders[90]; // 0x02C
        CGxShader * m_pixelShaders[16]; // 0x194
    };

    struct CSphereParticleEmitter : CParticleEmitter2
    {
        float m_minRadius; // 0x234
        float m_maxRadius; // 0x238
        float m_radiusSpan; // 0x23C
        float m_latitude; // 0x240
        float m_longitude; // 0x244
    };

    struct CSplineParticleEmitter : CParticleEmitter2
    {
        float m_ratePerUnit; // 0x234
        float m_start; // 0x238
        float m_end; // 0x23C
        float m_latitude; // 0x240
        float m_longitude; // 0x244
        int32_t m_emitAtEnd; // 0x248
        C3Spline_Bezier3 m_spline; // 0x24C
    };

    struct TSLink_CStatus_STATUSENTRY
    {
        TSLink_CStatus_STATUSENTRY * m_prevLink; // 0x000
        CStatus_STATUSENTRY * m_next; // 0x004
    };

    struct TSList_CStatus_STATUSENTRY_TSGetExplicitLink_CStatus_STATUSENTRY
    {
        ptrdiff_t m_linkoffset; // 0x000
        TSLink_CStatus_STATUSENTRY m_terminator; // 0x004
    };

    struct TSExplicitList_CStatus_STATUSENTRY_8 : TSList_CStatus_STATUSENTRY_TSGetExplicitLink_CStatus_STATUSENTRY
    {
    };

    struct CStatus
    {
        void* const* vftable; // 0x000
        TSExplicitList_CStatus_STATUSENTRY_8 m_statusList; // 0x004
        STATUS_TYPE m_highestSeverity; // 0x010
    };

    struct HASHKEY_TEXTUREFILE
    {
        char * m_filename; // 0x000
        CGxTexFlags m_texFlags; // 0x004
        uint32_t m_anyTexFlags : 1; // 0x008
    };

    struct TSLink_CTexture
    {
        TSLink_CTexture * m_prevLink; // 0x000
        CTexture * m_next; // 0x004
    };

    struct TSHashObject_CTexture_HASHKEY_TEXTUREFILE
    {
        uint32_t m_hashval; // 0x000
        TSLink_CTexture m_linktoslot; // 0x004
        TSLink_CTexture m_linktofull; // 0x00C
        HASHKEY_TEXTUREFILE m_key; // 0x014
    };

    struct CTexture : CHandleObject, TSHashObject_CTexture_HASHKEY_TEXTUREFILE
    {
        uint16_t m_flags; // 0x028
        uint8_t m_bestMip; // 0x02A
        uint8_t m_alphaBits; // 0x02B
        CStatus m_status; // 0x02C
        CAsyncObject * m_asyncObject; // 0x040
        CGxTex * m_gxTex; // 0x044
        EGxTexTarget m_gxTexTarget; // 0x048
        uint16_t m_gxWidth; // 0x04C
        uint16_t m_gxHeight; // 0x04E
        EGxTexFormat m_gxTexFormat; // 0x050
        EGxTexFormat m_dataFormat; // 0x054
        CGxTexFlags m_gxTexFlags; // 0x058
        CTextureAtlas * m_atlas; // 0x05C
        int32_t m_atlasBlockIndex; // 0x060
        TSLink_CTexture m_link; // 0x064
        char m_filename[260]; // 0x06C
    };

    struct CiRange
    {
        int32_t m_l; // 0x000
        int32_t m_h; // 0x004
    };

    struct HOBJECT__
    {
        int32_t m_unused; // 0x000
    };

    struct M2Array_C2Vector
    {
        uint32_t m_count; // 0x000
        uint32_t m_offset; // 0x004
    };

    struct M2Array_C3Vector
    {
        uint32_t m_count; // 0x000
        uint32_t m_offset; // 0x004
    };

    struct M2Array_M2Array_C3Vector
    {
        uint32_t m_count; // 0x000
        uint32_t m_offset; // 0x004
    };

    struct M2Array_M2Array_M2CompQuat
    {
        uint32_t m_count; // 0x000
        uint32_t m_offset; // 0x004
    };

    struct M2Array_M2Array_M2SplineKey_C3Vector
    {
        uint32_t m_count; // 0x000
        uint32_t m_offset; // 0x004
    };

    struct M2Array_M2Array_M2SplineKey_float
    {
        uint32_t m_count; // 0x000
        uint32_t m_offset; // 0x004
    };

    struct M2Array_M2Array_fixed16
    {
        uint32_t m_count; // 0x000
        uint32_t m_offset; // 0x004
    };

    struct M2Array_M2Array_float
    {
        uint32_t m_count; // 0x000
        uint32_t m_offset; // 0x004
    };

    struct M2Array_M2Array_unsignedchar
    {
        uint32_t m_count; // 0x000
        uint32_t m_offset; // 0x004
    };

    struct M2Array_M2Array_unsignedint
    {
        uint32_t m_count; // 0x000
        uint32_t m_offset; // 0x004
    };

    struct M2Array_M2Array_unsignedshort
    {
        uint32_t m_count; // 0x000
        uint32_t m_offset; // 0x004
    };

    struct M2Array_M2Attachment
    {
        uint32_t m_count; // 0x000
        uint32_t m_offset; // 0x004
    };

    struct M2Array_M2Batch
    {
        uint32_t m_count; // 0x000
        uint32_t m_offset; // 0x004
    };

    struct M2Array_M2Camera
    {
        uint32_t m_count; // 0x000
        uint32_t m_offset; // 0x004
    };

    struct M2Array_M2Color
    {
        uint32_t m_count; // 0x000
        uint32_t m_offset; // 0x004
    };

    struct M2Array_M2CompBone
    {
        uint32_t m_count; // 0x000
        uint32_t m_offset; // 0x004
    };

    struct M2Array_M2Event
    {
        uint32_t m_count; // 0x000
        uint32_t m_offset; // 0x004
    };

    struct M2Array_M2Light
    {
        uint32_t m_count; // 0x000
        uint32_t m_offset; // 0x004
    };

    struct M2Array_M2Loop
    {
        uint32_t m_count; // 0x000
        uint32_t m_offset; // 0x004
    };

    struct M2Array_M2Material
    {
        uint32_t m_count; // 0x000
        uint32_t m_offset; // 0x004
    };

    struct M2Array_M2Particle
    {
        uint32_t m_count; // 0x000
        uint32_t m_offset; // 0x004
    };

    struct M2Array_M2Ribbon
    {
        uint32_t m_count; // 0x000
        uint32_t m_offset; // 0x004
    };

    struct M2Array_M2Sequence
    {
        uint32_t m_count; // 0x000
        uint32_t m_offset; // 0x004
    };

    struct M2Array_M2SkinSection
    {
        uint32_t m_count; // 0x000
        uint32_t m_offset; // 0x004
    };

    struct M2Array_M2SplineKey_C3Vector
    {
        uint32_t m_count; // 0x000
        uint32_t m_offset; // 0x004
    };

    struct M2Array_M2SplineKey_float
    {
        uint32_t m_count; // 0x000
        uint32_t m_offset; // 0x004
    };

    struct M2Array_M2Texture
    {
        uint32_t m_count; // 0x000
        uint32_t m_offset; // 0x004
    };

    struct M2Array_M2TextureTransform
    {
        uint32_t m_count; // 0x000
        uint32_t m_offset; // 0x004
    };

    struct M2Array_M2TextureWeight
    {
        uint32_t m_count; // 0x000
        uint32_t m_offset; // 0x004
    };

    struct M2Array_M2Vertex
    {
        uint32_t m_count; // 0x000
        uint32_t m_offset; // 0x004
    };

    struct M2Array_char
    {
        uint32_t m_count; // 0x000
        uint32_t m_offset; // 0x004
    };

    struct M2Array_fixed16
    {
        uint32_t m_count; // 0x000
        uint32_t m_offset; // 0x004
    };

    struct M2Array_float
    {
        uint32_t m_count; // 0x000
        uint32_t m_offset; // 0x004
    };

    struct M2Array_ubyte4
    {
        uint32_t m_count; // 0x000
        uint32_t m_offset; // 0x004
    };

    struct M2Array_unsignedchar
    {
        uint32_t m_count; // 0x000
        uint32_t m_offset; // 0x004
    };

    struct M2Array_unsignedint
    {
        uint32_t m_count; // 0x000
        uint32_t m_offset; // 0x004
    };

    struct M2Array_unsignedshort
    {
        uint32_t m_count; // 0x000
        uint32_t m_offset; // 0x004
    };

    struct M2Batch
    {
        uint8_t m_flags; // 0x000
        int8_t m_priorityPlane; // 0x001
        uint16_t m_shader; // 0x002
        uint16_t m_skinSectionIndex; // 0x004
        uint16_t m_geosetIndex; // 0x006
        uint16_t m_colorIndex; // 0x008
        uint16_t m_materialIndex; // 0x00A
        uint16_t m_materialLayer; // 0x00C
        uint16_t m_textureCount; // 0x00E
        uint16_t m_textureComboIndex; // 0x010
        uint16_t m_textureCoordComboIndex; // 0x012
        uint16_t m_textureWeightComboIndex; // 0x014
        uint16_t m_textureTransformComboIndex; // 0x016
    };

    struct M2BatchRange
    {
        uint32_t m_first; // 0x000
        uint32_t m_last; // 0x004
    };

    struct M2Bounds
    {
        CAaBox m_extent; // 0x000
        float m_radius; // 0x018
    };

    struct M2TrackBase
    {
        uint16_t m_trackType; // 0x000
        uint16_t m_loopIndex; // 0x002
        M2Array_M2Array_unsignedint m_sequenceTimes; // 0x004
    };

    struct M2Track_M2SplineKey_C3Vector : M2TrackBase
    {
        M2Array_M2Array_M2SplineKey_C3Vector m_sequenceKeys; // 0x00C
    };

    struct M2Track_M2SplineKey_float : M2TrackBase
    {
        M2Array_M2Array_M2SplineKey_float m_sequenceKeys; // 0x00C
    };

    struct M2Camera
    {
        uint32_t m_type; // 0x000
        float m_fieldOfView; // 0x004
        float m_farClip; // 0x008
        float m_nearClip; // 0x00C
        M2Track_M2SplineKey_C3Vector m_positions; // 0x010
        C3Vector m_positionBase; // 0x024
        M2Track_M2SplineKey_C3Vector m_targetPositions; // 0x030
        C3Vector m_targetPositionBase; // 0x044
        M2Track_M2SplineKey_float m_roll; // 0x050
    };

    struct M2Track_C3Vector : M2TrackBase
    {
        M2Array_M2Array_C3Vector m_sequenceKeys; // 0x00C
    };

    struct M2Track_fixed16 : M2TrackBase
    {
        M2Array_M2Array_fixed16 m_sequenceKeys; // 0x00C
    };

    struct M2Color
    {
        M2Track_C3Vector m_color; // 0x000
        M2Track_fixed16 m_alpha; // 0x014
    };

    struct M2Track_M2CompQuat : M2TrackBase
    {
        M2Array_M2Array_M2CompQuat m_sequenceKeys; // 0x00C
    };

    struct M2CompBone
    {
        uint32_t m_boneId; // 0x000
        uint32_t m_flags; // 0x004
        uint16_t m_parentIndex; // 0x008
        uint16_t m_uDistToParent; // 0x00A
        uint32_t m_boneNameCRC; // 0x00C
        M2Track_C3Vector m_translationTrack; // 0x010
        M2Track_M2CompQuat m_rotationTrack; // 0x024
        M2Track_C3Vector m_scaleTrack; // 0x038
        C3Vector m_pivot; // 0x04C
    };

    struct M2Data
    {
        uint32_t m_magic; // 0x000
        uint32_t m_version; // 0x004
        M2Array_char m_name; // 0x008
        uint32_t m_flags; // 0x010
        M2Array_M2Loop m_loops; // 0x014
        M2Array_M2Sequence m_sequences; // 0x01C
        M2Array_unsignedshort m_sequenceIdxHashById; // 0x024
        M2Array_M2CompBone m_bones; // 0x02C
        M2Array_unsignedshort m_boneIndicesById; // 0x034
        M2Array_M2Vertex m_vertices; // 0x03C
        uint32_t m_numSkinProfiles; // 0x044
        M2Array_M2Color m_colors; // 0x048
        M2Array_M2Texture m_textures; // 0x050
        M2Array_M2TextureWeight m_textureWeights; // 0x058
        M2Array_M2TextureTransform m_textureTransforms; // 0x060
        M2Array_unsignedshort m_textureIndicesById; // 0x068
        M2Array_M2Material m_materials; // 0x070
        M2Array_unsignedshort m_boneCombos; // 0x078
        M2Array_unsignedshort m_textureCombos; // 0x080
        M2Array_unsignedshort m_textureCoordCombos; // 0x088
        M2Array_unsignedshort m_textureWeightCombos; // 0x090
        M2Array_unsignedshort m_textureTransformCombos; // 0x098
        M2Bounds m_bounds; // 0x0A0
        M2Bounds m_collisionBounds; // 0x0BC
        M2Array_unsignedshort m_collisionIndices; // 0x0D8
        M2Array_C3Vector m_collisionPositions; // 0x0E0
        M2Array_C3Vector m_collisionFaceNormals; // 0x0E8
        M2Array_M2Attachment m_attachments; // 0x0F0
        M2Array_unsignedshort m_attachmentIndicesById; // 0x0F8
        M2Array_M2Event m_events; // 0x100
        M2Array_M2Light m_lights; // 0x108
        M2Array_M2Camera m_cameras; // 0x110
        M2Array_unsignedshort m_cameraIndicesById; // 0x118
        M2Array_M2Ribbon m_ribbons; // 0x120
        M2Array_M2Particle m_particles; // 0x128
        M2Array_unsignedshort m_textureCombinerCombos; // 0x130
    };

    struct M2Element
    {
        int32_t m_type; // 0x000
        CM2Model * m_model; // 0x004
        uint32_t m_flags; // 0x008
        float m_alpha; // 0x00C
        float m_sortDepth; // 0x010
        float m_depth; // 0x014
        union { int32_t m_index; CParticleEmitter2 * m_emitter; } ; // 0x018
        uint32_t m_count; // 0x01C
        uint32_t m_doodadKey; // 0x020
        int32_t m_priorityPlane; // 0x024
        M2Batch * m_batch; // 0x028
        M2SkinSection * m_skinSection; // 0x02C
        CShaderEffect * m_effect; // 0x030
        uint32_t m_vertexPermute; // 0x034
        uint32_t m_pixelPermute; // 0x038
        uint32_t m_shadowValue; // 0x03C
        uint32_t m_sortKey; // 0x040
    };

    struct M2Track_float : M2TrackBase
    {
        M2Array_M2Array_float m_sequenceKeys; // 0x00C
    };

    struct M2Track_unsignedchar : M2TrackBase
    {
        M2Array_M2Array_unsignedchar m_sequenceKeys; // 0x00C
    };

    struct M2Light
    {
        uint16_t m_type; // 0x000
        uint16_t m_bone; // 0x002
        C3Vector m_position; // 0x004
        M2Track_C3Vector m_ambientColor; // 0x010
        M2Track_float m_ambientIntensity; // 0x024
        M2Track_C3Vector m_diffuseColor; // 0x038
        M2Track_float m_diffuseIntensity; // 0x04C
        M2Track_float m_attenuationStart; // 0x060
        M2Track_float m_attenuationEnd; // 0x074
        M2Track_unsignedchar m_visibility; // 0x088
    };

    struct M2Loop
    {
        uint32_t m_length; // 0x000
    };

    struct M2ModelBoneSeq
    {
        uint32_t m_currentTime; // 0x000
        uint16_t m_animIndex; // 0x004
        uint16_t m_sourceBoneIndex; // 0x006
        uint16_t m_sequenceIndex; // 0x008
        uint8_t m_finished; // 0x00A
        uint8_t m_pickRandomVariation; // 0x00B
        uint32_t m_startTime; // 0x00C
        uint32_t m_endTime; // 0x010
        float m_speed; // 0x014
        float m_invSpeed; // 0x018
        uint32_t m_startOffset; // 0x01C
        uint32_t m_repeatCount; // 0x020
    };

    struct M2ModelTrack_C3Vector
    {
        uint32_t m_currentKey; // 0x000
        uint32_t m_secondaryKey; // 0x004
        C3Vector m_currentValue; // 0x008
    };

    struct M2ModelTrack_C4Quaternion
    {
        uint32_t m_currentKey; // 0x000
        uint32_t m_secondaryKey; // 0x004
        C4Quaternion m_currentValue; // 0x008
    };

    struct M2ModelBone
    {
        M2ModelTrack_C3Vector m_translation; // 0x000
        M2ModelTrack_C4Quaternion m_rotation; // 0x014
        M2ModelTrack_C3Vector m_scale; // 0x02C
        M2ModelBoneSeq m_sequence; // 0x040
        M2ModelBoneSeq m_secondarySequence; // 0x064
        C44Matrix * m_proceduralTransform; // 0x088
        uint32_t m_flags; // 0x08C
        uint32_t m_sequenceId; // 0x090
        uint16_t m_variationIndex; // 0x094
        uint16_t m_animListNext; // 0x096
        uint16_t * m_animListPrev; // 0x098
        uint32_t m_blendEndTime; // 0x09C
        float m_invBlendDuration; // 0x0A0
        float m_blendWeightMax; // 0x0A4
        float m_blendFactor; // 0x0A8
    };

    struct M2ModelTrack_float
    {
        uint32_t m_currentKey; // 0x000
        uint32_t m_secondaryKey; // 0x004
        float m_currentValue; // 0x008
    };

    struct M2ModelCamera
    {
        M2ModelTrack_C3Vector m_positionTrack; // 0x000
        M2ModelTrack_C3Vector m_targetTrack; // 0x014
        M2ModelTrack_float m_rollTrack; // 0x028
        CCamera * m_camera; // 0x034
    };

    struct M2ModelColor
    {
        M2ModelTrack_C3Vector m_colorTrack; // 0x000
        M2ModelTrack_float m_alphaTrack; // 0x014
    };

    struct M2ModelTrack_unsignedchar
    {
        uint32_t m_currentKey; // 0x000
        uint32_t m_secondaryKey; // 0x004
        unsigned char m_currentValue; // 0x008
        uint8_t _pad_9[0x3];
    };

    struct M2ModelLight
    {
        M2ModelTrack_C3Vector m_ambientColorTrack; // 0x000
        M2ModelTrack_float m_ambientIntensityTrack; // 0x014
        M2ModelTrack_C3Vector m_diffuseColorTrack; // 0x020
        M2ModelTrack_float m_diffuseIntensityTrack; // 0x034
        M2ModelTrack_float m_attenuationStartTrack; // 0x040
        M2ModelTrack_float m_attenuationEndTrack; // 0x04C
        M2ModelTrack_unsignedchar m_visibilityTrack; // 0x058
        uint32_t m_enabled; // 0x064
        CM2Light m_light; // 0x068
    };

    struct M2ModelOptGeo
    {
        M2Batch * m_batches; // 0x000
        uint32_t m_batchCount; // 0x004
        M2SkinSection * m_skinSections; // 0x008
        uint32_t m_skinSectionCount; // 0x00C
        M2BatchRange * m_batchRanges; // 0x010
        CGxPool * m_indexPool; // 0x014
        CGxBuf * m_indexBuf; // 0x018
        CShaderEffect ** m_effects; // 0x01C
    };

    struct M2ModelParticle
    {
        M2ModelTrack_float m_speedTrack; // 0x000
        M2ModelTrack_float m_variationTrack; // 0x00C
        M2ModelTrack_float m_latitudeTrack; // 0x018
        M2ModelTrack_float m_longitudeTrack; // 0x024
        M2ModelTrack_float m_gravityTrack; // 0x030
        M2ModelTrack_float m_lifeTrack; // 0x03C
        M2ModelTrack_float m_emissionRateTrack; // 0x048
        M2ModelTrack_float m_widthTrack; // 0x054
        M2ModelTrack_float m_lengthTrack; // 0x060
        M2ModelTrack_float m_zsourceTrack; // 0x06C
        M2ModelTrack_unsignedchar m_visibilityTrack; // 0x078
        uint8_t m_emitting; // 0x084
        uint8_t m_active; // 0x085
        uint8_t m_burstFired; // 0x086
        uint8_t unused_0087; // 0x087
    };

    struct M2ModelTrack_unsignedshort
    {
        uint32_t m_currentKey; // 0x000
        uint32_t m_secondaryKey; // 0x004
        unsigned short m_currentValue; // 0x008
        uint8_t _pad_A[0x2];
    };

    struct M2ModelRibbon
    {
        M2ModelTrack_C3Vector m_colorTrack; // 0x000
        M2ModelTrack_float m_alphaTrack; // 0x014
        M2ModelTrack_float m_heightAboveTrack; // 0x020
        M2ModelTrack_float m_heightBelowTrack; // 0x02C
        M2ModelTrack_unsignedshort m_textureSlotTrack; // 0x038
        M2ModelTrack_unsignedchar m_visibilityTrack; // 0x044
    };

    struct M2ModelTextureTransform
    {
        M2ModelTrack_C3Vector m_translation; // 0x000
        M2ModelTrack_C4Quaternion m_rotation; // 0x014
        M2ModelTrack_C3Vector m_scaling; // 0x02C
    };

    struct M2PartTrack_C2Vector
    {
        M2Array_fixed16 m_times; // 0x000
        M2Array_C2Vector m_values; // 0x008
    };

    struct M2PartTrack_C3Vector
    {
        M2Array_fixed16 m_times; // 0x000
        M2Array_C3Vector m_values; // 0x008
    };

    struct M2PartTrack_fixed16
    {
        M2Array_fixed16 m_times; // 0x000
        M2Array_fixed16 m_values; // 0x008
    };

    struct M2PartTrack_unsignedshort
    {
        M2Array_fixed16 m_times; // 0x000
        M2Array_unsignedshort m_values; // 0x008
    };

    struct M2Particle
    {
        uint32_t m_particleId; // 0x000
        uint32_t m_flags; // 0x004
        C3Vector m_position; // 0x008
        uint16_t m_boneIndex; // 0x014
        uint16_t m_textureIndex; // 0x016
        M2Array_char m_geometryMdl; // 0x018
        M2Array_char m_recursionMdl; // 0x020
        uint8_t m_blendMode; // 0x028
        uint8_t m_emitterType; // 0x029
        uint16_t m_colorIndex; // 0x02A
        uint16_t unused_002C; // 0x02C
        int16_t m_priorityPlane; // 0x02E
        uint16_t m_rows; // 0x030
        uint16_t m_cols; // 0x032
        M2Track_float m_speedTrack; // 0x034
        M2Track_float m_variationTrack; // 0x048
        M2Track_float m_latitudeTrack; // 0x05C
        M2Track_float m_longitudeTrack; // 0x070
        M2Track_float m_gravityTrack; // 0x084
        M2Track_float m_lifeTrack; // 0x098
        float m_lifeVariation; // 0x0AC
        M2Track_float m_emissionRateTrack; // 0x0B0
        float m_emissionRateVariation; // 0x0C4
        M2Track_float m_widthTrack; // 0x0C8
        M2Track_float m_lengthTrack; // 0x0DC
        M2Track_float m_zsourceTrack; // 0x0F0
        M2PartTrack_C3Vector m_colorTrack; // 0x104
        M2PartTrack_fixed16 m_alphaTrack; // 0x114
        M2PartTrack_C2Vector m_scaleTrack; // 0x124
        C2Vector m_scaleVariation; // 0x134
        M2PartTrack_unsignedshort m_headCellTrack; // 0x13C
        M2PartTrack_unsignedshort m_tailCellTrack; // 0x14C
        float m_tailLength; // 0x15C
        float m_twinkleFPS; // 0x160
        float m_twinkleOnOff; // 0x164
        CRange m_twinkleScale; // 0x168
        float m_ivelScale; // 0x170
        float m_drag; // 0x174
        float m_initialSpin; // 0x178
        float m_initialSpinVariation; // 0x17C
        float m_spin; // 0x180
        float m_spinVariation; // 0x184
        CAaBox m_tumble; // 0x188
        C3Vector m_windVector; // 0x1A0
        float m_windTime; // 0x1AC
        float m_followSpeed1; // 0x1B0
        float m_followScale1; // 0x1B4
        float m_followSpeed2; // 0x1B8
        float m_followScale2; // 0x1BC
        M2Array_C3Vector m_spline; // 0x1C0
        M2Track_unsignedchar m_visibilityTrack; // 0x1C8
    };

    struct M2Track_unsignedshort : M2TrackBase
    {
        M2Array_M2Array_unsignedshort m_sequenceKeys; // 0x00C
    };

    struct M2Ribbon
    {
        uint32_t m_ribbonId; // 0x000
        uint16_t m_boneIndex; // 0x004
        uint16_t unused_0006; // 0x006
        C3Vector m_position; // 0x008
        M2Array_unsignedshort m_textureIndices; // 0x014
        M2Array_unsignedshort m_materialIndices; // 0x01C
        M2Track_C3Vector m_colorTrack; // 0x024
        M2Track_fixed16 m_alphaTrack; // 0x038
        M2Track_float m_heightAboveTrack; // 0x04C
        M2Track_float m_heightBelowTrack; // 0x060
        float m_edgesPerSecond; // 0x074
        float m_edgeLifetime; // 0x078
        float m_gravity; // 0x07C
        uint16_t m_textureRows; // 0x080
        uint16_t m_textureCols; // 0x082
        M2Track_unsignedshort m_textureSlotTrack; // 0x084
        M2Track_unsignedchar m_visibilityTrack; // 0x098
        int16_t m_priorityPlane; // 0x0AC
        uint16_t unused_00AE; // 0x0AE
    };

    struct M2Sequence
    {
        uint16_t m_id; // 0x000
        uint16_t m_variationIndex; // 0x002
        uint32_t m_duration; // 0x004
        float m_moveSpeed; // 0x008
        uint32_t m_flags; // 0x00C
        uint32_t m_frequency; // 0x010
        CiRange m_replay; // 0x014
        uint32_t m_blendTime; // 0x01C
        M2Bounds m_bounds; // 0x020
        uint16_t m_variationNext; // 0x03C
        uint16_t m_aliasNext; // 0x03E
    };

    struct M2SkinProfile
    {
        uint32_t m_magic; // 0x000
        M2Array_unsignedshort m_vertices; // 0x004
        M2Array_unsignedshort m_indices; // 0x00C
        M2Array_ubyte4 m_bones; // 0x014
        M2Array_M2SkinSection m_skinSections; // 0x01C
        M2Array_M2Batch m_batches; // 0x024
        uint32_t m_boneCountMax; // 0x02C
    };

    struct M2SkinSection
    {
        uint32_t m_skinSectionId; // 0x000
        uint16_t m_vertexStart; // 0x004
        uint16_t m_vertexCount; // 0x006
        uint16_t m_indexStart; // 0x008
        uint16_t m_indexCount; // 0x00A
        uint16_t m_boneCount; // 0x00C
        uint16_t m_boneComboIndex; // 0x00E
        uint16_t m_boneInfluences; // 0x010
        uint16_t m_centerBoneIndex; // 0x012
        C3Vector m_centerPosition; // 0x014
        C3Vector m_sortCenterPosition; // 0x020
        float m_sortRadius; // 0x02C
    };

    struct M2SplineKey_C3Vector
    {
        C3Vector m_value; // 0x000
        C3Vector m_inTan; // 0x00C
        C3Vector m_outTan; // 0x018
    };

    struct M2SplineKey_float
    {
        float m_value; // 0x000
        float m_inTan; // 0x004
        float m_outTan; // 0x008
    };

    struct M2Texture
    {
        uint32_t m_type; // 0x000
        uint32_t m_flags; // 0x004
        M2Array_char m_filename; // 0x008
    };

    struct M2TextureWeight
    {
        M2Track_fixed16 m_weight; // 0x000
    };

    struct ubyte4
    {
        uint8_t b[4]; // 0x000
    };

    struct M2Vertex
    {
        C3Vector m_position; // 0x000
        ubyte4 m_weights; // 0x00C
        ubyte4 m_indices; // 0x010
        C3Vector m_normal; // 0x014
        C2Vector m_texcoord[2]; // 0x020
    };

    struct M2VertexPNT2
    {
        C3Vector m_position; // 0x000
        C3Vector m_normal; // 0x00C
        C2Vector m_texcoord[2]; // 0x018
    };

    struct SArchive
    {
        uint32_t m_type; // 0x000
        System_SFile::ARCHIVEREC * m_archive; // 0x004
    };

    struct SFileImpl
    {
        uint32_t m_type; // 0x000
        Blizzard::File::StreamRecord * m_stream; // 0x004
        SArchive * m_archive; // 0x008
        char * m_name; // 0x00C
        void * m_actualName; // 0x010
        uint32_t m_size; // 0x014
        uint8_t * m_data; // 0x018
        uint32_t m_position; // 0x01C
        IOMpqUnit * m_file; // 0x020
        uint32_t unused_0024; // 0x024
        uint32_t unused_0028; // 0x028
        SFileLock * m_lock; // 0x02C
    };

    struct TSGetLink_CM2SequenceLoad
    {
        uint8_t _pad_0[0x1];
    };

    struct TSGetLink_CM2SequencePlayBack
    {
        uint8_t _pad_0[0x1];
    };

    struct VertexBufDesc
    {
        CGxVertexAttrib * attribs; // 0x000
        uint32_t attribCount; // 0x004
        uint32_t size; // 0x008
        uint32_t mask; // 0x00C
    };

    struct __std_type_info_data
    {
        const char * _UndecoratedName; // 0x000
        const char _DecoratedName[1]; // 0x004
        uint8_t _pad_5[0x3];
    };

    struct type_info
    {
        void* const* vftable; // 0x000
        __std_type_info_data _Data; // 0x004
    };

    static_assert(offsetof(C2Vector, x) == 0x0);
    static_assert(offsetof(C2Vector, y) == 0x4);
    static_assert(sizeof(C2Vector) == 0x8);
    static_assert(offsetof(C2iVector, x) == 0x0);
    static_assert(offsetof(C2iVector, y) == 0x4);
    static_assert(sizeof(C2iVector) == 0x8);
    static_assert(offsetof(C3Vector, x) == 0x0);
    static_assert(offsetof(C3Vector, y) == 0x4);
    static_assert(offsetof(C3Vector, z) == 0x8);
    static_assert(sizeof(C3Vector) == 0xC);
    static_assert(offsetof(TSBaseArray_C3Vector, m_alloc) == 0x0);
    static_assert(offsetof(TSBaseArray_C3Vector, m_count) == 0x4);
    static_assert(offsetof(TSBaseArray_C3Vector, m_data) == 0x8);
    static_assert(sizeof(TSBaseArray_C3Vector) == 0xC);
    static_assert(sizeof(TSFixedArray_C3Vector) == 0xC);
    static_assert(offsetof(TSGrowableArray_C3Vector, m_chunk) == 0xC);
    static_assert(sizeof(TSGrowableArray_C3Vector) == 0x10);
    static_assert(offsetof(TSBaseArray_float, m_alloc) == 0x0);
    static_assert(offsetof(TSBaseArray_float, m_count) == 0x4);
    static_assert(offsetof(TSBaseArray_float, m_data) == 0x8);
    static_assert(sizeof(TSBaseArray_float) == 0xC);
    static_assert(sizeof(TSFixedArray_float) == 0xC);
    static_assert(offsetof(TSGrowableArray_float, m_chunk) == 0xC);
    static_assert(sizeof(TSGrowableArray_float) == 0x10);
    static_assert(offsetof(C3Spline, vftable) == 0x0);
    static_assert(offsetof(C3Spline, m_length) == 0x4);
    static_assert(offsetof(C3Spline, m_points) == 0x8);
    static_assert(offsetof(C3Spline, m_extraPoints) == 0x134);
    static_assert(offsetof(C3Spline, m_pointCount) == 0x144);
    static_assert(offsetof(C3Spline, m_segLength) == 0x148);
    static_assert(offsetof(C3Spline, m_extraSegLength) == 0x1AC);
    static_assert(offsetof(C3Spline, m_segCount) == 0x1BC);
    static_assert(sizeof(C3Spline) == 0x1C0);
    static_assert(sizeof(C3Spline_Bezier3) == 0x1C0);
    static_assert(offsetof(C44Matrix, a0) == 0x0);
    static_assert(offsetof(C44Matrix, a1) == 0x4);
    static_assert(offsetof(C44Matrix, a2) == 0x8);
    static_assert(offsetof(C44Matrix, a3) == 0xC);
    static_assert(offsetof(C44Matrix, b0) == 0x10);
    static_assert(offsetof(C44Matrix, b1) == 0x14);
    static_assert(offsetof(C44Matrix, b2) == 0x18);
    static_assert(offsetof(C44Matrix, b3) == 0x1C);
    static_assert(offsetof(C44Matrix, c0) == 0x20);
    static_assert(offsetof(C44Matrix, c1) == 0x24);
    static_assert(offsetof(C44Matrix, c2) == 0x28);
    static_assert(offsetof(C44Matrix, c3) == 0x2C);
    static_assert(offsetof(C44Matrix, d0) == 0x30);
    static_assert(offsetof(C44Matrix, d1) == 0x34);
    static_assert(offsetof(C44Matrix, d2) == 0x38);
    static_assert(offsetof(C44Matrix, d3) == 0x3C);
    static_assert(sizeof(C44Matrix) == 0x40);
    static_assert(offsetof(C4Plane, n) == 0x0);
    static_assert(offsetof(C4Plane, d) == 0xC);
    static_assert(sizeof(C4Plane) == 0x10);
    static_assert(offsetof(C4Quaternion, x) == 0x0);
    static_assert(offsetof(C4Quaternion, y) == 0x4);
    static_assert(offsetof(C4Quaternion, z) == 0x8);
    static_assert(offsetof(C4Quaternion, w) == 0xC);
    static_assert(sizeof(C4Quaternion) == 0x10);
    static_assert(offsetof(C4Vector, x) == 0x0);
    static_assert(offsetof(C4Vector, y) == 0x4);
    static_assert(offsetof(C4Vector, z) == 0x8);
    static_assert(offsetof(C4Vector, w) == 0xC);
    static_assert(sizeof(C4Vector) == 0x10);
    static_assert(offsetof(CAaBox, b) == 0x0);
    static_assert(offsetof(CAaBox, t) == 0xC);
    static_assert(sizeof(CAaBox) == 0x18);
    static_assert(offsetof(CAaRect, minX) == 0x0);
    static_assert(offsetof(CAaRect, minY) == 0x4);
    static_assert(offsetof(CAaRect, maxX) == 0x8);
    static_assert(offsetof(CAaRect, maxY) == 0xC);
    static_assert(sizeof(CAaRect) == 0x10);
    static_assert(offsetof(CAaSphere, c) == 0x0);
    static_assert(offsetof(CAaSphere, r) == 0xC);
    static_assert(sizeof(CAaSphere) == 0x10);
    static_assert(offsetof(TSLink_CAsyncObject, m_prevLink) == 0x0);
    static_assert(offsetof(TSLink_CAsyncObject, m_next) == 0x4);
    static_assert(sizeof(TSLink_CAsyncObject) == 0x8);
    static_assert(offsetof(CAsyncObject, m_file) == 0x0);
    static_assert(offsetof(CAsyncObject, m_buffer) == 0x4);
    static_assert(offsetof(CAsyncObject, m_size) == 0x8);
    static_assert(offsetof(CAsyncObject, m_userArg) == 0xC);
    static_assert(offsetof(CAsyncObject, m_userPostloadCallback) == 0x10);
    static_assert(offsetof(CAsyncObject, m_userPostUnloadCallback) == 0x14);
    static_assert(offsetof(CAsyncObject, m_queue) == 0x18);
    static_assert(offsetof(CAsyncObject, m_queuedFrame) == 0x1C);
    static_assert(offsetof(CAsyncObject, m_priority) == 0x20);
    static_assert(offsetof(CAsyncObject, m_isProcessed) == 0x21);
    static_assert(offsetof(CAsyncObject, m_isRead) == 0x22);
    static_assert(offsetof(CAsyncObject, m_isCurrent) == 0x23);
    static_assert(offsetof(CAsyncObject, m_char24) == 0x24);
    static_assert(offsetof(CAsyncObject, m_char25) == 0x25);
    static_assert(offsetof(CAsyncObject, m_padding) == 0x26);
    static_assert(offsetof(CAsyncObject, m_link) == 0x28);
    static_assert(sizeof(CAsyncObject) == 0x30);
    static_assert(offsetof(CRange, m_l) == 0x0);
    static_assert(offsetof(CRange, m_h) == 0x4);
    static_assert(sizeof(CRange) == 0x8);
    static_assert(offsetof(CBoundingBox, m_x) == 0x0);
    static_assert(offsetof(CBoundingBox, m_y) == 0x8);
    static_assert(offsetof(CBoundingBox, m_z) == 0x10);
    static_assert(sizeof(CBoundingBox) == 0x18);
    static_assert(offsetof(CGxApiLight, m_dir) == 0x0);
    static_assert(offsetof(CGxApiLight, m_ambColor) == 0x10);
    static_assert(offsetof(CGxApiLight, m_dirColor) == 0x1C);
    static_assert(offsetof(CGxApiLight, m_specColor) == 0x28);
    static_assert(offsetof(CGxApiLight, m_constantAttenuation) == 0x34);
    static_assert(offsetof(CGxApiLight, m_linearAttenuation) == 0x38);
    static_assert(offsetof(CGxApiLight, m_quadraticAttenuation) == 0x3C);
    static_assert(offsetof(CGxApiLight, m_enable) == 0x40);
    static_assert(offsetof(CGxApiLight, m_flags) == 0x44);
    static_assert(offsetof(CGxApiLight, unk_0046) == 0x46);
    static_assert(sizeof(CGxApiLight) == 0x48);
    static_assert(offsetof(CGxStateBom, m_data) == 0x0);
    static_assert(offsetof(CGxStateBom, m_filler) == 0xC);
    static_assert(sizeof(CGxStateBom) == 0x10);
    static_assert(offsetof(CGxAppRenderState, m_value) == 0x0);
    static_assert(offsetof(CGxAppRenderState, m_stackDepth) == 0x10);
    static_assert(offsetof(CGxAppRenderState, m_dirty) == 0x14);
    static_assert(sizeof(CGxAppRenderState) == 0x18);
    static_assert(offsetof(CGxBatch, m_primType) == 0x0);
    static_assert(offsetof(CGxBatch, m_start) == 0x4);
    static_assert(offsetof(CGxBatch, m_count) == 0x8);
    static_assert(offsetof(CGxBatch, m_minIndex) == 0xC);
    static_assert(offsetof(CGxBatch, m_maxIndex) == 0xE);
    static_assert(sizeof(CGxBatch) == 0x10);
    static_assert(offsetof(TSLink_CGxBuf, m_prevLink) == 0x0);
    static_assert(offsetof(TSLink_CGxBuf, m_next) == 0x4);
    static_assert(sizeof(TSLink_CGxBuf) == 0x8);
    static_assert(offsetof(TSLinkedNode_CGxBuf, m_link) == 0x0);
    static_assert(sizeof(TSLinkedNode_CGxBuf) == 0x8);
    static_assert(offsetof(CGxBuf, m_pool) == 0x8);
    static_assert(offsetof(CGxBuf, m_itemSize) == 0xC);
    static_assert(offsetof(CGxBuf, m_itemCount) == 0x10);
    static_assert(offsetof(CGxBuf, m_size) == 0x14);
    static_assert(offsetof(CGxBuf, m_index) == 0x18);
    static_assert(offsetof(CGxBuf, m_hasData) == 0x1C);
    static_assert(offsetof(CGxBuf, m_valid) == 0x1D);
    static_assert(offsetof(CGxBuf, m_dirty) == 0x1E);
    static_assert(offsetof(CGxBuf, unk_001F) == 0x1F);
    static_assert(sizeof(CGxBuf) == 0x20);
    static_assert(offsetof(CGxCaps, m_numTmus) == 0x0);
    static_assert(offsetof(CGxCaps, m_pixelCenterOnEdge) == 0x4);
    static_assert(offsetof(CGxCaps, m_texelCenterOnEdge) == 0x8);
    static_assert(offsetof(CGxCaps, m_numStreams) == 0xC);
    static_assert(offsetof(CGxCaps, m_streamOffset) == 0x10);
    static_assert(offsetof(CGxCaps, m_colorFormat) == 0x14);
    static_assert(offsetof(CGxCaps, unk_0018) == 0x18);
    static_assert(offsetof(CGxCaps, m_maxIndex) == 0x1C);
    static_assert(offsetof(CGxCaps, m_generateMipMaps) == 0x20);
    static_assert(offsetof(CGxCaps, m_texFmt) == 0x24);
    static_assert(offsetof(CGxCaps, m_texTarget) == 0x58);
    static_assert(offsetof(CGxCaps, m_texNonPow2) == 0x68);
    static_assert(offsetof(CGxCaps, m_texMaxSize) == 0x6C);
    static_assert(offsetof(CGxCaps, m_rttFormat) == 0x7C);
    static_assert(offsetof(CGxCaps, unk_00B0) == 0xB0);
    static_assert(offsetof(CGxCaps, m_shaderTargets) == 0xB4);
    static_assert(offsetof(CGxCaps, m_shaderConstants) == 0xCC);
    static_assert(offsetof(CGxCaps, m_texFilterTrilinear) == 0xE4);
    static_assert(offsetof(CGxCaps, m_texFilterAnisotropic) == 0xE8);
    static_assert(offsetof(CGxCaps, m_maxTexAnisotropy) == 0xEC);
    static_assert(offsetof(CGxCaps, m_depthBias) == 0xF0);
    static_assert(offsetof(CGxCaps, m_colorWrite) == 0xF4);
    static_assert(offsetof(CGxCaps, m_maxClipPlanes) == 0xF8);
    static_assert(offsetof(CGxCaps, m_hwCursor) == 0xFC);
    static_assert(offsetof(CGxCaps, m_occlusionQuery) == 0x100);
    static_assert(offsetof(CGxCaps, m_pointParameters) == 0x104);
    static_assert(offsetof(CGxCaps, m_pointScaleMax) == 0x108);
    static_assert(offsetof(CGxCaps, m_pointSprite) == 0x10C);
    static_assert(offsetof(CGxCaps, m_blendFactor) == 0x110);
    static_assert(offsetof(CGxCaps, unused_0114) == 0x114);
    static_assert(offsetof(CGxCaps, m_oglRtAlpha) == 0x128);
    static_assert(offsetof(CGxCaps, m_stereoAvailable) == 0x12C);
    static_assert(offsetof(CGxCaps, m_shaderAlphaRef) == 0x130);
    static_assert(offsetof(CGxCaps, unk_0134) == 0x134);
    static_assert(offsetof(CGxCaps, unk_0138) == 0x138);
    static_assert(sizeof(CGxCaps) == 0x13C);
    static_assert(offsetof(CGxDevice_TextureTarget, m_texture) == 0x0);
    static_assert(offsetof(CGxDevice_TextureTarget, m_plane) == 0x4);
    static_assert(offsetof(CGxDevice_TextureTarget, m_apiSpecific) == 0x8);
    static_assert(sizeof(CGxDevice_TextureTarget) == 0xC);
    static_assert(offsetof(CGxFormat, m_apiSpecificModeID) == 0x0);
    static_assert(offsetof(CGxFormat, m_hwTnL) == 0x4);
    static_assert(offsetof(CGxFormat, m_hwCursor) == 0x5);
    static_assert(offsetof(CGxFormat, m_fixLag) == 0x6);
    static_assert(offsetof(CGxFormat, m_window) == 0x7);
    static_assert(offsetof(CGxFormat, m_aspect) == 0x8);
    static_assert(offsetof(CGxFormat, unused_0009) == 0x9);
    static_assert(offsetof(CGxFormat, m_maximize) == 0xC);
    static_assert(offsetof(CGxFormat, m_depthFormat) == 0x10);
    static_assert(offsetof(CGxFormat, m_size) == 0x14);
    static_assert(offsetof(CGxFormat, m_backBufferCount) == 0x1C);
    static_assert(offsetof(CGxFormat, m_multisampleCount) == 0x20);
    static_assert(offsetof(CGxFormat, m_multisampleQuality) == 0x24);
    static_assert(offsetof(CGxFormat, m_colorFormat) == 0x28);
    static_assert(offsetof(CGxFormat, m_refreshRate) == 0x2C);
    static_assert(offsetof(CGxFormat, m_vsync) == 0x30);
    static_assert(offsetof(CGxFormat, m_stereoEnabled) == 0x34);
    static_assert(offsetof(CGxFormat, unused_0035) == 0x35);
    static_assert(offsetof(CGxFormat, m_fixedFunction) == 0x38);
    static_assert(offsetof(CGxFormat, m_pos) == 0x50);
    static_assert(sizeof(CGxFormat) == 0x58);
    static_assert(offsetof(CGxGammaRamp, m_red) == 0x0);
    static_assert(offsetof(CGxGammaRamp, m_green) == 0x200);
    static_assert(offsetof(CGxGammaRamp, m_blue) == 0x400);
    static_assert(sizeof(CGxGammaRamp) == 0x600);
    static_assert(offsetof(CGxMatrixStack, m_level) == 0x0);
    static_assert(offsetof(CGxMatrixStack, m_dirty) == 0x4);
    static_assert(offsetof(CGxMatrixStack, unused_0005) == 0x5);
    static_assert(offsetof(CGxMatrixStack, m_mtx) == 0x8);
    static_assert(offsetof(CGxMatrixStack, m_flags) == 0x108);
    static_assert(sizeof(CGxMatrixStack) == 0x118);
    static_assert(offsetof(CGxVertexAttrib, m_attrib) == 0x0);
    static_assert(offsetof(CGxVertexAttrib, m_type) == 0x4);
    static_assert(offsetof(CGxVertexAttrib, m_offset) == 0x8);
    static_assert(offsetof(CGxVertexAttrib, m_bufSize) == 0xC);
    static_assert(sizeof(CGxVertexAttrib) == 0x10);
    static_assert(offsetof(CImVector, b) == 0x0);
    static_assert(offsetof(CImVector, g) == 0x1);
    static_assert(offsetof(CImVector, r) == 0x2);
    static_assert(offsetof(CImVector, a) == 0x3);
    static_assert(sizeof(CImVector) == 0x4);
    static_assert(offsetof(CRect, minY) == 0x0);
    static_assert(offsetof(CRect, minX) == 0x4);
    static_assert(offsetof(CRect, maxY) == 0x8);
    static_assert(offsetof(CRect, maxX) == 0xC);
    static_assert(sizeof(CRect) == 0x10);
    static_assert(offsetof(TSBaseArray_unsignedchar, m_alloc) == 0x0);
    static_assert(offsetof(TSBaseArray_unsignedchar, m_count) == 0x4);
    static_assert(offsetof(TSBaseArray_unsignedchar, m_data) == 0x8);
    static_assert(sizeof(TSBaseArray_unsignedchar) == 0xC);
    static_assert(sizeof(TSFixedArray_unsignedchar) == 0xC);
    static_assert(offsetof(TSGrowableArray_unsignedchar, m_chunk) == 0xC);
    static_assert(sizeof(TSGrowableArray_unsignedchar) == 0x10);
    static_assert(offsetof(EmergencyMem, m_data) == 0x0);
    static_assert(offsetof(EmergencyMem, m_lock) == 0x10);
    static_assert(offsetof(EmergencyMem, unused_0011) == 0x11);
    static_assert(sizeof(EmergencyMem) == 0x14);
    static_assert(offsetof(TSLink_CGxQuery, m_prevLink) == 0x0);
    static_assert(offsetof(TSLink_CGxQuery, m_next) == 0x4);
    static_assert(sizeof(TSLink_CGxQuery) == 0x8);
    static_assert(offsetof(TSList_CGxQuery_TSGetExplicitLink_CGxQuery, m_linkoffset) == 0x0);
    static_assert(offsetof(TSList_CGxQuery_TSGetExplicitLink_CGxQuery, m_terminator) == 0x4);
    static_assert(sizeof(TSList_CGxQuery_TSGetExplicitLink_CGxQuery) == 0xC);
    static_assert(sizeof(TSExplicitList_CGxQuery_8) == 0xC);
    static_assert(offsetof(TSLink_CGxTex, m_prevLink) == 0x0);
    static_assert(offsetof(TSLink_CGxTex, m_next) == 0x4);
    static_assert(sizeof(TSLink_CGxTex) == 0x8);
    static_assert(offsetof(TSList_CGxTex_TSGetExplicitLink_CGxTex, m_linkoffset) == 0x0);
    static_assert(offsetof(TSList_CGxTex_TSGetExplicitLink_CGxTex, m_terminator) == 0x4);
    static_assert(sizeof(TSList_CGxTex_TSGetExplicitLink_CGxTex) == 0xC);
    static_assert(sizeof(TSExplicitList_CGxTex_64) == 0xC);
    static_assert(offsetof(TSBaseArray_CGxAppRenderState, m_alloc) == 0x0);
    static_assert(offsetof(TSBaseArray_CGxAppRenderState, m_count) == 0x4);
    static_assert(offsetof(TSBaseArray_CGxAppRenderState, m_data) == 0x8);
    static_assert(sizeof(TSBaseArray_CGxAppRenderState) == 0xC);
    static_assert(sizeof(TSFixedArray_CGxAppRenderState) == 0xC);
    static_assert(offsetof(TSBaseArray_CGxStateBom, m_alloc) == 0x0);
    static_assert(offsetof(TSBaseArray_CGxStateBom, m_count) == 0x4);
    static_assert(offsetof(TSBaseArray_CGxStateBom, m_data) == 0x8);
    static_assert(sizeof(TSBaseArray_CGxStateBom) == 0xC);
    static_assert(sizeof(TSFixedArray_CGxStateBom) == 0xC);
    static_assert(offsetof(TSBaseArray_C2Vector, m_alloc) == 0x0);
    static_assert(offsetof(TSBaseArray_C2Vector, m_count) == 0x4);
    static_assert(offsetof(TSBaseArray_C2Vector, m_data) == 0x8);
    static_assert(sizeof(TSBaseArray_C2Vector) == 0xC);
    static_assert(sizeof(TSFixedArray_C2Vector) == 0xC);
    static_assert(offsetof(TSGrowableArray_C2Vector, m_chunk) == 0xC);
    static_assert(sizeof(TSGrowableArray_C2Vector) == 0x10);
    static_assert(offsetof(TSBaseArray_CGxPushedRenderState, m_alloc) == 0x0);
    static_assert(offsetof(TSBaseArray_CGxPushedRenderState, m_count) == 0x4);
    static_assert(offsetof(TSBaseArray_CGxPushedRenderState, m_data) == 0x8);
    static_assert(sizeof(TSBaseArray_CGxPushedRenderState) == 0xC);
    static_assert(sizeof(TSFixedArray_CGxPushedRenderState) == 0xC);
    static_assert(offsetof(TSGrowableArray_CGxPushedRenderState, m_chunk) == 0xC);
    static_assert(sizeof(TSGrowableArray_CGxPushedRenderState) == 0x10);
    static_assert(offsetof(TSBaseArray_CImVector, m_alloc) == 0x0);
    static_assert(offsetof(TSBaseArray_CImVector, m_count) == 0x4);
    static_assert(offsetof(TSBaseArray_CImVector, m_data) == 0x8);
    static_assert(sizeof(TSBaseArray_CImVector) == 0xC);
    static_assert(sizeof(TSFixedArray_CImVector) == 0xC);
    static_assert(offsetof(TSGrowableArray_CImVector, m_chunk) == 0xC);
    static_assert(sizeof(TSGrowableArray_CImVector) == 0x10);
    static_assert(offsetof(TSBaseArray_EGxRenderState, m_alloc) == 0x0);
    static_assert(offsetof(TSBaseArray_EGxRenderState, m_count) == 0x4);
    static_assert(offsetof(TSBaseArray_EGxRenderState, m_data) == 0x8);
    static_assert(sizeof(TSBaseArray_EGxRenderState) == 0xC);
    static_assert(sizeof(TSFixedArray_EGxRenderState) == 0xC);
    static_assert(offsetof(TSGrowableArray_EGxRenderState, m_chunk) == 0xC);
    static_assert(sizeof(TSGrowableArray_EGxRenderState) == 0x10);
    static_assert(offsetof(TSBaseArray_unsignedint, m_alloc) == 0x0);
    static_assert(offsetof(TSBaseArray_unsignedint, m_count) == 0x4);
    static_assert(offsetof(TSBaseArray_unsignedint, m_data) == 0x8);
    static_assert(sizeof(TSBaseArray_unsignedint) == 0xC);
    static_assert(sizeof(TSFixedArray_unsignedint) == 0xC);
    static_assert(offsetof(TSGrowableArray_unsignedint, m_chunk) == 0xC);
    static_assert(sizeof(TSGrowableArray_unsignedint) == 0x10);
    static_assert(offsetof(TSBaseArray_unsignedshort, m_alloc) == 0x0);
    static_assert(offsetof(TSBaseArray_unsignedshort, m_count) == 0x4);
    static_assert(offsetof(TSBaseArray_unsignedshort, m_data) == 0x8);
    static_assert(sizeof(TSBaseArray_unsignedshort) == 0xC);
    static_assert(sizeof(TSFixedArray_unsignedshort) == 0xC);
    static_assert(offsetof(TSGrowableArray_unsignedshort, m_chunk) == 0xC);
    static_assert(sizeof(TSGrowableArray_unsignedshort) == 0x10);
    static_assert(offsetof(TSLink_CGxShader, m_prevLink) == 0x0);
    static_assert(offsetof(TSLink_CGxShader, m_next) == 0x4);
    static_assert(sizeof(TSLink_CGxShader) == 0x8);
    static_assert(offsetof(TSList_CGxShader_TSGetExplicitLink_CGxShader, m_linkoffset) == 0x0);
    static_assert(offsetof(TSList_CGxShader_TSGetExplicitLink_CGxShader, m_terminator) == 0x4);
    static_assert(sizeof(TSList_CGxShader_TSGetExplicitLink_CGxShader) == 0xC);
    static_assert(sizeof(TSExplicitList_CGxShader_572662307) == 0xC);
    static_assert(offsetof(TSBaseArray_TSExplicitList_CGxShader, m_alloc) == 0x0);
    static_assert(offsetof(TSBaseArray_TSExplicitList_CGxShader, m_count) == 0x4);
    static_assert(offsetof(TSBaseArray_TSExplicitList_CGxShader, m_data) == 0x8);
    static_assert(sizeof(TSBaseArray_TSExplicitList_CGxShader) == 0xC);
    static_assert(sizeof(TSFixedArray_TSExplicitList_CGxShader) == 0xC);
    static_assert(offsetof(TSGrowableArray_TSExplicitList_CGxShader, m_chunk) == 0xC);
    static_assert(sizeof(TSGrowableArray_TSExplicitList_CGxShader) == 0x10);
    static_assert(offsetof(TSHashTable_CGxShader_HASHKEY_STRI, vftable) == 0x0);
    static_assert(offsetof(TSHashTable_CGxShader_HASHKEY_STRI, m_fulllist) == 0x4);
    static_assert(offsetof(TSHashTable_CGxShader_HASHKEY_STRI, m_fullnessIndicator) == 0x10);
    static_assert(offsetof(TSHashTable_CGxShader_HASHKEY_STRI, m_slotlistarray) == 0x14);
    static_assert(offsetof(TSHashTable_CGxShader_HASHKEY_STRI, m_slotmask) == 0x24);
    static_assert(sizeof(TSHashTable_CGxShader_HASHKEY_STRI) == 0x28);
    static_assert(offsetof(CGxDevice, vftable) == 0x0);
    static_assert(offsetof(CGxDevice, m_pushedStates) == 0x4);
    static_assert(offsetof(CGxDevice, m_stackOffsets) == 0x14);
    static_assert(offsetof(CGxDevice, m_dirtyStates) == 0x24);
    static_assert(offsetof(CGxDevice, m_primType) == 0x34);
    static_assert(offsetof(CGxDevice, m_indexLocked) == 0x38);
    static_assert(offsetof(CGxDevice, m_vertexLocked) == 0x3C);
    static_assert(offsetof(CGxDevice, m_inBeginEnd) == 0x40);
    static_assert(offsetof(CGxDevice, m_primVertex) == 0x44);
    static_assert(offsetof(CGxDevice, m_primTexCoord) == 0x50);
    static_assert(offsetof(CGxDevice, m_primNormal) == 0x90);
    static_assert(offsetof(CGxDevice, m_primColor) == 0x9C);
    static_assert(offsetof(CGxDevice, m_primVertexArray) == 0xA0);
    static_assert(offsetof(CGxDevice, m_primTexCoordArray) == 0xB0);
    static_assert(offsetof(CGxDevice, m_primNormalArray) == 0x130);
    static_assert(offsetof(CGxDevice, m_primColorArray) == 0x140);
    static_assert(offsetof(CGxDevice, m_primIndexArray) == 0x150);
    static_assert(offsetof(CGxDevice, m_primMask) == 0x160);
    static_assert(offsetof(CGxDevice, m_defWindowRect) == 0x164);
    static_assert(offsetof(CGxDevice, m_curWindowRect) == 0x174);
    static_assert(offsetof(CGxDevice, m_api) == 0x1B4);
    static_assert(offsetof(CGxDevice, m_cpuFeatures) == 0x1B8);
    static_assert(offsetof(CGxDevice, m_format) == 0x1BC);
    static_assert(offsetof(CGxDevice, m_caps) == 0x214);
    static_assert(offsetof(CGxDevice, m_baseMipLevel) == 0x350);
    static_assert(offsetof(CGxDevice, m_gammaRamp) == 0x354);
    static_assert(offsetof(CGxDevice, m_systemGammaRamp) == 0x954);
    static_assert(offsetof(CGxDevice, m_windowProc) == 0xF54);
    static_assert(offsetof(CGxDevice, m_context) == 0xF58);
    static_assert(offsetof(CGxDevice, m_intF5C) == 0xF5C);
    static_assert(offsetof(CGxDevice, m_windowVisible) == 0xF60);
    static_assert(offsetof(CGxDevice, m_windowFocus) == 0xF64);
    static_assert(offsetof(CGxDevice, m_frameCount) == 0xF68);
    static_assert(offsetof(CGxDevice, m_viewportDirty) == 0xF6C);
    static_assert(offsetof(CGxDevice, m_viewport) == 0xF70);
    static_assert(offsetof(CGxDevice, m_projection) == 0xF88);
    static_assert(offsetof(CGxDevice, m_projNative) == 0xFC8);
    static_assert(offsetof(CGxDevice, m_xforms) == 0x1008);
    static_assert(offsetof(CGxDevice, m_texGen) == 0x1C10);
    static_assert(offsetof(CGxDevice, m_clipPlaneMask) == 0x24D0);
    static_assert(offsetof(CGxDevice, m_clipPlane) == 0x24D4);
    static_assert(offsetof(CGxDevice, m_scissorRectDirty) == 0x2534);
    static_assert(offsetof(CGxDevice, m_scissorRect) == 0x2538);
    static_assert(offsetof(CGxDevice, m_lights) == 0x2548);
    static_assert(offsetof(CGxDevice, m_shaderList) == 0x2668);
    static_assert(offsetof(CGxDevice, m_appMasterEnables) == 0x2758);
    static_assert(offsetof(CGxDevice, m_hwMasterEnables) == 0x275C);
    static_assert(offsetof(CGxDevice, m_bufLocked) == 0x2778);
    static_assert(offsetof(CGxDevice, m_vertexPool) == 0x2780);
    static_assert(offsetof(CGxDevice, m_indexPool) == 0x2784);
    static_assert(offsetof(CGxDevice, m_streamBufs) == 0x2788);
    static_assert(offsetof(CGxDevice, m_primVertexFormatAttrib) == 0x2790);
    static_assert(offsetof(CGxDevice, m_primVertexFormatBuf) == 0x2870);
    static_assert(offsetof(CGxDevice, m_primVertexMask) == 0x28A8);
    static_assert(offsetof(CGxDevice, m_primVertexDirty) == 0x28AC);
    static_assert(offsetof(CGxDevice, m_primVertexFormat) == 0x28B0);
    static_assert(offsetof(CGxDevice, m_primVertexBuf) == 0x28B4);
    static_assert(offsetof(CGxDevice, m_primVertexSize) == 0x28B8);
    static_assert(offsetof(CGxDevice, m_primIndexBuf) == 0x28BC);
    static_assert(offsetof(CGxDevice, m_primIndexDirty) == 0x28C0);
    static_assert(offsetof(CGxDevice, m_emergencyMem) == 0x28C4);
    static_assert(offsetof(CGxDevice, m_appRenderStates) == 0x28EC);
    static_assert(offsetof(CGxDevice, m_hwRenderStates) == 0x28F8);
    static_assert(offsetof(CGxDevice, m_textures) == 0x2904);
    static_assert(offsetof(CGxDevice, m_textureTarget) == 0x2910);
    static_assert(offsetof(CGxDevice, m_queryList) == 0x2928);
    static_assert(offsetof(CGxDevice, m_scrShotClick) == 0x2934);
    static_assert(offsetof(CGxDevice, m_scrShotWidth) == 0x2938);
    static_assert(offsetof(CGxDevice, m_scrShotHeight) == 0x293C);
    static_assert(offsetof(CGxDevice, m_scrShotPixels) == 0x2940);
    static_assert(offsetof(CGxDevice, m_cursorVisible) == 0x2950);
    static_assert(offsetof(CGxDevice, m_hwCursor) == 0x2954);
    static_assert(offsetof(CGxDevice, m_cursorHotspotX) == 0x2958);
    static_assert(offsetof(CGxDevice, m_cursorHotspotY) == 0x295C);
    static_assert(offsetof(CGxDevice, m_cursor) == 0x2960);
    static_assert(offsetof(CGxDevice, m_cursorTexture) == 0x3960);
    static_assert(offsetof(CGxDevice, m_cursorDepth) == 0x3964);
    static_assert(sizeof(CGxDevice) == 0x3968);
    static_assert(offsetof(TSLink_CGxPool, m_prevLink) == 0x0);
    static_assert(offsetof(TSLink_CGxPool, m_next) == 0x4);
    static_assert(sizeof(TSLink_CGxPool) == 0x8);
    static_assert(offsetof(TSLinkedNode_CGxPool, m_link) == 0x0);
    static_assert(sizeof(TSLinkedNode_CGxPool) == 0x8);
    static_assert(offsetof(CGxPool, m_target) == 0x8);
    static_assert(offsetof(CGxPool, m_usage) == 0xC);
    static_assert(offsetof(CGxPool, m_size) == 0x10);
    static_assert(offsetof(CGxPool, m_apiSpecific) == 0x14);
    static_assert(offsetof(CGxPool, m_mem) == 0x18);
    static_assert(offsetof(CGxPool, m_offset) == 0x1C);
    static_assert(offsetof(CGxPool, m_hint) == 0x2C);
    static_assert(offsetof(CGxPool, m_name) == 0x30);
    static_assert(sizeof(CGxPool) == 0x34);
    static_assert(sizeof(CGxTexFlags) == 0x4);
    static_assert(offsetof(CiRect, minY) == 0x0);
    static_assert(offsetof(CiRect, minX) == 0x4);
    static_assert(offsetof(CiRect, maxY) == 0x8);
    static_assert(offsetof(CiRect, maxX) == 0xC);
    static_assert(sizeof(CiRect) == 0x10);
    static_assert(offsetof(CGxTex, m_updateRect) == 0x0);
    static_assert(offsetof(CGxTex, m_updatePlaneMin) == 0x10);
    static_assert(offsetof(CGxTex, m_updatePlaneMax) == 0x12);
    static_assert(offsetof(CGxTex, m_width) == 0x14);
    static_assert(offsetof(CGxTex, m_height) == 0x18);
    static_assert(offsetof(CGxTex, m_depth) == 0x1C);
    static_assert(offsetof(CGxTex, m_target) == 0x20);
    static_assert(offsetof(CGxTex, m_format) == 0x24);
    static_assert(offsetof(CGxTex, m_dataFormat) == 0x28);
    static_assert(offsetof(CGxTex, m_flags) == 0x2C);
    static_assert(offsetof(CGxTex, m_userArg) == 0x30);
    static_assert(offsetof(CGxTex, m_userFunc) == 0x34);
    static_assert(offsetof(CGxTex, m_apiSpecificData) == 0x38);
    static_assert(offsetof(CGxTex, m_apiSpecificData2) == 0x3C);
    static_assert(offsetof(CGxTex, m_link) == 0x40);
    static_assert(offsetof(CGxTex, m_link2) == 0x48);
    static_assert(offsetof(CGxTex, m_lastUsedFrame) == 0x50);
    static_assert(offsetof(CGxTex, unused_0054) == 0x54);
    static_assert(offsetof(CGxTex, m_char58) == 0x58);
    static_assert(offsetof(CGxTex, m_char59) == 0x59);
    static_assert(offsetof(CGxTex, m_needsUpdate) == 0x5A);
    static_assert(offsetof(CGxTex, m_needsCreation) == 0x5B);
    static_assert(offsetof(CGxTex, m_needsFlagUpdate) == 0x5C);
    static_assert(offsetof(CGxTex, m_char5D) == 0x5D);
    static_assert(offsetof(CGxTex, m_pad) == 0x5E);
    static_assert(sizeof(CGxTex) == 0x60);
    static_assert(offsetof(CHandleObject, vftable) == 0x0);
    static_assert(offsetof(CHandleObject, m_refcount) == 0x4);
    static_assert(sizeof(CHandleObject) == 0x8);
    static_assert(offsetof(HPROPCONTEXT__, m_unused) == 0x0);
    static_assert(sizeof(HPROPCONTEXT__) == 0x4);
    static_assert(sizeof(SSyncObject) == 0x4);
    static_assert(sizeof(SEvent) == 0x4);
    static_assert(sizeof(SThread) == 0x4);
    static_assert(offsetof(TSLink_CM2Shared, m_prevLink) == 0x0);
    static_assert(offsetof(TSLink_CM2Shared, m_next) == 0x4);
    static_assert(sizeof(TSLink_CM2Shared) == 0x8);
    static_assert(offsetof(TSList_CM2Shared_TSGetExplicitLink_CM2Shared, m_linkoffset) == 0x0);
    static_assert(offsetof(TSList_CM2Shared_TSGetExplicitLink_CM2Shared, m_terminator) == 0x4);
    static_assert(sizeof(TSList_CM2Shared_TSGetExplicitLink_CM2Shared) == 0xC);
    static_assert(sizeof(TSExplicitList_CM2Shared_416) == 0xC);
    static_assert(offsetof(CM2Cache, m_initialized) == 0x0);
    static_assert(offsetof(CM2Cache, m_flags) == 0x4);
    static_assert(offsetof(CM2Cache, m_freeList) == 0x8);
    static_assert(offsetof(CM2Cache, m_freeListTail) == 0xC);
    static_assert(offsetof(CM2Cache, m_shared) == 0x10);
    static_assert(offsetof(CM2Cache, m_thread) == 0x1004);
    static_assert(offsetof(CM2Cache, m_threadStart) == 0x1008);
    static_assert(offsetof(CM2Cache, m_threadDone) == 0x100C);
    static_assert(offsetof(CM2Cache, m_threadFunc) == 0x1014);
    static_assert(offsetof(CM2Cache, m_threadParam) == 0x1018);
    static_assert(offsetof(CM2Cache, unused_101C) == 0x101C);
    static_assert(offsetof(CM2Cache, unused_105C) == 0x105C);
    static_assert(offsetof(CM2Cache, m_updateTime) == 0x109C);
    static_assert(offsetof(CM2Cache, m_sharedUpdateList) == 0x10A0);
    static_assert(sizeof(CM2Cache) == 0x10AC);
    static_assert(offsetof(CM2Light, m_scene) == 0x0);
    static_assert(offsetof(CM2Light, m_stamp) == 0x4);
    static_assert(offsetof(CM2Light, m_type) == 0x8);
    static_assert(offsetof(CM2Light, m_pos) == 0xC);
    static_assert(offsetof(CM2Light, m_viewPos) == 0x18);
    static_assert(offsetof(CM2Light, m_dir) == 0x24);
    static_assert(offsetof(CM2Light, m_ambColor) == 0x30);
    static_assert(offsetof(CM2Light, m_dirColor) == 0x3C);
    static_assert(offsetof(CM2Light, m_specColor) == 0x48);
    static_assert(offsetof(CM2Light, m_constantAttenuation) == 0x54);
    static_assert(offsetof(CM2Light, m_linearAttenuation) == 0x58);
    static_assert(offsetof(CM2Light, m_quadraticAttenuation) == 0x5C);
    static_assert(offsetof(CM2Light, m_visible) == 0x60);
    static_assert(offsetof(CM2Light, m_lightPrev) == 0x64);
    static_assert(offsetof(CM2Light, m_lightNext) == 0x68);
    static_assert(sizeof(CM2Light) == 0x6C);
    static_assert(offsetof(CM2Lighting, m_scene) == 0x0);
    static_assert(offsetof(CM2Lighting, m_sphere4) == 0x4);
    static_assert(offsetof(CM2Lighting, m_flags) == 0x14);
    static_assert(offsetof(CM2Lighting, m_vector18) == 0x18);
    static_assert(offsetof(CM2Lighting, m_vector24) == 0x24);
    static_assert(offsetof(CM2Lighting, m_vector30) == 0x30);
    static_assert(offsetof(CM2Lighting, m_vector3C) == 0x3C);
    static_assert(offsetof(CM2Lighting, m_vector48) == 0x48);
    static_assert(offsetof(CM2Lighting, m_sunAmbient) == 0x54);
    static_assert(offsetof(CM2Lighting, m_sunDiffuse) == 0x60);
    static_assert(offsetof(CM2Lighting, m_sunSpecular) == 0x6C);
    static_assert(offsetof(CM2Lighting, m_sunDir) == 0x78);
    static_assert(offsetof(CM2Lighting, m_lights) == 0x84);
    static_assert(offsetof(CM2Lighting, m_lightDist) == 0x94);
    static_assert(offsetof(CM2Lighting, m_lightCount) == 0xA4);
    static_assert(offsetof(CM2Lighting, m_fogStart) == 0xA8);
    static_assert(offsetof(CM2Lighting, m_fogEnd) == 0xAC);
    static_assert(offsetof(CM2Lighting, m_fogScale) == 0xB0);
    static_assert(offsetof(CM2Lighting, m_fogDensity) == 0xB4);
    static_assert(offsetof(CM2Lighting, m_fogColor) == 0xB8);
    static_assert(offsetof(CM2Lighting, m_liquidPlane) == 0xC4);
    static_assert(sizeof(CM2Lighting) == 0xD4);
    static_assert(offsetof(CM2Model, m_refCount) == 0x0);
    static_assert(offsetof(CM2Model, m_flags) == 0x4);
    static_assert(offsetof(CM2Model, m_scenePrev) == 0x8);
    static_assert(offsetof(CM2Model, m_sceneNext) == 0xC);
    static_assert(offsetof(CM2Model, m_fFlags) == 0x10);
    static_assert(offsetof(CM2Model, m_animListHead) == 0x14);
    static_assert(offsetof(CM2Model, unused_0016) == 0x16);
    static_assert(offsetof(CM2Model, m_callbackPrev) == 0x18);
    static_assert(offsetof(CM2Model, m_callbackNext) == 0x1C);
    static_assert(offsetof(CM2Model, m_loadedCallback) == 0x20);
    static_assert(offsetof(CM2Model, m_loadedArg) == 0x24);
    static_assert(offsetof(CM2Model, m_scene) == 0x28);
    static_assert(offsetof(CM2Model, m_shared) == 0x2C);
    static_assert(offsetof(CM2Model, m_model30) == 0x30);
    static_assert(offsetof(CM2Model, m_modelCallList) == 0x34);
    static_assert(offsetof(CM2Model, m_modelCallTail) == 0x38);
    static_assert(offsetof(CM2Model, m_frameStamp) == 0x3C);
    static_assert(offsetof(CM2Model, m_animatePrev) == 0x40);
    static_assert(offsetof(CM2Model, m_animateNext) == 0x44);
    static_assert(offsetof(CM2Model, m_attachParent) == 0x48);
    static_assert(offsetof(CM2Model, m_attachments) == 0x4C);
    static_assert(offsetof(CM2Model, m_attachmentId) == 0x50);
    static_assert(offsetof(CM2Model, m_attachmentIndex) == 0x54);
    static_assert(offsetof(CM2Model, m_attachList) == 0x58);
    static_assert(offsetof(CM2Model, m_attachPrev) == 0x5C);
    static_assert(offsetof(CM2Model, m_attachNext) == 0x60);
    static_assert(offsetof(CM2Model, m_lastAnimTime) == 0x64);
    static_assert(offsetof(CM2Model, m_drawPrev) == 0x68);
    static_assert(offsetof(CM2Model, m_drawNext) == 0x6C);
    static_assert(offsetof(CM2Model, m_loops) == 0x70);
    static_assert(offsetof(CM2Model, m_loopOrigin) == 0x74);
    static_assert(offsetof(CM2Model, m_sequenceCallback) == 0x78);
    static_assert(offsetof(CM2Model, unused_007C) == 0x7C);
    static_assert(offsetof(CM2Model, m_sequenceCallbackParam) == 0x80);
    static_assert(offsetof(CM2Model, m_scaleSq) == 0x88);
    static_assert(offsetof(CM2Model, m_lastEmitterTime) == 0x8C);
    static_assert(offsetof(CM2Model, m_uint90) == 0x90);
    static_assert(offsetof(CM2Model, m_bones) == 0x94);
    static_assert(offsetof(CM2Model, m_boneMatrices) == 0x98);
    static_assert(offsetof(CM2Model, m_skinSections) == 0x9C);
    static_assert(offsetof(CM2Model, m_colors) == 0xA0);
    static_assert(offsetof(CM2Model, m_textures) == 0xA4);
    static_assert(offsetof(CM2Model, m_textureWeights) == 0xA8);
    static_assert(offsetof(CM2Model, m_textureTransforms) == 0xAC);
    static_assert(offsetof(CM2Model, m_textureMatrices) == 0xB0);
    static_assert(offsetof(CM2Model, m_worldTransform) == 0xB4);
    static_assert(offsetof(CM2Model, m_matrixF4) == 0xF4);
    static_assert(offsetof(CM2Model, m_frameOfReferenceMatrix) == 0x134);
    static_assert(offsetof(CM2Model, m_frameOfReference) == 0x174);
    static_assert(offsetof(CM2Model, m_fadeAlpha) == 0x178);
    static_assert(offsetof(CM2Model, m_baseAlpha) == 0x17C);
    static_assert(offsetof(CM2Model, m_diffuseTintR) == 0x180);
    static_assert(offsetof(CM2Model, m_diffuseTintG) == 0x184);
    static_assert(offsetof(CM2Model, m_diffuseTintB) == 0x188);
    static_assert(offsetof(CM2Model, m_emissiveTintR) == 0x18C);
    static_assert(offsetof(CM2Model, m_emissiveTintG) == 0x190);
    static_assert(offsetof(CM2Model, m_emissiveTintB) == 0x194);
    static_assert(offsetof(CM2Model, m_effectiveAlpha) == 0x198);
    static_assert(offsetof(CM2Model, m_alpha) == 0x19C);
    static_assert(offsetof(CM2Model, m_diffuseColor) == 0x1A0);
    static_assert(offsetof(CM2Model, m_emissiveColor) == 0x1AC);
    static_assert(offsetof(CM2Model, unk_01B8) == 0x1B8);
    static_assert(offsetof(CM2Model, m_drawCallback) == 0x1BC);
    static_assert(offsetof(CM2Model, m_drawArg) == 0x1C0);
    static_assert(offsetof(CM2Model, m_eventCallback) == 0x1C4);
    static_assert(offsetof(CM2Model, m_eventCallbackParam) == 0x1C8);
    static_assert(offsetof(CM2Model, m_lights) == 0x1D0);
    static_assert(offsetof(CM2Model, m_lighting) == 0x1D4);
    static_assert(offsetof(CM2Model, m_currentLighting) == 0x2A8);
    static_assert(offsetof(CM2Model, m_lightingCallback) == 0x2AC);
    static_assert(offsetof(CM2Model, m_lightingArg) == 0x2B0);
    static_assert(offsetof(CM2Model, m_cameras) == 0x2B4);
    static_assert(offsetof(CM2Model, m_ribbons) == 0x2B8);
    static_assert(offsetof(CM2Model, m_ribbonEmitters) == 0x2BC);
    static_assert(offsetof(CM2Model, m_particles) == 0x2C0);
    static_assert(offsetof(CM2Model, m_particleEmitters) == 0x2C4);
    static_assert(offsetof(CM2Model, m_particlePrev) == 0x2C8);
    static_assert(offsetof(CM2Model, m_particleNext) == 0x2CC);
    static_assert(offsetof(CM2Model, m_optGeo) == 0x2D0);
    static_assert(offsetof(CM2Model, m_hitTestMode) == 0x2D4);
    static_assert(offsetof(CM2Model, m_hitTestPrev) == 0x2D8);
    static_assert(offsetof(CM2Model, m_hitTestNext) == 0x2DC);
    static_assert(offsetof(CM2Model, m_hitTestOwner) == 0x2E0);
    static_assert(offsetof(CM2Model, m_hitTestGroup) == 0x2E4);
    static_assert(offsetof(CM2Model, m_handle) == 0x2E8);
    static_assert(offsetof(CM2Model, unused_02EC) == 0x2EC);
    static_assert(sizeof(CM2Model) == 0x2F0);
    static_assert(offsetof(CM2ModelCall, m_type) == 0x0);
    static_assert(offsetof(CM2ModelCall, m_next) == 0x4);
    static_assert(offsetof(CM2ModelCall, m_time) == 0x8);
    static_assert(offsetof(CM2ModelCall, m_args) == 0xC);
    static_assert(sizeof(CM2ModelCall) == 0x50);
    static_assert(offsetof(CM2ModelHeap, m_heapId) == 0x0);
    static_assert(sizeof(CM2ModelHeap) == 0x4);
    static_assert(offsetof(M2HitRec, m_model) == 0x0);
    static_assert(offsetof(M2HitRec, m_tNear) == 0x4);
    static_assert(offsetof(M2HitRec, m_tFar) == 0x8);
    static_assert(offsetof(M2HitRec, m_priority) == 0xC);
    static_assert(sizeof(M2HitRec) == 0x10);
    static_assert(offsetof(TSBaseArray_M2Element, m_alloc) == 0x0);
    static_assert(offsetof(TSBaseArray_M2Element, m_count) == 0x4);
    static_assert(offsetof(TSBaseArray_M2Element, m_data) == 0x8);
    static_assert(sizeof(TSBaseArray_M2Element) == 0xC);
    static_assert(sizeof(TSFixedArray_M2Element) == 0xC);
    static_assert(offsetof(TSGrowableArray_M2Element, m_chunk) == 0xC);
    static_assert(sizeof(TSGrowableArray_M2Element) == 0x10);
    static_assert(offsetof(CM2Scene, m_refCount) == 0x0);
    static_assert(offsetof(CM2Scene, m_cache) == 0x4);
    static_assert(offsetof(CM2Scene, m_modelList) == 0x8);
    static_assert(offsetof(CM2Scene, m_time) == 0xC);
    static_assert(offsetof(CM2Scene, m_timeDelta) == 0x10);
    static_assert(offsetof(CM2Scene, m_frameStamp) == 0x14);
    static_assert(offsetof(CM2Scene, m_float18) == 0x18);
    static_assert(offsetof(CM2Scene, m_flags) == 0x1C);
    static_assert(offsetof(CM2Scene, m_lightList) == 0x20);
    static_assert(offsetof(CM2Scene, m_lightGrid) == 0x24);
    static_assert(offsetof(CM2Scene, m_animateList) == 0x28);
    static_assert(offsetof(CM2Scene, m_drawList) == 0x2C);
    static_assert(offsetof(CM2Scene, m_particleList) == 0x30);
    static_assert(offsetof(CM2Scene, m_elements) == 0x34);
    static_assert(offsetof(CM2Scene, m_doodadElements) == 0x44);
    static_assert(offsetof(CM2Scene, m_passElements) == 0x54);
    static_assert(offsetof(CM2Scene, m_view) == 0x84);
    static_assert(offsetof(CM2Scene, m_viewInv) == 0xC4);
    static_assert(offsetof(CM2Scene, m_projectTextureCallback) == 0x104);
    static_assert(offsetof(CM2Scene, m_projectTextureParam) == 0x108);
    static_assert(offsetof(CM2Scene, m_projectPositionCallback) == 0x10C);
    static_assert(offsetof(CM2Scene, m_projectPositionParam) == 0x110);
    static_assert(offsetof(CM2Scene, m_hitTestList) == 0x114);
    static_assert(offsetof(CM2Scene, m_hitRecs) == 0x118);
    static_assert(offsetof(CM2Scene, m_hitOrder) == 0x11C);
    static_assert(offsetof(CM2Scene, m_hitCapacity) == 0x120);
    static_assert(offsetof(CM2Scene, m_hitVerts) == 0x124);
    static_assert(offsetof(CM2Scene, m_hitVertCapacity) == 0x128);
    static_assert(offsetof(CM2Scene, m_lastHit) == 0x12C);
    static_assert(offsetof(CM2Scene, m_lastHitOwner) == 0x13C);
    static_assert(offsetof(CM2Scene, m_liquidTypeId) == 0x140);
    static_assert(offsetof(CM2Scene, m_passMask) == 0x144);
    static_assert(sizeof(CM2Scene) == 0x148);
    static_assert(offsetof(M2Material, m_flags) == 0x0);
    static_assert(offsetof(M2Material, m_blendMode) == 0x2);
    static_assert(sizeof(M2Material) == 0x4);
    static_assert(offsetof(CM2SceneRender, m_matrix) == 0x0);
    static_assert(offsetof(CM2SceneRender, m_scene) == 0x40);
    static_assert(offsetof(CM2SceneRender, m_cache) == 0x44);
    static_assert(offsetof(CM2SceneRender, m_data) == 0x48);
    static_assert(offsetof(CM2SceneRender, m_pass) == 0x4C);
    static_assert(offsetof(CM2SceneRender, m_curElement) == 0x50);
    static_assert(offsetof(CM2SceneRender, m_prevElement) == 0x54);
    static_assert(offsetof(CM2SceneRender, m_curType) == 0x58);
    static_assert(offsetof(CM2SceneRender, m_prevType) == 0x5C);
    static_assert(offsetof(CM2SceneRender, m_curModel) == 0x60);
    static_assert(offsetof(CM2SceneRender, m_prevModel) == 0x64);
    static_assert(offsetof(CM2SceneRender, m_curShared) == 0x68);
    static_assert(offsetof(CM2SceneRender, m_prevShared) == 0x6C);
    static_assert(offsetof(CM2SceneRender, m_curLighting) == 0x70);
    static_assert(offsetof(CM2SceneRender, m_prevLighting) == 0x74);
    static_assert(offsetof(CM2SceneRender, m_curLocalLighting) == 0x78);
    static_assert(offsetof(CM2SceneRender, m_prevLocalLighting) == 0x7C);
    static_assert(offsetof(CM2SceneRender, m_curFogMode) == 0x80);
    static_assert(offsetof(CM2SceneRender, m_prevFogMode) == 0x84);
    static_assert(offsetof(CM2SceneRender, m_curBatch) == 0x88);
    static_assert(offsetof(CM2SceneRender, m_prevBatch) == 0x8C);
    static_assert(offsetof(CM2SceneRender, m_curSkinSection) == 0x90);
    static_assert(offsetof(CM2SceneRender, m_prevSkinSection) == 0x94);
    static_assert(offsetof(CM2SceneRender, m_curMaterial) == 0x98);
    static_assert(offsetof(CM2SceneRender, m_prevMaterial) == 0x9C);
    static_assert(offsetof(CM2SceneRender, m_particleEffect) == 0xA0);
    static_assert(offsetof(CM2SceneRender, m_particleUnlitEffect) == 0xA4);
    static_assert(offsetof(CM2SceneRender, m_projectedModModEffect) == 0xA8);
    static_assert(offsetof(CM2SceneRender, m_projectedModModUnlitEffect) == 0xAC);
    static_assert(offsetof(CM2SceneRender, m_projectedModAddEffect) == 0xB0);
    static_assert(offsetof(CM2SceneRender, m_projectedModAddUnlitEffect) == 0xB4);
    static_assert(offsetof(CM2SceneRender, m_defaultMaterial) == 0xB8);
    static_assert(sizeof(CM2SceneRender) == 0xBC);
    static_assert(offsetof(TSLink_CM2SequenceLoad, m_prevLink) == 0x0);
    static_assert(offsetof(TSLink_CM2SequenceLoad, m_next) == 0x4);
    static_assert(sizeof(TSLink_CM2SequenceLoad) == 0x8);
    static_assert(offsetof(TSLinkedNode_CM2SequenceLoad, m_link) == 0x0);
    static_assert(sizeof(TSLinkedNode_CM2SequenceLoad) == 0x8);
    static_assert(offsetof(TSLink_CM2SequencePlayBack, m_prevLink) == 0x0);
    static_assert(offsetof(TSLink_CM2SequencePlayBack, m_next) == 0x4);
    static_assert(sizeof(TSLink_CM2SequencePlayBack) == 0x8);
    static_assert(offsetof(TSList_CM2SequencePlayBack_TSGetLink_CM2SequencePlayBack, m_linkoffset) == 0x0);
    static_assert(offsetof(TSList_CM2SequencePlayBack_TSGetLink_CM2SequencePlayBack, m_terminator) == 0x4);
    static_assert(sizeof(TSList_CM2SequencePlayBack_TSGetLink_CM2SequencePlayBack) == 0xC);
    static_assert(offsetof(CM2SequenceLoad, m_asyncObject) == 0x8);
    static_assert(offsetof(CM2SequenceLoad, m_shared) == 0xC);
    static_assert(offsetof(CM2SequenceLoad, m_sequenceIndex) == 0x10);
    static_assert(offsetof(CM2SequenceLoad, m_sequenceBufferIndex) == 0x12);
    static_assert(offsetof(CM2SequenceLoad, m_playbacks) == 0x14);
    static_assert(sizeof(CM2SequenceLoad) == 0x20);
    static_assert(offsetof(M2SequenceFallback, m_id) == 0x0);
    static_assert(offsetof(M2SequenceFallback, m_mode) == 0x2);
    static_assert(sizeof(M2SequenceFallback) == 0x4);
    static_assert(offsetof(TSLinkedNode_CM2SequencePlayBack, m_link) == 0x0);
    static_assert(sizeof(TSLinkedNode_CM2SequencePlayBack) == 0x8);
    static_assert(offsetof(CM2SequencePlayBack, m_model) == 0x8);
    static_assert(offsetof(CM2SequencePlayBack, m_boneIndex) == 0xC);
    static_assert(offsetof(CM2SequencePlayBack, m_flags) == 0xE);
    static_assert(offsetof(CM2SequencePlayBack, m_time) == 0x10);
    static_assert(offsetof(CM2SequencePlayBack, m_speed) == 0x14);
    static_assert(offsetof(CM2SequencePlayBack, m_fallback) == 0x18);
    static_assert(sizeof(CM2SequencePlayBack) == 0x1C);
    static_assert(offsetof(TSList_CM2SequenceLoad_TSGetLink_CM2SequenceLoad, m_linkoffset) == 0x0);
    static_assert(offsetof(TSList_CM2SequenceLoad_TSGetLink_CM2SequenceLoad, m_terminator) == 0x4);
    static_assert(sizeof(TSList_CM2SequenceLoad_TSGetLink_CM2SequenceLoad) == 0xC);
    static_assert(offsetof(CM2Shared, m_refCount) == 0x0);
    static_assert(offsetof(CM2Shared, m_cache) == 0x4);
    static_assert(offsetof(CM2Shared, m_flags) == 0x8);
    static_assert(offsetof(CM2Shared, m_asyncObject) == 0xC);
    static_assert(offsetof(CM2Shared, m_callbackList) == 0x10);
    static_assert(offsetof(CM2Shared, m_callbackListTail) == 0x14);
    static_assert(offsetof(CM2Shared, m_sequenceLoads) == 0x18);
    static_assert(offsetof(CM2Shared, m_lowPrioritySequenceCapacity) == 0x24);
    static_assert(offsetof(CM2Shared, m_lowPrioritySequenceBuffers) == 0x28);
    static_assert(offsetof(CM2Shared, m_lowPrioritySequenceCount) == 0x2C);
    static_assert(offsetof(CM2Shared, m_freePrev) == 0x30);
    static_assert(offsetof(CM2Shared, m_freeNext) == 0x34);
    static_assert(offsetof(CM2Shared, m_freeTime) == 0x38);
    static_assert(offsetof(CM2Shared, m_fileName) == 0x3C);
    static_assert(offsetof(CM2Shared, m_fileNameWithoutPath) == 0x140);
    static_assert(offsetof(CM2Shared, m_previous) == 0x144);
    static_assert(offsetof(CM2Shared, m_next) == 0x148);
    static_assert(offsetof(CM2Shared, m_fileNameHash) == 0x14C);
    static_assert(offsetof(CM2Shared, m_data) == 0x150);
    static_assert(offsetof(CM2Shared, m_boundingBox) == 0x154);
    static_assert(offsetof(CM2Shared, m_fileSize) == 0x16C);
    static_assert(offsetof(CM2Shared, m_skinData) == 0x170);
    static_assert(offsetof(CM2Shared, m_textures) == 0x174);
    static_assert(offsetof(CM2Shared, m_indexPool) == 0x178);
    static_assert(offsetof(CM2Shared, m_indexBuf) == 0x17C);
    static_assert(offsetof(CM2Shared, m_vertexPool) == 0x180);
    static_assert(offsetof(CM2Shared, m_vertexBuf) == 0x184);
    static_assert(offsetof(CM2Shared, m_effects) == 0x188);
    static_assert(offsetof(CM2Shared, m_skinSections) == 0x18C);
    static_assert(offsetof(CM2Shared, m_instances) == 0x190);
    static_assert(offsetof(CM2Shared, m_maxInstances) == 0x194);
    static_assert(offsetof(CM2Shared, m_billboardBoneCount) == 0x198);
    static_assert(offsetof(CM2Shared, m_lastUsedTime) == 0x19C);
    static_assert(offsetof(CM2Shared, m_updateLink) == 0x1A0);
    static_assert(sizeof(CM2Shared) == 0x1A8);
    static_assert(offsetof(CModelBatch, m_model) == 0x0);
    static_assert(offsetof(CModelBatch, m_batchIndex) == 0x4);
    static_assert(offsetof(CModelBatch, m_count) == 0x8);
    static_assert(sizeof(CModelBatch) == 0xC);
    static_assert(offsetof(CModelBatchList, m_batches) == 0x0);
    static_assert(offsetof(CModelBatchList, m_count) == 0x4);
    static_assert(offsetof(CModelBatchList, m_maxCount) == 0x8);
    static_assert(sizeof(CModelBatchList) == 0xC);
    static_assert(offsetof(CParticleEmitter2_Params, m_hasModel) == 0x0);
    static_assert(offsetof(CParticleEmitter2_Params, m_emissionRate) == 0x4);
    static_assert(offsetof(CParticleEmitter2_Params, m_emissionRateVariation) == 0x8);
    static_assert(offsetof(CParticleEmitter2_Params, m_life) == 0xC);
    static_assert(offsetof(CParticleEmitter2_Params, m_lifeVariation) == 0x10);
    static_assert(offsetof(CParticleEmitter2_Params, m_tailLength) == 0x14);
    static_assert(offsetof(CParticleEmitter2_Params, m_speed) == 0x18);
    static_assert(offsetof(CParticleEmitter2_Params, m_gravity) == 0x1C);
    static_assert(offsetof(CParticleEmitter2_Params, m_variation) == 0x20);
    static_assert(offsetof(CParticleEmitter2_Params, m_zsource) == 0x24);
    static_assert(offsetof(CParticleEmitter2_Params, m_initialSpin) == 0x28);
    static_assert(offsetof(CParticleEmitter2_Params, m_initialSpinVariation) == 0x2C);
    static_assert(offsetof(CParticleEmitter2_Params, m_spin) == 0x30);
    static_assert(offsetof(CParticleEmitter2_Params, m_spinVariation) == 0x34);
    static_assert(offsetof(CParticleEmitter2_Params, m_materialBlend) == 0x38);
    static_assert(offsetof(CParticleEmitter2_Params, m_materialFlags) == 0x3C);
    static_assert(offsetof(CParticleEmitter2_Params, m_colorTrack) == 0x40);
    static_assert(offsetof(CParticleEmitter2_Params, m_alphaTrack) == 0x44);
    static_assert(offsetof(CParticleEmitter2_Params, m_scaleTrack) == 0x48);
    static_assert(offsetof(CParticleEmitter2_Params, m_scaleVariationX) == 0x4C);
    static_assert(offsetof(CParticleEmitter2_Params, m_scaleVariationY) == 0x50);
    static_assert(offsetof(CParticleEmitter2_Params, m_headCellTrack) == 0x54);
    static_assert(offsetof(CParticleEmitter2_Params, m_tailCellTrack) == 0x58);
    static_assert(offsetof(CParticleEmitter2_Params, m_replacementColors) == 0x5C);
    static_assert(offsetof(CParticleEmitter2_Params, m_simpleMidTime) == 0x80);
    static_assert(offsetof(CParticleEmitter2_Params, m_simpleKeys) == 0x84);
    static_assert(sizeof(CParticleEmitter2_Params) == 0x88);
    static_assert(offsetof(CRndSeed, rndacc) == 0x0);
    static_assert(offsetof(CRndSeed, rndvls) == 0x4);
    static_assert(sizeof(CRndSeed) == 0x8);
    static_assert(offsetof(TSBaseArray_CParticle2, m_alloc) == 0x0);
    static_assert(offsetof(TSBaseArray_CParticle2, m_count) == 0x4);
    static_assert(offsetof(TSBaseArray_CParticle2, m_data) == 0x8);
    static_assert(sizeof(TSBaseArray_CParticle2) == 0xC);
    static_assert(sizeof(TSFixedArray_CParticle2) == 0xC);
    static_assert(offsetof(TSGrowableArray_CParticle2, m_chunk) == 0xC);
    static_assert(sizeof(TSGrowableArray_CParticle2) == 0x10);
    static_assert(offsetof(TSBaseArray_CParticle2_Model, m_alloc) == 0x0);
    static_assert(offsetof(TSBaseArray_CParticle2_Model, m_count) == 0x4);
    static_assert(offsetof(TSBaseArray_CParticle2_Model, m_data) == 0x8);
    static_assert(sizeof(TSBaseArray_CParticle2_Model) == 0xC);
    static_assert(sizeof(TSFixedArray_CParticle2_Model) == 0xC);
    static_assert(offsetof(TSGrowableArray_CParticle2_Model, m_chunk) == 0xC);
    static_assert(sizeof(TSGrowableArray_CParticle2_Model) == 0x10);
    static_assert(offsetof(CParticleEmitter2, vftable) == 0x0);
    static_assert(offsetof(CParticleEmitter2, m_refCount) == 0x4);
    static_assert(offsetof(CParticleEmitter2, m_emitAccumulator) == 0x8);
    static_assert(offsetof(CParticleEmitter2, m_textureCellShift) == 0xC);
    static_assert(offsetof(CParticleEmitter2, m_textureCellWidth) == 0x10);
    static_assert(offsetof(CParticleEmitter2, m_textureCellHeight) == 0x14);
    static_assert(offsetof(CParticleEmitter2, m_priorityPlane) == 0x18);
    static_assert(offsetof(CParticleEmitter2, m_renderedParticles) == 0x1C);
    static_assert(offsetof(CParticleEmitter2, m_emitterType) == 0x20);
    static_assert(offsetof(CParticleEmitter2, m_random) == 0x24);
    static_assert(offsetof(CParticleEmitter2, m_particles) == 0x2C);
    static_assert(offsetof(CParticleEmitter2, m_particleModels) == 0x3C);
    static_assert(offsetof(CParticleEmitter2, m_liveList) == 0x4C);
    static_assert(offsetof(CParticleEmitter2, m_freeList) == 0x5C);
    static_assert(offsetof(CParticleEmitter2, m_childEmitterCount) == 0x6C);
    static_assert(offsetof(CParticleEmitter2, m_childEmitters) == 0x70);
    static_assert(offsetof(CParticleEmitter2, m_model) == 0x80);
    static_assert(offsetof(CParticleEmitter2, m_scene) == 0x84);
    static_assert(offsetof(CParticleEmitter2, m_childModel) == 0x88);
    static_assert(offsetof(CParticleEmitter2, m_vertsPerParticle) == 0x8C);
    static_assert(offsetof(CParticleEmitter2, m_indicesPerParticle) == 0x90);
    static_assert(offsetof(CParticleEmitter2, unused_0094) == 0x94);
    static_assert(offsetof(CParticleEmitter2, m_params) == 0x98);
    static_assert(offsetof(CParticleEmitter2, m_textureRows) == 0x120);
    static_assert(offsetof(CParticleEmitter2, m_textureCols) == 0x124);
    static_assert(offsetof(CParticleEmitter2, m_texture) == 0x128);
    static_assert(offsetof(CParticleEmitter2, unused_012C) == 0x12C);
    static_assert(offsetof(CParticleEmitter2, m_alphaScale) == 0x130);
    static_assert(offsetof(CParticleEmitter2, m_flags) == 0x134);
    static_assert(offsetof(CParticleEmitter2, m_batchFlags) == 0x138);
    static_assert(offsetof(CParticleEmitter2, m_twinkleFPS) == 0x13C);
    static_assert(offsetof(CParticleEmitter2, m_twinkleOnOff) == 0x140);
    static_assert(offsetof(CParticleEmitter2, m_twinkleScaleBase) == 0x144);
    static_assert(offsetof(CParticleEmitter2, m_twinkleScaleSpan) == 0x148);
    static_assert(offsetof(CParticleEmitter2, m_ivelScale) == 0x14C);
    static_assert(offsetof(CParticleEmitter2, m_tumbleBaseX) == 0x150);
    static_assert(offsetof(CParticleEmitter2, m_tumbleSpanX) == 0x154);
    static_assert(offsetof(CParticleEmitter2, m_tumbleBaseY) == 0x158);
    static_assert(offsetof(CParticleEmitter2, m_tumbleSpanY) == 0x15C);
    static_assert(offsetof(CParticleEmitter2, m_tumbleBaseZ) == 0x160);
    static_assert(offsetof(CParticleEmitter2, m_tumbleSpanZ) == 0x164);
    static_assert(offsetof(CParticleEmitter2, m_drag) == 0x168);
    static_assert(offsetof(CParticleEmitter2, m_windVectorX) == 0x16C);
    static_assert(offsetof(CParticleEmitter2, m_windVectorY) == 0x170);
    static_assert(offsetof(CParticleEmitter2, m_windVectorZ) == 0x174);
    static_assert(offsetof(CParticleEmitter2, m_windTime) == 0x178);
    static_assert(offsetof(CParticleEmitter2, m_followIntercept) == 0x17C);
    static_assert(offsetof(CParticleEmitter2, m_followSlope) == 0x180);
    static_assert(offsetof(CParticleEmitter2, m_xform) == 0x184);
    static_assert(offsetof(CParticleEmitter2, m_viewPos) == 0x1C4);
    static_assert(offsetof(CParticleEmitter2, m_parentPosition) == 0x1D0);
    static_assert(offsetof(CParticleEmitter2, m_ivelTimer) == 0x1DC);
    static_assert(offsetof(CParticleEmitter2, m_parentVelocity) == 0x1E0);
    static_assert(offsetof(CParticleEmitter2, m_xformScale) == 0x1EC);
    static_assert(offsetof(CParticleEmitter2, unused_01F0) == 0x1F0);
    static_assert(offsetof(CParticleEmitter2, m_followOffset) == 0x1F4);
    static_assert(offsetof(CParticleEmitter2, m_burstOffset) == 0x200);
    static_assert(offsetof(CParticleEmitter2, m_billboardAxis) == 0x20C);
    static_assert(offsetof(CParticleEmitter2, m_worldBounds) == 0x218);
    static_assert(offsetof(CParticleEmitter2, unused_0230) == 0x230);
    static_assert(sizeof(CParticleEmitter2) == 0x234);
    static_assert(offsetof(CParticleMat, m_blendMode) == 0x0);
    static_assert(offsetof(CParticleMat, m_flags) == 0x4);
    static_assert(sizeof(CParticleMat) == 0x8);
    static_assert(offsetof(CPlaneParticleEmitter, m_width) == 0x234);
    static_assert(offsetof(CPlaneParticleEmitter, m_height) == 0x238);
    static_assert(offsetof(CPlaneParticleEmitter, m_latitude) == 0x23C);
    static_assert(offsetof(CPlaneParticleEmitter, m_longitude) == 0x240);
    static_assert(sizeof(CPlaneParticleEmitter) == 0x244);
    static_assert(offsetof(TSBaseArray_CGxVertexPCT, m_alloc) == 0x0);
    static_assert(offsetof(TSBaseArray_CGxVertexPCT, m_count) == 0x4);
    static_assert(offsetof(TSBaseArray_CGxVertexPCT, m_data) == 0x8);
    static_assert(sizeof(TSBaseArray_CGxVertexPCT) == 0xC);
    static_assert(sizeof(TSFixedArray_CGxVertexPCT) == 0xC);
    static_assert(offsetof(TSGrowableArray_CGxVertexPCT, m_chunk) == 0xC);
    static_assert(sizeof(TSGrowableArray_CGxVertexPCT) == 0x10);
    static_assert(offsetof(TSBaseArray_CRibbonMat, m_alloc) == 0x0);
    static_assert(offsetof(TSBaseArray_CRibbonMat, m_count) == 0x4);
    static_assert(offsetof(TSBaseArray_CRibbonMat, m_data) == 0x8);
    static_assert(sizeof(TSBaseArray_CRibbonMat) == 0xC);
    static_assert(sizeof(TSFixedArray_CRibbonMat) == 0xC);
    static_assert(offsetof(TSGrowableArray_CRibbonMat, m_chunk) == 0xC);
    static_assert(sizeof(TSGrowableArray_CRibbonMat) == 0x10);
    static_assert(offsetof(TSBaseArray_CTexture_ptr, m_alloc) == 0x0);
    static_assert(offsetof(TSBaseArray_CTexture_ptr, m_count) == 0x4);
    static_assert(offsetof(TSBaseArray_CTexture_ptr, m_data) == 0x8);
    static_assert(sizeof(TSBaseArray_CTexture_ptr) == 0xC);
    static_assert(sizeof(TSFixedArray_CTexture_ptr) == 0xC);
    static_assert(offsetof(TSGrowableArray_CTexture_ptr, m_chunk) == 0xC);
    static_assert(sizeof(TSGrowableArray_CTexture_ptr) == 0x10);
    static_assert(offsetof(CRibbonEmitter, m_refCount) == 0x0);
    static_assert(offsetof(CRibbonEmitter, m_edgeAges) == 0x4);
    static_assert(offsetof(CRibbonEmitter, m_writePos) == 0x14);
    static_assert(offsetof(CRibbonEmitter, m_readPos) == 0x18);
    static_assert(offsetof(CRibbonEmitter, m_edgeFraction) == 0x1C);
    static_assert(offsetof(CRibbonEmitter, m_prevPos) == 0x20);
    static_assert(offsetof(CRibbonEmitter, m_localPos) == 0x2C);
    static_assert(offsetof(CRibbonEmitter, m_vertices) == 0x38);
    static_assert(offsetof(CRibbonEmitter, m_indices) == 0x48);
    static_assert(offsetof(CRibbonEmitter, m_invEdgeLifetime) == 0x58);
    static_assert(offsetof(CRibbonEmitter, m_texCellU) == 0x5C);
    static_assert(offsetof(CRibbonEmitter, m_texCellV) == 0x60);
    static_assert(offsetof(CRibbonEmitter, m_invTexCellU) == 0x64);
    static_assert(offsetof(CRibbonEmitter, m_invTexCellV) == 0x68);
    static_assert(offsetof(CRibbonEmitter, m_texSlotCoords) == 0x6C);
    static_assert(offsetof(CRibbonEmitter, m_prevUp) == 0x7C);
    static_assert(offsetof(CRibbonEmitter, m_currUp) == 0x88);
    static_assert(offsetof(CRibbonEmitter, m_prevDir) == 0x94);
    static_assert(offsetof(CRibbonEmitter, m_currDir) == 0xA0);
    static_assert(offsetof(CRibbonEmitter, m_startTangent) == 0xAC);
    static_assert(offsetof(CRibbonEmitter, m_endTangent) == 0xB8);
    static_assert(offsetof(CRibbonEmitter, m_startBelow) == 0xC4);
    static_assert(offsetof(CRibbonEmitter, m_endBelow) == 0xD0);
    static_assert(offsetof(CRibbonEmitter, m_startAbove) == 0xDC);
    static_assert(offsetof(CRibbonEmitter, m_endAbove) == 0xE8);
    static_assert(offsetof(CRibbonEmitter, m_worldBounds) == 0xF4);
    static_assert(offsetof(CRibbonEmitter, m_edgesPerSec) == 0x10C);
    static_assert(offsetof(CRibbonEmitter, m_edgeLifetime) == 0x110);
    static_assert(offsetof(CRibbonEmitter, m_materials) == 0x114);
    static_assert(offsetof(CRibbonEmitter, m_textures) == 0x124);
    static_assert(offsetof(CRibbonEmitter, m_textureTypes) == 0x134);
    static_assert(offsetof(CRibbonEmitter, m_color) == 0x144);
    static_assert(offsetof(CRibbonEmitter, m_texCoords) == 0x148);
    static_assert(offsetof(CRibbonEmitter, m_rows) == 0x158);
    static_assert(offsetof(CRibbonEmitter, m_cols) == 0x15C);
    static_assert(offsetof(CRibbonEmitter, m_flags) == 0x160);
    static_assert(offsetof(CRibbonEmitter, m_currPos) == 0x164);
    static_assert(offsetof(CRibbonEmitter, m_texSlot) == 0x170);
    static_assert(offsetof(CRibbonEmitter, m_above) == 0x174);
    static_assert(offsetof(CRibbonEmitter, m_below) == 0x178);
    static_assert(offsetof(CRibbonEmitter, m_gravity) == 0x17C);
    static_assert(sizeof(CRibbonEmitter) == 0x180);
    static_assert(offsetof(CRibbonMat, m_blendMode) == 0x4);
    static_assert(sizeof(CRibbonMat) == 0x8);
    static_assert(offsetof(HASHKEY_STR, m_str) == 0x0);
    static_assert(sizeof(HASHKEY_STR) == 0x4);
    static_assert(sizeof(HASHKEY_STRI) == 0x4);
    static_assert(offsetof(TSLink_CShaderEffect, m_prevLink) == 0x0);
    static_assert(offsetof(TSLink_CShaderEffect, m_next) == 0x4);
    static_assert(sizeof(TSLink_CShaderEffect) == 0x8);
    static_assert(offsetof(TSHashObject_CShaderEffect_HASHKEY_STRI, m_hashval) == 0x0);
    static_assert(offsetof(TSHashObject_CShaderEffect_HASHKEY_STRI, m_linktoslot) == 0x4);
    static_assert(offsetof(TSHashObject_CShaderEffect_HASHKEY_STRI, m_linktofull) == 0xC);
    static_assert(offsetof(TSHashObject_CShaderEffect_HASHKEY_STRI, m_key) == 0x14);
    static_assert(sizeof(TSHashObject_CShaderEffect_HASHKEY_STRI) == 0x18);
    static_assert(offsetof(CShaderEffect, m_fixedFuncPassCount) == 0x18);
    static_assert(offsetof(CShaderEffect, m_colorOps) == 0x1C);
    static_assert(offsetof(CShaderEffect, m_alphaOps) == 0x24);
    static_assert(offsetof(CShaderEffect, m_vertexShaders) == 0x2C);
    static_assert(offsetof(CShaderEffect, m_pixelShaders) == 0x194);
    static_assert(sizeof(CShaderEffect) == 0x1D4);
    static_assert(offsetof(CSphereParticleEmitter, m_minRadius) == 0x234);
    static_assert(offsetof(CSphereParticleEmitter, m_maxRadius) == 0x238);
    static_assert(offsetof(CSphereParticleEmitter, m_radiusSpan) == 0x23C);
    static_assert(offsetof(CSphereParticleEmitter, m_latitude) == 0x240);
    static_assert(offsetof(CSphereParticleEmitter, m_longitude) == 0x244);
    static_assert(sizeof(CSphereParticleEmitter) == 0x248);
    static_assert(offsetof(CSplineParticleEmitter, m_ratePerUnit) == 0x234);
    static_assert(offsetof(CSplineParticleEmitter, m_start) == 0x238);
    static_assert(offsetof(CSplineParticleEmitter, m_end) == 0x23C);
    static_assert(offsetof(CSplineParticleEmitter, m_latitude) == 0x240);
    static_assert(offsetof(CSplineParticleEmitter, m_longitude) == 0x244);
    static_assert(offsetof(CSplineParticleEmitter, m_emitAtEnd) == 0x248);
    static_assert(offsetof(CSplineParticleEmitter, m_spline) == 0x24C);
    static_assert(sizeof(CSplineParticleEmitter) == 0x40C);
    static_assert(offsetof(TSLink_CStatus_STATUSENTRY, m_prevLink) == 0x0);
    static_assert(offsetof(TSLink_CStatus_STATUSENTRY, m_next) == 0x4);
    static_assert(sizeof(TSLink_CStatus_STATUSENTRY) == 0x8);
    static_assert(offsetof(TSList_CStatus_STATUSENTRY_TSGetExplicitLink_CStatus_STATUSENTRY, m_linkoffset) == 0x0);
    static_assert(offsetof(TSList_CStatus_STATUSENTRY_TSGetExplicitLink_CStatus_STATUSENTRY, m_terminator) == 0x4);
    static_assert(sizeof(TSList_CStatus_STATUSENTRY_TSGetExplicitLink_CStatus_STATUSENTRY) == 0xC);
    static_assert(sizeof(TSExplicitList_CStatus_STATUSENTRY_8) == 0xC);
    static_assert(offsetof(CStatus, vftable) == 0x0);
    static_assert(offsetof(CStatus, m_statusList) == 0x4);
    static_assert(offsetof(CStatus, m_highestSeverity) == 0x10);
    static_assert(sizeof(CStatus) == 0x14);
    static_assert(offsetof(HASHKEY_TEXTUREFILE, m_filename) == 0x0);
    static_assert(offsetof(HASHKEY_TEXTUREFILE, m_texFlags) == 0x4);
    static_assert(sizeof(HASHKEY_TEXTUREFILE) == 0xC);
    static_assert(offsetof(TSLink_CTexture, m_prevLink) == 0x0);
    static_assert(offsetof(TSLink_CTexture, m_next) == 0x4);
    static_assert(sizeof(TSLink_CTexture) == 0x8);
    static_assert(offsetof(TSHashObject_CTexture_HASHKEY_TEXTUREFILE, m_hashval) == 0x0);
    static_assert(offsetof(TSHashObject_CTexture_HASHKEY_TEXTUREFILE, m_linktoslot) == 0x4);
    static_assert(offsetof(TSHashObject_CTexture_HASHKEY_TEXTUREFILE, m_linktofull) == 0xC);
    static_assert(offsetof(TSHashObject_CTexture_HASHKEY_TEXTUREFILE, m_key) == 0x14);
    static_assert(sizeof(TSHashObject_CTexture_HASHKEY_TEXTUREFILE) == 0x20);
    static_assert(offsetof(CTexture, m_flags) == 0x28);
    static_assert(offsetof(CTexture, m_bestMip) == 0x2A);
    static_assert(offsetof(CTexture, m_alphaBits) == 0x2B);
    static_assert(offsetof(CTexture, m_status) == 0x2C);
    static_assert(offsetof(CTexture, m_asyncObject) == 0x40);
    static_assert(offsetof(CTexture, m_gxTex) == 0x44);
    static_assert(offsetof(CTexture, m_gxTexTarget) == 0x48);
    static_assert(offsetof(CTexture, m_gxWidth) == 0x4C);
    static_assert(offsetof(CTexture, m_gxHeight) == 0x4E);
    static_assert(offsetof(CTexture, m_gxTexFormat) == 0x50);
    static_assert(offsetof(CTexture, m_dataFormat) == 0x54);
    static_assert(offsetof(CTexture, m_gxTexFlags) == 0x58);
    static_assert(offsetof(CTexture, m_atlas) == 0x5C);
    static_assert(offsetof(CTexture, m_atlasBlockIndex) == 0x60);
    static_assert(offsetof(CTexture, m_link) == 0x64);
    static_assert(offsetof(CTexture, m_filename) == 0x6C);
    static_assert(sizeof(CTexture) == 0x170);
    static_assert(offsetof(CiRange, m_l) == 0x0);
    static_assert(offsetof(CiRange, m_h) == 0x4);
    static_assert(sizeof(CiRange) == 0x8);
    static_assert(offsetof(HOBJECT__, m_unused) == 0x0);
    static_assert(sizeof(HOBJECT__) == 0x4);
    static_assert(offsetof(M2Array_C2Vector, m_count) == 0x0);
    static_assert(offsetof(M2Array_C2Vector, m_offset) == 0x4);
    static_assert(sizeof(M2Array_C2Vector) == 0x8);
    static_assert(offsetof(M2Array_C3Vector, m_count) == 0x0);
    static_assert(offsetof(M2Array_C3Vector, m_offset) == 0x4);
    static_assert(sizeof(M2Array_C3Vector) == 0x8);
    static_assert(offsetof(M2Array_M2Array_C3Vector, m_count) == 0x0);
    static_assert(offsetof(M2Array_M2Array_C3Vector, m_offset) == 0x4);
    static_assert(sizeof(M2Array_M2Array_C3Vector) == 0x8);
    static_assert(offsetof(M2Array_M2Array_M2CompQuat, m_count) == 0x0);
    static_assert(offsetof(M2Array_M2Array_M2CompQuat, m_offset) == 0x4);
    static_assert(sizeof(M2Array_M2Array_M2CompQuat) == 0x8);
    static_assert(offsetof(M2Array_M2Array_M2SplineKey_C3Vector, m_count) == 0x0);
    static_assert(offsetof(M2Array_M2Array_M2SplineKey_C3Vector, m_offset) == 0x4);
    static_assert(sizeof(M2Array_M2Array_M2SplineKey_C3Vector) == 0x8);
    static_assert(offsetof(M2Array_M2Array_M2SplineKey_float, m_count) == 0x0);
    static_assert(offsetof(M2Array_M2Array_M2SplineKey_float, m_offset) == 0x4);
    static_assert(sizeof(M2Array_M2Array_M2SplineKey_float) == 0x8);
    static_assert(offsetof(M2Array_M2Array_fixed16, m_count) == 0x0);
    static_assert(offsetof(M2Array_M2Array_fixed16, m_offset) == 0x4);
    static_assert(sizeof(M2Array_M2Array_fixed16) == 0x8);
    static_assert(offsetof(M2Array_M2Array_float, m_count) == 0x0);
    static_assert(offsetof(M2Array_M2Array_float, m_offset) == 0x4);
    static_assert(sizeof(M2Array_M2Array_float) == 0x8);
    static_assert(offsetof(M2Array_M2Array_unsignedchar, m_count) == 0x0);
    static_assert(offsetof(M2Array_M2Array_unsignedchar, m_offset) == 0x4);
    static_assert(sizeof(M2Array_M2Array_unsignedchar) == 0x8);
    static_assert(offsetof(M2Array_M2Array_unsignedint, m_count) == 0x0);
    static_assert(offsetof(M2Array_M2Array_unsignedint, m_offset) == 0x4);
    static_assert(sizeof(M2Array_M2Array_unsignedint) == 0x8);
    static_assert(offsetof(M2Array_M2Array_unsignedshort, m_count) == 0x0);
    static_assert(offsetof(M2Array_M2Array_unsignedshort, m_offset) == 0x4);
    static_assert(sizeof(M2Array_M2Array_unsignedshort) == 0x8);
    static_assert(offsetof(M2Array_M2Attachment, m_count) == 0x0);
    static_assert(offsetof(M2Array_M2Attachment, m_offset) == 0x4);
    static_assert(sizeof(M2Array_M2Attachment) == 0x8);
    static_assert(offsetof(M2Array_M2Batch, m_count) == 0x0);
    static_assert(offsetof(M2Array_M2Batch, m_offset) == 0x4);
    static_assert(sizeof(M2Array_M2Batch) == 0x8);
    static_assert(offsetof(M2Array_M2Camera, m_count) == 0x0);
    static_assert(offsetof(M2Array_M2Camera, m_offset) == 0x4);
    static_assert(sizeof(M2Array_M2Camera) == 0x8);
    static_assert(offsetof(M2Array_M2Color, m_count) == 0x0);
    static_assert(offsetof(M2Array_M2Color, m_offset) == 0x4);
    static_assert(sizeof(M2Array_M2Color) == 0x8);
    static_assert(offsetof(M2Array_M2CompBone, m_count) == 0x0);
    static_assert(offsetof(M2Array_M2CompBone, m_offset) == 0x4);
    static_assert(sizeof(M2Array_M2CompBone) == 0x8);
    static_assert(offsetof(M2Array_M2Event, m_count) == 0x0);
    static_assert(offsetof(M2Array_M2Event, m_offset) == 0x4);
    static_assert(sizeof(M2Array_M2Event) == 0x8);
    static_assert(offsetof(M2Array_M2Light, m_count) == 0x0);
    static_assert(offsetof(M2Array_M2Light, m_offset) == 0x4);
    static_assert(sizeof(M2Array_M2Light) == 0x8);
    static_assert(offsetof(M2Array_M2Loop, m_count) == 0x0);
    static_assert(offsetof(M2Array_M2Loop, m_offset) == 0x4);
    static_assert(sizeof(M2Array_M2Loop) == 0x8);
    static_assert(offsetof(M2Array_M2Material, m_count) == 0x0);
    static_assert(offsetof(M2Array_M2Material, m_offset) == 0x4);
    static_assert(sizeof(M2Array_M2Material) == 0x8);
    static_assert(offsetof(M2Array_M2Particle, m_count) == 0x0);
    static_assert(offsetof(M2Array_M2Particle, m_offset) == 0x4);
    static_assert(sizeof(M2Array_M2Particle) == 0x8);
    static_assert(offsetof(M2Array_M2Ribbon, m_count) == 0x0);
    static_assert(offsetof(M2Array_M2Ribbon, m_offset) == 0x4);
    static_assert(sizeof(M2Array_M2Ribbon) == 0x8);
    static_assert(offsetof(M2Array_M2Sequence, m_count) == 0x0);
    static_assert(offsetof(M2Array_M2Sequence, m_offset) == 0x4);
    static_assert(sizeof(M2Array_M2Sequence) == 0x8);
    static_assert(offsetof(M2Array_M2SkinSection, m_count) == 0x0);
    static_assert(offsetof(M2Array_M2SkinSection, m_offset) == 0x4);
    static_assert(sizeof(M2Array_M2SkinSection) == 0x8);
    static_assert(offsetof(M2Array_M2SplineKey_C3Vector, m_count) == 0x0);
    static_assert(offsetof(M2Array_M2SplineKey_C3Vector, m_offset) == 0x4);
    static_assert(sizeof(M2Array_M2SplineKey_C3Vector) == 0x8);
    static_assert(offsetof(M2Array_M2SplineKey_float, m_count) == 0x0);
    static_assert(offsetof(M2Array_M2SplineKey_float, m_offset) == 0x4);
    static_assert(sizeof(M2Array_M2SplineKey_float) == 0x8);
    static_assert(offsetof(M2Array_M2Texture, m_count) == 0x0);
    static_assert(offsetof(M2Array_M2Texture, m_offset) == 0x4);
    static_assert(sizeof(M2Array_M2Texture) == 0x8);
    static_assert(offsetof(M2Array_M2TextureTransform, m_count) == 0x0);
    static_assert(offsetof(M2Array_M2TextureTransform, m_offset) == 0x4);
    static_assert(sizeof(M2Array_M2TextureTransform) == 0x8);
    static_assert(offsetof(M2Array_M2TextureWeight, m_count) == 0x0);
    static_assert(offsetof(M2Array_M2TextureWeight, m_offset) == 0x4);
    static_assert(sizeof(M2Array_M2TextureWeight) == 0x8);
    static_assert(offsetof(M2Array_M2Vertex, m_count) == 0x0);
    static_assert(offsetof(M2Array_M2Vertex, m_offset) == 0x4);
    static_assert(sizeof(M2Array_M2Vertex) == 0x8);
    static_assert(offsetof(M2Array_char, m_count) == 0x0);
    static_assert(offsetof(M2Array_char, m_offset) == 0x4);
    static_assert(sizeof(M2Array_char) == 0x8);
    static_assert(offsetof(M2Array_fixed16, m_count) == 0x0);
    static_assert(offsetof(M2Array_fixed16, m_offset) == 0x4);
    static_assert(sizeof(M2Array_fixed16) == 0x8);
    static_assert(offsetof(M2Array_float, m_count) == 0x0);
    static_assert(offsetof(M2Array_float, m_offset) == 0x4);
    static_assert(sizeof(M2Array_float) == 0x8);
    static_assert(offsetof(M2Array_ubyte4, m_count) == 0x0);
    static_assert(offsetof(M2Array_ubyte4, m_offset) == 0x4);
    static_assert(sizeof(M2Array_ubyte4) == 0x8);
    static_assert(offsetof(M2Array_unsignedchar, m_count) == 0x0);
    static_assert(offsetof(M2Array_unsignedchar, m_offset) == 0x4);
    static_assert(sizeof(M2Array_unsignedchar) == 0x8);
    static_assert(offsetof(M2Array_unsignedint, m_count) == 0x0);
    static_assert(offsetof(M2Array_unsignedint, m_offset) == 0x4);
    static_assert(sizeof(M2Array_unsignedint) == 0x8);
    static_assert(offsetof(M2Array_unsignedshort, m_count) == 0x0);
    static_assert(offsetof(M2Array_unsignedshort, m_offset) == 0x4);
    static_assert(sizeof(M2Array_unsignedshort) == 0x8);
    static_assert(offsetof(M2Batch, m_flags) == 0x0);
    static_assert(offsetof(M2Batch, m_priorityPlane) == 0x1);
    static_assert(offsetof(M2Batch, m_shader) == 0x2);
    static_assert(offsetof(M2Batch, m_skinSectionIndex) == 0x4);
    static_assert(offsetof(M2Batch, m_geosetIndex) == 0x6);
    static_assert(offsetof(M2Batch, m_colorIndex) == 0x8);
    static_assert(offsetof(M2Batch, m_materialIndex) == 0xA);
    static_assert(offsetof(M2Batch, m_materialLayer) == 0xC);
    static_assert(offsetof(M2Batch, m_textureCount) == 0xE);
    static_assert(offsetof(M2Batch, m_textureComboIndex) == 0x10);
    static_assert(offsetof(M2Batch, m_textureCoordComboIndex) == 0x12);
    static_assert(offsetof(M2Batch, m_textureWeightComboIndex) == 0x14);
    static_assert(offsetof(M2Batch, m_textureTransformComboIndex) == 0x16);
    static_assert(sizeof(M2Batch) == 0x18);
    static_assert(offsetof(M2BatchRange, m_first) == 0x0);
    static_assert(offsetof(M2BatchRange, m_last) == 0x4);
    static_assert(sizeof(M2BatchRange) == 0x8);
    static_assert(offsetof(M2Bounds, m_extent) == 0x0);
    static_assert(offsetof(M2Bounds, m_radius) == 0x18);
    static_assert(sizeof(M2Bounds) == 0x1C);
    static_assert(offsetof(M2TrackBase, m_trackType) == 0x0);
    static_assert(offsetof(M2TrackBase, m_loopIndex) == 0x2);
    static_assert(offsetof(M2TrackBase, m_sequenceTimes) == 0x4);
    static_assert(sizeof(M2TrackBase) == 0xC);
    static_assert(offsetof(M2Track_M2SplineKey_C3Vector, m_sequenceKeys) == 0xC);
    static_assert(sizeof(M2Track_M2SplineKey_C3Vector) == 0x14);
    static_assert(offsetof(M2Track_M2SplineKey_float, m_sequenceKeys) == 0xC);
    static_assert(sizeof(M2Track_M2SplineKey_float) == 0x14);
    static_assert(offsetof(M2Camera, m_type) == 0x0);
    static_assert(offsetof(M2Camera, m_fieldOfView) == 0x4);
    static_assert(offsetof(M2Camera, m_farClip) == 0x8);
    static_assert(offsetof(M2Camera, m_nearClip) == 0xC);
    static_assert(offsetof(M2Camera, m_positions) == 0x10);
    static_assert(offsetof(M2Camera, m_positionBase) == 0x24);
    static_assert(offsetof(M2Camera, m_targetPositions) == 0x30);
    static_assert(offsetof(M2Camera, m_targetPositionBase) == 0x44);
    static_assert(offsetof(M2Camera, m_roll) == 0x50);
    static_assert(sizeof(M2Camera) == 0x64);
    static_assert(offsetof(M2Track_C3Vector, m_sequenceKeys) == 0xC);
    static_assert(sizeof(M2Track_C3Vector) == 0x14);
    static_assert(offsetof(M2Track_fixed16, m_sequenceKeys) == 0xC);
    static_assert(sizeof(M2Track_fixed16) == 0x14);
    static_assert(offsetof(M2Color, m_color) == 0x0);
    static_assert(offsetof(M2Color, m_alpha) == 0x14);
    static_assert(sizeof(M2Color) == 0x28);
    static_assert(offsetof(M2Track_M2CompQuat, m_sequenceKeys) == 0xC);
    static_assert(sizeof(M2Track_M2CompQuat) == 0x14);
    static_assert(offsetof(M2CompBone, m_boneId) == 0x0);
    static_assert(offsetof(M2CompBone, m_flags) == 0x4);
    static_assert(offsetof(M2CompBone, m_parentIndex) == 0x8);
    static_assert(offsetof(M2CompBone, m_uDistToParent) == 0xA);
    static_assert(offsetof(M2CompBone, m_boneNameCRC) == 0xC);
    static_assert(offsetof(M2CompBone, m_translationTrack) == 0x10);
    static_assert(offsetof(M2CompBone, m_rotationTrack) == 0x24);
    static_assert(offsetof(M2CompBone, m_scaleTrack) == 0x38);
    static_assert(offsetof(M2CompBone, m_pivot) == 0x4C);
    static_assert(sizeof(M2CompBone) == 0x58);
    static_assert(offsetof(M2Data, m_magic) == 0x0);
    static_assert(offsetof(M2Data, m_version) == 0x4);
    static_assert(offsetof(M2Data, m_name) == 0x8);
    static_assert(offsetof(M2Data, m_flags) == 0x10);
    static_assert(offsetof(M2Data, m_loops) == 0x14);
    static_assert(offsetof(M2Data, m_sequences) == 0x1C);
    static_assert(offsetof(M2Data, m_sequenceIdxHashById) == 0x24);
    static_assert(offsetof(M2Data, m_bones) == 0x2C);
    static_assert(offsetof(M2Data, m_boneIndicesById) == 0x34);
    static_assert(offsetof(M2Data, m_vertices) == 0x3C);
    static_assert(offsetof(M2Data, m_numSkinProfiles) == 0x44);
    static_assert(offsetof(M2Data, m_colors) == 0x48);
    static_assert(offsetof(M2Data, m_textures) == 0x50);
    static_assert(offsetof(M2Data, m_textureWeights) == 0x58);
    static_assert(offsetof(M2Data, m_textureTransforms) == 0x60);
    static_assert(offsetof(M2Data, m_textureIndicesById) == 0x68);
    static_assert(offsetof(M2Data, m_materials) == 0x70);
    static_assert(offsetof(M2Data, m_boneCombos) == 0x78);
    static_assert(offsetof(M2Data, m_textureCombos) == 0x80);
    static_assert(offsetof(M2Data, m_textureCoordCombos) == 0x88);
    static_assert(offsetof(M2Data, m_textureWeightCombos) == 0x90);
    static_assert(offsetof(M2Data, m_textureTransformCombos) == 0x98);
    static_assert(offsetof(M2Data, m_bounds) == 0xA0);
    static_assert(offsetof(M2Data, m_collisionBounds) == 0xBC);
    static_assert(offsetof(M2Data, m_collisionIndices) == 0xD8);
    static_assert(offsetof(M2Data, m_collisionPositions) == 0xE0);
    static_assert(offsetof(M2Data, m_collisionFaceNormals) == 0xE8);
    static_assert(offsetof(M2Data, m_attachments) == 0xF0);
    static_assert(offsetof(M2Data, m_attachmentIndicesById) == 0xF8);
    static_assert(offsetof(M2Data, m_events) == 0x100);
    static_assert(offsetof(M2Data, m_lights) == 0x108);
    static_assert(offsetof(M2Data, m_cameras) == 0x110);
    static_assert(offsetof(M2Data, m_cameraIndicesById) == 0x118);
    static_assert(offsetof(M2Data, m_ribbons) == 0x120);
    static_assert(offsetof(M2Data, m_particles) == 0x128);
    static_assert(offsetof(M2Data, m_textureCombinerCombos) == 0x130);
    static_assert(sizeof(M2Data) == 0x138);
    static_assert(offsetof(M2Element, m_index) == 0x18);
    static_assert(offsetof(M2Element, m_emitter) == 0x18);
    static_assert(offsetof(M2Element, m_type) == 0x0);
    static_assert(offsetof(M2Element, m_model) == 0x4);
    static_assert(offsetof(M2Element, m_flags) == 0x8);
    static_assert(offsetof(M2Element, m_alpha) == 0xC);
    static_assert(offsetof(M2Element, m_sortDepth) == 0x10);
    static_assert(offsetof(M2Element, m_depth) == 0x14);
    static_assert(offsetof(M2Element, m_count) == 0x1C);
    static_assert(offsetof(M2Element, m_doodadKey) == 0x20);
    static_assert(offsetof(M2Element, m_priorityPlane) == 0x24);
    static_assert(offsetof(M2Element, m_batch) == 0x28);
    static_assert(offsetof(M2Element, m_skinSection) == 0x2C);
    static_assert(offsetof(M2Element, m_effect) == 0x30);
    static_assert(offsetof(M2Element, m_vertexPermute) == 0x34);
    static_assert(offsetof(M2Element, m_pixelPermute) == 0x38);
    static_assert(offsetof(M2Element, m_shadowValue) == 0x3C);
    static_assert(offsetof(M2Element, m_sortKey) == 0x40);
    static_assert(sizeof(M2Element) == 0x44);
    static_assert(offsetof(M2Track_float, m_sequenceKeys) == 0xC);
    static_assert(sizeof(M2Track_float) == 0x14);
    static_assert(offsetof(M2Track_unsignedchar, m_sequenceKeys) == 0xC);
    static_assert(sizeof(M2Track_unsignedchar) == 0x14);
    static_assert(offsetof(M2Light, m_type) == 0x0);
    static_assert(offsetof(M2Light, m_bone) == 0x2);
    static_assert(offsetof(M2Light, m_position) == 0x4);
    static_assert(offsetof(M2Light, m_ambientColor) == 0x10);
    static_assert(offsetof(M2Light, m_ambientIntensity) == 0x24);
    static_assert(offsetof(M2Light, m_diffuseColor) == 0x38);
    static_assert(offsetof(M2Light, m_diffuseIntensity) == 0x4C);
    static_assert(offsetof(M2Light, m_attenuationStart) == 0x60);
    static_assert(offsetof(M2Light, m_attenuationEnd) == 0x74);
    static_assert(offsetof(M2Light, m_visibility) == 0x88);
    static_assert(sizeof(M2Light) == 0x9C);
    static_assert(offsetof(M2Loop, m_length) == 0x0);
    static_assert(sizeof(M2Loop) == 0x4);
    static_assert(offsetof(M2ModelBoneSeq, m_currentTime) == 0x0);
    static_assert(offsetof(M2ModelBoneSeq, m_animIndex) == 0x4);
    static_assert(offsetof(M2ModelBoneSeq, m_sourceBoneIndex) == 0x6);
    static_assert(offsetof(M2ModelBoneSeq, m_sequenceIndex) == 0x8);
    static_assert(offsetof(M2ModelBoneSeq, m_finished) == 0xA);
    static_assert(offsetof(M2ModelBoneSeq, m_pickRandomVariation) == 0xB);
    static_assert(offsetof(M2ModelBoneSeq, m_startTime) == 0xC);
    static_assert(offsetof(M2ModelBoneSeq, m_endTime) == 0x10);
    static_assert(offsetof(M2ModelBoneSeq, m_speed) == 0x14);
    static_assert(offsetof(M2ModelBoneSeq, m_invSpeed) == 0x18);
    static_assert(offsetof(M2ModelBoneSeq, m_startOffset) == 0x1C);
    static_assert(offsetof(M2ModelBoneSeq, m_repeatCount) == 0x20);
    static_assert(sizeof(M2ModelBoneSeq) == 0x24);
    static_assert(offsetof(M2ModelTrack_C3Vector, m_currentKey) == 0x0);
    static_assert(offsetof(M2ModelTrack_C3Vector, m_secondaryKey) == 0x4);
    static_assert(offsetof(M2ModelTrack_C3Vector, m_currentValue) == 0x8);
    static_assert(sizeof(M2ModelTrack_C3Vector) == 0x14);
    static_assert(offsetof(M2ModelTrack_C4Quaternion, m_currentKey) == 0x0);
    static_assert(offsetof(M2ModelTrack_C4Quaternion, m_secondaryKey) == 0x4);
    static_assert(offsetof(M2ModelTrack_C4Quaternion, m_currentValue) == 0x8);
    static_assert(sizeof(M2ModelTrack_C4Quaternion) == 0x18);
    static_assert(offsetof(M2ModelBone, m_translation) == 0x0);
    static_assert(offsetof(M2ModelBone, m_rotation) == 0x14);
    static_assert(offsetof(M2ModelBone, m_scale) == 0x2C);
    static_assert(offsetof(M2ModelBone, m_sequence) == 0x40);
    static_assert(offsetof(M2ModelBone, m_secondarySequence) == 0x64);
    static_assert(offsetof(M2ModelBone, m_proceduralTransform) == 0x88);
    static_assert(offsetof(M2ModelBone, m_flags) == 0x8C);
    static_assert(offsetof(M2ModelBone, m_sequenceId) == 0x90);
    static_assert(offsetof(M2ModelBone, m_variationIndex) == 0x94);
    static_assert(offsetof(M2ModelBone, m_animListNext) == 0x96);
    static_assert(offsetof(M2ModelBone, m_animListPrev) == 0x98);
    static_assert(offsetof(M2ModelBone, m_blendEndTime) == 0x9C);
    static_assert(offsetof(M2ModelBone, m_invBlendDuration) == 0xA0);
    static_assert(offsetof(M2ModelBone, m_blendWeightMax) == 0xA4);
    static_assert(offsetof(M2ModelBone, m_blendFactor) == 0xA8);
    static_assert(sizeof(M2ModelBone) == 0xAC);
    static_assert(offsetof(M2ModelTrack_float, m_currentKey) == 0x0);
    static_assert(offsetof(M2ModelTrack_float, m_secondaryKey) == 0x4);
    static_assert(offsetof(M2ModelTrack_float, m_currentValue) == 0x8);
    static_assert(sizeof(M2ModelTrack_float) == 0xC);
    static_assert(offsetof(M2ModelCamera, m_positionTrack) == 0x0);
    static_assert(offsetof(M2ModelCamera, m_targetTrack) == 0x14);
    static_assert(offsetof(M2ModelCamera, m_rollTrack) == 0x28);
    static_assert(offsetof(M2ModelCamera, m_camera) == 0x34);
    static_assert(sizeof(M2ModelCamera) == 0x38);
    static_assert(offsetof(M2ModelColor, m_colorTrack) == 0x0);
    static_assert(offsetof(M2ModelColor, m_alphaTrack) == 0x14);
    static_assert(sizeof(M2ModelColor) == 0x20);
    static_assert(offsetof(M2ModelTrack_unsignedchar, m_currentKey) == 0x0);
    static_assert(offsetof(M2ModelTrack_unsignedchar, m_secondaryKey) == 0x4);
    static_assert(offsetof(M2ModelTrack_unsignedchar, m_currentValue) == 0x8);
    static_assert(sizeof(M2ModelTrack_unsignedchar) == 0xC);
    static_assert(offsetof(M2ModelLight, m_ambientColorTrack) == 0x0);
    static_assert(offsetof(M2ModelLight, m_ambientIntensityTrack) == 0x14);
    static_assert(offsetof(M2ModelLight, m_diffuseColorTrack) == 0x20);
    static_assert(offsetof(M2ModelLight, m_diffuseIntensityTrack) == 0x34);
    static_assert(offsetof(M2ModelLight, m_attenuationStartTrack) == 0x40);
    static_assert(offsetof(M2ModelLight, m_attenuationEndTrack) == 0x4C);
    static_assert(offsetof(M2ModelLight, m_visibilityTrack) == 0x58);
    static_assert(offsetof(M2ModelLight, m_enabled) == 0x64);
    static_assert(offsetof(M2ModelLight, m_light) == 0x68);
    static_assert(sizeof(M2ModelLight) == 0xD4);
    static_assert(offsetof(M2ModelOptGeo, m_batches) == 0x0);
    static_assert(offsetof(M2ModelOptGeo, m_batchCount) == 0x4);
    static_assert(offsetof(M2ModelOptGeo, m_skinSections) == 0x8);
    static_assert(offsetof(M2ModelOptGeo, m_skinSectionCount) == 0xC);
    static_assert(offsetof(M2ModelOptGeo, m_batchRanges) == 0x10);
    static_assert(offsetof(M2ModelOptGeo, m_indexPool) == 0x14);
    static_assert(offsetof(M2ModelOptGeo, m_indexBuf) == 0x18);
    static_assert(offsetof(M2ModelOptGeo, m_effects) == 0x1C);
    static_assert(sizeof(M2ModelOptGeo) == 0x20);
    static_assert(offsetof(M2ModelParticle, m_speedTrack) == 0x0);
    static_assert(offsetof(M2ModelParticle, m_variationTrack) == 0xC);
    static_assert(offsetof(M2ModelParticle, m_latitudeTrack) == 0x18);
    static_assert(offsetof(M2ModelParticle, m_longitudeTrack) == 0x24);
    static_assert(offsetof(M2ModelParticle, m_gravityTrack) == 0x30);
    static_assert(offsetof(M2ModelParticle, m_lifeTrack) == 0x3C);
    static_assert(offsetof(M2ModelParticle, m_emissionRateTrack) == 0x48);
    static_assert(offsetof(M2ModelParticle, m_widthTrack) == 0x54);
    static_assert(offsetof(M2ModelParticle, m_lengthTrack) == 0x60);
    static_assert(offsetof(M2ModelParticle, m_zsourceTrack) == 0x6C);
    static_assert(offsetof(M2ModelParticle, m_visibilityTrack) == 0x78);
    static_assert(offsetof(M2ModelParticle, m_emitting) == 0x84);
    static_assert(offsetof(M2ModelParticle, m_active) == 0x85);
    static_assert(offsetof(M2ModelParticle, m_burstFired) == 0x86);
    static_assert(offsetof(M2ModelParticle, unused_0087) == 0x87);
    static_assert(sizeof(M2ModelParticle) == 0x88);
    static_assert(offsetof(M2ModelTrack_unsignedshort, m_currentKey) == 0x0);
    static_assert(offsetof(M2ModelTrack_unsignedshort, m_secondaryKey) == 0x4);
    static_assert(offsetof(M2ModelTrack_unsignedshort, m_currentValue) == 0x8);
    static_assert(sizeof(M2ModelTrack_unsignedshort) == 0xC);
    static_assert(offsetof(M2ModelRibbon, m_colorTrack) == 0x0);
    static_assert(offsetof(M2ModelRibbon, m_alphaTrack) == 0x14);
    static_assert(offsetof(M2ModelRibbon, m_heightAboveTrack) == 0x20);
    static_assert(offsetof(M2ModelRibbon, m_heightBelowTrack) == 0x2C);
    static_assert(offsetof(M2ModelRibbon, m_textureSlotTrack) == 0x38);
    static_assert(offsetof(M2ModelRibbon, m_visibilityTrack) == 0x44);
    static_assert(sizeof(M2ModelRibbon) == 0x50);
    static_assert(offsetof(M2ModelTextureTransform, m_translation) == 0x0);
    static_assert(offsetof(M2ModelTextureTransform, m_rotation) == 0x14);
    static_assert(offsetof(M2ModelTextureTransform, m_scaling) == 0x2C);
    static_assert(sizeof(M2ModelTextureTransform) == 0x40);
    static_assert(offsetof(M2PartTrack_C2Vector, m_times) == 0x0);
    static_assert(offsetof(M2PartTrack_C2Vector, m_values) == 0x8);
    static_assert(sizeof(M2PartTrack_C2Vector) == 0x10);
    static_assert(offsetof(M2PartTrack_C3Vector, m_times) == 0x0);
    static_assert(offsetof(M2PartTrack_C3Vector, m_values) == 0x8);
    static_assert(sizeof(M2PartTrack_C3Vector) == 0x10);
    static_assert(offsetof(M2PartTrack_fixed16, m_times) == 0x0);
    static_assert(offsetof(M2PartTrack_fixed16, m_values) == 0x8);
    static_assert(sizeof(M2PartTrack_fixed16) == 0x10);
    static_assert(offsetof(M2PartTrack_unsignedshort, m_times) == 0x0);
    static_assert(offsetof(M2PartTrack_unsignedshort, m_values) == 0x8);
    static_assert(sizeof(M2PartTrack_unsignedshort) == 0x10);
    static_assert(offsetof(M2Particle, m_particleId) == 0x0);
    static_assert(offsetof(M2Particle, m_flags) == 0x4);
    static_assert(offsetof(M2Particle, m_position) == 0x8);
    static_assert(offsetof(M2Particle, m_boneIndex) == 0x14);
    static_assert(offsetof(M2Particle, m_textureIndex) == 0x16);
    static_assert(offsetof(M2Particle, m_geometryMdl) == 0x18);
    static_assert(offsetof(M2Particle, m_recursionMdl) == 0x20);
    static_assert(offsetof(M2Particle, m_blendMode) == 0x28);
    static_assert(offsetof(M2Particle, m_emitterType) == 0x29);
    static_assert(offsetof(M2Particle, m_colorIndex) == 0x2A);
    static_assert(offsetof(M2Particle, unused_002C) == 0x2C);
    static_assert(offsetof(M2Particle, m_priorityPlane) == 0x2E);
    static_assert(offsetof(M2Particle, m_rows) == 0x30);
    static_assert(offsetof(M2Particle, m_cols) == 0x32);
    static_assert(offsetof(M2Particle, m_speedTrack) == 0x34);
    static_assert(offsetof(M2Particle, m_variationTrack) == 0x48);
    static_assert(offsetof(M2Particle, m_latitudeTrack) == 0x5C);
    static_assert(offsetof(M2Particle, m_longitudeTrack) == 0x70);
    static_assert(offsetof(M2Particle, m_gravityTrack) == 0x84);
    static_assert(offsetof(M2Particle, m_lifeTrack) == 0x98);
    static_assert(offsetof(M2Particle, m_lifeVariation) == 0xAC);
    static_assert(offsetof(M2Particle, m_emissionRateTrack) == 0xB0);
    static_assert(offsetof(M2Particle, m_emissionRateVariation) == 0xC4);
    static_assert(offsetof(M2Particle, m_widthTrack) == 0xC8);
    static_assert(offsetof(M2Particle, m_lengthTrack) == 0xDC);
    static_assert(offsetof(M2Particle, m_zsourceTrack) == 0xF0);
    static_assert(offsetof(M2Particle, m_colorTrack) == 0x104);
    static_assert(offsetof(M2Particle, m_alphaTrack) == 0x114);
    static_assert(offsetof(M2Particle, m_scaleTrack) == 0x124);
    static_assert(offsetof(M2Particle, m_scaleVariation) == 0x134);
    static_assert(offsetof(M2Particle, m_headCellTrack) == 0x13C);
    static_assert(offsetof(M2Particle, m_tailCellTrack) == 0x14C);
    static_assert(offsetof(M2Particle, m_tailLength) == 0x15C);
    static_assert(offsetof(M2Particle, m_twinkleFPS) == 0x160);
    static_assert(offsetof(M2Particle, m_twinkleOnOff) == 0x164);
    static_assert(offsetof(M2Particle, m_twinkleScale) == 0x168);
    static_assert(offsetof(M2Particle, m_ivelScale) == 0x170);
    static_assert(offsetof(M2Particle, m_drag) == 0x174);
    static_assert(offsetof(M2Particle, m_initialSpin) == 0x178);
    static_assert(offsetof(M2Particle, m_initialSpinVariation) == 0x17C);
    static_assert(offsetof(M2Particle, m_spin) == 0x180);
    static_assert(offsetof(M2Particle, m_spinVariation) == 0x184);
    static_assert(offsetof(M2Particle, m_tumble) == 0x188);
    static_assert(offsetof(M2Particle, m_windVector) == 0x1A0);
    static_assert(offsetof(M2Particle, m_windTime) == 0x1AC);
    static_assert(offsetof(M2Particle, m_followSpeed1) == 0x1B0);
    static_assert(offsetof(M2Particle, m_followScale1) == 0x1B4);
    static_assert(offsetof(M2Particle, m_followSpeed2) == 0x1B8);
    static_assert(offsetof(M2Particle, m_followScale2) == 0x1BC);
    static_assert(offsetof(M2Particle, m_spline) == 0x1C0);
    static_assert(offsetof(M2Particle, m_visibilityTrack) == 0x1C8);
    static_assert(sizeof(M2Particle) == 0x1DC);
    static_assert(offsetof(M2Track_unsignedshort, m_sequenceKeys) == 0xC);
    static_assert(sizeof(M2Track_unsignedshort) == 0x14);
    static_assert(offsetof(M2Ribbon, m_ribbonId) == 0x0);
    static_assert(offsetof(M2Ribbon, m_boneIndex) == 0x4);
    static_assert(offsetof(M2Ribbon, unused_0006) == 0x6);
    static_assert(offsetof(M2Ribbon, m_position) == 0x8);
    static_assert(offsetof(M2Ribbon, m_textureIndices) == 0x14);
    static_assert(offsetof(M2Ribbon, m_materialIndices) == 0x1C);
    static_assert(offsetof(M2Ribbon, m_colorTrack) == 0x24);
    static_assert(offsetof(M2Ribbon, m_alphaTrack) == 0x38);
    static_assert(offsetof(M2Ribbon, m_heightAboveTrack) == 0x4C);
    static_assert(offsetof(M2Ribbon, m_heightBelowTrack) == 0x60);
    static_assert(offsetof(M2Ribbon, m_edgesPerSecond) == 0x74);
    static_assert(offsetof(M2Ribbon, m_edgeLifetime) == 0x78);
    static_assert(offsetof(M2Ribbon, m_gravity) == 0x7C);
    static_assert(offsetof(M2Ribbon, m_textureRows) == 0x80);
    static_assert(offsetof(M2Ribbon, m_textureCols) == 0x82);
    static_assert(offsetof(M2Ribbon, m_textureSlotTrack) == 0x84);
    static_assert(offsetof(M2Ribbon, m_visibilityTrack) == 0x98);
    static_assert(offsetof(M2Ribbon, m_priorityPlane) == 0xAC);
    static_assert(offsetof(M2Ribbon, unused_00AE) == 0xAE);
    static_assert(sizeof(M2Ribbon) == 0xB0);
    static_assert(offsetof(M2Sequence, m_id) == 0x0);
    static_assert(offsetof(M2Sequence, m_variationIndex) == 0x2);
    static_assert(offsetof(M2Sequence, m_duration) == 0x4);
    static_assert(offsetof(M2Sequence, m_moveSpeed) == 0x8);
    static_assert(offsetof(M2Sequence, m_flags) == 0xC);
    static_assert(offsetof(M2Sequence, m_frequency) == 0x10);
    static_assert(offsetof(M2Sequence, m_replay) == 0x14);
    static_assert(offsetof(M2Sequence, m_blendTime) == 0x1C);
    static_assert(offsetof(M2Sequence, m_bounds) == 0x20);
    static_assert(offsetof(M2Sequence, m_variationNext) == 0x3C);
    static_assert(offsetof(M2Sequence, m_aliasNext) == 0x3E);
    static_assert(sizeof(M2Sequence) == 0x40);
    static_assert(offsetof(M2SkinProfile, m_magic) == 0x0);
    static_assert(offsetof(M2SkinProfile, m_vertices) == 0x4);
    static_assert(offsetof(M2SkinProfile, m_indices) == 0xC);
    static_assert(offsetof(M2SkinProfile, m_bones) == 0x14);
    static_assert(offsetof(M2SkinProfile, m_skinSections) == 0x1C);
    static_assert(offsetof(M2SkinProfile, m_batches) == 0x24);
    static_assert(offsetof(M2SkinProfile, m_boneCountMax) == 0x2C);
    static_assert(sizeof(M2SkinProfile) == 0x30);
    static_assert(offsetof(M2SkinSection, m_skinSectionId) == 0x0);
    static_assert(offsetof(M2SkinSection, m_vertexStart) == 0x4);
    static_assert(offsetof(M2SkinSection, m_vertexCount) == 0x6);
    static_assert(offsetof(M2SkinSection, m_indexStart) == 0x8);
    static_assert(offsetof(M2SkinSection, m_indexCount) == 0xA);
    static_assert(offsetof(M2SkinSection, m_boneCount) == 0xC);
    static_assert(offsetof(M2SkinSection, m_boneComboIndex) == 0xE);
    static_assert(offsetof(M2SkinSection, m_boneInfluences) == 0x10);
    static_assert(offsetof(M2SkinSection, m_centerBoneIndex) == 0x12);
    static_assert(offsetof(M2SkinSection, m_centerPosition) == 0x14);
    static_assert(offsetof(M2SkinSection, m_sortCenterPosition) == 0x20);
    static_assert(offsetof(M2SkinSection, m_sortRadius) == 0x2C);
    static_assert(sizeof(M2SkinSection) == 0x30);
    static_assert(offsetof(M2SplineKey_C3Vector, m_value) == 0x0);
    static_assert(offsetof(M2SplineKey_C3Vector, m_inTan) == 0xC);
    static_assert(offsetof(M2SplineKey_C3Vector, m_outTan) == 0x18);
    static_assert(sizeof(M2SplineKey_C3Vector) == 0x24);
    static_assert(offsetof(M2SplineKey_float, m_value) == 0x0);
    static_assert(offsetof(M2SplineKey_float, m_inTan) == 0x4);
    static_assert(offsetof(M2SplineKey_float, m_outTan) == 0x8);
    static_assert(sizeof(M2SplineKey_float) == 0xC);
    static_assert(offsetof(M2Texture, m_type) == 0x0);
    static_assert(offsetof(M2Texture, m_flags) == 0x4);
    static_assert(offsetof(M2Texture, m_filename) == 0x8);
    static_assert(sizeof(M2Texture) == 0x10);
    static_assert(offsetof(M2TextureWeight, m_weight) == 0x0);
    static_assert(sizeof(M2TextureWeight) == 0x14);
    static_assert(offsetof(ubyte4, b) == 0x0);
    static_assert(sizeof(ubyte4) == 0x4);
    static_assert(offsetof(M2Vertex, m_position) == 0x0);
    static_assert(offsetof(M2Vertex, m_weights) == 0xC);
    static_assert(offsetof(M2Vertex, m_indices) == 0x10);
    static_assert(offsetof(M2Vertex, m_normal) == 0x14);
    static_assert(offsetof(M2Vertex, m_texcoord) == 0x20);
    static_assert(sizeof(M2Vertex) == 0x30);
    static_assert(offsetof(M2VertexPNT2, m_position) == 0x0);
    static_assert(offsetof(M2VertexPNT2, m_normal) == 0xC);
    static_assert(offsetof(M2VertexPNT2, m_texcoord) == 0x18);
    static_assert(sizeof(M2VertexPNT2) == 0x28);
    static_assert(offsetof(SArchive, m_type) == 0x0);
    static_assert(offsetof(SArchive, m_archive) == 0x4);
    static_assert(sizeof(SArchive) == 0x8);
    static_assert(offsetof(SFileImpl, m_type) == 0x0);
    static_assert(offsetof(SFileImpl, m_stream) == 0x4);
    static_assert(offsetof(SFileImpl, m_archive) == 0x8);
    static_assert(offsetof(SFileImpl, m_name) == 0xC);
    static_assert(offsetof(SFileImpl, m_actualName) == 0x10);
    static_assert(offsetof(SFileImpl, m_size) == 0x14);
    static_assert(offsetof(SFileImpl, m_data) == 0x18);
    static_assert(offsetof(SFileImpl, m_position) == 0x1C);
    static_assert(offsetof(SFileImpl, m_file) == 0x20);
    static_assert(offsetof(SFileImpl, unused_0024) == 0x24);
    static_assert(offsetof(SFileImpl, unused_0028) == 0x28);
    static_assert(offsetof(SFileImpl, m_lock) == 0x2C);
    static_assert(sizeof(SFileImpl) == 0x30);
    static_assert(sizeof(TSGetLink_CM2SequenceLoad) == 0x1);
    static_assert(sizeof(TSGetLink_CM2SequencePlayBack) == 0x1);
    static_assert(offsetof(VertexBufDesc, attribs) == 0x0);
    static_assert(offsetof(VertexBufDesc, attribCount) == 0x4);
    static_assert(offsetof(VertexBufDesc, size) == 0x8);
    static_assert(offsetof(VertexBufDesc, mask) == 0xC);
    static_assert(sizeof(VertexBufDesc) == 0x10);
    static_assert(sizeof(__std_type_info_data) == 0x8);
    static_assert(offsetof(type_info, vftable) == 0x0);
    static_assert(sizeof(type_info) == 0xC);

    /// The address of a temporary, alive to the end of the full expression (a call on a value).
    template <class T>
    inline T* TemporaryAddress(T&& value) { return &value; }
}
#pragma clang diagnostic pop
#pragma pack(pop)
