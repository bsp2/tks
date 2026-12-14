// ----
// ---- file   : minnie.h
// ---- author : Bastian Spiegel <bs@tkscript.de>
// ---- legal  : Distributed under terms of the MIT license (https://opensource.org/licenses/MIT)
// ----          Copyright 2014-2026 by bsp
// ----
// ----          Permission is hereby granted, free of charge, to any person obtaining a copy of this software and
// ----          associated documentation files (the "Software"), to deal in the Software without restriction, including
// ----          without limitation the rights to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// ----          copies of the Software, and to permit persons to whom the Software is furnished to do so, subject to
// ----          the following conditions:
// ----
// ----          The above copyright notice and this permission notice shall be included in all copies or substantial
// ----          portions of the Software.
// ----
// ----          THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT
// ----          NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.
// ----          IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY,
// ----          WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE
// ----          SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
// ----
// ---- info   : "minnie" binary loader + renderer / display list and vertex attribute buffer exporter
// ----
// ----
// ----

#pragma once

#define YG(a)
YG("minnie");

#include <stdlib.h>

#if defined(__cplusplus)
#include <new>
#endif

#ifdef HAVE_VGTESSELATE
#if defined(__cplusplus)
extern "C" {
#endif // __cplusplus
#include "VG_tesselator/tesselator/tessbinding.h"
#if defined(__cplusplus)
}
#endif // __cplusplus
#endif // HAVE_VGTESSELATE

#ifndef MINNIE_SW_RENDER
#define MINNIE_SW_RENDER 1
#endif // MINNIE_SW_RENDER

#ifndef MINNIE_BIG_ENDIAN
#define MINNIE_BIG_ENDIAN 0
#endif // MINNIE_BIG_ENDIAN

#ifndef MINNIE_ALLOC_DEBUG
#define MINNIE_ALLOC_DEBUG 1
#endif // MINNIE_ALLOC_DEBUG

#ifndef MINNIE_ARRAY_BOUNDARY_CHECK
#define MINNIE_ARRAY_BOUNDARY_CHECK 1
#endif // MINNIE_ARRAY_BOUNDARY_CHECK

#ifndef MINNIE_MAX_FRAMEBUFFERS
#define MINNIE_MAX_FRAMEBUFFERS 8u
#endif // MINNIE_MAX_FRAMEBUFFERS

#ifndef MINNIE_MAX_PATHS
/* #define MINNIE_MAX_PATHS 512u */
/* #define MINNIE_MAX_PATHS 1024u */
#define MINNIE_MAX_PATHS 4096u
#endif // MINNIE_MAX_PATHS

#ifndef MINNIE_MAX_SUB_PATHS
/* #define MINNIE_MAX_SUB_PATHS 16u */
/* #define MINNIE_MAX_SUB_PATHS 192u */
#define MINNIE_MAX_SUB_PATHS 256u
#endif // MINNIE_MAX_SUB_PATHS

#ifndef MINNIE_MAX_COLORS
#define MINNIE_MAX_COLORS 256u
#endif // MINNIE_MAX_COLORS

#ifndef MINNIE_MAX_MAT_2D
#define MINNIE_MAX_MAT_2D 32u
#endif // MINNIE_MAX_MAT_2D

#ifndef MINNIE_MAX_MAT_3D
#define MINNIE_MAX_MAT_3D 32u
#endif // MINNIE_MAX_MAT_3D

#ifndef MINNIE_MAX_PAINTS
#define MINNIE_MAX_PAINTS 32u
#endif // MINNIE_MAX_PAINTS

// when 1, export vertices and edge-AA scaling factors as signed 16bit integers (scaled by 4.0)
// when 0, export as regular 32bit floats
#ifndef MINNIE_EXPORT_VERTEX_16BIT
#define MINNIE_EXPORT_VERTEX_16BIT   1
#endif // MINNIE_EXPORT_VERTEX_16BIT

#ifndef MINNIE_EXPORT_TRIS_SIMPLE
// debug. export as triangle array (u8 r,g,b,a followed by f32 x,y. 12 bytes/vertex) (MSAA)
#define MINNIE_EXPORT_TRIS_SIMPLE  1
#endif // MINNIE_EXPORT_TRIS_SIMPLE

#ifndef MINNIE_EXPORT_TRIS_EDGEAA
// debug. export as triangle array (pos,color,edgeflags,s/t/u scaling. 28 bytes/vertex)
#define MINNIE_EXPORT_TRIS_EDGEAA              1
#define MINNIE_EXPORT_TRIS_EDGEAA_BC           1    // 1=export barycentric coordinates (30 bytes/vertex)
#define MINNIE_EXPORT_TRIS_EDGEAA_SCALE_16BIT  0    // 1=export scale factors as 16bit ints (*1024)  BREAKS RENDERING
#define MINNIE_EDGEAA_FIND_SHARED              1    // high CPU load (e.g. test076_hamster: 121ms with, 1ms without)
#define MINNIE_EDGEAA_CALC_FACTORS             1
/* // turn off 'simple' mesh export in edgeAA mode: */
/* /\* #if MINNIE_EXPORT_TRIS_EDGEAA *\/ */
/* /\* #undef MINNIE_EXPORT_TRIS_SIMPLE *\/ */
/* /\* #define MINNIE_EXPORT_TRIS_SIMPLE 0 *\/ */
/* /\* #endif // MINNIE_EXPORT_TRIS_EDGEAA *\/ */
#endif // MINNIE_EXPORT_TRIS_EDGEAA

#ifndef MINNIE_EXPORT_TRIS_EDGEAA_SCALE_16BIT
#define MINNIE_EXPORT_TRIS_EDGEAA_SCALE_16BIT 0
#endif // MINNIE_EXPORT_TRIS_EDGEAA_SCALE_16BIT

#ifndef MINNIE_MIN_DIV_ROUND_LINE_JOINT
#define MINNIE_MIN_DIV_ROUND_LINE_JOINT 7
#endif // MINNIE_MIN_DIV_ROUND_LINE_JOINT

#define MINNIE_CAP_BEZIER2 defined

#ifndef MINNIE_PROCEDURAL_API
// include procedural API (api*() methods)
#define MINNIE_PROCEDURAL_API  1
#endif // MINNIE_PROCEDURAL_API

#ifndef MINNIE_SKIP_TYPEDEFS  // (note) when not including "yac.h"

typedef char            sChar;
typedef unsigned char   sU8;
typedef signed char     sS8;
typedef unsigned short  sU16;
typedef signed short    sS16;
typedef unsigned int    sU32;
typedef signed int      sS32;
typedef float           sF32;
typedef int             sBool;

#ifndef NULL
#define NULL 0
#endif // NULL

#define sABS(x) (((x)>0)?(x):-(x))
#define sMIN(a,b) (((a)>(b))?(b):(a))
#define sMAX(a,b) (((a)>(b))?(a):(b))

#define sM_PI  3.14159265358f
#define sM_2PI 6.28318530718f

#ifndef YAC_TLS
#if defined(_MSC_VER)
#define YAC_TLS __declspec(thread)
#elif defined(__clang__)
#define YAC_TLS _Thread_local
#elif defined(__GNUC__)
#define YAC_TLS __thread
#else
//#error unsupported TLS platform
#define YAC_TLS
#endif // TLS platform
#endif // YAC_TLS

#endif // MINNIE_SKIP_TYPEDEFS

#define Dgrowarray(a) (sMAX(256u,(((a)+1u) + ((a)>>1))))

#ifndef MINNIE_USE_TLS
#undef YAC_TLS
#define YAC_TLS
#endif // MINNIE_USE_TLS

typedef void *minnie_context_t;
#ifdef __cplusplus
extern "C" {
#endif // __cplusplus
extern YAC_TLS minnie_context_t minnie_context;
#ifdef __cplusplus
}
#endif // __cplusplus

// helper macros for writing to a stream
#ifdef SHADERVG_SCRIPT_API
#define Dstream_write_i8(s,v)  ((YAC_Object*)(s))->yacStreamWriteI8(v)
#define Dstream_write_i16(s,v) ((YAC_Object*)(s))->yacStreamWriteI16(v)
#define Dstream_write_s16(s,v) ((YAC_Object*)(s))->yacStreamWriteI16(v)
#define Dstream_write_1fx(s,v) ((YAC_Object*)(s))->yacStreamWriteI16(sS16((v)*4.0f))
#define Dstream_write_2s16(s,v1,v2) ((YAC_Object*)(s))->yacStreamWriteI16(v1); ((YAC_Object*)(s))->yacStreamWriteI16(v2)
#define Dstream_write_i32(s,v) ((YAC_Object*)(s))->yacStreamWriteI32(v)
#define Dstream_write_f32(s,v) ((YAC_Object*)(s))->yacStreamWriteF32(v)
#define Dstream_write_2f(s,v1,v2) ((YAC_Object*)(s))->yacStreamWriteF32(v1); ((YAC_Object*)(s))->yacStreamWriteF32(v2)
#define Dstream_write_2fx(s,v1,v2) ((YAC_Object*)(s))->yacStreamWriteI16(sS16((v1)*4.0f)); ((YAC_Object*)(s))->yacStreamWriteI16(sS16((v2)*4.0f))
#define Dstream_write_3fx(s,v1,v2,v3) ((YAC_Object*)(s))->yacStreamWriteI16(sS16((v1)*4.0f)); ((YAC_Object*)(s))->yacStreamWriteI16(sS16((v2)*4.0f)); ((YAC_Object*)(s))->yacStreamWriteI16(sS16((v3)*4.0f))
#define Dstream_write_4fx(s,v1,v2,v3,v4) ((YAC_Object*)(s))->yacStreamWriteI16(sS16((v1)*4.0f)); ((YAC_Object*)(s))->yacStreamWriteI16(sS16((v2)*4.0f)); ((YAC_Object*)(s))->yacStreamWriteI16(sS16((v3)*4.0f)); ((YAC_Object*)(s))->yacStreamWriteI16(sS16((v4)*4.0f))
#define Dstream_get_offset(s)  ((YAC_Object*)(s))->yacStreamGetOffset()
#define Dstream_set_offset(s,o) ((YAC_Object*)(s))->yacStreamSetOffset(o)

// helper macros for reading from a stream
#define Dstream_read_i8(s)  ((YAC_Object*)(s))->yacStreamReadI8()
#define Dstream_read_i16(s) ((YAC_Object*)(s))->yacStreamReadI16()
#define Dstream_read_s16(s) ((YAC_Object*)(s))->yacStreamReadI16()
#define Dstream_read_i32(s) ((YAC_Object*)(s))->yacStreamReadI32()
#define Dstream_read_f32(s) ((YAC_Object*)(s))->yacStreamReadF32()

#else
// MINNIE_LIB
#define Dstream_write_i8(s,v)  ((YAC_Buffer*)(s))->writeI8(v)
#define Dstream_write_i16(s,v) ((YAC_Buffer*)(s))->writeI16(v)
#define Dstream_write_s16(s,v) ((YAC_Buffer*)(s))->writeI16(v)
#define Dstream_write_2s16(s,v1,v2) ((YAC_Buffer*)(s))->writeI16(v1); ((YAC_Buffer*)(s))->writeI16(v2)
#define Dstream_write_1fx(s,v) ((YAC_Buffer*)(s))->writeI16(sS16((v)*4.0f))
#define Dstream_write_i32(s,v) ((YAC_Buffer*)(s))->writeI32(v)
#define Dstream_write_f32(s,v) ((YAC_Buffer*)(s))->writeF32(v)
#define Dstream_write_2f(s,v1,v2) ((YAC_Buffer*)(s))->writeF32(v1); ((YAC_Buffer*)(s))->writeF32(v2)
#define Dstream_write_2fx(s,v1,v2) ((YAC_Buffer*)(s))->writeI16(sS16((v1)*4.0f)); ((YAC_Buffer*)(s))->writeI16(sS16((v2)*4.0f))
#define Dstream_write_3fx(s,v1,v2,v3) ((YAC_Buffer*)(s))->writeI16(sS16((v1)*4.0f)); ((YAC_Buffer*)(s))->writeI16(sS16((v2)*4.0f)); ((YAC_Buffer*)(s))->writeI16(sS16((v3)*4.0f))
#define Dstream_get_offset(s)  ((YAC_Buffer*)(s))->io_offset
#define Dstream_set_offset(s,o) ((YAC_Buffer*)(s))->io_offset = (o)

// helper macros for reading from a stream
#define Dstream_read_i8(s)  ((YAC_Buffer*)(s))->readI8()
#define Dstream_read_i16(s) ((YAC_Buffer*)(s))->readI16()
#define Dstream_read_s16(s) ((YAC_Buffer*)(s))->readI16()
#define Dstream_read_i32(s) ((YAC_Buffer*)(s))->readI32()
#define Dstream_read_f32(s) ((YAC_Buffer*)(s))->readF32()
#endif // SHADERVG_SCRIPT_API

#define Dstream_dec_i16(s,off) { sUI cur = Dstream_get_offset(s); Dstream_set_offset(s,off); sU16 vCur = Dstream_read_i16(s); Dstream_set_offset(s,off); Dstream_write_i16(s,vCur-1u); Dstream_set_offset(s,cur); } while(0)


// helper macros for writing to vertex buffer stream
#define Dexport_vb_i8(a)  Dstream_write_i8(vb_export_ofs, a)
#define Dexport_vb_i16(a) Dstream_write_i16(vb_export_ofs, a)
#define Dexport_vb_i32(a) Dstream_write_i32(vb_export_ofs, a)
#define Dexport_vb_f32(a) Dstream_write_f32(vb_export_ofs, a)
#define Dexport_vb_add2f(a, b)       Dexport_vb_f32(a); Dexport_vb_f32(b)
#define Dexport_vb_add3f(a, b, c)    Dexport_vb_f32(a); Dexport_vb_f32(b); Dexport_vb_f32(c)
#define Dexport_vb_add4f(a, b, c, d) Dexport_vb_f32(a); Dexport_vb_f32(b); Dexport_vb_f32(c); Dexport_vb_f32(d)
#define Dexport_vb_get_offset() Dstream_get_offset(vb_export_ofs)

// helper macros for writing to display list buffer stream
#define Dexport_dl_i8(a)  Dstream_write_i8(dl_export_ofs, a)
#define Dexport_dl_i16(a) Dstream_write_i16(dl_export_ofs, a)
#define Dexport_dl_i32(a) Dstream_write_i32(dl_export_ofs, a)
#define Dexport_dl_f32(a) Dstream_write_f32(dl_export_ofs, a)
#define Dexport_dl_vboffset32() Dstream_write_i32(dl_export_ofs, Dexport_vb_get_offset())
#define Dexport_dl_get_offset() Dstream_get_offset(dl_export_ofs)
#define Dexport_dl_dec_i16(off) Dstream_dec_i16(dl_export_ofs, off)

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~ draw ops
#define MINNIE_DRAWOP_END                                    0x00
#define MINNIE_DRAWOP_TRIANGLES_FILL_FLAT_UNIFORM_32         0x01
#define MINNIE_DRAWOP_TRIANGLES_FILL_FLAT_UNIFORM_14_2       0x02
#define MINNIE_DRAWOP_TRIANGLES_STROKE_FLAT_UNIFORM_32       0x03
#define MINNIE_DRAWOP_TRIANGLES_STROKE_FLAT_UNIFORM_14_2     0x04
#define MINNIE_DRAWOP_TRIANGLES_FILL_FLAT_32                 0x05
#define MINNIE_DRAWOP_TRIANGLES_FILL_FLAT_14_2               0x06
#define MINNIE_DRAWOP_TRIANGLES_FILL_GOURAUD_32              0x07
#define MINNIE_DRAWOP_TRIANGLES_FILL_GOURAUD_14_2            0x08
#define MINNIE_DRAWOP_TRIANGLES_FILL_FLAT_EDGEAA_32          0x09
#define MINNIE_DRAWOP_TRIANGLES_FILL_FLAT_EDGEAA_14_2        0x0A
#define MINNIE_DRAWOP_TRIANGLES_FILL_GOURAUD_EDGEAA_32       0x0B
#define MINNIE_DRAWOP_TRIANGLES_FILL_GOURAUD_EDGEAA_14_2     0x0C
#define MINNIE_DRAWOP_POLYGON_FIRST                          0x0D
#define MINNIE_DRAWOP_POLYGON_FILL_FLAT_UNIFORM_32           0x0D
#define MINNIE_DRAWOP_POLYGON_FILL_FLAT_UNIFORM_32_AA        0x0E  // must follow no-AA draw-op
#define MINNIE_DRAWOP_POLYGON_FILL_FLAT_UNIFORM_14_2         0x0F
#define MINNIE_DRAWOP_POLYGON_FILL_FLAT_UNIFORM_14_2_AA      0x10  // must follow no-AA draw-op
#define MINNIE_DRAWOP_POLYGON_FILL_FLAT_UNIFORM_32_BEGIN     0x11
#define MINNIE_DRAWOP_POLYGON_FILL_FLAT_UNIFORM_14_2_BEGIN   0x12
#define MINNIE_DRAWOP_POLYGON_FILL_FLAT_UNIFORM_32_SUB       0x13
#define MINNIE_DRAWOP_POLYGON_FILL_FLAT_UNIFORM_14_2_SUB     0x14
#define MINNIE_DRAWOP_POLYGON_FILL_FLAT_UNIFORM_32_END       0x15
#define MINNIE_DRAWOP_POLYGON_FILL_FLAT_UNIFORM_32_END_AA    0x16  // must follow no-AA draw-op
#define MINNIE_DRAWOP_POLYGON_FILL_FLAT_UNIFORM_14_2_END     0x17
#define MINNIE_DRAWOP_POLYGON_FILL_FLAT_UNIFORM_14_2_END_AA  0x18  // must follow no-AA draw-op
#define MINNIE_DRAWOP_POLYGON_LAST                           0x18
#define MINNIE_DRAWOP_RECT_FILL                              0x19
#define MINNIE_DRAWOP_RECT_STROKE                            0x1A
#define MINNIE_DRAWOP_RECT_FILL_STROKE                       0x1B
#define MINNIE_DRAWOP_ELLIPSE_FILL                           0x1C
#define MINNIE_DRAWOP_ELLIPSE_STROKE                         0x1D
#define MINNIE_DRAWOP_ELLIPSE_FILL_STROKE                    0x1E
#define MINNIE_DRAWOP_ROUNDRECT_FILL                         0x1F
#define MINNIE_DRAWOP_ROUNDRECT_STROKE                       0x20
#define MINNIE_DRAWOP_ROUNDRECT_FILL_STROKE                  0x21
#define MINNIE_DRAWOP_BIND_TEXTURE                           0x22
#define MINNIE_DRAWOP_UNBIND_TEXTURE                         0x23
#define MINNIE_DRAWOP_DECAL_ALPHA                            0x24
#define MINNIE_DRAWOP_PAINT_SOLID                            0x25
#define MINNIE_DRAWOP_PAINT_LINEAR                           0x26
#define MINNIE_DRAWOP_PAINT_RADIAL                           0x27
#define MINNIE_DRAWOP_PAINT_CONIC                            0x28
#define MINNIE_DRAWOP_PAINT_PATTERN                          0x29
#define MINNIE_DRAWOP_PAINT_PATTERN_ALPHA                    0x2A
#define MINNIE_DRAWOP_PAINT_PATTERN_DECAL                    0x2B
#define MINNIE_DRAWOP_PAINT_PATTERN_DECAL_ALPHA              0x2C
#define MINNIE_DRAWOP_TRIANGLES_TEX_UV_FLAT_32               0x2D
#define MINNIE_DRAWOP_TRIANGLES_TEX_UV_FLAT_DECAL_32         0x2E
#define MINNIE_DRAWOP_TRIANGLES_TEX_UV_GOURAUD_32            0x2F
#define MINNIE_DRAWOP_TRIANGLES_TEX_UV_GOURAUD_DECAL_32      0x30
#define MINNIE_DRAWOP_LINE_STRIP_FLAT_32                     0x31
#define MINNIE_DRAWOP_LINE_STRIP_FLAT_14_2                   0x32
#define MINNIE_DRAWOP_LINE_STRIP_PATTERN_32                  0x33
#define MINNIE_DRAWOP_LINE_STRIP_PATTERN_14_2                0x34
#define MINNIE_DRAWOP_LINE_STRIP_PATTERN_DECAL_32            0x35
#define MINNIE_DRAWOP_LINE_STRIP_PATTERN_DECAL_14_2          0x36
#define MINNIE_DRAWOP_LINE_STRIP_FLAT_BEVEL_32               0x37
#define MINNIE_DRAWOP_LINE_STRIP_FLAT_BEVEL_14_2             0x38
#define MINNIE_DRAWOP_LINE_STRIP_PATTERN_BEVEL_32            0x39
#define MINNIE_DRAWOP_LINE_STRIP_PATTERN_BEVEL_14_2          0x3A
#define MINNIE_DRAWOP_LINE_STRIP_FLAT_MITER_32               0x3B
#define MINNIE_DRAWOP_LINE_STRIP_FLAT_MITER_14_2             0x3C
#define MINNIE_DRAWOP_LINE_STRIP_PATTERN_MITER_32            0x3D
#define MINNIE_DRAWOP_LINE_STRIP_PATTERN_MITER_14_2          0x3E
#define MINNIE_DRAWOP_AA_RANGE                               0x3F
#define MINNIE_DRAWOP_FILLRULE_EVENODD                       0x40
#define MINNIE_DRAWOP_FILLRULE_NONZERO                       0x41
#define MINNIE_DRAWOP_LINE_PATTERN                           0x42
#define MINNIE_DRAWOP_COLOR                                  0x43
#define MINNIE_DRAWOP_COLOR_FILL                             0x44
#define MINNIE_DRAWOP_COLOR_STROKE                           0x45
#define MINNIE_DRAWOP_COLOR_FILL_STROKE                      0x46


// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
#define MINNIE_DRAWOP_LINE_STRIP_FLAG_ROUND_NONE  0x00
#define MINNIE_DRAWOP_LINE_STRIP_FLAG_CLOSED      0x01
#define MINNIE_DRAWOP_LINE_STRIP_FLAG_ROUND_CAP   0x02
#define MINNIE_DRAWOP_LINE_STRIP_FLAG_ROUND_JOIN  0x04
#define MINNIE_DRAWOP_LINE_STRIP_FLAG_DECAL       0x08

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
// (note) must match shadervg settings
#define MINNIE_LINE_AA_STROKE_W_OFFSET        0.75f
#define MINNIE_RECT_FILL_AA_SIZE_OFFSET       1.0f
#define MINNIE_RECT_AA_SIZE_OFFSET            0.75f
#define MINNIE_RECT_AA_STROKE_OFFSET          0.25f
#define MINNIE_ELLIPSE_FILL_AA_SIZE_OFFSET    1.0f
#define MINNIE_ELLIPSE_AA_SIZE_OFFSET         0.75f
#define MINNIE_ELLIPSE_AA_STROKE_OFFSET       0.25f
#define MINNIE_ROUNDRECT_FILL_AA_SIZE_OFFSET  1.0f
#define MINNIE_ROUNDRECT_AA_SIZE_OFFSET       0.75f
#define MINNIE_ROUNDRECT_AA_STROKE_OFFSET     0.25f

#define MINNIE_LINE_PATTERN_TEX_W  112

typedef sUI MinPathId;
typedef sUI MinSubPathId;
typedef sUI MinPaintId;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~ rasterizer
#if defined(MINNIE_IMPLEMENTATION) && MINNIE_SW_RENDER
#define Dprintf if(!MINNIE_PRINTF);else printf
#define AA_C defined
#include "../tkopengl/tri_raster_aa.h"
// #if 0
// #include "../tkopengl/tri_raster_aa_fx.h"
// #else
// #define AAFX_C defined
// #define AAFX_USE_DIVSW   0
// #define AAFX_DELTA       0
// #define AAFX_ALLOW_AA    1
// #define AAFX_NUM_SAMPLES 4
// #define AAFX_NOAA_BIAS   1
// #include "../tkopengl/tri_raster_aa_fx_opt.h"
// #endif

#define HSPAN_DIV_TBL 1
#define HSPAN_TOPLEFT_FILLRULE 1
#define HSPAN_SAFE 1
#define Dprintfmissing if(0);else printf
#include "../tkopengl/tri_hspan.h"
#undef Dprintf
#undef Dprintfmissing
#endif // MINNIE_IMPLEMENTATION && MINNIE_SW_RENDER
// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~ /rasterizer
#ifdef SHADERVG_SCRIPT_API
#define Dprintf         if(!MINNIE_PRINTF);else Dyac_host_printf
#else
#define Dprintf         if(!MINNIE_PRINTF);else printf
#endif // SHADERVG_SCRIPT_API
#define Dprintfv        if( MINNIE_PRINTF);else Dprintf
#define Dprintfvv       if( MINNIE_PRINTF);else Dprintf

#define Derrorprintf     if(!MINNIE_PRINTF);else Dprintf
#define Ddebugprintf     if( MINNIE_PRINTF);else Dprintf
#define Ddebugprintfv    if( MINNIE_PRINTF);else Dprintf
#define Dtorprintf       if( MINNIE_PRINTF);else Dprintf  // Constructor / Destructor debug
#define Dinitprintf      if( MINNIE_PRINTF);else Dprintf  // object init debug
#define Dallocprintf     if( MINNIE_PRINTF);else Dprintf  // object alloc debug
#define Dpathprintf      if( MINNIE_PRINTF);else Dprintf  // path alloc/begin/end/draw debug
#define Dfixpolyaaprintf if( MINNIE_PRINTF);else Dprintf  // filled polygon AA-fix debug
#define Dedgeaaprintfv   if( MINNIE_PRINTF);else Dprintf
#define Dedgeaaprintf    if( MINNIE_PRINTF);else Dprintf
#define Dexportprintf    if( MINNIE_PRINTF);else Dprintf
#define Dexportprintfv   if( MINNIE_PRINTF);else Dprintf
#define Dexportprintfvv  if( MINNIE_PRINTF);else Dprintf
#define Dapiprintf       if(!MINNIE_PRINTF);else Dprintf
#define Dapierror        if(!MINNIE_PRINTF);else Dprintf

#define Dkbytes(a)  (sSI(a*(100.0f/1024.0f))/100.0f)

// row major matrix access helpers
//   0 1 2
//   3 4 5
#define M2x3(row, col) (((row)*3)+(col))
#define M3(row, col)   (((row)*3)+(col))
#define M4(row, col)   (((row)<<2)+(col))

#define TM2x3F(r,c)  floats[M2x3(r,c)]
#define OM2x3F(r,c)  o->floats[M2x3(r,c)]
#define M2x3F(a,r,c) (a)->floats[M2x3(r,c)]

#define TM3F(r,c)  floats[M3(r,c)]
#define OM3F(r,c)  o->floats[M3(r,c)]
#define M3F(a,r,c) (a)->floats[M3(r,c)]

#define TM4F(r,c)  floats[M4(r,c)]
#define OM4F(r,c)  o->floats[M4(r,c)]
#define M4F(a,r,c) (a)->floats[M4(r,c)]
#define M4FA(a,r,c) (a)[M4(r,c)]
#define TM4FA(r,c) _floats[M4(r,c)]
#define OM4FA(r,c) _oFloats[M4(r,c)]


// <class.png>
struct Vector2f {
   sF32 x, y;

#ifdef __cplusplus
   void operator =(const Vector2f *_o) {
      x = _o->x;
      y = _o->y;
   }

   void operator =(const Vector2f &_o) {
      x = _o.x;
      y = _o.y;
   }

   bool operator ==(const Vector2f *_o) {
      return (x == _o->x) && (y == _o->y);
   }

   bool operator ==(const Vector2f &_o) {
      return (x == _o.x) && (y == _o.y);
   }

   void copyFrom(const Vector2f *_o) {
      x = _o->x;
      y = _o->y;
   }

   void init(sF32 _x, sF32 _y) {
      x = _x;
      y = _y;
   }

   void add(const Vector2f *_o) {
      x += _o->x;
      y += _o->y;
   }

   void addFrom(const Vector2f *_a, const Vector2f *_b) {
      x = _a->x + _b->x;
      y = _a->y + _b->y;
   }

   void sub(const Vector2f *_o) {
      x -= _o->x;
      y -= _o->y;
   }

   void subFrom(const Vector2f *_a, const Vector2f *_b) {
      x = _a->x - _b->x;
      y = _a->y - _b->y;
   }

   sF32 dot(const Vector2f *_o) const {
      return x * _o->x + y * _o->y;
   }

   inline sF32 crossZ(const Vector2f *_o) const {
      return x * _o->y - y * _o->x;
   }

   void mulf(const sF32 _s) {
      x *= _s;
      y *= _s;
   }

   void mulfFrom(const Vector2f *_o, const sF32 _s) {
      x = _o->x * _s;
      y = _o->y * _s;
   }

   void mul2f(const sF32 _sx, const sF32 _sy) {
      x *= _sx;
      y *= _sy;
   }

   void lerpFrom(const Vector2f *_a, const Vector2f *_b, const sF32 _s) {
      x = _a->x + (_b->x - _a->x) * _s;
      y = _a->y + (_b->y - _a->y) * _s;
   }

   sF32 getAbs(void) const {
      return ::sqrtf(x*x + y*y);
   }

   void unit(void) {
      sF32 absval = getAbs();
      if(0.0f != absval)
      {
         absval = 1.0f / absval;
         x *= absval;
         y *= absval;
      }
      else
      {
         x = 0.0f;
         y = 0.0f;
      }
   }

   void unitScale(const sF32 _s) {
      sF32 absval = getAbs();
      if(0.0f != absval)
      {
         absval = _s / absval;
         x *= absval;
         y *= absval;
      }
      else
      {
         x = 0.0f;
         y = 0.0f;
      }
   }

#if 0
   void unitScale2f(const sF32 _sx, const sF32 _sy) {
      sF32 absval = getAbs();
      if(0.0f != absval)
      {
         absval = 1.0f / absval;
         x *= _sx * absval;
         y *= _sy * absval;
      }
      else
      {
         x = 0.0f;
         y = 0.0f;
      }
   }
#endif

   void unitScaleFrom(const Vector2f *_v, const sF32 _s) {
      sF32 absval = _v->getAbs();
      if(0.0f != absval)
      {
         absval = _s / absval;
         x = _v->x * absval;
         y = _v->y * absval;
      }
      else
      {
         x = 0.0f;
         y = 0.0f;
      }
   }

   inline void rotateCW90(void) {
      const sF32 t = x;
      x = y;
      y = -t;
   }

   inline void rotateCCW90(void) {
      const sF32 t = x;
      x = -y;
      y = t;
   }

   /* method distanceToPlane,Vector2f q,Vector2f n:float
      Calc distance of vertex to plane defined by Vector2f q (on plane) and plane normal n
      @arg q Point on plane
      @arg n Plane normal
      @return distance
    */
   sF32 distanceToPlane(const Vector2f *_q, const Vector2f *_n) const {
      Vector2f v; v.subFrom(this, _q);
      const sF32 nAbs = _n->getAbs();
      return (0.0f != nAbs) ? (v.dot(_n) / nAbs) : 999999999.0f;
   }

   sF32 intersect(const Vector2f *_v1s, const Vector2f *_v1e,
                  const Vector2f *_v2s, const Vector2f *_v2e,
                  const sBool _bExtrapolate
                  ) {
      // returns intersection point in 'this'
      // returns normalized position on edge v2s<>v2e

      Vector2f vE; vE.subFrom(_v1e, _v1s);
      Vector2f vF; vF.subFrom(_v2e, _v2s);
      Vector2f vP; vP.init(-vE.y, vE.x);
      Vector2f vG; vG.init(_v1s->x - _v2s->x, _v1s->y - _v2s->y);
      sF32 h = vF.dot(&vP);
      if(0.0f != h)
         h = vG.dot(&vP) / h;
      if( _bExtrapolate || ((0.0 <= h) && (h <= 1.0)) )
      {
         mulfFrom(&vF, h);  // (todo) fmaFrom()
         add(_v2s);
      }
      else
      {
         copyFrom(_v2s);
      }
      return h;
   }
#endif // __cplusplus

};

// <class.png>
#if defined(__cplusplus)
struct Vector4f {
#else
typedef struct Vector4f_s {
#endif
   sF32 x, y, z, w;

#ifdef __cplusplus
   void init(sF32 _x, sF32 _y, sF32 _z, sF32 _w) {
      x = _x;
      y = _y;
      z = _z;
      w = _w;
   }

   void divzTo(Vector2f *_v2) {
      if(z > 0.0f)
      {
         _v2->x = x / z;
         _v2->y = y / z;
      }
      else
      {
         _v2->x = 0.0f;
         _v2->y = 0.0f;
      }
   }
#endif // __cplusplus

#if defined(__cplusplus)
};
#else
} Vector4f;
#endif


// <class.png>
#if defined(__cplusplus)
struct Matrix4f {
#else
typedef struct Matrix4f_s {
#endif
   // row major
   sF32 floats[4*4];

#ifdef __cplusplus

   static void CopyFromA(sF32 *_floats, const sF32 *_oFloats) {
      ::memcpy(_floats, _oFloats, sizeof(sF32)*4*4);
   }

   void copyFrom(const Matrix4f *_o) {
      ::memcpy(floats, _o->floats, sizeof(floats));
   }

   void init(sF32 a, sF32 b, sF32 c, sF32 d,
             sF32 e, sF32 f, sF32 g, sF32 h,
             sF32 i, sF32 j, sF32 k, sF32 l,
             sF32 m, sF32 n, sF32 o, sF32 p
             ) {
      // a b c d  (row-major)
      // e f g h
      // i j k l
      // m n o p
      floats[ 0] = a;  floats[ 1] = b;  floats[ 2] = c;  floats[ 3] = d;
      floats[ 4] = e;  floats[ 5] = f;  floats[ 6] = g;  floats[ 7] = h;
      floats[ 8] = i;  floats[ 9] = j;  floats[10] = k;  floats[11] = l;
      floats[12] = m;  floats[13] = n;  floats[14] = o;  floats[15] = p;
   }

   static void InitIdentityA(sF32 *_floats) {
      TM4FA(0,0) = 1.0f;  TM4FA(0,1) = 0.0f;  TM4FA(0,2) = 0.0f;  TM4FA(0,3) = 0.0f;
      TM4FA(1,0) = 0.0f;  TM4FA(1,1) = 1.0f;  TM4FA(1,2) = 0.0f;  TM4FA(1,3) = 0.0f;
      TM4FA(2,0) = 0.0f;  TM4FA(2,1) = 0.0f;  TM4FA(2,2) = 1.0f;  TM4FA(2,3) = 0.0f;
      TM4FA(3,0) = 0.0f;  TM4FA(3,1) = 0.0f;  TM4FA(3,2) = 0.0f;  TM4FA(3,3) = 1.0f;
   }

   void initIdentity(void) {
      InitIdentityA(floats);
   }

   static void InitOrthoA(sF32 *_floats,
                          sF32 _left,   sF32 _right,
                          sF32 _bottom, sF32 _top,
                          sF32 _znear,  sF32 _zfar
                          ) {
      /*
       *  2/(r-l)   0        0         -(r+l)/(r-l)
       *  0         2/(t-b)  0         -(t+b)/(t-b)
       *  0         0        -2/(f-n)  -(f+n)/(f-n)
       *  0         0        0         1
       *
       */
      const sF32 rml = _right - _left;
      const sF32 tmb = _top   - _bottom;
      const sF32 fmn = _zfar  - _znear;

      if(0.0f != rml && tmb != 0.0f && fmn != 0.0f)
      {
         TM4FA(0, 0) = 2.0f / rml;
         TM4FA(0, 1) = 0.0f;
         TM4FA(0, 2) = 0.0f;
         TM4FA(0, 3) = -(_right + _left) / rml;

         TM4FA(1, 0) = 0.0f;
         TM4FA(1, 1) = 2.0f / tmb;
         TM4FA(1, 2) = 0.0f;
         TM4FA(1, 3) = -(_top + _bottom) / tmb;

         TM4FA(2, 0) = 0.0f;
         TM4FA(2, 1) = 0.0f;
         TM4FA(2, 2) = -2.0f / fmn;
         TM4FA(2, 3) = -(_zfar + _znear) / fmn;

         TM4FA(3, 0) = 0.0f;
         TM4FA(3, 1) = 0.0f;
         TM4FA(3, 2) = 0.0f;
         TM4FA(3, 3) = 1.0f;
      }
   }

   void initOrtho(sF32 _left,   sF32 _right,
                  sF32 _bottom, sF32 _top,
                  sF32 _znear,  sF32 _zfar
                  ) {
      InitOrthoA(floats, _left, _right, _bottom, _top, _znear, _zfar);
   }

   void initScalef(sF32 _x, sF32 _y, sF32 _z) {
      init(_x,    0.0f,  0.0f, 0.0f,
           0.0f, _y,     0.0f, 0.0f,
           0.0f,  0.0f, _z,    0.0f,
           0.0f,  0.0f,  0.0f, 1.0f
           );
   }

   void initTranslatef(sF32 _x, sF32 _y, sF32 _z) {
      init(1, 0, 0, _x,
           0, 1, 0, _y,
           0, 0, 1, _z,
           0, 0, 0,  1
           );
   }

   void initRotatef(sF32 a, sF32 b, sF32 c) {
      sF32 s1 = sinf(a), c1 = cosf(a);
      sF32 s2 = sinf(b), c2 = cosf(b);
      sF32 s3 = sinf(c), c3 = cosf(c);

      TM4F(0,0) = c2*c3;
      TM4F(0,1) = c3*s1*s2-c1*s3;
      TM4F(0,2) = c1*c3*s2+s1*s3;
      TM4F(0,3) = 0.0f;

      TM4F(1,0) = c2*s3;
      TM4F(1,1) = c1*c3+s1*s2*s3;
      TM4F(1,2) = c1*s2*s3-c3*s1;
      TM4F(1,3) = 0.0f;

      TM4F(2,0) = -s2;
      TM4F(2,1) = c2*s1;
      TM4F(2,2) = c1*c2;
      TM4F(2,3) = 0.0f;

      TM4F(3,0) = 0.0f;
      TM4F(3,1) = 0.0f;
      TM4F(3,2) = 0.0f;
      TM4F(3,3) = 1.0f;
   }

   void mulv(Vector4f *_v) const {
      sF32 t[4];
      for(sUI y = 0u; y < 4u; y++)
      {
         t[y] =
            TM4F(y,0) * _v->x +
            TM4F(y,1) * _v->y +
            TM4F(y,2) * _v->z +
            TM4F(y,3) * _v->w ;
      }
      _v->x = t[0];
      _v->y = t[1];
      _v->z = t[2];
      _v->w = t[3];
   }

   void project2f(const sF32 _x, const sF32 _y,
                  const sUI _vpX, const sUI _vpY, const sUI _vpW, const sUI _vpH,
                  sF32 &_retX, sF32 &_retY
                  ) const {
      // to NDC
      sF32 t[2];
      for(sUI y = 0u; y < 2u; y++)
      {
         t[y] =
            TM4F(y,0) * _x +
            TM4F(y,1) * _y +
            /* TM4F(y,2) * 0.0f + */
            TM4F(y,3) * 1.0f ;
      }
      // Dprintf("[trc] minnie::Matrix4f::project2f: p=(%f;%f) => t=(%f;%f)  (vp=(%u,%u,%u,%u))\n", _x, _y, t[0], t[1], _vpX, _vpY, _vpW, _vpH);
      // to WDC
      const sF32 vpWh = _vpW * 0.5f;
      const sF32 vpHh = _vpH * 0.5f;
      _retX = t[0] * vpWh + vpWh + _vpX;
      _retY = t[1] * vpHh + vpHh + _vpY;
   }

   static void MulrA(const sF32 *_floats, const sF32 *_oFloats, sF32 *_rFloats) {
      // Multiply by matrix o (this * o) and store in r
      for(sUI y = 0u; y < 4u; y++)
      {
         for(sUI x = 0u; x < 4u; x++)
         {
            M4FA(_rFloats,y,x) =
               TM4FA(y,0) * OM4FA(0,x) +
               TM4FA(y,1) * OM4FA(1,x) +
               TM4FA(y,2) * OM4FA(2,x) +
               TM4FA(y,3) * OM4FA(3,x) ;
         }
      }
   }

   void mulr(const Matrix4f *o, Matrix4f *r) const {
      MulrA(floats, o->floats, r->floats);
   }

   static void MulA(sF32 *_floats, const sF32 *_oFloats) {
      // Multiply by matrix o (this * o)
      sF32 t[4*4];
      MulrA(_floats, _oFloats, t);
      CopyFromA(_floats, t);
   }

   void mul(const Matrix4f *o) {
      MulA(floats, o->floats);
   }

   static void ScalefA(sF32 *_floats, sF32 _x, sF32 _y, sF32 _z) {
      Matrix4f t;
      t.initScalef(_x, _y, _z);
      MulA(_floats, t.floats);
   }

   void scalef(sF32 _x, sF32 _y, sF32 _z) {
      ScalefA(floats, _x, _y, _z);
   }

   static void TranslatefA(sF32 *_floats, sF32 _x, sF32 _y, sF32 _z) {
      Matrix4f t;
      t.initTranslatef(_x, _y, _z);
      MulA(_floats, t.floats);
   }

   void translatef(sF32 _x, sF32 _y, sF32 _z) {
      TranslatefA(floats, _x, _y, _z);
   }

   static void RotatefA(sF32 *_floats, sF32 _x, sF32 _y, sF32 _z) {
      // (note) positive values rotate counter-clockwise, and negative values rotate clockwise (like in OpenGL)
      Matrix4f t;
      t.initRotatef(_x, _y, _z);
      MulA(_floats, t.floats);
   }

   void rotatef(sF32 _x, sF32 _y, sF32 _z) {
      RotatefA(floats, _x, _y, _z);
   }

   // by eelstork (MIT license) <https://github.com/eelstork/Matrix-Inversion/blob/master/4x4-matrix-inversion.c>
   static float invf(int i, int j, const float* m) {
      int o = 2+(j-i);
      i += 4+o;
      j += 4-o;
#define De(a,b) m[ ((j+b)%4)*4 + ((i+a)%4) ]
      float inv =
         + De( 1,-1) * De( 0, 0) * De(-1, 1)
         + De( 1, 1) * De( 0,-1) * De(-1, 0)
         + De(-1,-1) * De( 1, 0) * De( 0, 1)
         - De(-1,-1) * De( 0, 0) * De( 1, 1)
         - De(-1, 1) * De( 0,-1) * De( 1, 0)
         - De( 1,-1) * De(-1, 0) * De( 0, 1);
      return (o%2)?inv : -inv;
#undef De
   }

   static bool inverseMatrix4x4(const float *m, float *out) {
      float inv[16];
      for(int i=0;i<4;i++) for(int j=0;j<4;j++) inv[j*4+i] = invf(i,j,m);
      double D = 0;
      for(int k=0;k<4;k++) D += m[k] * inv[k*4];
      if (D == 0) return false;
      D = 1.0 / D;
      for (int i = 0; i < 16; i++)
         out[i] = (float)(inv[i] * D);
      return true;
   }

   void invert(Matrix4f *o) const {
      inverseMatrix4x4(floats, o->floats);
   }
#endif // __cplusplus

#if defined(__cplusplus)
};
extern "C" {
extern void minnie_matrix4f_initIdentity (Matrix4f *_this);
extern void minnie_matrix4f_initOrtho (Matrix4f *_this, sF32 _left, sF32 _right, sF32 _bottom, sF32 _top, sF32 _znear,  sF32 _zfar);
extern void minnie_matrix4f_mulr (const Matrix4f *_this, const Matrix4f *_o, Matrix4f *_r);
extern void minnie_matrix4f_scalef (Matrix4f *_this, sF32 _x, sF32 _y, sF32 _z);
extern void minnie_matrix4f_translatef (Matrix4f *_this, sF32 _x, sF32 _y, sF32 _z);
extern void minnie_matrix4f_rotatef (Matrix4f *_this, sF32 _x, sF32 _y, sF32 _z);
extern void minnie_matrix4f_invert (Matrix4f *_this, Matrix4f *_dest);
}
#else
} Matrix4f;
extern void minnie_matrix4f_initIdentity (Matrix4f *_this);
extern void minnie_matrix4f_initOrtho (Matrix4f *_this, sF32 _left, sF32 _right, sF32 _bottom, sF32 _top, sF32 _znear,  sF32 _zfar);
extern void minnie_matrix4f_mulr (const Matrix4f *_this, const Matrix4f *_o, Matrix4f *_r);
extern void minnie_matrix4f_scalef (Matrix4f *_this, sF32 _x, sF32 _y, sF32 _z);
extern void minnie_matrix4f_translatef (Matrix4f *_this, sF32 _x, sF32 _y, sF32 _z);
extern void minnie_matrix4f_rotatef (Matrix4f *_this, sF32 _x, sF32 _y, sF32 _z);
extern void minnie_matrix4f_invert (Matrix4f *_this, Matrix4f *_dest);
#endif

#ifdef __cplusplus
extern "C" {
#endif // __cplusplus
#ifndef MINNIE_ALLOC_DECLARED
#define MINNIE_ALLOC_DECLARED defined
typedef void *minnie_allocator_handle_t;
extern void *minnie_alloc (minnie_allocator_handle_t _allocator, sU32 _sz);
extern void minnie_free (minnie_allocator_handle_t _allocator, void *_ptr);
#endif // MINNIE_ALLOC_DECLARED
#ifdef __cplusplus
}
#endif // __cplusplus


#ifdef MINNIE_IMPLEMENTATION  // ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#if !defined(__cplusplus)
#error MINNIE_IMPLEMENTATION must be defined in a .cpp file
#endif

namespace minnie {

static sBool b_debug_op;  // echo parsed ops  2=echo curve/line/blit
static sBool b_debug_pal;
static sBool b_debug_fb;
static sBool b_debug_cubic;
static sBool b_debug_arc;
static sBool b_debug_clip2d;
static sBool b_debug_clip3d;
static sBool b_debug_fill;  // 1=show batch draw calls  2=also show individual tri draw calls   3=debug 3d transform
static sBool b_debug_multipath;
static sBool b_debug_extrude;  // 2=verbose
static sBool b_debug_line_strip;  // 2=verbose
static sBool b_debug_line;
static sBool b_debug_tess;  // 2=verbose
// static sBool b_debug_prims   = 1;  // show #points, #lines and #tris at end of file (moved to test.tks)
static sBool b_debug_edgeaa;

#if MINNIE_ALLOC_DEBUG
static sSI g_minnie_alloc_num;
static sSI g_minnie_alloc_cur;
static sSI g_minnie_alloc_max;
static sSI g_minnie_free_num;

static sSI g_vgtesselator_alloc_num;
static sSI g_vgtesselator_alloc_cur;
static sSI g_vgtesselator_alloc_max;
static sSI g_vgtesselator_free_num;
#endif // MINNIE_ALLOC_DEBUG

// Path types
#define MINNIE_PATH_TYPE_DRAW       0  // 0x84: no points / no tesselator (main draw list)
#define MINNIE_PATH_TYPE_CONVEX     1  // 0x84: no tesselator
#define MINNIE_PATH_TYPE_CONCAVE    2  // 0x85: (simple) ear-clipping tesselator
#define MINNIE_PATH_TYPE_COMPLEX    3  // 0x87: SGI/VG tesselator (can add holes with sub-paths)
#define MINNIE_PATH_TYPE_IMMEDIATE  4  // 0x8D: specialized render functions (rect, roundrect, ellipse, circle, ..)

// https://www.w3.org/TR/SVG11/painting.html#StrokeLinecapProperty
#define MINNIE_LINEJOIN_NONE   0
#define MINNIE_LINEJOIN_MITER  1
#define MINNIE_LINEJOIN_ROUND  2
#define MINNIE_LINEJOIN_BEVEL  3

#define MINNIE_LINECAP_NONE    0
#define MINNIE_LINECAP_BUTT    1
#define MINNIE_LINECAP_ROUND   2
#define MINNIE_LINECAP_SQUARE  3

struct Paint { // 28 bytes
#define MINNIE_PAINT_SOLID                0
#define MINNIE_PAINT_LINEAR               1
#define MINNIE_PAINT_RADIAL               2
#define MINNIE_PAINT_CONIC                3
#define MINNIE_PAINT_PATTERN              4
#define MINNIE_PAINT_PATTERN_ALPHA        5
#define MINNIE_PAINT_PATTERN_DECAL        6
#define MINNIE_PAINT_PATTERN_DECAL_ALPHA  7
   sSI  mode;
   struct linear_t {
      sF32 start_x;
      sF32 start_y;
      sF32 dir_x;
      sF32 dir_y;
   };

   struct radial_t {
      sF32 start_x;
      sF32 start_y;
      sF32 radius_x;
      sF32 radius_y;
   };

   struct conic_t {
      sF32 start_x;
      sF32 start_y;
      sF32 radius_x;
      sF32 radius_y;
      sF32 angle01;    // 0..1 => 0..2PI
   };
   struct pattern_t {
      sF32 start_x;
      sF32 start_y;
      sF32 dir_x;
      sF32 dir_y;
      sF32 size_x;
      sF32 size_y;
   };
   union {
      linear_t  linear;
      radial_t  radial;
      conic_t   conic;
      pattern_t pattern;
   };
};


typedef union mem32_u {
   sU32 u32;
   sS32 s32;
   sF32 f32;
} mem32_t;

typedef union cmemptr_u {
   const void *any;
   const sU8  *u8;
   const sS8  *s8;
   const sU16 *u16;
   const sS16 *s16;
   const sU32 *u32;
   const sS32 *s32;
   const sF32 *f32;
} cmemptr_t;

typedef union memptr_u {
   void *any;
   sU8  *u8;
   sS8  *s8;
   sU16 *u16;
   sS16 *s16;
   sU32 *u32;
   sS32 *s32;
   sF32 *f32;
} memptr_t;

#ifndef MINNIE_CUSTOM_ALLOC
#ifdef __cplusplus
extern "C" {
#endif // __cplusplus
void *minnie_alloc(minnie_allocator_handle_t _allocator, sU32 _sz) {
   void *ret = NULL;
   (void)_allocator;

#if MINNIE_ALLOC_DEBUG
   // (note) VG tesselator crashes when memory is not aligned to 16 bytes
   sU32 allocSz = _sz + 4*sizeof(sU32);
   sU32 *hdr = (sU32*)::malloc(allocSz);
   if(NULL != hdr)
   {
      hdr[0] = sUI(g_minnie_alloc_num);
      hdr[1] = _sz;

      g_minnie_alloc_num++;
      g_minnie_alloc_cur += sSI(_sz);
      if(g_minnie_alloc_cur > g_minnie_alloc_max)
      {
         g_minnie_alloc_max = g_minnie_alloc_cur;
      }

      Dallocprintf("[trc] minnie_alloc: serial=%d live=%d size=%u(%3.2fk) cur_total=%3.2fk\n", g_minnie_alloc_num-1, (g_minnie_alloc_num - g_minnie_free_num), _sz, Dkbytes(_sz), Dkbytes(g_minnie_alloc_cur));

      ret = (void*)(hdr + 4);
   }
#else
   ret = ::malloc(_sz);
#endif // MINNIE_ALLOC_DEBUG
   Dallocprintf("[trc] minnie_alloc: sz=%u => ret=%p\n", _sz, ret);
   return ret;
}

void minnie_free(minnie_allocator_handle_t _allocator, void *_ptr) {
   (void)_allocator;
#if MINNIE_ALLOC_DEBUG
   // Dallocprintf("[trc] minnie_free: ptr=%p\n", _ptr);
   if(NULL != _ptr)
   {
      sU32 *hdr = ((sU32*)_ptr) - 4;
      g_minnie_free_num++;
      g_minnie_alloc_cur -= (sSI)hdr[1];
      Dallocprintf("[trc] minnie_free: ptr=%p serial=%d sz=%u => new alloc_cur=%d\n", _ptr, hdr[0], hdr[1], g_minnie_alloc_cur);
      ::free((void*)hdr);
   }
#else
   ::free(_ptr);
#endif // MINNIE_ALLOC_DEBUG
   fflush(stdout);
}
#ifdef __cplusplus
}
#endif // __cplusplus

#if 0
void *minnie_realloc(minnie_allocator_handle_t _allocator, void *_ptr, sU32 _sz) {
   Dallocprintf("[trc] minnie_realloc: ptr=%p sz=%u\n", _ptr, _sz);
#if MINNIE_ALLOC_DEBUG
   void *addrNew = minnie_alloc(_allocator, _sz);
   if(NULL != addrNew)
   {
      if(NULL != _ptr)
      {
         const sU32 *hdrOld = ((const sU32*)_ptr) - 4;
         unsigned int copySz = sMIN(hdrOld[1], _sz);
         if(copySz > 0u)
         {
            ::memcpy(addrNew, _ptr, copySz);
         }
         minnie_free(_allocator, _ptr);
      }
   }
   return addrNew;
#else
   return ::realloc(_ptr, _sz);
#endif // MINNIE_ALLOC_DEBUG
}
#endif
#endif // MINNIE_CUSTOM_ALLOC


#if defined(__cplusplus)
extern "C" {
#endif // __cplusplus
void *vgtesselator_alloc(unsigned int _sz) {
   void *ret = NULL;

#if MINNIE_ALLOC_DEBUG
   // (note) / (todo) VG tesselator crashes when memory is not aligned to 16 bytes
   sU32 allocSz = _sz + 4*sizeof(sU32);
   sU32 *hdr = (sU32*)::malloc(allocSz);
   if(NULL != hdr)
   {
      hdr[0] = sUI(g_vgtesselator_alloc_num);
      hdr[1] = _sz;

      g_vgtesselator_alloc_num++;
      g_vgtesselator_alloc_cur += sSI(_sz);
      if(g_vgtesselator_alloc_cur > g_vgtesselator_alloc_max)
      {
         g_vgtesselator_alloc_max = g_vgtesselator_alloc_cur;
      }

      Dallocprintf("[trc] vgtesselator_alloc: serial=%d live=%d size=%u(%3.2fk) cur_total=%3.2fk\n", g_vgtesselator_alloc_num-1, (g_vgtesselator_alloc_num - g_vgtesselator_free_num), _sz, Dkbytes(_sz), Dkbytes(g_vgtesselator_alloc_cur));

      ret = (void*)(hdr + 4);
   }
#else
   ret = ::malloc(_sz);
#endif // MINNIE_ALLOC_DEBUG
   Dallocprintf("[trc] vgtesselator_alloc: sz=%u => ret=%p\n", _sz, ret);
   return ret;
}

void vgtesselator_free(void *_ptr) {
#if MINNIE_ALLOC_DEBUG
   // Dallocprintf("[trc] vgtesselator_free: ptr=%p\n", _ptr);
   if(NULL != _ptr)
   {
      sU32 *hdr = ((sU32*)_ptr) - 4;
      g_vgtesselator_free_num++;
      g_vgtesselator_alloc_cur -= (sSI)hdr[1];
      Dallocprintf("[trc] vgtesselator_free: ptr=%p serial=%d sz=%u => new alloc_cur=%d\n", _ptr, hdr[0], hdr[1], g_vgtesselator_alloc_cur);
      ::free((void*)hdr);
   }
#else
   ::free(_ptr);
#endif // MINNIE_ALLOC_DEBUG
   fflush(stdout);
}

void *vgtesselator_realloc(void *_ptr, unsigned int _sz) {
   Dallocprintf("[trc] vgtesselator_realloc: ptr=%p sz=%u\n", _ptr, _sz);
#if MINNIE_ALLOC_DEBUG
   void *addrNew = vgtesselator_alloc(_sz);
   if(NULL != addrNew)
   {
      if(NULL != _ptr)
      {
         const sU32 *hdrOld = ((const sU32*)_ptr) - 4;
         unsigned int copySz = sMIN(hdrOld[1], _sz);
         if(copySz > 0u)
         {
            ::memcpy(addrNew, _ptr, copySz);
         }
         vgtesselator_free(_ptr);
      }
   }
   return addrNew;
#else
   return ::realloc(_ptr, _sz);
#endif // MINNIE_ALLOC_DEBUG
}

#if defined(__cplusplus)
} // extern "C"
#endif // __cplusplus


void minnie_alloc_debug_print_stats(void) {
#if MINNIE_ALLOC_DEBUG
   Dprintf("[...] minnie_alloc_debug_print_stats: #alloc=%d #free=%d live=%d max=%3.2fk cur=%3.2fk\n", g_minnie_alloc_num, g_minnie_free_num, (g_minnie_alloc_num - g_minnie_free_num), Dkbytes(g_minnie_alloc_max), Dkbytes(g_minnie_alloc_cur));
   Dprintf("[...] vgtesselator_alloc_debug_print_stats: #alloc=%d #free=%d live=%d max=%3.2fk cur=%3.2fk\n", g_vgtesselator_alloc_num, g_vgtesselator_free_num, (g_vgtesselator_alloc_num - g_vgtesselator_free_num), Dkbytes(g_vgtesselator_alloc_max), Dkbytes(g_vgtesselator_alloc_cur));
#endif // MINNIE_ALLOC_DEBUG
}

void minnie_reset_alloc_stats(void) {
#if MINNIE_ALLOC_DEBUG
   if(0 == g_minnie_alloc_cur)
   {
      g_minnie_alloc_num = 0;
      g_minnie_free_num  = 0;
   }

   if(0 == g_vgtesselator_alloc_cur)
   {
      g_vgtesselator_alloc_num = 0;
      g_vgtesselator_free_num  = 0;
   }
#endif // MINNIE_ALLOC_DEBUG
}

sU32 i32rgba8_from_argb32(const sU32 _c32) {
   // little endian:
   //   c32: ARGB32 = b,g,r,a in memory => swap b<=>r => ABGR32 = r,g,b,a in memory
   return
      ( (_c32 & 0xFF00FFFFu) | ((_c32 & 0x000000FFu) << 16) ) |
      ( (_c32 & 0xFFFFFF00u) | ((_c32 & 0x00FF0000u) >> 16) ) ;
   // (todo) big endian
}

static inline sF32 mathLerpf(const sF32 _a, const sF32 _b, const sF32 _t) {
   return _a + (_b - _a) * _t;
}

static inline sSI mathWrapi(sSI _a, sSI _b, sSI _c) {
   if(_a < _b)
      return (_a - _b) + _c;
   else if(_a >= _c)
      return _b + (_a - _c);
   else
      return _a;
}

static sF32 f32_from_f16(sSI _v) {
   mem32_t r; r.u32 = 0;

   // Convert exponent from 5 bits (bias = 15) to 8 bits (bias = 127)
   r.u32 = (0 != _v) ? (sUI( ( (sS8(_v >> 10) & 31) -  15) + 127 ) << 23) : 0;

   // Convert mantissa bits from 10 bits to 23 bits
   r.u32 |= (_v & 1023u) << (23 - 10);

   // Add sign bit
   r.u32 |= (_v >> 15) << 31;

   return r.f32;
}


#if MINNIE_EXPORT_TRIS_EDGEAA
// #define MINNIE_EDGEAA_MAX_VERTICES_PER_PATH  4096
// #define MINNIE_EDGEAA_MAX_VERTICES_PER_PATH  65536
#define MINNIE_EDGEAA_MAX_VERTICES_PER_PATH  131072

struct VertexAA {
   sS32  x;   // float*1024
   sS32  y;   // float*1024
   sU8   r,g,b,a;
   sBool b_edge_bc;  // opposite from A  ('s')   0=AA  1=noAA(shared)
   sBool b_edge_ca;  // opposite from B  ('u')   ..
   sBool b_edge_ab;  // opposite from C  ('t')   ..
   sF32  scale_s;
   sF32  scale_t;
   sF32  scale_u;
};
#endif // MINNIE_EXPORT_TRIS_EDGEAA


// <class.png>
struct StreamReader {
   cmemptr_t data;
   cmemptr_t data_end;

  public:

   void init(const void *_data, sU32 _sz) {
      data.any = _data;
      data_end.u8 = data.u8 + _sz;
   }

   sS8 getS8(void) {
      return *data.s8++;
   }

   sU8 getU8(void) {
      return *data.u8++;
   }

   sS16 getS16(void) {
      union {
         sS16 s16;
         sU8  u8[2];
      } u;
#ifdef YAC_LITTLE_ENDIAN
      u.u8[0] = *data.u8++;
      u.u8[1] = *data.u8++;
#else
      u.u8[1] = *data.u8++;
      u.u8[0] = *data.u8++;
#endif // YAC_LITTLE_ENDIAN
      return u.s16;
   }

   sU16 getU16(void) {
      union {
         sU16 u16;
         sU8  u8[2];
      } u;
#ifdef YAC_LITTLE_ENDIAN
      u.u8[0] = *data.u8++;
      u.u8[1] = *data.u8++;
#else
      u.u8[1] = *data.u8++;
      u.u8[0] = *data.u8++;
#endif // YAC_LITTLE_ENDIAN
      return u.u16;
   }

   sF32 getF32(void) {
      // Dprintf("[trc] minnie::StreamReader::getF32: data.u8=%p\n", data.u8);
#if 1
      union {
         sF32 f32;
         sU8  u8[4];
      } u;
      u.u8[0] = *data.u8++;
      u.u8[1] = *data.u8++;
      u.u8[2] = *data.u8++;
      u.u8[3] = *data.u8++;
      return u.f32;
#else
      return *data.f32++;
#endif
   }

};


// <class.png>
struct StreamReader4 {
   StreamReader *ifs;
   sU8 cur_byte;
   sUI bit_off;

  public:

   void begin(StreamReader *_ifs) {
      ifs      = _ifs;
      cur_byte = 0u;
      bit_off  = 8u;
   }

   sU8 read4(void) {
      if(8u == bit_off)
      {
         cur_byte = ifs->getU8();
         bit_off = 0;
      }
      sU8 r = (cur_byte >> bit_off) & 15u;
      bit_off += 4u;
      return r;
   }

   sU16 read12u() {
      // unsigned
      sU16 r = read4();
      r |= (read4() << 4);
      r |= (read4() << 8);
      return r;
   }

   sS32 read12s() {
      // sign-extend
      mem32_t r; r.u32 = read4();
      r.u32 |= (read4() << 4);
      r.u32 |= (read4() << 8);
      if(r.u32 & 2048u)
         r.u32 |= 0xFFFFF000u;
      return r.s32;
   }

   void end(void) { }

};


// <class.png>
class Framebuffer {
  public:
   minnie_allocator_handle_t allocator;

   sU32     fb_idx;
   sU32     w;
   sU32     h;

#if MINNIE_SW_RENDER
   sU32     pitch;  // bytes per scanline
   memptr_t pixels;
   sBool    b_own_pixels;

   // tri_raster_aa Bitmap
   Bitmap tri_aa_bitmap;
#endif // MINNIE_SW_RENDER

  public:
   Framebuffer(void) {
      allocator    = NULL;
      fb_idx       = 0u;
      w            = 0u;
      h            = 0u;
#if MINNIE_SW_RENDER
      pitch        = 0u;
      pixels.any   = NULL;
      b_own_pixels = YAC_FALSE;
#endif // MINNIE_SW_RENDER
   }

   void free(void) {
#if MINNIE_SW_RENDER
      if(b_own_pixels)
      {
         minnie_free(allocator, pixels.any);
         b_own_pixels = YAC_FALSE;
      }
      pixels.any = NULL;
      pitch = 0u;
#endif // MINNIE_SW_RENDER
      w = h = 0u;
   }

   ~Framebuffer() {
      free();
   }

   sBool init(minnie_allocator_handle_t _allocator, sU32 _fbIdx, sU32 _w, sU32 _h, sU32 _pitch, void *_pixelsOrNull) {
      free();
      allocator = _allocator;
      w = _w;
      h = _h;
#if MINNIE_SW_RENDER
      if(NULL == _pixelsOrNull)
      {
         pitch        = w * sizeof(sU32);
         pixels.any   = minnie_alloc(allocator, sizeof(h * pitch));
         b_own_pixels = (NULL != pixels.any);
         Dinitprintf("[dbg] minnie::Framebuffer::init: alloc sz=(%u,%u) pitch=%u => pixels=%p\n", w, h, pitch, pixels.any);
      }
      else
      {
         pixels.any   = _pixelsOrNull;
         pitch        = _pitch;
         b_own_pixels = YAC_FALSE;
         Dinitprintf("[dbg] minnie::Framebuffer::init: ref sz=(%u,%u) pitch=%u => pixels=%p\n", w, h, pitch, pixels.any);
      }

      // Copy to Bitmap struct for renderTriToBitmap()
      tri_aa_bitmap.s.x = (sS32)w;
      tri_aa_bitmap.s.y = (sS32)h;
      tri_aa_bitmap.data.any = pixels.any;
      tri_aa_bitmap.stride = (sS32)pitch;

      return (NULL != pixels.any);
#else
      return YAC_TRUE;
#endif // MINNIE_SW_RENDER
   }

};


// <class.png>
struct FramebufferOverride {
   memptr_t pixels;
   sU32     w;
   sU32     h;
   sU32     pitch;  // bytes per scanline
};


// <class.png>
class IntArray {
  public:
   minnie_allocator_handle_t allocator;
   memptr_t elements;
   sBool    b_own_elements;
   sU32     num_elements;
   sU32     max_elements;

  public:

   IntArray(void) {
      allocator      = NULL;
      elements.any   = NULL;
      b_own_elements = YAC_FALSE;
      num_elements   = 0u;
      max_elements   = 0u;
   }

   void free(void) {
      if(b_own_elements)
      {
         Dtorprintf("~IntArray this=%p (max=%u)\n", this, max_elements);
         minnie_free(allocator, elements.any);
         b_own_elements = YAC_FALSE;
      }
      elements.any = NULL;
      max_elements = num_elements = 0u;
   }

   ~IntArray() {
      free();
   }

   sBool init(minnie_allocator_handle_t _allocator, sU32 _maxElements, void *_elementsOrNull) {
      free();
      allocator = _allocator;
      num_elements = max_elements = 0u;
      b_own_elements = YAC_FALSE;
      if(NULL == _elementsOrNull)
      {
         elements.any = minnie_alloc(allocator, sizeof(sS32) * _maxElements);
         if(NULL != elements.any)
         {
            b_own_elements = YAC_TRUE;
            max_elements = _maxElements;
         }
      }
      else
      {
         elements.any = _elementsOrNull;
         max_elements = _maxElements;
      }
      return (NULL != elements.any);
   }

   void empty(void) {
      num_elements  = 0u;
   }

   void add(sS32 _i) {
#if MINNIE_ARRAY_BOUNDARY_CHECK
      if(num_elements >= max_elements)
      {
         Derrorprintf("[---] minnie::IntArray::add: out of bounds (max=%u)\n", max_elements);
         return;
      }
#endif // MINNIE_ARRAY_BOUNDARY_CHECK
      elements.s32[num_elements++] = _i;
   }

   void addU32(sU32 _i) {
#if MINNIE_ARRAY_BOUNDARY_CHECK
      if(num_elements >= max_elements)
      {
         Derrorprintf("[---] minnie::IntArray::addU32: out of bounds (max=%u)\n", max_elements);
         return;
      }
#endif // MINNIE_ARRAY_BOUNDARY_CHECK
      elements.u32[num_elements++] = _i;
   }

   void add3(sS32 _a, sS32 _b, sS32 _c) {
#if MINNIE_ARRAY_BOUNDARY_CHECK
      if(num_elements + 3u > max_elements)
      {
         Derrorprintf("[---] minnie::IntArray::add3: out of bounds (max=%u)\n", max_elements);
         return;
      }
#endif // MINNIE_ARRAY_BOUNDARY_CHECK
      elements.s32[num_elements++] = _a;
      elements.s32[num_elements++] = _b;
      elements.s32[num_elements++] = _c;
   }

   sS32 get(sUI _idx) const {
#if MINNIE_ARRAY_BOUNDARY_CHECK
      if(_idx >= num_elements)
      {
         Derrorprintf("[---] minnie::IntArray::get: idx %u out of bounds (num=%u)\n", _idx, num_elements);
         return 0;
      }
#endif // MINNIE_ARRAY_BOUNDARY_CHECK
      return elements.s32[_idx];
   }

   sU32 getU32(sUI _idx) const {
#if MINNIE_ARRAY_BOUNDARY_CHECK
      if(_idx >= num_elements)
      {
         Derrorprintf("[---] minnie::IntArray::getU32: idx %u out of bounds (num=%u)\n", _idx, num_elements);
         return 0;
      }
#endif // MINNIE_ARRAY_BOUNDARY_CHECK
      return elements.u32[_idx];
   }

   void copyFrom(const IntArray *_o) {
#if MINNIE_ARRAY_BOUNDARY_CHECK
      if(_o->num_elements > max_elements)
      {
         Derrorprintf("[---] minnie::IntArray::copyFrom: out of bounds (need=%u max=%u)\n", _o->num_elements, max_elements);
         return;
      }
#endif // MINNIE_ARRAY_BOUNDARY_CHECK
      ::memcpy(elements.any, _o->elements.any, sizeof(sS32) * _o->num_elements);
      num_elements = _o->num_elements;
   }

   sBool alloc(sUI _max) {
      free();
      elements.any = minnie_alloc(allocator, sizeof(sS32) * _max);
      if(NULL != elements.any)
      {
         b_own_elements = YAC_TRUE;
         max_elements = _max;
         return YAC_TRUE;
      }
      return YAC_FALSE;
   }

   sBool identity(const sUI _num) {
      if(max_elements < _num)
      {
         if(!alloc(_num))
            return YAC_FALSE;
      }
      num_elements = _num;
      for(sUI i = 0u; i < num_elements; i++)
         elements.s32[i] = i;
      return YAC_TRUE;
   }

};


// <class.png>
class FloatArray {
  public:
   minnie_allocator_handle_t allocator;
   memptr_t elements;
   sBool    b_own_elements;
   sU32     num_elements;
   sU32     max_elements;

  public:

   FloatArray(void) {
      allocator      = NULL;
      elements.any   = NULL;
      num_elements   = 0u;
      max_elements   = 0u;
      elements.any   = NULL;
      b_own_elements = YAC_FALSE;
   }

   void free(void) {
      if(b_own_elements)
      {
         Dtorprintf("~FloatArray this=%p (elements=%p max=%u)\n", this, elements.any, max_elements);
         minnie_free(allocator, elements.any);
         b_own_elements = YAC_FALSE;
      }
      elements.any = NULL;
      max_elements = num_elements = 0u;
   }

   ~FloatArray() {
      free();
   }

   sBool init(minnie_allocator_handle_t _allocator, sU32 _maxElements, void *_elementsOrNull) {
      free();
      allocator = _allocator;
      num_elements = max_elements = 0u;
      b_own_elements = YAC_FALSE;
      if(NULL == _elementsOrNull)
      {
         elements.any = minnie_alloc(allocator, sizeof(sF32) * _maxElements);
         Dinitprintf("[trc] minnie::FloatArray::init: this=%p max=%u => alloc elements=%p\n", this, _maxElements, elements.any);
         if(NULL != elements.any)
         {
            b_own_elements = YAC_TRUE;
            max_elements = _maxElements;
         }
      }
      else
      {
         elements.any = _elementsOrNull;
         max_elements = _maxElements;
         Dinitprintf("[trc] minnie::FloatArray::init: this=%p max=%u => ref elements=%p\n", this, _maxElements, elements.any);
      }
      return (NULL != elements.any);
   }

   void empty(void) {
      num_elements  = 0u;
   }

   sBool isEmpty(void) {
      return (0u == num_elements);
   }

   sBool resize(sUI _num) {
      if(b_own_elements)
      {
         sF32 *ne = (sF32*)minnie_alloc(allocator, sizeof(sF32) * _num);
         if(NULL != ne)
         {
            sUI copyNum = sMIN(num_elements, _num);
            ::memcpy((void*)ne, elements.any, sizeof(sF32) * copyNum);
            minnie_free(allocator, elements.any);
            elements.f32 = ne;
            return YAC_TRUE;
         }
         return YAC_FALSE;
      }
      return YAC_FALSE;
   }

   void add2(sF32 _x, sF32 _y) {
#if MINNIE_ARRAY_BOUNDARY_CHECK
      if(num_elements + 2u > max_elements)
      {
         if(!resize(Dgrowarray(num_elements + 2u)))
         {
            Derrorprintf("[---] minnie::FloatArray::add2: out of bounds (max=%u)\n", max_elements);
            return;
         }
      }
#endif // MINNIE_ARRAY_BOUNDARY_CHECK
      elements.f32[num_elements++] = _x;
      elements.f32[num_elements++] = _y;
   }

   void add2ui(sUI _x, sUI _y) {
      add2((sF32)_x, (sF32)_y);
   }

   void add3(sF32 _x, sF32 _y, sF32 _z) {
#if MINNIE_ARRAY_BOUNDARY_CHECK
      if(num_elements + 3u > max_elements)
      {
         if(!resize(Dgrowarray(num_elements + 3u)))
         {
            Derrorprintf("[---] minnie::FloatArray::add3: out of bounds (max=%u)\n", max_elements);
            return;
         }
      }
#endif // MINNIE_ARRAY_BOUNDARY_CHECK
      elements.f32[num_elements++] = _x;
      elements.f32[num_elements++] = _y;
      elements.f32[num_elements++] = _z;
   }

   sF32 get(sUI _idx) const {
#if MINNIE_ARRAY_BOUNDARY_CHECK
      if(_idx >= num_elements)
      {
         Derrorprintf("[---] minnie::FloatArray::get: out of bounds (num=%u)\n", num_elements);
         return 0.0f;
      }
#endif // MINNIE_ARRAY_BOUNDARY_CHECK
      return elements.f32[_idx];
   }

   sF32 getRev(sUI _idx) const {
#if MINNIE_ARRAY_BOUNDARY_CHECK
      if(_idx >= num_elements)
      {
         Derrorprintf("[---] minnie::FloatArray::getRev: revIdx=%u out of bounds (num=%u)\n", _idx, num_elements);
         return 0.0f;
      }
#endif // MINNIE_ARRAY_BOUNDARY_CHECK
      return elements.f32[num_elements - 1u - _idx];
   }

   void copyFrom(const FloatArray *_o) {
#if MINNIE_ARRAY_BOUNDARY_CHECK
      if(_o->num_elements > max_elements)
      {
         Derrorprintf("[---] minnie::FloatArray::copyFrom: out of bounds (need=%u max=%u)\n", _o->num_elements, max_elements);
         return;
      }
#endif // MINNIE_ARRAY_BOUNDARY_CHECK
      ::memcpy(elements.any, _o->elements.any, sizeof(sF32) * _o->num_elements);
      num_elements = _o->num_elements;
   }

   void debugPrint2(const char *_msg) const {
      Dprintf("%s",_msg);
      for(sUI i = 0u; (i+1u) < num_elements; i+=2u)
      {
         if(i > 0u)
         {
            Dprintf(", ");
         }
         Dprintf("(%f;%f)", elements.f32[i], elements.f32[i+1]);
      }
      Dprintf("\n");
   }

};


// <class.png>
template <class T> class PointerArray {
  public:
   minnie_allocator_handle_t allocator;
   T **elements;
   sBool b_own_elements;
   sU32  num_elements;
   sU32  max_elements;

  public:

   PointerArray(void) {
      allocator      = NULL;
      elements       = NULL;
      num_elements   = 0u;
      max_elements   = 0u;
      b_own_elements = YAC_FALSE;
   }

   void free(void) {
      if(b_own_elements)
      {
         Dtorprintf("~PointerArray this=%p (num=%u max=%u)\n", this, num_elements, max_elements);
      }
      for(sUI i = 0u; i < num_elements; i++)
      {
         if(NULL != elements[i])
         {
            // Dprintf("[>>>] minnie::PointerArray: begin destruct element %u\n", i);
            elements[i]->~T();
            // Dprintf("[>>>] minnie::PointerArray: end destruct element %u\n", i);
            minnie_free(allocator, (void*)elements[i]);
            // Dprintf("[>>>] minnie::PointerArray: element %u freed\n", i);
            elements[i] = NULL;
         }
      }
      if(b_own_elements)
      {
         minnie_free(allocator, (void*)elements);
         b_own_elements = YAC_FALSE;
      }
      elements = NULL;
      max_elements = num_elements = 0u;
   }

   ~PointerArray() {
      free();
   }

   sBool init(minnie_allocator_handle_t _allocator, sU32 _maxElements, void *_elementsOrNull) {
      free();
      allocator = _allocator;
      num_elements = max_elements = 0u;
      b_own_elements = YAC_FALSE;
      if(NULL == _elementsOrNull)
      {
         const sUI allocSz = sizeof(T*) * _maxElements;
         elements = (T**)minnie_alloc(allocator, allocSz);
         Dallocprintf("[>>>] alloc PointerArray max=%u (%u bytes) => elements=%p\n", _maxElements, allocSz, elements);
         if(NULL != elements)
         {
            b_own_elements = YAC_TRUE;
            max_elements = _maxElements;
         }
      }
      else
      {
         elements = (T**)_elementsOrNull;
         max_elements = _maxElements;
      }
      Dinitprintf("[>>>] minnie::PointerArray::init: LEAVE this=%p num=%u max=%u\n", this, num_elements, max_elements);
      return (NULL != elements);
   }

   void empty(void) {
      num_elements  = 0u;
   }

   T *addNew(void) {
#if MINNIE_ARRAY_BOUNDARY_CHECK
      // Dprintf("[>>>] minnie::PointerArray::addNew: this=%p num=%u max=%u\n", this, num_elements, max_elements);
      if(num_elements >= max_elements)
      {
         Derrorprintf("[---] minnie::PointerArray::addNew: out of bounds (max=%u)\n", max_elements);
         return NULL;
      }
#endif // MINNIE_ARRAY_BOUNDARY_CHECK
      T *o = (T*)minnie_alloc(allocator, sizeof(T));
      // Dprintf("[>>>] minnie::PointerArray::addNew: this=%p => o=%p (num is now %u)\n", this, o, (num_elements+1u));
      new(o)T();
      elements[num_elements++] = o;
      return o;
   }

   T *get(sUI _idx) const {
#if MINNIE_ARRAY_BOUNDARY_CHECK
      if(_idx >= num_elements)
      {
         Derrorprintf("[---] minnie::PointerArray::get: idx=%u out of bounds (num=%u)\n", _idx, num_elements);
         return NULL;
      }
#endif // MINNIE_ARRAY_BOUNDARY_CHECK
      return elements[_idx];
   }

   T *getRev(sUI _idx) const {
#if MINNIE_ARRAY_BOUNDARY_CHECK
      if(_idx >= num_elements)
      {
         Derrorprintf("[---] minnie::PointerArray::getRev: revIdx=%u out of bounds (num=%u)\n", _idx, num_elements);
         return NULL;
      }
#endif // MINNIE_ARRAY_BOUNDARY_CHECK
      return elements[num_elements - 1u - _idx];
   }

};

// <class.png>
struct Vector3f {
  public:
   sF32 x, y, z;

   void init(sF32 _x, sF32 _y, sF32 _z) {
      x = _x;
      y = _y;
      z = _z;
   }

   void subFrom(const Vector3f *_a, const Vector3f *_b) {
      x = _a->x - _b->x;
      y = _a->y - _b->y;
      z = _a->z - _b->z;
   }

   inline sF32 dot(const Vector3f *_o) const {
      return x*_o->x + y*_o->y + z*_o->z;
   }

   static inline sF32 Dot(const Vector3f *_a, const Vector3f *_b) {
      return _a->x * _b->x + _a->y * _b->y + _a->z * _b->z ;
   }

   sF32 getAbs(void) const {
      return ::sqrtf(x*x + y*y + z*z);
   }

   void diffUnit(const Vector3f *_a, const Vector3f *_b) {
      // b - a
      x = _b->x - _a->x;
      y = _b->y - _a->y;
      z = _b->z - _a->z;

      // calc length
      sF32 l =  ::sqrtf(x * x + y * y + z * z);

      // normalize
      if(0.0f != l)
      {
         l = 1.0f / l;
         x *= l;
         y *= l;
         z *= l;
      }
      else
      {
         x = 0.0f;
         y = 0.0f;
         z = 0.0f;
      }
   }

   sF32 distanceToPlane(const Vector3f *_q, const Vector3f *_n) const {
      Vector3f v;
      v.subFrom(this, _q);
      const sF32 nAbs = _n->getAbs();
      return (0.0f != nAbs) ? (v.dot(_n) / nAbs) : 999999999.0f;
   }

   sBool intersectPlane(const Vector3f *_q, const Vector3f *_n, const Vector3f *_p1, const Vector3f *_p2) {
      Vector3f pDir; pDir.diffUnit(_p1, _p2);  // pDir = normalize(p2 - p1)

      const sF32 dotNQ = Dot(_n, _q);
      const sF32 dotN1 = Dot(_n, _p1);
      const sF32 dotND = Dot(_n, &pDir);

      if(0.0f != dotND)
      {
         const sF32 t = (dotNQ - dotN1) / dotND;
         x = _p1->x + pDir.x * t;
         y = _p1->y + pDir.y * t;
         z = _p1->z + pDir.z * t;
         return YAC_TRUE;
      }
      else
      {
         // fix GCC warning
         x = 0.0f;
         y = 0.0f;
         z = 0.0f;
      }

      // colinear
      return YAC_FALSE;
   }

   void divzTo(Vector2f *_v2) {
      if(z > 0.0f)
      {
         _v2->x = x / z;
         _v2->y = y / z;
      }
      else
      {
         _v2->x = 0.0f;
         _v2->y = 0.0f;
      }
   }

};


// <class.png>
struct Matrix2x3f {
   // row major
  public:
   sF32 floats[2*3];

   void initIdentity(void) {
      TM2x3F(0, 0) = 1.0f;  TM2x3F(0, 1) = 0.0f;  TM2x3F(0, 2) = 0.0f;
      TM2x3F(1, 0) = 0.0f;  TM2x3F(1, 1) = 1.0f;  TM2x3F(1, 2) = 0.0f;
   }

   void mulv(Vector2f *_v) const {
      sF32 t[2]; t[0] = _v->x; t[1] = _v->y;
      _v->x = floats[0]*t[0] + floats[1]*t[1] + floats[2];
      _v->y = floats[3]*t[0] + floats[4]*t[1] + floats[5];
   }

   void copyFrom(const Matrix2x3f *_o) {
      ::memcpy(floats, _o->floats, sizeof(floats));
   }

};



// <class.png>
class ShapePolyline {

  protected:
   const FloatArray *line_vertices;
   FloatArray *v_tri;  // triangle mesh vertices (out)

   sF32  const_line_width;           // radius (total_w = const_line_width*2)
   sBool b_line_closed;
   sF32  line_miter_limit;           // [def=32.0]
#define LINE_BEVEL_FB_DIST  4.0f
   sUI   line_joint_type;            // 1=miter, 2=round, 3=bevel  [def=bevel]
   sUI   line_cap_type;              // 1=butt, 2=round, 3=square  [def=butt]
   sUI   num_div_round_line_joint;   // [def=11]
   sU16  line_pattern;               // [def=#ffff(solid)]
#define LINE_VIS_MIN_ANG 0.2f        // [def=0.2]


  public:

   void setLineVerticesRef(FloatArray *_a) {
      line_vertices = _a;
   }

   void setTriVerticesRef(FloatArray *_a) {
      v_tri = _a;
   }

   void setLineWidth(sF32 _w) {
      // (note) the total effective line width is (w * 2)
      // Dprintf("[trc] minnie::ShapePolyline::setLineWidth w=%f\n", _w);
      const_line_width = _w;
   }

   void setEnableClosed(sBool _bEnable) {
      b_line_closed = _bEnable;
   }

   void setLineJointType(sUI _type) {
      // Dprintf("[trc] minnie::ShapePolyline::setLineJointType(%u)\n", _type);
      line_joint_type = _type;
   }

   void setLineCapType(sUI _type) {
      line_cap_type = _type;
   }

   void setMiterLimit(sF32 _f) {
      line_miter_limit = _f;
   }

   void setNumDivRoundLineJoint(sUI _num) {
      num_div_round_line_joint = sMAX(MINNIE_MIN_DIV_ROUND_LINE_JOINT, _num);
   }

   void setLinePattern (sU16 _pattern) {
      line_pattern = _pattern;
   }

  protected:
   void addTri(const Vector2f *_vLT,
               const Vector2f *_vRT,
               const Vector2f *_vRB
               ) {
      v_tri->add2(_vLT->x, _vLT->y);
      v_tri->add2(_vRT->x, _vRT->y);
      v_tri->add2(_vRB->x, _vRB->y);
   }

   void addQuad(const Vector2f *_vLT,
                const Vector2f *_vRT,
                const Vector2f *_vRB,
                const Vector2f *_vLB
                ) {
      v_tri->add2(_vLT->x, _vLT->y);
      v_tri->add2(_vRT->x, _vRT->y);
      v_tri->add2(_vRB->x, _vRB->y);

      v_tri->add2(_vLT->x, _vLT->y);
      v_tri->add2(_vRB->x, _vRB->y);
      v_tri->add2(_vLB->x, _vLB->y);
   }

   void addRoundLineJoint_bezier(const Vector2f *_vCtr,
                                 const Vector2f *_vL,
                                 const Vector2f *_vMiter,
                                 const Vector2f *_vR,
                                 const sUI _numDiv
                                 ) {

      sF32 aStep = 1.0f / (_numDiv - 1u);
      sF32 a = aStep;

      Vector2f vPrev; vPrev = _vL;
      Vector2f vCur;
      Vector2f vCtr; vCtr = _vCtr;

      Vector2f vDirL; vDirL.subFrom(_vMiter, _vL);
      Vector2f vDirR; vDirR.subFrom(_vMiter, _vR);
      Vector2f vDir;
      Vector2f vMidL;
      Vector2f vMidR;

      for(sUI divIdx = 0u; divIdx < _numDiv - 1u; divIdx++)
      {
         vMidL.mulfFrom(&vDirL, a);
         vMidR.mulfFrom(&vDirR, 1.0f - a);
         vMidL.add(_vL);
         vMidR.add(_vR);
         vDir.subFrom(&vMidR, &vMidL);
         vCur.mulfFrom(&vDir, a);
         vCur.add(&vMidL);

         addTri(&vCtr, &vPrev, &vCur);

         // Next vertex
         vPrev = vCur;
         a += aStep;
      }
   }

#ifdef MINNIE_CAP_BEZIER2
   void addRoundLineCap_bezier2(const Vector2f *_vL,
                                const Vector2f *_vDir,
                                const Vector2f *_vR,
                                const sUI _numDiv
                                ) {
      // cubic
      const sF32 aStep = 1.0f / (_numDiv - 1u);
      sF32 a = aStep;

      Vector2f vPrev; vPrev = _vL;
      Vector2f vCur;

      Vector2f vMidL;
      Vector2f vMidC;
      Vector2f vMidR;
      Vector2f vC1; vC1.addFrom(_vL, _vDir);
      Vector2f vC2; vC2.addFrom(_vR, _vDir);
      Vector2f vQ0;
      Vector2f vQ1;

      for(sUI divIdx = 0u; divIdx < _numDiv - 1u; divIdx++)
      {
         vMidL.lerpFrom(_vL,    &vC1  , a);
         vMidC.lerpFrom(&vC1,   &vC2,   a);
         vMidR.lerpFrom(&vC2,   _vR,    a);
         vQ0  .lerpFrom(&vMidL, &vMidC, a);
         vQ1  .lerpFrom(&vMidC, &vMidR, a);
         vCur .lerpFrom(&vQ0,   &vQ1,   a);

         addTri(&vPrev, &vCur, _vR);

         // Next vertex
         vPrev = vCur;
         a += aStep;
      }
   }
#else
   void addRoundLineCap_bezier(const Vector2f *_vL,
                               const Vector2f *_vMiter,
                               const Vector2f *_vR,
                               const sUI _numDiv
                               ) {
      // quadratic
      const sF32 aStep = 1.0f / (_numDiv - 1u);
      sF32 a = aStep;

      Vector2f vPrev; vPrev = _vL;
      Vector2f vCur;

      Vector2f vDirL; vDirL.subFrom(_vMiter, _vL);
      Vector2f vDirR; vDirR.subFrom(_vMiter, _vR);
      Vector2f vDir;
      Vector2f vMidL;
      Vector2f vMidR;

      for(sUI divIdx = 0u; divIdx < _numDiv - 1u; divIdx++)
      {
         vMidL.mulfFrom(&vDirL, a);
         vMidR.mulfFrom(&vDirR, 1.0f - a);
         vMidL.add(_vL);
         vMidR.add(_vR);
         vDir.subFrom(&vMidR, &vMidL);
         vCur.mulfFrom(&vDir, a);
         vCur.add(&vMidL);

         addTri(&vPrev, &vCur, _vR);

         // Next vertex
         vPrev = vCur;
         a += aStep;
      }
   }
#endif // MINNIE_CAP_BEZIER2

   // (todo) remove pattern ?
   void tesselatePolyline(const FloatArray *_vertices,
                          const sBool       _bClosed,
                          const sU16        _pattern
                          ) {
      // // // allocTriVertices(_vertices.numElements * (12/2));
      // // // queueVBOUpdate();

      const sUI numVertices = _vertices->num_elements / 2u;

      Vector2f vStart;
      Vector2f vStartLast;
      /* sF32 wStart; */
      /* sF32 wStartLast; */

      Vector2f vEnd;
      /* sF32 wEnd; */
      /* sF32 wFirst; */

      /* sF32 wStartLastSclL; */
      /* sF32 wStartLastSclR; */
      /* sF32 wEndLastSclL; */
      /* sF32 wEndLastSclR; */
      /* sF32 wStartSclL; */
      /* sF32 wStartSclR; */
      /* sF32 wEndSclL; */
      /* sF32 wEndSclR; */
      /* sF32 wEndSclLFirst; */
      /* sF32 wEndSclRFirst; */

      Vector2f vTmp;
      Vector2f vTmp2;

      Vector2f nLine;

      Vector2f vStartL;
      Vector2f vStartR;
      Vector2f vEndL;
      Vector2f vEndR;

      Vector2f vStartLastL;
      Vector2f vStartLastR;
      Vector2f vEndLastL;
      vEndLastL.init(0.0f, 0.0f); // fix GCC warning
      Vector2f vEndLastR;
      vEndLastR.init(0.0f, 0.0f); // fix GCC warning

      Vector2f vDirLast;
      vDirLast.init(0.0f, 0.0f); // fix GCC warning
      int skipQuad = 0;
      /* int segIdx = 0; */

      if(0 == _pattern)
         return;
      sU16 patternBit = _bClosed ? (1 << 0) : (1 << (15-(numVertices & 15)));
      /* sBool bDrawQuadPrev = YAC_FALSE; */

      if(_bClosed)
      {
         skipQuad = 1;
         vStart.init(_vertices->get( (numVertices-1u) * 2u +0u),
                     _vertices->get( (numVertices-1u) * 2u +1u)
                     );
         /* wStart = const_line_width; */
      }
      else
      {
         vStart.init(_vertices->get(0),
                     _vertices->get(1)
                     );
         /* wStart = const_line_width; */
      }

      /* wFirst = wStart; */


      /* /\* float wStartSclLFirst = wStartSclL; *\/ */
      /* /\* float wStartSclRFirst = wStartSclR; *\/ */

      // if(null != left_widths)
      // {
      //    trace "xxx wFirst="+wFirst+" const_line_width="+const_line_width+" factor="+((wFirst / const_line_width))+" shape_left.const_line_width="+shape_left.const_line_width;
      //    left_widths.add(mathMaxf(0.5f, (wFirst / const_line_width) * shape_left.const_line_width));
      // }

      // if(null != right_widths)
      //    right_widths.add(mathMaxf(0.5f, (wFirst / const_line_width) * shape_right.const_line_width));

      if(2u == numVertices)
      {
         // (todo) special case: single segment polyline
      }

      /* int aaEdgeFlags; */

      sUI vertexIdx = _bClosed ? 0u : 1u;  // current line segment end vertex
      sUI vertexIterIdx = 0u;

      Vector2f vISFirst;
      vISFirst.init(0.0f, 0.0f); // fix GCC warning
      /* sF32 wISSclFirst; */

      sBool bFirstQuad = YAC_TRUE;

#ifndef MINNIE_CAP_BEZIER2
      Vector2f vCapCtr;
      Vector2f vCapOuter;
#endif // MINNIE_CAP_BEZIER2

      const sBool bMiter = (MINNIE_LINEJOIN_MITER == line_joint_type);
      const sBool bRound = (MINNIE_LINEJOIN_ROUND == line_joint_type);

      for(sUI loopVtxIdx = 0u; loopVtxIdx < numVertices + (_bClosed*2); loopVtxIdx++)
      {
         vEnd.init(_vertices->get(vertexIdx*2u + 0u),
                   _vertices->get(vertexIdx*2u + 1u)
                   );

         /* wEnd = const_line_width; */

         // Line start / end normals scaled to line start / end width
         nLine.init(vStart.y - vEnd.y, vEnd.x - vStart.x);
         nLine.unitScale(const_line_width);
         // nLine.unitScale2f(const_line_width*1.5f, const_line_width*0.5f);

         // Extrude start and end
         vStartL.init(vStart.x - nLine.x, vStart.y - nLine.y);
         vStartR.init(vStart.x + nLine.x, vStart.y + nLine.y);
         vEndL.init(vEnd.x - nLine.x, vEnd.y - nLine.y);
         vEndR.init(vEnd.x + nLine.x, vEnd.y + nLine.y);

         Vector2f vDir; vDir.init(vEnd.x - vStart.x, vEnd.y - vStart.y);
         Vector2f vDirCap;

         if(0u == vertexIdx)
            patternBit = 1u;

         sBool bDrawQuad = (0u != (_pattern & patternBit));
         sU16 patternBitNext;
         if( (vertexIdx+1u) == numVertices )
            patternBitNext = 1u;
         else
            patternBitNext = mathWrapi(patternBit << 1, 0, 65535);
         sBool bDrawQuadNext = (0u != (_pattern & patternBitNext));
         sBool bAllowJoint = bDrawQuad && bDrawQuadNext;

         Vector2f vCapL;
         Vector2f vCapR;

         if(vertexIterIdx > 0u)
         {
            sBool bDrawSeg = bDrawQuad && !skipQuad && (vertexIterIdx >= (0u + _bClosed));

            // Calc winding
            sBool bLastVertex  = (vertexIterIdx == (numVertices - 1u + _bClosed*2u));
            if(!bLastVertex || _bClosed)
            {
               Vector2f vIS;
               Vector2f vLT;
               Vector2f vRT;
               /* float    wISScl; */

               Vector2f vMiterOrig;
               Vector2f vMiter;
               Vector2f vMiterL;
               Vector2f vMiterR;
               Vector2f vMiterStart;
               Vector2f vMiterEnd;
               /* float    wMiterScl; */
               /* float    wMiterSclL; */
               /* float    wMiterSclR; */

               Vector2f vLTDraw;
               Vector2f vRTDraw;
               Vector2f vISDraw;

               int winding = int( (vDirLast.x*vDir.y - vDirLast.y * vDir.x) * 16.0 );

               sF32 t;
               sF32 h;

               sBool bBevel = (MINNIE_LINEJOIN_BEVEL == line_joint_type);

               if(winding > 0)
               {
                  // Right turn joint

                  // Calc intersection between vStartLastR<>vEndLastR and vStartR<>vEndR
                  if(1 && _bClosed && (vertexIterIdx == numVertices+1))
                  {
                     /* if(b_debug) */
                     /*    trace "xxx <right> load vIS="+vIS+" vertexIdx="+vertexIdx; */
                     vIS = vISFirst;
                     /* wISScl = wISSclFirst; */
                  }
                  else
                  {
                     h = 0.0f;
                     vTmp.subFrom(&vStartR, &vEndLastR);
                     if(vTmp.getAbs() < 2.0f)
                     {
                        vIS.addFrom(&vStartR, &vEndLastR);
                        vIS.mulf(0.5f);
                        /* wISScl = wEndLastSclR;  // [02Apr2024] */
                        h = -999999.0f;
                     }
                     else
                     {
                        vTmp.subFrom(&vEndLastR, &vStartLastR);
                        vTmp2.subFrom(&vEndR, &vStartR);
                        vTmp.unit();
                        vTmp2.unit();
                        t = (vTmp.x*vTmp2.y - vTmp.y*vTmp2.x);

                        if(sABS(t) < LINE_VIS_MIN_ANG)
                        {
                           vIS.addFrom(&vStartR, &vEndLastR);
                           vIS.mulf(0.5f);
                           /* wISScl = wEndLastSclR;  // [02Apr2024] */
                           h = -999999.0f;
                        }

                        // trace "xxx vTmp="+vTmp+" vTmp2="+vTmp2+" vTmp X vTmp2="+t+" => h="+h;
                     }

                     if(h > -999999.0f)
                     {
                        h = vIS.intersect(&vStartLastR, &vEndLastR,
                                          &vStartR, &vEndR,
                                          YAC_FALSE/*bExtrapolate*/
                                          );
                        /* if!(0.0f <= h <= 1.0) */
                        if(h < 0.0f || h > 1.0f)
                        {
                           vIS = vStartR;
                           /* wISScl = wStartSclR; */
                        }
                        else
                        {
                           /* wISScl = mathLerpf(wStartLastSclR, wEndLastSclR, h); */
                        }
                     }
                  }

                  // if(b_debug)
                  //    trace "xxx <right> vIS="+vIS+" h="+h;

                  vEndLastR = vIS;
                  vStartR   = vIS;

                  /* wEndLastSclR = wISScl; */
                  /* wStartSclR   = wISScl; */

                  // trace "xxx vertexIdx="+vertexIdx+" vertexIterIdx="+vertexIterIdx+" vIS="+vIS;

                  if(_bClosed && (vertexIterIdx == 1u))
                  {
                     /* if(b_debug) */
                     /*    trace "xxx save vIS="+vIS+" vertexIdx="+vertexIdx; */
                     vISFirst = vIS;
                     /* wISSclFirst = wISScl; */
                  }

                  /* if(b_debug) */
                  /*    trace "xxx <right> h="+h+" vIS="+vIS+"  vIS_int=("+int(vIS.x)+";"+int(vIS.y)+")"; */

                  // Fall back to Bevel joints ?
                  vTmp.subFrom(&vStartL, &vEndLastL);
                  if(bMiter)
                     bBevel |= (vTmp.getAbs() <= LINE_BEVEL_FB_DIST);

                  ////if(!bBevel)
                  if(bMiter || bRound)
                  {
                     // Calc miter intersection (right turn)
                     h = vMiterOrig.intersect(&vStartLastL, &vEndLastL,
                                              &vEndL, &vStartL,
                                              YAC_TRUE/*bExtrapolate*/
                                              );

                     vTmp.subFrom(&vMiterOrig, &vStart);

                     /* wMiterScl = mathLerpf(wStartLastSclL, wEndLastSclL, h); */
                     /* wMiterSclL = wMiterScl; */
                     /* wMiterSclR = wMiterScl; */

                     /* if(b_debug) */
                     /*    trace "xxx miterLen="+vTmp.abs+" line_miter_limit="+line_miter_limit+" h="+h; */

                     if(vTmp.getAbs() > line_miter_limit)
                     {
                        vMiter.unitScaleFrom(&vTmp, line_miter_limit);
                        vMiter.add(&vStart);

                        vTmp.subFrom(&vMiterOrig, &vEndLastL);

                        vMiterStart.subFrom(&vEndLastL, &vEndLastL); // (todo) 0!??
                        vMiterStart.add(&vMiter);
                        vMiterEnd.subFrom(&vStartL, &vEndLastL);
                        vMiterEnd.add(&vMiter);

                        vMiterL.intersect(&vEndLastL, &vMiterOrig, &vMiterStart, &vMiterEnd,   YAC_TRUE/*bExtrapolate*/);
                        vMiterR.intersect(&vStartL,   &vMiterOrig, &vMiterEnd,   &vMiterStart, YAC_TRUE/*bExtrapolate*/);

                        /* if(b_debug) */
                        /*    trace "xxx vMiterOrig="+vMiterOrig+" vMiter="+vMiter+" vMiterStart="+vMiterStart+" vMiterEnd="+vMiterEnd+" vMiterL="+vMiterL+" vMiterR="+vMiterR; */
                     }
                     else
                     {
                        vMiter = vMiterOrig;
                        vMiterL = vMiter;
                        vMiterR = vMiter;

                        /* wMiterSclL = wMiterScl; */
                        /* wMiterSclR = wMiterScl; */
                     }


                     // Draw line joint (right turn)
                     if( (vertexIterIdx >= (1/*+_bClosed*/)))
                     {
                        if(MINNIE_LINEJOIN_MITER == line_joint_type)
                        {
                           if(vMiter == vMiterOrig)
                           {
                              vEndLastL = vMiter;
                              vStartL   = vMiter;

                              /* wEndLastSclL = wMiterScl; */
                              /* wStartSclL   = wMiterScl; */
                           }
                           else
                           {
                              vEndLastL = vMiterL;
                              vStartL   = vMiterR;

                              /* wEndLastSclL = wMiterSclL; */
                              /* wStartSclL   = wMiterSclR; */

                              bBevel = YAC_TRUE;
                           }
                        }
                     }

                     if(bAllowJoint && (vertexIterIdx >= (1u+_bClosed)))
                     {
                        if(MINNIE_LINEJOIN_ROUND == line_joint_type)
                        {
                           addRoundLineJoint_bezier(&vIS, &vEndLastL, &vMiter, &vStartL,
                                                    num_div_round_line_joint
                                                    );
                        }
                     }

                  } // if !bBevel

                  if(bBevel && bAllowJoint && (vertexIterIdx >= (1u+_bClosed)))
                  {
                     // bevel line joint (right turn)

                     vLT = vEndLastL;
                     vRT = vStartL;

                     // trace "xxx bevelLineJoint: bottom vRB="+vRB+" vAA3="+vAA3+" nAA3="+nAA3+" ilAA3="+ilAA3;

                     if(1)
                     {
                        vLTDraw = vLT;
                        vRTDraw = vRT;
                        vISDraw = vIS;

                        addTri(&vLTDraw, &vRTDraw, &vISDraw);
                     }
                  } // if bBevel

               }
               else if(winding < 0)
               {
                  // Left turn joint
                  /* if(b_debug) */
                  /*    trace "xxx left turn joint"; */

                  // Calc intersection between vStartLastL<>vEndLastL and vStartL<>vEndL
                  if(_bClosed && (vertexIterIdx == numVertices+1u))
                  {
                     /* if(b_debug) */
                     /*    trace "xxx <left> load vIS="+vIS+" vertexIdx="+vertexIdx; */
                     vIS = vISFirst;
                     /* wISScl = wISSclFirst; */
                  }
                  else
                  {
                     h = 0.0f;
                     vTmp.subFrom(&vStartL, &vEndLastL);
                     if(vTmp.getAbs() < 2.0f)
                     {
                        vIS.addFrom(&vStartL, &vEndLastL);
                        vIS.mulf(0.5f);
                        /* wISScl = wEndLastSclL;  // [02Apr2024] */
                        h = -999999.0f;
                     }
                     else
                     {
                        vTmp.subFrom(&vEndLastL, &vStartLastL);
                        vTmp2.subFrom(&vEndL, &vStartL);
                        vTmp.unit();
                        vTmp2.unit();
                        t = (vTmp.x*vTmp2.y - vTmp.y*vTmp2.x);

                        if(sABS(t) < LINE_VIS_MIN_ANG)
                        {
                           vIS.addFrom(&vStartL, &vEndLastL);
                           vIS.mulf(0.5f);
                           h = -999999.0f;
                           /* wISScl = wEndLastSclL;  // [02Apr2024] */
                        }

                        // trace "xxx vTmp="+vTmp+" vTmp2="+vTmp2+" vTmp X vTmp2="+t+" => h="+h;
                     }

                     // trace "xxx h="+h;
                     if(h > -999999.0f)
                     {
                        h = vIS.intersect(&vStartLastL, &vEndLastL,
                                          &vEndL, &vStartL,
                                          YAC_FALSE/*bExtrapolate*/
                                          );
                        /* if!(0.0f <= h <= 1.0) */
                        if(h < 0.0f || h > 1.0f)
                        {
                           vIS = vStartL;
                           /* wISScl = wStartSclL; */
                        }
                        else
                        {
                           /* wISScl = mathLerpf(wStartLastSclL, wEndLastSclL, h); */
                        }
                     }

                  }

                  vEndLastL = vIS;
                  vStartL   = vIS;

                  /* wEndLastSclL = wISScl; */
                  /* wStartSclL   = wISScl; */

                  if(_bClosed && (vertexIterIdx == 1u))
                  {
                     /* if(b_debug) */
                     /*    trace "xxx save vIS="+vIS+" vertexIdx="+vertexIdx; */
                     vISFirst = vIS;
                     /* wISSclFirst = wISScl; */
                  }

                  /* if(b_debug) */
                  /*    trace "xxx <left> vIS="+vIS; */

                  // Fall back to Bevel joints ?
                  vTmp.subFrom(&vStartR, &vEndLastR);
                  if(bMiter)
                     bBevel |= (vTmp.getAbs() < LINE_BEVEL_FB_DIST);

                  /* if(b_debug) */
                  /*    trace "xxx <left> bBevel="+bBevel+" vTmp="+vTmp+" vTmp.abs="+vTmp.abs+" vEndLastR="+vEndLastR+" vStartR="+vStartR+" vStartLast="+vStartLast+" vStart="+vStart+" vEnd="+vEnd; */

                  // Dprintf("xxx bBevel=%d bMiter=%d\n", bBevel, bMiter);

                  // // if(!bBevel)
                  if(bMiter || bRound)
                  {
                     // Calc miter intersection (left turn)
                     h = vMiterOrig.intersect(&vStartLastR, &vEndLastR,
                                              &vEndR, &vStartR,
                                              YAC_TRUE/*bExtrapolate*/
                                              );

                     vTmp.subFrom(&vMiterOrig, &vStart);

                     /* wMiterScl = mathLerpf(wStartLastSclR, wEndLastSclR, h); */
                     /* wMiterSclL = wMiterScl; */
                     /* wMiterSclR = wMiterScl; */

                     /* if(b_debug) */
                     /*    trace "xxx miterLen="+vTmp.abs+" line_miter_limit="+line_miter_limit; */

                     if(vTmp.getAbs() > line_miter_limit)
                     {
                        vMiter.unitScaleFrom(&vTmp, line_miter_limit);
                        vMiter.add(&vStart);

                        vTmp.subFrom(&vMiterOrig, &vEndLastR);

                        vMiterStart.subFrom(&vEndLastR, &vEndLastR);  // (todo) 0!??
                        vMiterStart.add(&vMiter);
                        vMiterEnd.subFrom(&vStartR, &vEndLastR);
                        vMiterEnd.add(&vMiter);

                        vMiterR.intersect(&vEndLastR, &vMiterOrig, &vMiterStart, &vMiterEnd,   YAC_TRUE/*bExtrapolate*/);
                        vMiterL.intersect(&vStartR,   &vMiterOrig, &vMiterEnd,   &vMiterStart, YAC_TRUE/*bExtrapolate*/);

                        /* if(b_debug) */
                        /*    trace "xxx vMiterOrig="+vMiterOrig+" vMiter="+vMiter+" vMiterStart="+vMiterStart+" vMiterEnd="+vMiterEnd+" vMiterL="+vMiterL+" vMiterR="+vMiterR; */
                     }
                     else
                     {
                        vMiter = vMiterOrig;
                        vMiterL = vMiter;
                        vMiterR = vMiter;

                        /* wMiterSclL = wMiterScl; */
                        /* wMiterSclR = wMiterScl; */
                     }

                     // Draw line joint (left turn)
                     if(bAllowJoint && (vertexIterIdx >= (1u/*+_bClosed*/)))
                     {
                        if(MINNIE_LINEJOIN_MITER == line_joint_type)
                        {
                           if(vMiter == vMiterOrig)
                           {
                              vEndLastR = vMiter;
                              vStartR   = vMiter;

                              /* wEndLastSclR = wMiterScl; */
                              /* wStartSclR   = wMiterScl; */
                           }
                           else
                           {
                              vEndLastR = vMiterR;
                              vStartR   = vMiterL;

                              /* wEndLastSclR = wMiterSclR; */
                              /* wStartSclR   = wMiterSclL; */

                              bBevel = YAC_TRUE;
                           }
                        }
                     }

                     if(bAllowJoint && (vertexIterIdx >= (1u+_bClosed)))
                     {
                        if(MINNIE_LINEJOIN_ROUND == line_joint_type)
                        {
                           addRoundLineJoint_bezier(&vIS, &vEndLastR, &vMiter, &vStartR,
                                                    num_div_round_line_joint
                                                    );
                        }
                     }
                  } // if !bBevel

                  if(bBevel && bAllowJoint && (vertexIterIdx >= (1u+_bClosed)))
                  {
                     // bevel line joint (left turn)

                     // top-side AA edge:
                     vLT = vStartR;
                     vRT = vEndLastR;

                     // // // bottom-side AA edge: shift top-side AA edge to vIS edge
                     // // vLB = vStartR;   vLB.sub(vEndLastR); vLB.add(vIS);  // (todo) remove
                     // // vRB = vEndLastR; vRB.sub(vEndLastR); vRB.add(vIS);  // (todo) remove
                     // // if(b_debug)
                     // //    trace "xxx bevelLineJoint: <left> vertexIterIdx="+vertexIterIdx+" bottom vRB="+vRB;

                     if(1)
                     {
                        vLTDraw = vLT;
                        vRTDraw = vRT;
                        vISDraw = vIS;

                        // trace "xxx ########### <left> draw Bevel joint vertexIterIdx="+vertexIterIdx+" vLT="+vLTDraw+" vRT="+vRTDraw+" vIS="+vISDraw;

                        addTri(&vLTDraw, &vRTDraw, &vISDraw);
                     }
                  } // if bBevel

               }
               else
               {
                  // Straight (no joint)
                  vEndLastL = vStartL;
                  vEndLastR = vStartR;

                  /* wEndLastSclL = wStartSclL; */
                  /* wEndLastSclR = wStartSclR; */

               } // winding
            } // if !bLastVertex

            // Draw (previous) line segment
            // Dprintf("[>>>] minnie::ShapePolyline::tesselatePolyline: vertexIdx=%u skipQuad=%d\n", vertexIdx, skipQuad);
            if(!skipQuad)
            {
               if(bDrawSeg)
               {
                  if(!b_line_closed)
                  {
                     if(MINNIE_LINECAP_ROUND == line_cap_type)
                     {
                        // Dprintf("[>>>] minnie::ShapePolyline::tesselatePolyline: bFirstQuad=%d vertexIdx=%u numVertices=%u\n", bFirstQuad, vertexIdx, numVertices);
                        if(bFirstQuad)
                        {
                           bFirstQuad = YAC_FALSE;
#ifdef MINNIE_CAP_BEZIER2
                           vDirCap.subFrom(&vEndLastL, &vStartLastL);
                           vDirCap.unitScale(const_line_width*-1.33f);
                           addRoundLineCap_bezier2(&vStartLastL, &vDirCap, &vStartLastR,
                                                   num_div_round_line_joint
                                                   );
#else
                           vCapCtr.init( (vStartLastL.x + vStartLastR.x) * 0.5f,
                                         (vStartLastL.y + vStartLastR.y) * 0.5f
                                         );
                           vCapOuter = vEndLastL;
                           vCapOuter.sub(&vStartLastL);
                           vCapOuter.unitScale(-const_line_width*2.0f);
                           vCapOuter.add(&vCapCtr);

                           addRoundLineCap_bezier(&vStartLastL, &vCapOuter, &vStartLastR,
                                                  num_div_round_line_joint
                                                  );
#endif // MINNIE_CAP_BEZIER2
                        }
                        if(vertexIdx == numVertices-1u)
                        {
#ifdef MINNIE_CAP_BEZIER2
                           vDirCap.subFrom(&vEndL, &vStartL);
                           vDirCap.unitScale(const_line_width*1.33f);
                           addRoundLineCap_bezier2(&vEndL, &vDirCap, &vEndR,
                                                   num_div_round_line_joint
                                                   );
#else
                           vCapCtr.init( (vEndL.x + vEndR.x) * 0.5f,
                                         (vEndL.y + vEndR.y) * 0.5f
                                         );
                           // vDir ?
                           vCapOuter = vEndL;
                           vCapOuter.sub(&vStartL);
                           vCapOuter.unitScale(const_line_width*2.0f);
                           vCapOuter.add(&vCapCtr);

                           addRoundLineCap_bezier(&vEndL, &vCapOuter, &vEndR,
                                                  num_div_round_line_joint
                                                  );
#endif // MINNIE_CAP_BEZIER2
                        }
                     } // LINECAP_ROUND
                     else if(MINNIE_LINECAP_SQUARE == line_cap_type)
                     {
                        if(bFirstQuad)
                        {
                           bFirstQuad = YAC_FALSE;
                           vDirCap.subFrom(&vEndLastL, &vStartLastL);
                           vDirCap.unitScale(-const_line_width);
                           vCapL.addFrom(&vStartLastL, &vDirCap);
                           vCapR.addFrom(&vStartLastR, &vDirCap);
                           addQuad(&vCapR, &vCapL, &vStartLastL, &vStartLastR);
                        }
                        if(vertexIdx == numVertices-1u)
                        {
                           vDirCap.subFrom(&vEndL, &vStartL);
                           vDirCap.unitScale(const_line_width);
                           vCapL.addFrom(&vEndL, &vDirCap);
                           vCapR.addFrom(&vEndR, &vDirCap);
                           addQuad(&vCapL, &vCapR, &vEndR, &vEndL);
                        }
                     }
                  } // if !b_line_closed

                  addQuad(&vStartLastL, &vEndLastL, &vEndLastR, &vStartLastR);
               } // if bDrawSeg
            }
            else
               skipQuad--;

            /* segIdx++; */

         } // if vertexIterIdx > 0

         // Next line
         vStartLast  = vStart;
         vStart      = vEnd;
         vStartLastL = vStartL;
         vStartLastR = vStartR;
         vEndLastL   = vEndL;
         vEndLastR   = vEndR;

         /* wStartLast  = wStart; */
         /* wStart      = wEnd; */

         /* wStartLastSclL = wStartSclL; */
         /* wStartLastSclR = wStartSclR; */
         /* wEndLastSclL   = wEndSclL; */
         /* wEndLastSclR   = wEndSclR; */
         /* wStartSclL     = wEndSclL; */
         /* wStartSclR     = wEndSclR; */

         vDirLast = vDir;
         /* vertexIdx = (vertexIdx + 1) % numVertices; */
         vertexIdx++; if(vertexIdx >= numVertices) vertexIdx = 0u;
         vertexIterIdx++;
         /* bDrawQuadPrev = bDrawQuad; */
         patternBit = patternBitNext;

         // if(null != left_widths)
         //    trace "xxx vertexIterIdx="+vertexIterIdx+" left_widths="+#(left_widths);
      }

      /* if(b_debug) trace "[dbg] ShapePolyline::tesselatePolyline: mesh has "+(v_tri.numElements/(2*3))+" triangles"; */
   }

  public:
   void tesselate(void) {
      tesselatePolyline(line_vertices, b_line_closed, line_pattern);
   }

};


// <class.png>
class Path {
  public:
   minnie_allocator_handle_t allocator;
   sUI        path_id;  // 0=main path, 1..n=user defined path
   FloatArray points;  // vec2
   sBool      b_closed;  // (note) last point of closed path must equal first point (fixed in end())
   sUI        type;  // see MINNIE_PATH_TYPE_xxx

   IntArray ia_fill;  // tesselated triangle indices

   FloatArray     va_extrude;   // extruded polyline vertices ('v_tri')
   IntArray       ia_extrude;   // (todo)
   ShapePolyline  shape_extrude;

   Path *parent_path;
   PointerArray<Path> sub_paths;

#ifdef HAVE_VGTESSELATE
   struct {
      Element *input;  // single-linked list of polygons (or NULL)
      Element *output;
   } vgtesselate;
#endif // HAVE_VGTESSELATE

  public:
   Path() {
      path_id = 0u;
      parent_path = NULL;
   }

   void free(void) {
      points.free();
      va_extrude.free();
      sub_paths.free();
   }

   ~Path() {
      Dtorprintf("~Path this=%p\n", this);
      Dtorprintf("~Path this=%p  points.elements=%p ia_fill.elements=%p va_extrude.elements=%p ia_extrude.elements=%p\n", this, points.elements.any, ia_fill.elements.any, va_extrude.elements.any, ia_extrude.elements.any);
      free();
      Dtorprintf("~Path LEAVE this=%p\n", this);
   }

   void init(minnie_allocator_handle_t _allocator,
             const sUI _pathId, const sU8 _type,
             void *_pointsDataOrNull, const sU32 _pointsMaxElements,
             void *_vaExtrudeData, const sU32 _maxExtrudedElements
             ) {
      Dinitprintf("[trc] minnie::Path::init: this=%p pathId=%u pointsMax=%u\n", this, _pathId, _pointsMaxElements);
      allocator = _allocator;
      points.init(_allocator, _pointsMaxElements, _pointsDataOrNull);
      va_extrude.init(_allocator, _maxExtrudedElements, _vaExtrudeData);
      path_id   = _pathId;
      type      = _type;
      sub_paths.init(_allocator, MINNIE_MAX_SUB_PATHS, NULL/*elementsOrNull*/);
   }

   sBool isAllocated (void) const {
      return (points.max_elements > 0u);
   }

   void updateFromFbRect(const sUI _w, const sUI _h) {
      points.empty();
      points.add2ui( 0,  0);
      points.add2ui(_w,  0);
      points.add2ui(_w, _h);
      points.add2ui( 0, _h);
      points.add2ui( 0,  0);  // 19Mar2026 wrap
      b_closed = YAC_TRUE;
   }

   void lazyBegin(const sF32 _lx, const sF32 _ly) {
      if(points.isEmpty())
         points.add2(_lx, _ly);
   }

   void lineTo(const sF32 _px, const sF32 _py) {
      points.add2(_px, _py);
   }

   void rect(const sF32 _x, const sF32 _y, const sF32 _w, const sF32 _h) {
      points.add2(_x,      _y);
      points.add2(_x + _w, _y);
      points.add2(_x + _w, _y + _h);
      points.add2(_x,      _y + _h);
      points.add2(_x,      _y);  // 19Mar2026 wrap
   }

   void roundRect(const sF32 _x, const sF32 _y,
                  const sF32 _w, const sF32 _h,
                  const sF32 _rx, const sF32 _ry,
                  const sUI _numSeg,
                  const sF32 _minDistSqr
                  ) {
      if(_rx < 0.001f && _ry < 0.001f)
      {
         rect(_x, _y, _w, _h);
      }
      else
      {
         // top
         points.add2(_x + _rx,      _y);
         points.add2(_x + _w - _rx, _y);

         // right-top
         cubicTo(_x + _w - _rx,      _y,             // p
                 _x + _w - _rx*0.5f, _y,             // c1
                 _x + _w,            _y + _ry*0.5f,  // c2
                 _x + _w,            _y + _ry,       // q
                 _numSeg,
                 _minDistSqr
                 );

         // right
         points.add2(_x + _w, _y + _h - _ry);

         // right-bottom
         cubicTo(_x + _w,            _y + _h - _ry,       // p
                 _x + _w,            _y + _h - _ry*0.5f,  // c1
                 _x + _w - _rx*0.5f, _y + _h,             // c2
                 _x + _w - _rx,      _y + _h,             // q
                 _numSeg,
                 _minDistSqr
                 );

         // bottom
         points.add2(_x + _rx, _y + _h);

         // left-bottom
         cubicTo(_x + _rx,      _y + _h,             // p
                 _x + _rx*0.5f, _y + _h,             // c1
                 _x,            _y + _h - _ry*0.5f,  // c2
                 _x,            _y + _h - _ry,       // q
                 _numSeg,
                 _minDistSqr
                 );

         // left
         points.add2(_x, _y + _ry);

         // left-top
         cubicTo(_x,            _y + _ry,       // p
                 _x,            _y + _ry*0.5f,  // c1
                 _x + _rx*0.5f, _y,             // c2
                 _x + _rx,      _y,             // q
                 _numSeg,
                 _minDistSqr
                 );
      }
   }

   void ellipse(const sF32 _cx, const sF32 _cy, const sF32 _rx, const sF32 _ry, const sUI _numSeg) {
      Dpathprintf("[trc] minnie::ellipse: c=(%f;%f) r=(%f;%f)\n", _cx, _cy, _rx, _ry);
      const sF32 step = (sF32)(sM_2PI / _numSeg);
      sF32 a = 0.0f;
      for(sUI segIdx = 0u; segIdx < _numSeg; segIdx++)
      {
         const sF32 x = _cx + cosf(a) * _rx;
         const sF32 y = _cy + sinf(a) * _ry;
         points.add2(x, y);
         a += step;
      }
      points.add2(_cx + _rx, _cy);  // 19Mar2026 wrap
      b_closed = YAC_TRUE;
   }

   void circle(const sF32 _cx, const sF32 _cy, const sF32 _r, const sUI _numSeg) {
      ellipse(_cx, _cy, _r, _r, _numSeg);
   }

   void cubicTo(const sF32 _px,  const sF32 _py,
                const sF32 _c1x, const sF32 _c1y,
                const sF32 _c2x, const sF32 _c2y,
                const sF32 _qx,  const sF32 _qy,
                const sUI _numSeg,
                const sF32 _minDistSqr
                ) {
      // if(b_debug_cubic) trace "[trc] minnie::Path::cubicTo: p=("+_px+";"+_py+") c1=("+_c1x+";"+_c1y+") c2=("+_c2x+";"+_c2y+") q=("+_qx+";"+_qy+") #seg="+_numSeg;
      const sF32 dsqr = (_qx-_px)*(_qx-_px) + (_qy-_py)*(_qy-_py);
      if(dsqr >= _minDistSqr)  // workaround / fix for test066_cat
      {
         const sF32 step = 1.0f / _numSeg;
         sF32 t = step;
         for(sUI segIdx = 0u; segIdx < _numSeg - 1u; segIdx++)
         {
            const sF32 pc1x = _px + (_c1x - _px) * t;
            const sF32 pc1y = _py + (_c1y - _py) * t;

            const sF32 c2qx = _c2x + (_qx - _c2x) * t;
            const sF32 c2qy = _c2y + (_qy - _c2y) * t;

            const sF32 c12x = _c1x + (_c2x - _c1x) * t;
            const sF32 c12y = _c1y + (_c2y - _c1y) * t;

            const sF32 m1x = pc1x + (c12x - pc1x) * t;
            const sF32 m1y = pc1y + (c12y - pc1y) * t;

            const sF32 m2x = c12x + (c2qx - c12x) * t;
            const sF32 m2y = c12y + (c2qy - c12y) * t;

            const sF32 x = m1x + (m2x - m1x) * t;
            const sF32 y = m1y + (m2y - m1y) * t;

            points.add2(x, y);

            t += step;
         }
      }
      else
      {
         // Dprintf("[trc] minnie::Path::cubicTo: skip dist=%f < minDist=%f  q=(%f;%f) p=(%f;%f)\n", dist, _minDist, _qx, _qy, _px, _py);
      }
      points.add2(_qx, _qy);
   }

   void arcTo(sF32 _px, sF32 _py,
              sF32 _rx, sF32 _ry,
              sF32 _rot,
              sBool _bLargeArc,
              sBool _bArcSweep,
              sF32 _qx, sF32 _qy,
              sUI _numSeg
              ) {
      if(b_debug_arc) { Dprintf("[trc] minnie::Path::arcTo p=(%f;%f) r=(%f;%f) rot=%f bLargeArc=%d bArcSweep=%d q=(%f;%f) #seg=%u\n", _px, _py, _rx, _ry, _rot, _bLargeArc, _bArcSweep, _qx, _qy, _numSeg); }

      if(_rx > 0.0f && _ry > 0.0f)
      {
         // correct out of range radii
         sF32 bx = (_px - _qx) * 0.5f;
         sF32 by = (_py - _qy) * 0.5f;

         sF32 lambda = (bx*bx) / (_rx*_rx) + (by*by) / (_ry*_ry);
         if(b_debug_arc >= 2) { Dprintf("[trc] arcTo: lambda=%f r=(%f;%f) bLargeArc=%d bArcSweep=%d\n", lambda, _rx, _ry, _bLargeArc, _bArcSweep); }
         sF32 pxd;
         sF32 pyd;
         sF32 cxd;
         sF32 cyd;
         sF32 cx;
         sF32 cy;
         sF32 prx;  // relative to center
         sF32 pry;
         sF32 qrx;
         sF32 qry;
         sF32 angP;
         sF32 angQ;

         if(lambda > 1.0f)
         {
            // radii are smaller than distance between start/end points => start/end angles are opposite from eachother
            //  - largeArcFlag has no effect
            //  - ellipse center is halfway between start/end
            lambda = ::sqrtf(lambda);
            _rx *= lambda;
            _ry *= lambda;
            if(b_debug_arc >= 2) { Dprintf("[trc] minnie::Path::arcTo: => fixed lambda=%f new r=(%f; %f)\n", lambda, _rx, _ry); }
         }

         // x' = x*cos(a) - y*sin(a)
         // y' = x*sin(a) + y*cos(a)
         const sF32 cr = ::cosf(_rot);
         const sF32 sr = ::sinf(_rot);

         // compute (x1',y1')
         const sF32 pxd1 = (_px - _qx) * 0.5f;  // x1'  == bx
         const sF32 pyd1 = (_py - _qy) * 0.5f;  // y1'

         pxd = pxd1*cr - pyd1*sr;
         pyd = pxd1*sr + pyd1*cr;

         // compute (cx',cy')
         const sF32 rxs = _rx * _rx;
         const sF32 rys = _ry * _ry;
         const sF32 pxds = pxd * pxd;
         const sF32 pyds = pyd * pyd;

         const sF32 cfacDiv1 = (rxs*pyds + rys*pxds);
         sF32 cfac = 0.0f;
         if(0.0f != cfacDiv1)
         {
            sF32 cfacDiv2 = (rxs*rys - rxs*pyds - rys*pxds) / cfacDiv1;
            if(cfacDiv2 > 0.0f)
               cfac = ::sqrtf( cfacDiv2 );  // +-
         }

         if( (_bLargeArc == _bArcSweep) ^ 0 )
         {
            cfac = -cfac;
         }
         const sF32 cxd1 = (cfac *  (_rx * pyd)) / _ry;
         const sF32 cyd1 = (cfac * -(_ry * pxd)) / _rx;

         // compute (cx,cy)
         cxd = cxd1*cr + cyd1*sr;
         cyd = -cxd1*sr + cyd1*cr;

         cx = cxd + (_px + _qx)*0.5f;
         cy = cyd + (_py + _qy)*0.5f;

         if(1)
         {
            if(b_debug_arc >= 2) { Dprintf("[trc] arcTo: p=(%f;%f) c=(%f;%f) r=(%f; %f) cfac=%f  dist p-c=%f\n", _px, _py, cx, cy, _rx, _ry, cfac, ::sqrtf( (_px-cx)*(_px-cx) + (_py-cy)*(_py-cy) )); }
         }

         // Calc start / end angles
         prx = (_px - cx) / _rx;  // relative to center + normalize
         pry = (_py - cy) / _ry;
         angP = (prx > 1.0f) ? 0.0f : (prx < -1.0f) ? (sF32)sM_PI : acosf(prx);  // >1 workaround for micro-overflows (which would result in NaN)
         if(pry < 0.0f)
            angP = (sF32)(sM_2PI - angP);

         qrx = (_qx - cx) / _rx;
         qry = (_qy - cy) / _ry;
         angQ = (qrx > 1.0f) ? 0.0f : ::acosf(qrx);  // >1 workaround for micro-overflows (which would result in NaN)
         if(qry < 0.0f)
            angQ = (sF32)(sM_2PI - angQ);

         if(b_debug_arc >= 2) { Dprintf("[trc] arcTo: p=(%f; %f) q=(%f; %f) => c=(%f; %f)  pr=(%f; %f)  qr=(%f; %f)  angP=%f  angQ=%f\n", _px, _py, _qx, _qy, cx, cy, prx, pry, qrx, qry, (angP*(360.0f/sM_2PI)), (angQ*(360.0f/sM_2PI))); }

         sF32 w;
         sF32 aDelta;

         if(angP > angQ)
         {
            if(b_debug_arc >= 2) { Dprintf("[trc] minnie::Path::arcTo: angP > angQ\n"); }
            if(lambda < 1.0f)
            {
               if( (angP - angQ) >= (sF32)sM_PI )
               {
                  if(_bLargeArc)
                     aDelta = angQ - angP;
                  else
                  {
                     angP -= (sF32)sM_2PI;
                     aDelta = angQ - angP;
                  }
               }
               else
               {
                  if(_bLargeArc)
                     aDelta = angQ + (sF32)sM_2PI - angP;
                  else
                     aDelta = angQ - angP;
               }
            }
            else
            {
               if(_bLargeArc)
                  aDelta = angP - angQ;
               else
                  aDelta = angQ - angP;
               if(_bArcSweep != _bLargeArc)
                  aDelta = -aDelta;
            }
         }
         else
         {
            if(b_debug_arc >= 2) { Dprintf("[trc] minnie::Path::arcTo: angP <= angQ\n"); }
            if(lambda < 1.0f)
            {
               if( (angQ - angP) >= (sF32)sM_PI)
               {
                  if(_bLargeArc)
                     aDelta = angQ - angP;
                  else
                  {
                     angQ -= (sF32)sM_2PI;
                     aDelta = angQ - angP;
                  }
               }
               else
               {
                  if(_bLargeArc)
                     aDelta = angQ - angP - (sF32)sM_2PI;
                  else
                     aDelta = angQ - angP;
               }
            }
            else
            {
               if(_bLargeArc)
                  aDelta = angQ - angP;
               else
                  aDelta = angP - angQ;
               if(_bArcSweep != _bLargeArc)
                  aDelta = -aDelta;
            }
         }

         w = aDelta / _numSeg;

         if(b_debug_arc >= 2) { Dprintf("[trc] minnie::Path::arcTo: interp  angP=%f  angQ=%f  aDelta=%f  w=%f\n", (angP*(360.0f/sM_2PI)), (angQ*(360.0f/sM_2PI)), (aDelta*(360.0f/sM_2PI)), (w*(360.0f/sM_2PI))); }

         sF32 a = angP + w;
         for(sUI segIdx = 0u; segIdx < _numSeg - 1u; segIdx++)
         {
            const sF32 x = cosf(a) * _rx + cx;
            const sF32 y = sinf(a) * _ry + cy;

            points.add2(x, y);
            a += w;
         }

         points.add2(_qx, _qy);
      }
      else
      {
         // invalid radius => straight line
         //  (note) should not be reachable when .mib has been generated with 'minnie'
         points.add2(_qx, _qy);
      }
   }

   sUI end(const sBool _bClosed) {
      /* if(b_debug_paths && path_id > 0) trace "[dbg] path_id="+path_id+" has "+(points.numElements/2)+" points"; */
      // Dprintf("[>>>] minnie::Path::end: bClosed=%d\n", _bClosed);
      b_closed = _bClosed;

      if(_bClosed && points.num_elements >= 4u)
      {
         // [19Mar2026] filled arcs
         const sF32 *pe = points.elements.f32;
         if(sSI(round(pe[points.num_elements - 2u]*16.0f)) != sSI(round(pe[0u]*16.0f)) ||
            sSI(round(pe[points.num_elements - 1u]*16.0f)) != sSI(round(pe[1u]*16.0f))
            )
         {
            Ddebugprintf("[dbg] minnie::Path::end: close path: points.num_elements=%u points.max_elements=%u\n", points.num_elements, points.max_elements);
            points.add2(pe[0u], pe[1u]);
         }
      }
      return (points.num_elements / 2u);
   }

   void extrudeShape(FloatArray *_points, const sF32 _strokeW, const sU8 _joinCapMode, const sUI _roundNumSeg, const sF32 _miterLimit) {
      // // // shape_extrude.initShapePolyline();
      // Dprintf("[>>>] minnie::Path::extrudeShape: va_extrude.max_elements=%u joinCapMode=$%02x\n", va_extrude.max_elements, _joinCapMode);

      if(_points->get(0) == _points->getRev(1) &&  // first equals last point ?
         _points->get(1) == _points->getRev(0))
         _points->num_elements -= 2u;

      shape_extrude.setLineVerticesRef(_points);
      shape_extrude.setTriVerticesRef(&va_extrude);
      shape_extrude.setLineWidth(_strokeW);  // radius
      shape_extrude.setEnableClosed(b_closed);
      shape_extrude.setMiterLimit(_miterLimit);
      shape_extrude.setLineJointType(_joinCapMode & 15u);
      shape_extrude.setLineCapType((_joinCapMode>>4) & 15u);
      shape_extrude.setNumDivRoundLineJoint(_roundNumSeg);
      shape_extrude.setLinePattern(0xFFFFu);

      // (todo) emit indices
      va_extrude.empty();
      shape_extrude.tesselate();

      (void)ia_extrude.identity(va_extrude.num_elements / 2u);

      /* extrude_stroke_w = _strokeW; */
      /* extrude_join_cap = _joinCapMode; */
      /* extrude_num_seg  = _roundNumSeg; */
   }

   // <method.png>
   void exportVertices(void *_ofs, const sF32 *_va, const sUI _vaNumElements, const sU32 _c32Fill,
                       const sF32 _tx, const sF32 _ty,
                       const sF32 _geoScaleX, const sF32 _geoScaleY,
                       const sBool _bUniformColors,
                       const sUI _numWrap
                       ) {
      // export path points (will later be tesselated by GPU)
      const sUI numVerts = (_vaNumElements >> 1u);
      const sUI numVertsWrap = numVerts + _numWrap;
      if(numVerts >= 3u)
      {
         Dexportprintfv("[trc] minnie::Path::exportVertices: write %u vertices at vboffset=%u 16bit=%d numWrap=%u bUniformColors=%d c32Fill=#%08x\n", numVerts + _numWrap, Dstream_get_offset(_ofs), MINNIE_EXPORT_VERTEX_16BIT, _numWrap, _bUniformColors, _c32Fill);
         for(sUI vtxIdxWrap = 0u; vtxIdxWrap < numVertsWrap; vtxIdxWrap++)
         {
            sUI vtxIdx = (vtxIdxWrap >= numVerts) ? (vtxIdxWrap - numVerts) : vtxIdxWrap;

            sF32 x = (_va[(vtxIdx<<1)+0] + _tx) * _geoScaleX;
            sF32 y = (_va[(vtxIdx<<1)+1] + _ty) * _geoScaleY;

            Dexportprintfvv("[>>>] minnie::Path::exportVertices: va[%u]=(%f;%f)\n", vtxIdxWrap, x, y);

#ifdef SHADERVG_GL_VERTEX_ID
            if(!_bUniformColors)
            {
               Dstream_write_i8(_ofs, (_c32Fill >> 16) & 255 );  // r
               Dstream_write_i8(_ofs, (_c32Fill >>  8) & 255 );  // g
               Dstream_write_i8(_ofs, (_c32Fill      ) & 255 );  // b
               Dstream_write_i8(_ofs, (_c32Fill >> 24) & 255 );  // a
            }

#if MINNIE_EXPORT_VERTEX_16BIT
            Dstream_write_i16(_ofs, sS16(x*4.0f));
            Dstream_write_i16(_ofs, sS16(y*4.0f));
#else
            Dstream_write_f32(_ofs, x);
            Dstream_write_f32(_ofs, y);
#endif // MINNIE_EXPORT_VERTEX_16BIT

#else
            if(!_bUniformColors)
            {
               Dstream_write_i8(_ofs, (_c32Fill >> 16) & 255 );  // r
               Dstream_write_i8(_ofs, (_c32Fill >>  8) & 255 );  // g
               Dstream_write_i8(_ofs, (_c32Fill      ) & 255 );  // b
               Dstream_write_i8(_ofs, (_c32Fill >> 24) & 255 );  // a
            }

#if MINNIE_EXPORT_VERTEX_16BIT
            Dstream_write_i16(_ofs, sS16(x*4.0f));
            Dstream_write_i16(_ofs, sS16(y*4.0f));
#else
            Dstream_write_f32(_ofs, x);
            Dstream_write_f32(_ofs, y);
#endif // MINNIE_EXPORT_VERTEX_16BIT

#endif // SHADERVG_GL_VERTEX_ID
         }
      }
   }

   // <method.png>
   void exportVerticesTransform2d(void *_ofs, const sF32 *_va, const sUI _vaNumElements, const sU32 _c32Fill,
                                  const Matrix2x3f *_mat2d, const sF32 _tx, const sF32 _ty,
                                  const sF32 _geoScaleX, const sF32 _geoScaleY,
                                  const sBool _bUniformColors,
                                  const sUI _numWrap
                                  ) {
      // export path points (will later be tesselated by GPU)
      const sUI numVerts = (_vaNumElements >> 1u);
      const sUI numVertsWrap = numVerts + _numWrap;
      if(numVerts >= 3u)
      {
         Dexportprintfv("[trc] minnie::Path::exportVerticesTransform2d: write %u vertices at vboffset=%u 16bit=%d numWrap=%u bUniformColors=%d c32Fill=#%08x\n", numVerts + _numWrap, Dstream_get_offset(_ofs), MINNIE_EXPORT_VERTEX_16BIT, _numWrap, _bUniformColors, _c32Fill);
         for(sUI vtxIdxWrap = 0u; vtxIdxWrap < numVertsWrap; vtxIdxWrap++)
         {
            const sUI vtxIdx = (vtxIdxWrap >= numVerts) ? (vtxIdxWrap - numVerts) : vtxIdxWrap;

            if(!_bUniformColors)
            {
               Dstream_write_i8(_ofs, (_c32Fill >> 16) & 255 );  // r
               Dstream_write_i8(_ofs, (_c32Fill >>  8) & 255 );  // g
               Dstream_write_i8(_ofs, (_c32Fill      ) & 255 );  // b
               Dstream_write_i8(_ofs, (_c32Fill >> 24) & 255 );  // a
            }

            Vector2f v; v.init(_va[(vtxIdx<<1)+0u],
                               _va[(vtxIdx<<1)+1u]
                               );
            _mat2d->mulv(&v);
            v.x += _tx;
            v.y += _ty;
            v.mul2f(_geoScaleX, _geoScaleY);

            Dexportprintfvv("[>>>] minnie::Path::exportVerticesTransform2d: va[%u]=(%f;%f)\n", vtxIdxWrap, v.x, v.y);

#if MINNIE_EXPORT_VERTEX_16BIT
            Dstream_write_i16(_ofs, sS16(v.x*4.0f));
            Dstream_write_i16(_ofs, sS16(v.y*4.0f));
#else
            Dstream_write_f32(_ofs, v.x);
            Dstream_write_f32(_ofs, v.y);
#endif // MINNIE_EXPORT_VERTEX_16BIT
         }
      }
   }

   // <method.png>
   sBool tesselateConcave(const FloatArray *_va, IntArray *indices/*==tmpia_tesselate_concave*/) {
      // ear clipping
      //  - expects clock-wise vertices

      if(b_debug_tess) _va->debugPrint2("[trc] tesselateConcave: va=");

      sUI numVerts = _va->num_elements / 2u;
      if(numVerts < 3u)
         return YAC_TRUE;
      indices->identity(numVerts);

      ia_fill.alloc( (numVerts-2u) * 3u );
      // Dprintf("[trc] minnie::Path::tesselateConcave: numVerts=%u indices->num=%u/max=%u ia_fill.num=%u/max=%u\n", numVerts, indices->num_elements, indices->max_elements, ia_fill.num_elements, ia_fill.max_elements);

      sSI firstIndex = 0;
      sSI lastIndex = indices->num_elements - 1;
      sSI numIndices = (sSI)indices->num_elements;
      sSI numIndicesLeft = numIndices;

      sSI idxCI;

      for(;;)
      {
         /* if(b_debug_tess) trace "[trc] Path::tesselateConcave: remove START ---------------------------"; */
         /* if(b_debug_tess) trace "[trc] ~~~~~~~~~~~ numIndicesLeft="+numIndicesLeft+" indices="+indices+" first="+firstIndex+" last="+lastIndex; */

         sSI idxAI = lastIndex;
         while(-1 == indices->elements.s32[lastIndex])
            lastIndex--;
         sSI idxBI = firstIndex;
         if(-1 == indices->elements.s32[firstIndex])
            firstIndex++;
         // trace "xxx tesselateConcave numIndicesLeft="+numIndicesLeft+" numIndices="+numIndices+" first="+firstIndex+" last="+lastIndex;
         sSI idxA;
         sSI idxB;
         sSI idxC;
         sBool bRemoved;
         for(sSI loopIndicesLeftIdx = 0; loopIndicesLeftIdx < numIndicesLeft; loopIndicesLeftIdx++)
         {
            bRemoved = YAC_FALSE;

            idxCI = idxBI + 1;
            if(idxCI > lastIndex)
               idxCI = firstIndex;

            while(-1 == indices->elements.s32[idxCI])
            {
               if(++ idxCI > lastIndex)
                  idxCI = firstIndex;
            }

            idxA = indices->get(idxAI);
            idxB = indices->get(idxBI);
            idxC = indices->get(idxCI);

            if(b_debug_tess)
            {
               Dprintf("xxx try I(%d,%d,%d) = (%d,%d,%d)\n", idxAI, idxBI, idxCI, idxA, idxB, idxC);
            }

            if(b_debug_tess >= 2)
            {
               Dprintf("xxx CW check:\n");
               Dprintf("    vA=(%f;%f)\n", _va->get(idxA*2+0), _va->get(idxA*2+1));
               Dprintf("    vB=(%f;%f)\n", _va->get(idxB*2+0), _va->get(idxB*2+1));
               Dprintf("    vC=(%f;%f)\n", _va->get(idxC*2+0), _va->get(idxC*2+1));
            }

            sF32 vABx = (_va->get(idxB*2+0) - _va->get(idxA*2+0));
            sF32 vABy = (_va->get(idxB*2+1) - _va->get(idxA*2+1));
            sF32 vACx = (_va->get(idxC*2+0) - _va->get(idxA*2+0));
            sF32 vACy = (_va->get(idxC*2+1) - _va->get(idxA*2+1));
            sF32 crossZ = vABx * vACy - vABy * vACx;
            if(b_debug_tess) { Dprintf("[trc] Path::tesselateConcave: crossZ=%f\n", +crossZ); }

            if(crossZ >= 0.0f)
            {
               // clock-wise triangle (idxA, idxB, idxC)
               /* if(b_debug_tess) trace "[trc] Path::tesselateConcave: candidate triI=("+idxAI+","+idxBI+","+idxCI+") tri=("+idxA+","+idxB+","+idxC+")"; */

               // Check if any other vertex lies inside of triangle
               //  (todo) cache results ? (numVerts * ( (numVerts)*3 - 2 )) (lots of bits for e.g. 1000 vertices)

               sF32 ax = _va->get(idxA*2+0);
               sF32 ay = _va->get(idxA*2+1);

               sF32 bx = _va->get(idxB*2+0);
               sF32 by = _va->get(idxB*2+1);

               sF32 cx = _va->get(idxC*2+0);
               sF32 cy = _va->get(idxC*2+1);

               sF32 bxmax = bx - ax;
               sF32 bymay = by - ay;

               sF32 cxmax = cx - ax;
               sF32 cymay = cy - ay;

               sF32 cxmbx = cx - bx;
               sF32 cymby = cy - by;

               int otherIdx = 0;
               for(sUI loopNumVertsIdx = 0u; loopNumVertsIdx < numVerts; loopNumVertsIdx++)
               {
                  if( (otherIdx != idxA) && (otherIdx != idxB) && (otherIdx != idxC) )
                  {
                     sF32 sx = _va->get(otherIdx*2+0);
                     sF32 sy = _va->get(otherIdx*2+1);

                     sF32 as_x = sx - ax;
                     sF32 as_y = sy - ay;

                     sBool s_ab = bxmax * as_y - bymay * as_x > 0;

                     if( (cxmax * as_y - cymay * as_x > 0) != s_ab )
                     {
                        if( (cxmbx * (sy - by) - cymby * (sx - bx) > 0) == s_ab )
                        {
                           // within tri
                           /* if(b_debug_tess) trace "[trc] Path::tesselateConcave: otherIdx="+otherIdx+" within tri ("+idxA+","+idxB+","+idxC+")"; */
                           break;
                        }
                     }
                  }

                  otherIdx++;
               }

               if(otherIdx == (sSI)numVerts)
               {
                  // no other vertex inside of tri => add triangle and remove center vertex
                  // if(9 == idxA && 1 == idxB && 2 == idxC)
                  // {
                  ia_fill.add3(idxA, idxB, idxC);
                  //    trace "xxx remove points="+points.string2;
                  //    trace "    remove addTri vA=("+points.get(idxA*2+0)+";"+points.get(idxA*2+1)+")";
                  //    trace "    remove addTri vB=("+points.get(idxB*2+0)+";"+points.get(idxB*2+1)+")";
                  //    trace "    remove addTri vC=("+points.get(idxC*2+0)+";"+points.get(idxC*2+1)+")";
                  // }
                  if(idxBI == firstIndex)
                  {
                     while(-1 == indices->get(++firstIndex))
                        ;
                  }
                  else if(idxBI == lastIndex)
                  {
                     while(-1 == indices->get(--lastIndex))
                        ;
                  }
                  indices->elements.s32[idxBI] = -1;
                  if(b_debug_tess) { Dprintf("[trc] Path::tesselateConcave: addTri (%d,%d,%d) #indices=%u firstIndex=%d lastIndex=%d\n", idxA, idxB, idxC, indices->num_elements, firstIndex, lastIndex); }
                  bRemoved = YAC_TRUE;
                  numIndicesLeft--;

                  // Restart from first index
                  break;
               }
            } // if is CW

            // else: skip and try next vertex
            idxAI = idxBI;
            idxBI = idxCI;
            /* /\* numIndicesLeft--; *\/ */

         } // loop numIndicesLeft

         if(!bRemoved)
         {
            Dprintf("[!!!] Path::tesselateConcave: failed (no removable triangles left) (numIndicesLeft=%u)\n", numIndicesLeft);
            break;
         }

         if(b_debug_tess) { Dprintf("[trc] Path::tesselateConcave: numIndicesLeft=%u\n", numIndicesLeft); }
         if(numIndicesLeft <= 3)
            break;

      } // for(;;)

      // Add remaining triangle
      if(indices->num_elements >= 3u)
      {
         /* if(b_debug_tess) */
         /* { */
         /*    trace "[trc] remaining tri: indices="+#(indices); */
         /*    trace "[trc] remaining tri: firstIndex="+firstIndex+" ("+indices.get(firstIndex)+")"; */
         /*    trace "[trc] remaining tri: lastIndex="+lastIndex+" ("+indices.get(lastIndex)+")"; */
         /* } */
         if(1)
         {
            ia_fill.add(indices->elements.s32[lastIndex]);
            ia_fill.add(indices->elements.s32[firstIndex]);
            idxCI = firstIndex + 1;
            if(idxCI > lastIndex)
               idxCI = firstIndex;
            while(-1 == indices->elements.s32[idxCI])
            {
               idxCI++;
               if(idxCI > lastIndex)
                  idxCI = firstIndex;
            }
            /* if(b_debug_tess) trace "[trc] remaining tri: CIndex="+idxCI+" ("+indices.get(idxCI)+")"; */
            ia_fill.add(indices->elements.s32[idxCI]);
         }
      }

      if(b_debug_tess) { Dprintf("[trc] Path::tesselateConcave: #ia_fill=%u numVerts=%u(*3=%u)\n", ia_fill.num_elements, numVerts, (numVerts*3u)); }
      return YAC_TRUE;
   }

   // <method.png>
#ifdef HAVE_VGTESSELATE
   sBool vgtesselateAddPolygonRegion(const sF32 *_va, const sUI _numElements) {
      const sUI numVertices = _numElements / 2u;
      const size_t allocSz = sizeof(Element) + (numVertices - 1u) * sizeof(VGES_Vector2);
      Dallocprintf("[trc] minnie::Path::vgtesselateAddPolygonRegion: numVertices=%u allocSz=%3.2fk\n", numVertices, Dkbytes(allocSz));

      Element *e = (Element *) minnie_alloc(allocator, (sUI)allocSz);
      if(NULL != e)
      {
         ::memset((void*)e, 0, sizeof(Element));
         e->m_NumVertices     = numVertices;
         e->m_IndexBufferSize = 0u;
         e->m_IndexBuffer     = NULL;

         if(NULL == vgtesselate.input)
         {
            vgtesselate.input = e;
         }
         else
         {
            // (todo) remember last
            Element *eLast = vgtesselate.input;
            while(NULL != eLast->m_Next)
               eLast = eLast->m_Next;
            eLast->m_Next = e;
         }

         VGES_Vector2 *vgInputVerts = e->m_Vertices;
#if 0
         for(sUI debugIdx = 0u; debugIdx < numVertices; debugIdx++)
         {
            Dprintf("xxx vgtesselateAddPolygonRegion: va[%u] = (%f; %f)\n", debugIdx, _va[debugIdx*2+0u], _va[debugIdx*2+1u]);
         }
#endif
         ::memcpy((void*)vgInputVerts, (const void*)_va, sizeof(VGES_Vector2) * numVertices);

         // Succeeded
         return YAC_TRUE;
      }
      else
      {
         Dprintf("[~~~] minnie::Path::vgtesselateAddPolygonRegion: failed to alloc input element (%u vertices)\n", numVertices);
      }
      return YAC_FALSE;
   }

   // <method.png>
   void vgtesselateFreeInput(void) {
      // Free tesselator input
      Element *e = vgtesselate.input;
      while(NULL != e)
      {
         Element *eNext = e->m_Next;
         minnie_free(allocator, (void*)e);
         e = eNext;
      }
      vgtesselate.input = NULL;
   }
#endif // HAVE_VGTESSELATE

   // <method_get.png>
   static sUI CalcBBoxNumPixels(const FloatArray *_va) {
      sF32 bbMinX =  9999999.0f;
      sF32 bbMinY =  9999999.0f;
      sF32 bbMaxX = -9999999.0f;
      sF32 bbMaxY = -9999999.0f;
      for(sUI vaOff = 0u; vaOff < _va->num_elements; vaOff += 2u)
      {
         sF32 x = _va->elements.f32[vaOff + 0u];
         sF32 y = _va->elements.f32[vaOff + 1u];
         if(x < bbMinX)
            bbMinX = x;
         if(x > bbMaxX)
            bbMaxX = x;
         if(y < bbMinY)
            bbMinY = y;
         if(y > bbMaxY)
            bbMaxY = y;
      }
      sUI w = (sUI)(bbMaxX - bbMinX);
      sUI h = (sUI)(bbMaxY - bbMinY);
      return w * h;
   }

   // <method.png>
   sBool tesselateComplex(const FloatArray *_vaIn, FloatArray *_vaOut, sBool _bNonZero) {
      if(b_debug_tess >= 2)
      {
         Dprintf("[>>>] minnie::Path::tesselateComplex: ENTER\n");
      }
#ifdef HAVE_VGTESSELATE

      vgtesselate.input  = NULL;
      vgtesselate.output = NULL;

      sUI numElem = _vaIn->num_elements;
      if(numElem > 0u)
      {
         // Dprintf("[>>>] minnie::Path:: tesselateComplex: 1\n");
         if(1)
         {
            if(_vaIn->get(0) == _vaIn->getRev(1) &&  // first equals last point ?
               _vaIn->get(1) == _vaIn->getRev(0))
               numElem -= 2u;
            if(numElem >= (2u*3u))
            {
               if(b_debug_tess >= 2) { Dprintf("[trc] minnie::Path::tesselateComplex: add numVert=%u origNumVert=%u\n", (numElem/2u), (_vaIn->num_elements/2u)); }
               if(!vgtesselateAddPolygonRegion(_vaIn->elements.f32, numElem))
               {
                  vgtesselateFreeInput();
                  return YAC_FALSE;
               }
            }
         }

         // Dprintf("[>>>] minnie::Path::tesselateComplex: 2\n");

#if 1
         if(_vaIn == &points)  // (todo) support 2d/3d transformed sub-paths
         {
            for(sUI spIdx = 0u; spIdx < sub_paths.num_elements; spIdx++)
            {
               Path *sp = sub_paths.elements[spIdx];
               numElem = sp->points.num_elements;
               if(numElem > 0u)
               {
                  if(sp->points.get(0) == sp->points.getRev(1) &&  // first equals last point ?
                     sp->points.get(1) == sp->points.getRev(0))
                     numElem -= 2u;
                  if(numElem >= (2u*3u))
                  {
                     if(b_debug_tess >= 2) { Dprintf("[trc] minnie::Path::tesselateComplex: add sp numVert=%u origNumVert=%u\n", (numElem/2), (sp->points.num_elements/2u)); }
                     if(!vgtesselateAddPolygonRegion(sp->points.elements.f32, numElem))
                     {
                        vgtesselateFreeInput();
                        return YAC_FALSE;
                     }
                  }
               }
            }
         }
         else if(sub_paths.num_elements > 0u)
         {
            Dprintf("[~~~] minnie::Path::tesselateComplex: skipping 2d/3d transformed sub-paths (missing implementation)\n");
         }
#endif

         // Dprintf("[>>>] minnie::Path::tesselateComplex: 3\n");

#if 0
         {
            Element *e = vgtesselate.input;
            while(NULL != e)
            {
               printf("xxx tesselate e=%p e.numVerts=%u next=%p\n", e, e->m_NumVertices, e->m_Next);
               Element *eNext = e->m_Next;
               e = eNext;
            }
         }
#endif

         Dprintf("[>>>] minnie::Path::tesselateComplex: 4\n");

         sBool bOk = YAC_FALSE;

         if(b_debug_tess >= 1)
         {
            Dprintf("[>>>] minnie::Path::tesselateComplex: VGES_NewTesselator: start  vgtesselate.input=%p elem1.#vertices=%u\n", vgtesselate.input, (NULL != vgtesselate.input) ? vgtesselate.input->m_NumVertices : 0u);
         }

         if(NULL != vgtesselate.input)
         {
            VGTesselator tesselator = VGES_NewTesselator();
            if(b_debug_tess >= 2)
            {
               Dprintf("[>>>] minnie::Path::tesselateComplex: VGES_NewTesselator: tesselator=%p\n", tesselator);
            }
            vgtesselate.output = VGES_TesselateElements(tesselator,
                                                        vgtesselate.input,
                                                        _bNonZero ? VG_NON_ZERO : VG_EVEN_ODD,
                                                        VG_FALSE/*CreateEdgeFlags*/
                                                        );
            if(b_debug_tess >= 2)
            {
               Dprintf("[>>>] minnie::Path::tesselateComplex: VGES_NewTesselator: end\n");
            }
            VGES_DeleteTesselator(tesselator);

            // Dprintf("[>>>] minnie::Path::tesselateComplex: 5\n");

            // Store (indexed) result in 'points' / 'ia_fill'
            //
            //  (todo) return ref to vgtesselate.output and free after rendering
            //
#if 1
            ia_fill.empty();
            {
               sUI numVertices = (NULL != vgtesselate.output) ? vgtesselate.output->m_NumVertices     : 0u;
               sUI numIndices  = (NULL != vgtesselate.output) ? vgtesselate.output->m_IndexBufferSize : 0u;

               _vaOut->num_elements  = 0u;
               ia_fill.num_elements = 0u;

               if(numVertices > 0u && numIndices > 0u)
               {
                  if((numVertices*2u) <= _vaOut->max_elements)
                  {
                     Dallocprintf("xxx minnie::Path::tesselateComplex: ia_fill.alloc(numIndices=%u)\n", numIndices);
                     if(ia_fill.alloc(numIndices))
                     {
                        // Copy vertices
                        ::memcpy(_vaOut->elements.any, (const void*)vgtesselate.output->m_Vertices, sizeof(sF32)*2u*numVertices);
                        _vaOut->num_elements = numVertices * 2u;

                        // Copy indices
                        const VGshort *triIndices = vgtesselate.output->m_IndexBuffer;
                        for(sUI idx = 0u; idx < numIndices; idx++)
                           ia_fill.elements.s32[idx] = (sS32)triIndices[idx];
                        ia_fill.num_elements = numIndices;

                        if(b_debug_tess) { Dprintf("[trc] Path::tesselateComplex: #vertices=%u #indices=%u\n", (_vaOut->num_elements/2u), ia_fill.num_elements); }
                        // Succeeded
                        bOk = YAC_TRUE;
                        // // // bOk = YAC_FALSE;
                     }
                     else
                     {
                        Derrorprintf("[---] Path::tesselateComplex: failed to allocate %u result indices\n", numIndices);
                     }
                  }
                  else
                  {
                     Derrorprintf("[---] Path::tesselateComplex: points array too small for result (%u < %u)\n", _vaOut->max_elements, numVertices*2u);
                  }
               }
               else
               {
                  if(b_debug_tess) { Derrorprintf("[---] minnie:Path::tesselateComplex: number of result triangles is ZERO.\n"); }
               }
            }
#endif

            vgtesselateFreeInput();

         } // if vgtesselate.input

         // Free tesselator output
         //  (note) allocated via vgtesselator_alloc()
         if(NULL != vgtesselate.output)
         {
            vgtesselator_free((void*)vgtesselate.output);
            vgtesselate.output = NULL;
         }

         if(b_debug_tess >= 2)
         {
            Dprintf("[>>>] minnie::Path::tesselateComplex: LEAVE bOk=%d\n", bOk);
         }

         return bOk;
      }
#endif // HAVE_VGTESSELATE

      if(b_debug_tess >= 2)
      {
         Dprintf("[>>>] minnie::Path::tesselateComplex: LEAVE YAC_FALSE\n");
      }
      return YAC_FALSE;
   }

};


// <class.png>
/* @class MinnieSetup
 */
struct MinnieSetup;
static void loc_minnie_setup_default (void);

struct MinnieSetup {
/* @constant MINNIE_PATH_TYPE_CONVEX
 */
/* @constant MINNIE_PATH_TYPE_CONCAVE
 */
/* @constant MINNIE_PATH_TYPE_COMPLEX
 */
/* @constant MINNIE_PATH_TYPE_IMMEDIATE
 */

/* @constant MINNIE_LINEJOIN_NONE
 */
/* @constant MINNIE_LINEJOIN_MITER
 */
/* @constant MINNIE_LINEJOIN_ROUND
 */
/* @constant MINNIE_LINEJOIN_BEVEL
 */

/* @constant MINNIE_LINECAP_NONE
 */
/* @constant MINNIE_LINECAP_BUTT
 */
/* @constant MINNIE_LINECAP_ROUND
 */
/* @constant MINNIE_LINECAP_SQUARE
 */

#define MINNIE_RECT_SINGLE_AREA_THRESHOLD  256
#define MINNIE_ROUNDRECT_SINGLE_AREA_THRESHOLD  256

#define MINNIE_ELLIPSE_EXTRUDE_I  2.0f
#define MINNIE_ELLIPSE_EXTRUDE_O  6.0f
#define MINNIE_ELLIPSE_NUM_SEG    16
#define MINNIE_ELLIPSE_SINGLE_RADIUS_THRESHOLD  10.0f

// (note) see shadervg::Shape
#define MINNIE_SHAPE_AA_RANGE  1.5f

   sF32 fb_scale;  // (todo) REMOVE (must be 1.0)
   sF32 geo_scale_x;  // remove ?
   sF32 geo_scale_y;  // remove ?

   sBool b_draw_tri;
   sBool b_draw_line;
   sBool b_draw_fill;

   sBool b_draw_sw_tri;
   sBool b_draw_sw_line;
   sBool b_draw_sw_fill;

   sBool b_allow_line_opt;  // 1=draw narrow strokes as lines   0=allow tesselate

   sUI total_num_points;
   sUI total_num_lines;
   sUI total_num_line_strips;
   sUI total_num_tris;
   sUI total_num_tris_tex;
   sUI total_num_rects;
   sUI total_num_roundrects;
   sUI total_num_ellipses;

   sUI debug_num_paths;
   sUI debug_num_swtess_paths;
   sUI debug_num_small_paths;
   sUI debug_num_small_path_points;
   sUI debug_num_large_paths;
   sUI debug_num_large_path_points;
   sUI debug_num_stroke_open_paths;
   sUI debug_num_stroke_open_path_points;
   sUI debug_num_stroke_closed_paths;
   sUI debug_num_stroke_closed_path_points;

   minnie_allocator_handle_t allocator;

   void *vb_export_ofs;  // YAC_Object* in script-plugin build, YAC_Buffer* in native-library build
   void *dl_export_ofs;

   sF32 stroke_scale;
   sF32 stroke_offset;

   PointerArray<Paint> paints;
   Paint *cur_paint;  // NULL(solid) or ref to paints[1..MINNIE_MAX_PAINTS]
   sUI cur_paint_id;  // 0=solid(def), or 1..MINNIE_MAX_PAINTS

   sF32 cur_aa_range;

   sBool cur_fillrule_nonzero;  // 0=even/odd  1=non-zero

   sUI   cur_linepattern_len;
   sUI   cur_linepattern_bits;
   sF32  cur_linepattern_scale;
   sF32  cur_linepattern_offset;
   sBool cur_linepattern_decal;

   sUI last_polygon_aa_path_id;    // 0u=none, 1..n otherwise
   sUI last_polygon_aa_dl_offset;  // location of concave polygon or polygon_end draw-op

   sUI   active_dl_op;            // MINNIE_DRAWOP_xxx
   sUI   active_dl_num_tris;
   sUI   active_dl_num_verts;
   sUI   active_dl_start_offset;  // VB byte offset
   sUI   active_dl_c32_fill;
   sUI   active_dl_c32_stroke;
   sUI   prev_dl_c32_fill;
   sUI   prev_dl_c32_stroke;
   sF32  active_dl_stroke_w;
   sF32  active_dl_decal_alpha;
   sF32  active_dl_miter_limit;
   sBool active_dl_line_strip_flags;  // MINNIE_DRAWOP_LINE_STRIP_FLAG_xxx
   sF32  active_dl_cx;
   sF32  active_dl_cy;
   sF32  active_dl_rx;
   sF32  active_dl_ry;
   sF32  active_dl_sx;
   sF32  active_dl_sy;
   sUI   active_dl_paint_id;
   sF32  active_dl_aa_range;
   sBool active_dl_fillrule_nonzero;
   sU8   active_dl_linepattern_len;
   sUI   active_dl_linepattern_bits;
   sF32  active_dl_linepattern_scale;
   sF32  active_dl_linepattern_offset;
   sBool active_dl_linepattern_decal;

   sSI   dl_tex_id;
   sBool dl_tex_repeat;
   sBool dl_tex_filter;

   sUI geo_w;
   sUI geo_h;
   sF32 aspect;  // geo_h/geo_w, e.g. (600/800)=0.75
   IntArray palette;  // c32 initialized from RGB888 or RGB444
   PointerArray<Framebuffer> framebuffers;
   FramebufferOverride framebuffer_overrides[MINNIE_MAX_FRAMEBUFFERS];
   sF32 aa_bias;
   PointerArray<Matrix2x3f> matrices_2d;
   PointerArray<Matrix4f>   matrices_3d;  // read from 3x3 matrix
   PointerArray<Path>       paths;  // in reverse order
   Path *cur_path;
   Path *last_parent_path;
   Path *last_drawn_path;
   Path  path_fb;
   sF32  path_fb_data[5*2];
   sF32 last_x;
   sF32 last_y;

   sU32         cur_pal_idx;  // 8bit
   sU32         cur_c32_fill;
   sU32         cur_c32_stroke;
   sF32         cur_decal_alpha;
   Matrix2x3f   cur_mat_2d;
   Matrix4f     cur_mat_3d;
   sBool        b_aa;
   Framebuffer *cur_fb;
   Framebuffer *cur_src_fb;
   sF32         cur_x;
   sF32         cur_y;
   sF32         cur_mirror_x;
   sF32         cur_mirror_y;
   sS16         cur_mask_idx;  // -1=none
   sF32         cur_stroke_w;  // total width = (cur_stroke_w * 2)
   sUI          cur_join_cap;  // (cap<<4)|join
   sUI          cur_num_seg;
   sF32         cur_miter_limit;
   Path        *cur_clip2d_path;
   sBool        b_cur_clip2d_pre;
   sBool        b_cur_clip_fb;
   sBool        b_cur_clip_3d;
   sF32         cubic_min_dist_sqr;

   sUI def_points_per_path;  // see initScratchBuffers()
   sUI max_extruded_vertices_per_path;

   FloatArray tmpfa_extrude;            // maxExtrudedVerticesPerPath*2
   FloatArray tmpfa_points2;            // maxPointsPerPath*2. translateAndScalePoints(), transform2DAndTranslateAndScale(), p->tesselateComplex()
   IntArray   tmpia_tesselate_concave;  // maxPointsPerPath*1
   FloatArray tmpfa_clip2;              // maxClippedPointsPerPath*2
   FloatArray tmpfa_clip2d_tmp1;        // maxClippedPointsPerPath*2
   FloatArray tmpfa_va3;                // maxClippedPointsPerPath*3
   FloatArray tmpfa_clip3;              // maxClippedPointsPerPath*3
   IntArray   tmpia_clip3;              // maxClippedTrisPerPath*3
   IntArray   tmpia_clip2;              // maxClippedTrisPerPath*3
   IntArray   tmpia_clip_ia_tri_in;     // 3..6 indices ?
   IntArray   tmpia_clip_ia_tri_out;    // 3..6 indices ?
   FloatArray tmpfa_proj2;              // maxClippedTrisPerPath*2*3

#if MINNIE_EXPORT_TRIS_EDGEAA
   // temporary during path export
   VertexAA edgeaa_vertices[MINNIE_EDGEAA_MAX_VERTICES_PER_PATH];
   sUI edgeaa_vertices_num;
#endif // MINNIE_EXPORT_TRIS_EDGEAA

   sBool b_edge_aa;                // def=1  can be enabled/disabled per-path
   sBool b_tesselate_concave;      // def=1 (tesselate to triangles).  0=export as-is (and later tesselate via GPU)
   sBool b_force_concave_complex;  // def=0  (1=treat concave paths as complex paths via SGI tesselator)
   sBool b_force_complex_concave;  // def=0  (1=treat complex (sub-)paths as concave paths)
   sBool b_multipath_hw_polygons;  // 1=draw filled multipath polygons via GPU and skip SW tesselation
   sUI   sw_tesselate_size_threshold;
   sBool b_render_strokes;
   sBool b_render_join_cap;
   sBool b_render_fill_concave;
   sBool b_render_fill_complex;
   sBool b_uniform_colors;         // 1=set path colors via uniforms    0=store colors in vertex attribs [default]
   sBool b_polygon_aa;
   sBool b_force_miter_to_bevel;   // 1=replace miter by bevel line joints
                                   //  (default=1 when MINNIE_FORCE_MITER_TO_BEVEL_LINE_JOIN build option is defined)
   sF32  stroke_w_line_strip_threshold;  // use line strips if stroke_w <= threshold  (0.0f == off)
   sF32  stroke_w_line_join_threshold;   // disable BEVEL/ROUND line joins if stroke_w <= threshold  (0.0f == off)


   static void InitStatic() {

      if(NULL == minnie_context)
         loc_minnie_setup_default();

      b_debug_op         = 0;  // echo parsed ops  2=echo curve/line/blit
      b_debug_pal        = 0;
      b_debug_fb         = 0;
      b_debug_cubic      = 0;
      b_debug_arc        = 0;
      b_debug_clip2d     = 0;
      b_debug_clip3d     = 0;
      b_debug_fill       = 0;  // 1=show batch draw calls  2=also show individual tri draw calls   3=debug 3d transform
      b_debug_multipath  = 0;
      b_debug_extrude    = 0;  // 2=verbose
      b_debug_line_strip = 0;  // 2=verbose
      b_debug_line       = 0;
      b_debug_tess       = 0;  // 2=verbose
      // b_debug_prims      = 1;  // show #points, #lines and #tris at end of file (moved to test.tks)
      b_debug_edgeaa     = 1;
   }

  // public:
   void init(void) {

      fb_scale      = 1.0f;  // (todo) REMOVE (must be 1.0)
      geo_scale_x   = 1.0f;  // remove ?
      geo_scale_y   = 1.0f;  // remove ?

      b_draw_tri  = YAC_TRUE;
      b_draw_line = YAC_TRUE;
      b_draw_fill = YAC_TRUE;

      b_draw_sw_tri  = YAC_TRUE;
      b_draw_sw_line = YAC_TRUE;
      b_draw_sw_fill = YAC_TRUE;

      b_allow_line_opt = 0;  // 1=draw narrow strokes as lines   0=allow tesselate

      total_num_points      = 0u;
      total_num_lines       = 0u;
      total_num_line_strips = 0u;
      total_num_tris        = 0u;
      total_num_tris_tex    = 0u;
      total_num_rects       = 0u;
      total_num_roundrects  = 0u;
      total_num_ellipses    = 0u;

      debug_num_paths     = 0u;
      def_points_per_path = 0u;
      ::memset(framebuffer_overrides, 0, sizeof(framebuffer_overrides));
      vb_export_ofs = NULL;
      dl_export_ofs = NULL;
      b_edge_aa                     = YAC_FALSE;
      b_tesselate_concave           = YAC_TRUE;
      b_force_concave_complex       = YAC_FALSE;
      b_force_complex_concave       = YAC_FALSE;
      b_multipath_hw_polygons       = YAC_FALSE;
      sw_tesselate_size_threshold   = 0u;
      b_render_strokes              = YAC_TRUE;
      b_render_join_cap             = YAC_TRUE;
      b_render_fill_concave         = YAC_TRUE;
      b_render_fill_complex         = YAC_TRUE;
      b_uniform_colors              = YAC_TRUE;
#ifdef MINNIE_FORCE_MITER_TO_BEVEL_LINE_JOIN
      b_force_miter_to_bevel        = YAC_TRUE;
#else
      b_force_miter_to_bevel        = YAC_FALSE;
#endif // MINNIE_FORCE_MITER_TO_BEVEL_LINE_JOIN
      stroke_w_line_strip_threshold = 0.0f;
      stroke_w_line_join_threshold  = 0.0f;
      stroke_scale                  = fb_scale/*1.0f*/;
      stroke_offset                 = 0.0f;  // e.g. for GL edge_aa renderer
   }

   void freeDynamic(void) {
      path_fb     .free();
      framebuffers.free();
      matrices_2d .free();
      matrices_3d .free();
      paths       .free();
      palette     .free();
      paints      .free();
   }

   void exit(void) {
      // Dtorprintf("~Minnie this=%p tmpfa_extrude=%p tmpfa_extrude.elements=%p\n", this, &tmpfa_extrude, tmpfa_extrude.elements.any);
      freeDynamic();
      tmpfa_extrude          .free();
      tmpfa_points2          .free();
      tmpia_tesselate_concave.free();
      tmpfa_clip2            .free();
      tmpfa_clip2d_tmp1      .free();
      tmpfa_va3              .free();
      tmpfa_clip3            .free();
      tmpia_clip3            .free();
      tmpia_clip2            .free();
      tmpia_clip_ia_tri_in   .free();
      tmpia_clip_ia_tri_out  .free();
      tmpfa_proj2            .free();
      Dtorprintf("~Minnie: LEAVE\n");
   }

   // <method.png>
   void reset(void) {

      freeDynamic();

      last_x       = 0.0f;
      last_y       = 0.0f;

      last_parent_path = NULL;
      last_drawn_path = NULL;

      cur_mat_2d.initIdentity();
      cur_mat_3d.initIdentity();

      b_aa         = YAC_FALSE;

      aspect = (600.0f / 800.0f);

      cur_fb                 = NULL;
      cur_src_fb             = NULL;
      cur_path               = NULL;
      cur_x                  = 0.0f;
      cur_y                  = 0.0f;
      cur_mask_idx           = -1;
      cur_stroke_w           = 0.0f;
      cur_aa_range           = MINNIE_SHAPE_AA_RANGE;
      cur_num_seg            = 6u;
      cur_pal_idx            = 1u;
      cur_c32_fill           = 0xFFffffffu;
      cur_c32_stroke         = 0xFFffffffu;
      cur_decal_alpha        = 1.0f;
      cur_join_cap           = MINNIE_LINEJOIN_BEVEL | (MINNIE_LINECAP_ROUND << 4);
      cur_miter_limit        = 32.0f;
      cur_clip2d_path        = NULL;
      b_cur_clip2d_pre       = YAC_FALSE;
      b_cur_clip_fb          = YAC_FALSE;
      b_cur_clip_3d          = YAC_FALSE;
      cubic_min_dist_sqr     = 4.0f;
      cur_linepattern_len    = 0u;
      cur_linepattern_bits   = 0u;
      cur_linepattern_scale  = 1.0f;
      cur_linepattern_offset = 0.0f;
      cur_linepattern_decal  = YAC_FALSE;

      total_num_points      = 0u;
      total_num_lines       = 0u;
      total_num_line_strips = 0u;
      total_num_tris        = 0u;
      total_num_tris_tex    = 0u;
      total_num_rects       = 0u;
      total_num_roundrects  = 0u;
      total_num_ellipses    = 0u;

      last_polygon_aa_path_id = 0u;
      last_polygon_aa_dl_offset = 0u;

      active_dl_op                 = 0u;
      active_dl_num_tris           = 0u;
      active_dl_num_verts          = 0u;
      active_dl_start_offset       = 0u;
      active_dl_c32_fill           = 0x12CD04EFu;
      active_dl_c32_stroke         = 0x12CD04EFu;
      prev_dl_c32_fill             = 0x12CD04EFu;
      prev_dl_c32_stroke           = 0x12CD04EFu;
      active_dl_decal_alpha        = 1.0f;
      active_dl_stroke_w           = 0.0f;
      active_dl_miter_limit        = 32.0f;
      active_dl_cx                 = 0.0f;
      active_dl_cy                 = 0.0f;
      active_dl_rx                 = 0.0f;
      active_dl_ry                 = 0.0f;
      active_dl_sx                 = 0.0f;
      active_dl_sy                 = 0.0f;
      active_dl_linepattern_len    = 0u;
      active_dl_linepattern_bits   = 0u;
      active_dl_linepattern_scale  = 1.0f;
      active_dl_linepattern_offset = 0.0f;
      active_dl_linepattern_decal  = YAC_FALSE;

      dl_tex_id          = 0;
      dl_tex_repeat      = YAC_FALSE;
      dl_tex_filter      = YAC_FALSE;

      debug_num_paths                     = 0u;
      debug_num_swtess_paths              = 0u;
      debug_num_small_paths               = 0u;
      debug_num_small_path_points         = 0u;
      debug_num_large_paths               = 0u;
      debug_num_large_path_points         = 0u;
      debug_num_stroke_open_paths         = 0u;
      debug_num_stroke_open_path_points   = 0u;
      debug_num_stroke_closed_paths       = 0u;
      debug_num_stroke_closed_path_points = 0u;
   }

   // <method_set.png>
   void setEnableDraw(sBool _bEnable) {
      b_draw_tri  = _bEnable;
      b_draw_line = _bEnable;
      b_draw_fill = _bEnable;
   }

   // <method_set.png>
   void setEnableDrawSW(sBool _bEnable) {
      b_draw_sw_tri  = _bEnable;
      b_draw_sw_line = _bEnable;
      b_draw_sw_fill = _bEnable;
   }

   // <method_set.png>
   void setVertexBufferExportOFS(void *_ofs) {
      vb_export_ofs = _ofs;
   }

   // <method_set.png>
   void setDrawListExportOFS(void *_ofs) {
      dl_export_ofs = _ofs;
   }

   // <method_set.png>
   void setEnableRenderStrokes(sBool _bEnable) {
      b_render_strokes = _bEnable;
   }

   // <method_get.png>
   sBool getEnableRenderStrokes(void) {
      return b_render_strokes;
   }

   // <method_set.png>
   void setEnableRenderJoinCap(sBool _bEnable) {
      b_render_join_cap = _bEnable;
   }

   // <method_get.png>
   sBool getEnableRenderJoinCap(void) {
      return b_render_join_cap;
   }

   // <method_set.png>
   void setEnableRenderFillConcave(sBool _bEnable) {
      b_render_fill_concave = _bEnable;
   }

   // <method_get.png>
   sBool getEnableRenderFillConcave(void) {
      return b_render_fill_concave;
   }

   // <method_set.png>
   void setEnableRenderFillComplex(sBool _bEnable) {
      b_render_fill_complex = _bEnable;
   }

   // <method_get.png>
   sBool getEnableRenderFillComplex(void) {
      return b_render_fill_complex;
   }

   // <method_set.png>
   void setEnableUniformColors(sBool _bEnable) {
      b_uniform_colors = _bEnable;
   }

   // <method_get.png>
   sBool getEnableUniformColors(void) {
      return b_uniform_colors;
   }

   // <method_set.png>
   void setEnablePolygonAA(sBool _bEnable) {
      b_polygon_aa = _bEnable;
   }

   // <method_get.png>
   sBool getEnablePolygonAA(void) {
      return b_polygon_aa;
   }

   // <method_set.png>
   void setEnableMultiPathHWPolygons(sBool _bEnable) {
      b_multipath_hw_polygons = _bEnable;
   }

   // <method_get.png>
   sBool getEnableMultiPathHWPolygons(void) {
      return b_multipath_hw_polygons;
   }

   // <method_set.png>
   void setStrokeWLineStripThreshold(sF32 _threshold) {
      stroke_w_line_strip_threshold = _threshold;
   }

   // <method_get.png>
   sF32 getStrokeWLineStripThreshold(void) {
      return stroke_w_line_strip_threshold;
   }

   // <method_set.png>
   void setStrokeWLineJoinThreshold(sF32 _threshold) {
      stroke_w_line_join_threshold = _threshold;
   }

   // <method_get.png>
   sF32 getStrokeWLineJoinThreshold(void) {
      return stroke_w_line_join_threshold;
   }

   // <method_set.png>
   void setEnableEdgeAA(sBool _bEnable) {
#if MINNIE_EXPORT_TRIS_EDGEAA
      b_edge_aa = _bEnable;
#endif // MINNIE_EXPORT_TRIS_EDGEAA
   }

   // <method_get.png>
   sBool getEnableEdgeAA(void) {
      return b_edge_aa;
   }

   // <method_set.png>
   void setEnableTesselateConcave(sBool _bEnable) {
      b_tesselate_concave = _bEnable;
   }

   // <method_get.png>
   sBool getEnableTesselateConcave(void) {
      return b_tesselate_concave;
   }

   // <method_set.png>
   void setSwTesselateSizeThreshold(sUI _sizeThreshold) {
      sw_tesselate_size_threshold = _sizeThreshold;
   }

   // <method_get.png>
   sUI getSwTesselateSizeThreshold(void) {
      return sw_tesselate_size_threshold;
   }

   // <method_set.png>
   void setEnableForceConcaveComplex(sBool _bEnable) {
      b_force_concave_complex = _bEnable;
   }

   // <method_get.png>
   sBool getEnableForceConcaveComplex(void) {
      return b_force_concave_complex;
   }

   // <method_set.png>
   void setEnableForceComplexConcave(sBool _bEnable) {
      b_force_complex_concave = _bEnable;
   }

   // <method_get.png>
   sBool getEnableForceComplexConcave(void) {
      return b_force_complex_concave;
   }

   // <method_set.png>
   void setEnableForceMiterToBevel(sBool _bEnable) {
      b_force_miter_to_bevel = _bEnable;
   }

   // <method_get.png>
   sBool getEnableForceMiterToBevel(void) {
      return b_force_miter_to_bevel;
   }

   // <method.png>
   void translateAndScalePoints(FloatArray *_vaPoints, FloatArray *_vaOut) {
      _vaOut->empty();
      for(sUI vaOff = 0u; vaOff < _vaPoints->num_elements; vaOff += 2u)
      {
         _vaOut->add2((_vaPoints->get(vaOff+0u) + cur_x) * geo_scale_x,
                     (_vaPoints->get(vaOff+1u) + cur_y) * geo_scale_y
                     );
      }
   }

   // <method.png>
   Path *updateAndGetPathFb(void) {
      path_fb.updateFromFbRect(cur_fb->w, cur_fb->h);
      return &path_fb;
   }

   // <method.png>
   void Clip2D(const FloatArray *_vaIn, const FloatArray *_clipPath, const sBool _bClipPathClosed, FloatArray *_vaOut) {
      // <https://en.wikipedia.org/wiki/Sutherland%E2%80%93Hodgman_algorithm>
      if(b_debug_clip2d) { Dprintf("[dbg] minnie::MinnieSetup::Clip2D ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~\n"); }

      // if(b_debug_clip2d) _vaIn->debugPrint2("[trc] Clip2D: vaIn=");

      _vaOut->empty();

      Ddebugprintf("[>>>] minnie::MinnieSetup::Clip2D: _clipPath->num_elements=%u bClosed=%d\n", _clipPath->num_elements, _bClipPathClosed);

      if(_clipPath->num_elements >= 2u)
      {
         FloatArray *vaIn = &tmpfa_clip2d_tmp1;
         vaIn->copyFrom(_vaIn);

         Vector2f e1; e1.init(_clipPath->get(0) * geo_scale_x, _clipPath->get(1) * geo_scale_y);
         sUI clipOff = 2u;

         /* if(b_debug_clip2d) trace "[dbg] Clip2D: loop "+(_clipPath.numElements/2)+" clip path vertices"; */
         const sUI clipPathNumPoints = (_clipPath->num_elements / 2u) - sUI(_bClipPathClosed);
         for(sUI loopClipPathIdx = 0u; loopClipPathIdx < clipPathNumPoints; loopClipPathIdx++)
         {
            _vaOut->empty();

            Vector2f e2; e2.init(_clipPath->get(clipOff+0u) * geo_scale_x, _clipPath->get(clipOff+1u) * geo_scale_y);

            Vector2f vN; vN.init( (e2.y - e1.y),
                                  -(e2.x - e1.x)
                                  );

            Vector2f vPrev; vPrev.init(vaIn->get(0), vaIn->get(1));
            /* if(b_debug_clip2d) trace "[dbg] Clip2D: loop "+(vaIn.numElements/2)+" input path vertices  ------- e1="+e1+" e2="+e2+" vN="+vN; */
            sUI inOff = 2u;
            for(sUI loopVaInIdx = 0u; loopVaInIdx < vaIn->num_elements / 2u; loopVaInIdx++)
            {
               Vector2f vCur; vCur.init(vaIn->get(inOff+0u), vaIn->get(inOff+1u));
               Vector2f vIS;
               sF32 dPrev = vPrev.distanceToPlane(&e1, &vN);
               sF32 dCur  = vCur.distanceToPlane(&e1, &vN);
               /* if(b_debug_clip2d) trace "[dbg] Clip2D: inOff="+inOff+" v1="+vPrev+" v2="+vCur+" e1="+e1+" e2="+e2+" vN="+vN+" dPrev="+dPrev+" dCur="+dCur; */

               if(dCur < 0.0f)
               {
                  if(dPrev >= 0.0f)
                  {
                     vIS.intersect(&vPrev, &vCur, &e1, &e2, YAC_TRUE/*bExtrapolate*/);
                     _vaOut->add2(vIS.x, vIS.y);
                  }
                  _vaOut->add2(vCur.x, vCur.y);
               }
               else
               {
                  if(dPrev < 0.0f)
                  {
                     vIS.intersect(&vPrev, &vCur, &e1, &e2, YAC_TRUE/*bExtrapolate*/);
                     _vaOut->add2(vIS.x, vIS.y);
                  }
               }

               // Next vertex
               vPrev = vCur;
               inOff += 2u;
               if(inOff >= vaIn->num_elements)
                  inOff = 0u;
            }

            // trace "xxx Clip2D e1="+e1+" e2="+e2;

            if(0u == _vaOut->num_elements)
               break;

            // Next clip edge
            e1 = e2;
            clipOff += 2u;
            if(clipOff >= (clipPathNumPoints << 1))
               clipOff = 0u;

            if(2u != clipOff)
               vaIn->copyFrom(_vaOut);
         }
      }

      if(b_debug_clip2d) { Dprintf("[dbg] minnie::MinnieSetup::Clip2D: #vaOut=%u\n", _vaOut->num_elements/2u); }
   }

   // <method.png>
   void Clip3DZNear(const FloatArray *_vaIn3, const sF32 _zNear, FloatArray *_vaOut3) {
      // <https://en.wikipedia.org/wiki/Sutherland%E2%80%93Hodgman_algorithm>
      if(b_debug_clip3d) { Dprintf("[dbg] minnie::MinnieSetup::Clip3DZNear ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~\n"); };

      _vaOut3->empty();
      Vector3f vQ; vQ.init(0.0f, 0.0f, _zNear);
      Vector3f vN; vN.init(0.0f, 0.0f, 1.0f);

      Vector3f vPrev; vPrev.init(_vaIn3->get(0), _vaIn3->get(1), _vaIn3->get(2));
      /* if(b_debug_clip3d) trace "[dbg] Clip3DZNear: loop "+(_vaIn3.numElements/2)+" input path vertices  ------- vN="+vN; */
      sUI inOff = 3u;
      const sUI vaIn3NumVerts = (_vaIn3->num_elements / 3u);
      for(sUI loopVaIn3Idx = 0u; loopVaIn3Idx < vaIn3NumVerts; loopVaIn3Idx++)
      {
         Vector3f vCur; vCur.init(_vaIn3->get(inOff+0), _vaIn3->get(inOff+1), _vaIn3->get(inOff+2));
         Vector3f vIS;
         sF32 dPrev = vPrev.distanceToPlane(&vQ, &vN);
         sF32 dCur  = vCur .distanceToPlane(&vQ, &vN);
         /* if(b_debug_clip3d) trace "[trc] Clip3DZNear: inOff="+inOff+" v1="+vPrev+" v2="+vCur+" dPrev="+dPrev+" dCur="+dCur; */

         if(dCur >= 0.0f)
         {
            if(dPrev < 0.0f)
            {
               vIS.intersectPlane(&vQ, &vN, &vPrev, &vCur);
               /* if(b_debug_clip3d) trace "[trc] Clip3DZNear: dCur>=0 dPrev<0 vPrev="+vPrev+" vCur="+vCur+" => vIS="+vIS; */
               _vaOut3->add3(vIS.x, vIS.y, vIS.z);
            }
            /* if(b_debug_clip3d) trace "[trc] Clip3DZNear: add vCur="+vCur; */
            _vaOut3->add3(vCur.x, vCur.y, vCur.z);
         }
         else
         {
            if(dPrev >= 0.0f)
            {
               vIS.intersectPlane(&vQ, &vN, &vPrev, &vCur);
               /* if(b_debug_clip3d) trace "[trc] Clip3DZNear: dCur<0 dPrev>=0 vPrev="+vPrev+" vCur="+vCur+" => vIS="+vIS; */
               _vaOut3->add3(vIS.x, vIS.y, vIS.z);
            }
         }

         // Next vertex
         vPrev = vCur;
         inOff += 3;
         if(inOff >= _vaIn3->num_elements)
            inOff = 0u;
      }

      // trace "xxx Clip3D e1="+e1+" e2="+e2;

      /* if(b_debug_clip3d) trace "[dbg] Clip3DZNear: vaOut3="+_vaOut3.string3; */
   }

   void ClipIndexedTris2D(FloatArray *_va, const IntArray *_iaIn, const FloatArray *_clipPath, const sBool _bClipPathClosed, IntArray *_iaOut) {
      // <https://en.wikipedia.org/wiki/Sutherland%E2%80%93Hodgman_algorithm>
      if(b_debug_clip2d) { Dprintf("[>>>] minnie::MinnieSetup::ClipIndexedTris2D ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~\n"); }
      /* if(b_debug_clip2d) trace "[dbg]   #vert="+(_va.numElements/2)+" #ind="+_iaIn.numElements+" #tris="+(_iaIn.numElements/3); */

      _iaOut->empty();

      if(_clipPath->num_elements >= 2u)
      {
         sUI triOff = 0u;
         const sUI numTris = (_iaIn->num_elements / 3u);
         IntArray *iaTriIn = &tmpia_clip_ia_tri_in;
         IntArray *iaTriOut = &tmpia_clip_ia_tri_out;
         for(sUI loopIaInIdx = 0u; loopIaInIdx < numTris; loopIaInIdx++)
         {
            // Dprintf("[>>>] minnie::MinnieSetup::ClipIndexedTris2D: loopIaInIdx=%u iaIn->num_elements=%u va->num_elements=%u\n", loopIaInIdx, _iaIn->num_elements, _va->num_elements);
            iaTriIn->empty();
            iaTriIn->add(_iaIn->get(triOff + 0u));
            iaTriIn->add(_iaIn->get(triOff + 1u));
            iaTriIn->add(_iaIn->get(triOff + 2u));

            Vector2f e1; e1.init(_clipPath->get(0) * geo_scale_x, _clipPath->get(1) * geo_scale_y);

            /* if(b_debug_clip2d >= 2) trace "[trc] ClipIndexedTris2D: loop "+(_clipPath.numElements/2)+" clip path vertices"; */
            sUI clipOff = 2u;
            sUI iaOff;
            const sUI clipPathNumPoints = (_clipPath->num_elements / 2u) - sUI(_bClipPathClosed);
            for(sUI loopClipPathIdx = 0u; loopClipPathIdx < clipPathNumPoints; loopClipPathIdx++)
            {
               // Dprintf("[>>>] minnie::MinnieSetup::ClipIndexedTris2D: 1 iaTriIn->num_elements=%u iaTriOut->num=%u/max=%u\n", iaTriIn->num_elements, iaTriOut->num_elements, iaTriOut->max_elements);
               iaTriOut->empty();

               Vector2f e2; e2.init(_clipPath->get(clipOff+0u) * geo_scale_x, _clipPath->get(clipOff+1u) * geo_scale_y);
               Vector2f vN; vN.init( (e2.y - e1.y),
                                     -(e2.x - e1.x)
                                     );
               /* if(b_debug_clip2d >= 2) trace "[trc] ClipIndexedTris2D: loop "+(iaTriIn.numElements)+" tri indices   ------- e1="+e1+" e2="+e2+" vN="+vN; */
               // Dprintf("[>>>] minnie::MinnieSetup::ClipIndexedTris2D: 2 iaTriIn->num_elements=%u\n", iaTriIn->num_elements);

               Vector2f vPrev; vPrev.init(_va->get(iaTriIn->get(0)*2u+0u), _va->get(iaTriIn->get(0)*2u+1u));

               iaOff = 1u;
               for(sUI loopIaTriInIdx = 0u; loopIaTriInIdx < iaTriIn->num_elements; loopIaTriInIdx++)
               {
                  Vector2f vCur; vCur.init(_va->get(iaTriIn->get(iaOff)*2u+0u), _va->get(iaTriIn->get(iaOff)*2u+1u));
                  Vector2f vIS;
                  const sF32 dPrev = vPrev.distanceToPlane(&e1, &vN);
                  const sF32 dCur  = vCur.distanceToPlane(&e1, &vN);
                  if(b_debug_clip2d >= 2)
                  {
                     Dprintf("[>>>] minnie::MinnieSetup::ClipIndexedTris2D: iaOff=%u v1=(%f;%f) v2=(%f;%f) e1=(%f;%f) e2=(%f;%f) vN=(%f;%f) dPrev=%f dCur=%f\n", iaOff, vPrev.x, vPrev.y, vCur.x, vCur.y, e1.x, e1.y, e2.x, e2.y, vN.x, vN.y, dPrev, dCur);
                  }

                  if(dCur < 0.0f)
                  {
                     if(dPrev >= 0.0f)
                     {
                        vIS.intersect(&vPrev, &vCur, &e1, &e2, YAC_TRUE/*bExtrapolate*/);
                        // trace "xxx add vIS idx="+(_va.numElements/2);
                        iaTriOut->add(_va->num_elements / 2u);
                        _va->add2(vIS.x, vIS.y);
                     }
                     iaTriOut->add(iaTriIn->get(iaOff));
                  }
                  else
                  {
                     if(dPrev < 0.0f)
                     {
                        vIS.intersect(&vPrev, &vCur, &e1, &e2, YAC_TRUE/*bExtrapolate*/);
                        /* if(b_debug_clip2d >= 2) trace "[dbg] add vIS idx="+(_va.numElements/2); */
                        iaTriOut->add(_va->num_elements / 2u);
                        _va->add2(vIS.x, vIS.y);
                     }
                  }

                  // Next vertex
                  vPrev = vCur;
                  if(++iaOff >= iaTriIn->num_elements)
                     iaOff = 0u;
               } // loop tri indices

               // trace "xxx Clip2D e1="+e1+" e2="+e2;

               if(0u == iaTriOut->num_elements)
                  break;

               // Next clip edge
               e1 = e2;
               clipOff += 2u;
               if(clipOff >= (clipPathNumPoints << 1))
                  clipOff = 0u;

               if(2u != clipOff)
                  iaTriIn->copyFrom(iaTriOut);

            } // loop clip path

            /* if(b_debug_clip2d) trace "[trc] triIdx="+(triOff/3)+" iaTriOut="+iaTriOut; */
            if(iaTriOut->num_elements >= 3u)
            {
               iaOff = 2u;
               for(sUI loopIaTriOutIdx = 0u; loopIaTriOutIdx < iaTriOut->num_elements - 2u; loopIaTriOutIdx++)
               {
                  _iaOut->add(iaTriOut->get(0));
                  _iaOut->add(iaTriOut->get(iaOff - 1u));
                  _iaOut->add(iaTriOut->get(iaOff));
                  iaOff++;
               }
            }

            triOff += 3u;
         } // loop triangles
      }

      /* if(b_debug_clip2d) trace "[dbg] ClipIndexedTris2D: iaOut="+_iaOut; */
   }

   void ClipIndexedTris3DZNear(FloatArray *_va3, const IntArray *_iaIn, const sF32 _zNear, IntArray *_iaOut) {
      // <https://en.wikipedia.org/wiki/Sutherland%E2%80%93Hodgman_algorithm>
      /* if(b_debug_clip3d) trace "[dbg] ClipIndexedTris3DZNear ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~"; */
      /* if(b_debug_clip3d) trace "[dbg]   #vert="+(_va3.numElements/2)+" #ind="+_iaIn.numElements+" #tris="+(_iaIn.numElements/3); */

      _iaOut->empty();

      Vector3f vQ; vQ.init(0.0f, 0.0f, _zNear);
      Vector3f vN; vN.init(0.0f, 0.0f, 1.0f);

      sUI triOff = 0u;
      const sUI numTris = _iaIn->num_elements / 3u;
      IntArray *iaTriIn = &tmpia_clip_ia_tri_in;
      IntArray *iaTriOut = &tmpia_clip_ia_tri_out;
      for(sUI loopIaInIdx = 0u; loopIaInIdx < numTris; loopIaInIdx++)
      {
         iaTriIn->empty();
         iaTriIn->add(_iaIn->get(triOff + 0u));
         iaTriIn->add(_iaIn->get(triOff + 1u));
         iaTriIn->add(_iaIn->get(triOff + 2u));

         iaTriOut->empty();

         /* if(b_debug_clip3d) trace "[trc] ClipIndexedTris3DZNear: loop "+(iaTriIn.numElements)+" tri indices   ------- znear="+_zNear+" vN="+vN; */

         Vector3f vPrev; vPrev.init(_va3->get(iaTriIn->get(0)*3u+0u),
                                    _va3->get(iaTriIn->get(0)*3u+1u),
                                    _va3->get(iaTriIn->get(0)*3u+2u)
                                    );

         sUI iaOff = 1u;
         for(sUI loopIaTriInIdx = 0u; loopIaTriInIdx < iaTriIn->num_elements; loopIaTriInIdx++)
         {
            Vector3f vCur; vCur.init(_va3->get(iaTriIn->get(iaOff)*3u+0u),
                                     _va3->get(iaTriIn->get(iaOff)*3u+1u),
                                     _va3->get(iaTriIn->get(iaOff)*3u+2u)
                                     );
            Vector3f vIS;
            const sF32 dPrev = vPrev.distanceToPlane(&vQ, &vN);
            const sF32 dCur  = vCur .distanceToPlane(&vQ, &vN);
            /* if(b_debug_clip3d >= 2) trace "[trc] ClipIndexedTris3DZNear: iaOff="+iaOff+" v1="+vPrev+" v2="+vCur+" dPrev="+dPrev+" dCur="+dCur; */

            if(dCur >= 0.0f)
            {
               if(dPrev < 0.0f)
               {
                  vIS.intersectPlane(&vQ, &vN, &vPrev, &vCur);
                  /* if(b_debug_clip3d) trace "[trc] ClipIndexedTris3DZNear: dCur>=0 dPrev<0 vPrev="+vPrev+" vCur="+vCur+" => vIS="+vIS; */
                  // trace "xxx add vIS idx="+(_va3.numElements/2);
                  iaTriOut->add(_va3->num_elements / 2u);
                  _va3->add3(vIS.x, vIS.y, vIS.z);
               }
               iaTriOut->add(iaTriIn->get(iaOff));
            }
            else
            {
               if(dPrev >= 0.0f)
               {
                  vIS.intersectPlane(&vQ, &vN, &vPrev, &vCur);
                  /* if(b_debug_clip3d) trace "[trc] ClipIndexedTris3DZNear: dCur<0 dPrev>=0 vPrev="+vPrev+" vCur="+vCur+" => vIS="+vIS; */
                  iaTriOut->add(_va3->num_elements / 2u);
                  _va3->add3(vIS.x, vIS.y, vIS.z);
               }
            }

            // Next vertex
            vPrev = vCur;
            iaOff++;
            if(iaOff >= iaTriIn->num_elements)
               iaOff = 0u;
         } // loop tri indices

         /* if(b_debug_clip3d) trace "[trc] triIdx="+(triOff/3)+" iaTriOut="+iaTriOut; */
         if(iaTriOut->num_elements >= 3u)
         {
            iaOff = 2;
            for(sUI loopIaTriOutIdx = 0u; loopIaTriOutIdx < iaTriOut->num_elements - 2u; loopIaTriOutIdx++)
            {
               _iaOut->add(iaTriOut->get(0));
               _iaOut->add(iaTriOut->get(iaOff - 1u));
               _iaOut->add(iaTriOut->get(iaOff));
               iaOff++;
            }
         }

         triOff += 3u;
      } // loop triangles

      /* if(b_debug_clip3d) trace "[dbg] ClipIndexedTris3DZNear: iaOut="+_iaOut; */
   }

   // <method.png>
   void transform2DAndTranslateAndScale(FloatArray *_vaPoints, FloatArray *_vaOut) {
      _vaOut->empty();
      sUI vaOff = 0u;
      const sUI numVerts = _vaPoints->num_elements / 2u;
      for(sUI loopVaPointsIdx = 0u; loopVaPointsIdx < numVerts; loopVaPointsIdx++)
      {
         Vector2f v;
         v.init(_vaPoints->get(vaOff+0u),
                _vaPoints->get(vaOff+1u)
                );
         cur_mat_2d.mulv(&v);

         _vaOut->add2( (v.x + cur_x) * geo_scale_x,
                       (v.y + cur_y) * geo_scale_y
                       );
         vaOff += 2u;
      }
   }

   // <method.png>
#if MINNIE_SW_RENDER
   void opFillCoverageAA() {
      const sUI numPix = cur_fb->w * cur_fb->h;
      if(numPix > 0u)
         ::memset(cur_fb->pixels.any, 0, cur_fb->h * cur_fb->pitch);
   }
#endif // MINNIE_SW_RENDER

   // <method.png>
#if MINNIE_SW_RENDER
   void applyClearColorAfterDrawTriAA(const sUI _c24) {
      // Apply clear color after drawTriAA()
      //   (note) fb byte order: B,G,R,A (ARGB32)

// #define CLR_DEBUG defined

      const sU8 dr = (_c24 >> 16) & 255u;
      const sU8 dg = (_c24 >>  8) & 255u;
      const sU8 db = (_c24      ) & 255u;
      sU8 *dRow = cur_fb->pixels.u8;
#ifdef CLR_DEBUG
      int debugLeft = 30;
#endif // CLR_DEBUG
      for(sUI y = 0u; y < cur_fb->h; y++)
      {
         sU8 *d = dRow;
         for(sUI x = 0u; x < cur_fb->w; x++)
         {
            const sU8 as = d[3];
#if 1
            // (GL_ONE, GL_ONE_MINUS_SRC_ALPHA)
            const sU8 ad = 255u - as;
#endif
            if(as < 255u)
            {
               const sU8 rs = d[2];
               const sU8 gs = d[1];
               const sU8 bs = d[0];
               d[3] = 255u;
#if 1
               // (GL_ONE, GL_ONE_MINUS_SRC_ALPHA)
               d[2] = rs + ((dr * ad) >> 8);
               d[1] = gs + ((dg * ad) >> 8);
               d[0] = bs + ((db * ad) >> 8);
#else
               // old (bad AA): (GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA)
               d[2] = dr + (((rs - dr) * as) >> 8);
               d[1] = dg + (((gs - dg) * as) >> 8);
               d[0] = db + (((bs - db) * as) >> 8);
#endif // 1
#ifdef CLR_DEBUG
               if(debugLeft && as > 0)
               {
                  debugLeft--;
                  Dprintf("xxx src=#%02x%02x%02x d=#%02x%02x%02x as=%u => #%02x%02x%02x\n", rs,gs,bs, dr,dg,db, as, d[2],d[1],d[0]);
               }
#endif // CLR_DEBUG
            }
            d += sizeof(sU32);
         }
         dRow += cur_fb->pitch;
      }
#undef CLR_DEBUG
   }
#endif // MINNIE_SW_RENDER

   // <method.png>
#if MINNIE_SW_RENDER
   void opFill(const sU8 _palIdx) {
      const sU32 c32 = palette.getU32(_palIdx);
      if(b_aa)
      {
         if(b_debug_fill)
         {
            Dprintf("[trc] opFill: applyClearColorAfterDrawTriAA(c32=#0x%08x)\n", c32);
         }
         applyClearColorAfterDrawTriAA(c32);
      }
      else
      {
         memptr_t d = cur_fb->pixels;
         if(b_debug_fill)
         {
            Dprintf("[trc] opFill: c32=#0x%08x cur_fb->sz=(%u;%u) pitch=%u pixels=%p\n", c32, cur_fb->w, cur_fb->h, cur_fb->pitch, d.any);
         }
         for(sUI y = 0u; y < cur_fb->h; y++)
         {
            for(sUI x = 0u; x < cur_fb->w; x++)
               d.u32[x] = c32;
            d.u8 += cur_fb->pitch;
         }
      }
   }
#endif // MINNIE_SW_RENDER

   // <method.png>
#if MINNIE_SW_RENDER
   void drawLine(sS16 _px, sS16 _py, sS16 _qx, sS16 _qy, sU32 _c) {
      // TKSTexture::drawLine()

      // 2d clipping
      if(_px<0 || _px>=(sS16)cur_fb->w || _py<0 || _py>=(sS16)cur_fb->h ||
         _qx<0 || _qx>=(sS16)cur_fb->w || _qy<0 || _qy>=(sS16)cur_fb->h
         )
         return; // only accept lines that are completely visible

      // prepare ~bresenham
      sS16 dx=_qx-_px;
      sS16 dy=_qy-_py;
      sS16 adx=(dx<0)?-dx:dx;
      sS16 ady=(dy<0)?-dy:dy;
      if(!adx)
         adx=1; // catch divbyzero
      if(!ady)
         ady=1; // catch divbyzero
      sS16 cadv;
      sU32 iadv;
      if(adx>ady)
      {
         // constant advance x
         double ax=(((double)ady)/((double)adx))*65536;
         iadv=(sU32)ax;
         cadv=(dx<0)?-1:1;
         if(dy<0)
         {
            sS16 t; // swap coords
            t=_px;
            _px=_qx;
            _qx=t;
            t=_py;
            _py=_qy;
            _qy=t;
            cadv=-cadv;
         }
         //cadv*=screen->z;
      }
      else
      {
         // constant advance y
         double ay=(((double)adx)/((double)ady))*65536;
         iadv=(sU32)ay;
         cadv=(dy<0)?-1:1;
         if(dx<0)
         {
            sS16 t; // swap coords
            t=_px;
            _px=_qx;
            _qx=t;
            t=_py;
            _py=_qy;
            _qy=t;
            cadv=-cadv;
         }
         cadv*=cur_fb->w; // xxx assumes s.x*z==stride
      }
      memptr_t d; d.u8 = cur_fb->pixels.u8 + _py*cur_fb->pitch + sizeof(sU32)*_px;
      sU32 count32=0;
      switch(4u/*screen->z*/)
      {
         case 1:
         {
            if(adx>ady)
            {
               // const advance x
               for(; adx>=0; adx--)
               {
                  d.u8[(count32>>16) * cur_fb->pitch] = _c;
                  d.u8+=cadv;
                  count32+=iadv;
               }
            }
            else
            {
               // const advance y
               for(; ady>=0; ady--)
               {
                  d.u8[(count32>>16)]=_c;
                  d.u8+=cadv;
                  count32+=iadv;
               }
            }
         }
         break;
         case 2:
            // line 16bit not implemented yet
            break;
         case 3:
            // line 24bit not implemented yet
            break;
         case 4:
            // line 32bit
         {
            if(adx>ady)
            {
               // const advance x
               if(b_aa)
               {
                  for(; adx >= 0; adx--)
                  {
                     const sUI off = (count32>>16) * cur_fb->w;
                     if( sU8(d.u32[off] >> 24) < 255u )
                        d.u32[off] = _c;
                     d.u32 += cadv;
                     count32 += iadv;
                  }
               }
               else
               {
                  for(; adx >= 0; adx--)
                  {
                     d.u32[(count32>>16)*cur_fb->w] = _c;
                     d.u32+=cadv;
                     count32+=iadv;
                  }
               }
            }
            else
            {
               // const advance y
               if(b_aa)
               {
                  for(; ady >= 0; ady--)
                  {
                     const sUI off = (count32>>16);
                     if( sU8(d.u32[off] >> 24) < 255u )
                        d.u32[off] = _c;
                     d.u32 += cadv;
                     count32 += iadv;
                  }
               }
               else
               {
                  for(; ady>=0; ady--)
                  {
                     d.u32[(count32>>16)]=_c;
                     d.u32+=cadv;
                     count32+=iadv;
                  }
               }
            }
         }
         break;
      }
   }
#endif // MINNIE_SW_RENDER

   // <method.png>
   void opLine(sF32 _lx, sF32 _ly, sF32 _x, sF32 _y) {
      if(b_debug_line) { Dprintf("[trc] opLine(palIdx=%u c32=#%08x l=(%f;%f) c=(%f;%f))\n", cur_pal_idx, cur_c32_stroke, _lx, _ly, _x, _y); }
#if MINNIE_SW_RENDER
      if(b_draw_sw_line)
         drawLine((sS16)_lx, (sS16)_ly, (sS16)_x, (sS16)_y, cur_c32_stroke);
#endif // MINNIE_SW_RENDER

      total_num_lines++;
   }

   // <method.png>
   void emitQuadVertices(const sF32 _x, const sF32 _y, const sF32 _w, const sF32 _h) {
      // (note) GL_TRIANGLE_FAN
      Dexport_vb_add2f(_x,      _y     );
      Dexport_vb_add2f(_x + _w, _y     );
      Dexport_vb_add2f(_x + _w, _y + _h);
      Dexport_vb_add2f(_x,      _y + _h);
   }

   // <method.png>
   void emitRectBorderVertices(const sF32 _centerX, const sF32 _centerY,
                               const sF32 _sizeX, const sF32 _sizeY,
                               const sF32 _strokeW,
                               const sF32 _aaRange
                               ) {
      // A_______________________B
      // | C___________________D |
      // | |                   | |
      // | |                   | |
      // | |                   | |
      // | E-------------------F |
      // G_______________________H

      const sF32 ax = _centerX - _sizeX - _strokeW;
      const sF32 ay = _centerY - _sizeY - _strokeW;

      const sF32 bx = _centerX + _sizeX + _strokeW;
      const sF32 by = ay;

      const sF32 cx = _centerX - _sizeX + _strokeW + _aaRange;
      const sF32 cy = _centerY - _sizeY + _strokeW + _aaRange;

      const sF32 dx = _centerX + _sizeX - _strokeW - _aaRange;
      const sF32 dy = cy;

      const sF32 ex = cx;
      const sF32 ey = _centerY + _sizeY - _strokeW - _aaRange;

      const sF32 fx = dx;
      const sF32 fy = ey;

      const sF32 gx = ax;
      const sF32 gy = _centerY + _sizeY + _strokeW;

      const sF32 hx = bx;
      const sF32 hy = gy;

      Dexport_vb_add2f(ax, ay);  Dexport_vb_add2f(bx, by);  Dexport_vb_add2f(cx, cy);
      Dexport_vb_add2f(cx, cy);  Dexport_vb_add2f(bx, by);  Dexport_vb_add2f(dx, dy);
      Dexport_vb_add2f(ax, ay);  Dexport_vb_add2f(cx, cy);  Dexport_vb_add2f(ex, ey);
      Dexport_vb_add2f(ax, ay);  Dexport_vb_add2f(ex, ey);  Dexport_vb_add2f(gx, gy);
      Dexport_vb_add2f(dx, dy);  Dexport_vb_add2f(bx, by);  Dexport_vb_add2f(fx, fy);
      Dexport_vb_add2f(fx, fy);  Dexport_vb_add2f(bx, by);  Dexport_vb_add2f(hx, hy);
      Dexport_vb_add2f(fx, fy);  Dexport_vb_add2f(hx, hy);  Dexport_vb_add2f(ex, ey);
      Dexport_vb_add2f(ex, ey);  Dexport_vb_add2f(hx, hy);  Dexport_vb_add2f(gx, gy);
   }

   // <method.png>
   void setupRectFillVBO32(sF32 _centerX, sF32 _centerY,
                           sF32 _sizeX,   sF32 _sizeY,
                           sF32 _aaRange
                           ) {
      //  +0  i32 vbOffInner
      //  +4  u16 numVertsInner  (0 or 6. GL_TRIANGLES)
      //  +6  i32 vbOffBorder
      //  +10 u16 numVertsBorder
      //  +12 u16 primTypeBorder

      const sBool bSingle = ((_sizeX*_sizeY) <= MINNIE_RECT_SINGLE_AREA_THRESHOLD);
      sUI numVerts;

      // Inner
#if 1
      const sBool bInner = !bSingle;
#else
      const sBool bInner = YAC_FALSE;  // debug
#endif
      if(bInner)
      {
         // (note) GL_TRIANGLES
         numVerts = 6u;

         Dexport_dl_vboffset32();
         Dexport_dl_i16(numVerts);

         // left/top
         Dexport_vb_f32(_centerX - _sizeX + _aaRange);
         Dexport_vb_f32(_centerY - _sizeY + _aaRange);

         Dexport_vb_f32(_centerX + _sizeX - _aaRange);
         Dexport_vb_f32(_centerY - _sizeY + _aaRange);

         Dexport_vb_f32(_centerX - _sizeX + _aaRange);
         Dexport_vb_f32(_centerY + _sizeY - _aaRange);

         // right/bottom
         Dexport_vb_f32(_centerX - _sizeX + _aaRange);
         Dexport_vb_f32(_centerY + _sizeY - _aaRange);

         Dexport_vb_f32(_centerX + _sizeX - _aaRange);
         Dexport_vb_f32(_centerY - _sizeY + _aaRange);

         Dexport_vb_f32(_centerX + _sizeX - _aaRange);
         Dexport_vb_f32(_centerY + _sizeY - _aaRange);
      }
      else
      {
         Dexport_dl_vboffset32();
         Dexport_dl_i16(0/*numVerts*/);
      }

      if(bSingle)
      {
         numVerts = 4u;

         Dexport_dl_vboffset32();
         Dexport_dl_i16(numVerts);
         Dexport_dl_i16(0x0006/*GL_TRIANGLE_FAN*/);

         emitQuadVertices(_centerX - _sizeX,
                          _centerY - _sizeY,
                          _sizeX * 2.0f,
                          _sizeY * 2.0f
                          );
      }
      else if(YAC_TRUE/*b_draw_border*/)
      {
         numVerts = 8u * 3u;

         Dexport_dl_vboffset32();
         Dexport_dl_i16(numVerts);
         Dexport_dl_i16(0x0004/*GL_TRIANGLES*/);

         emitRectBorderVertices(_centerX, _centerY,
                                _sizeX, _sizeY,
                                0.0f/*_strokeW*/,
                                _aaRange
                                );
      }

   }

   // <method.png>
   void setupRectFillStrokeVBO32(sF32 _centerX, sF32 _centerY,
                                 sF32 _sizeX,   sF32 _sizeY,
                                 sF32 _strokeW, sF32 _aaRange
                                 ) {
      //  +0  i32 vbOffInner
      //  +4  u16 numVertsInner  (0 or 6. GL_TRIANGLES)
      //  +6  i32 vbOffBorder
      //  +10 u16 numVertsBorder
      //  +12 u16 primTypeBorder

      const sBool bSingle = ((_sizeX*_sizeY) <= MINNIE_RECT_SINGLE_AREA_THRESHOLD);
      sSI numVerts;

      // Inner
#if 1
      const sBool bInner = !bSingle;
#else
      const sBool bInner = 0;  // debug
#endif
      if(bInner)
      {
         // (note) GL_TRIANGLES
         numVerts = 6u;

         Dexport_dl_vboffset32();
         Dexport_dl_i16(numVerts);

         // left/top
         Dexport_vb_f32(_centerX - _sizeX + _strokeW + _aaRange);
         Dexport_vb_f32(_centerY - _sizeY + _strokeW + _aaRange);

         Dexport_vb_f32(_centerX + _sizeX - _strokeW - _aaRange);
         Dexport_vb_f32(_centerY - _sizeY + _strokeW + _aaRange);

         Dexport_vb_f32(_centerX - _sizeX + _strokeW + _aaRange);
         Dexport_vb_f32(_centerY + _sizeY - _strokeW - _aaRange);

         // right/bottom
         Dexport_vb_f32(_centerX - _sizeX + _strokeW + _aaRange);
         Dexport_vb_f32(_centerY + _sizeY - _strokeW - _aaRange);

         Dexport_vb_f32(_centerX + _sizeX - _strokeW - _aaRange);
         Dexport_vb_f32(_centerY - _sizeY + _strokeW + _aaRange);

         Dexport_vb_f32(_centerX + _sizeX - _strokeW - _aaRange);
         Dexport_vb_f32(_centerY + _sizeY - _strokeW - _aaRange);
      }
      else
      {
         Dexport_dl_vboffset32();
         Dexport_dl_i16(0/*numVerts*/);
      }

      if(bSingle)
      {
         numVerts = 4u;

         Dexport_dl_vboffset32();
         Dexport_dl_i16(numVerts);
         Dexport_dl_i16(0x0006/*GL_TRIANGLE_FAN*/);

         emitQuadVertices(_centerX - _sizeX - _strokeW,
                          _centerY - _sizeY - _strokeW,
                          (_sizeX + _strokeW) * 2.0f,
                          (_sizeY + _strokeW) * 2.0f
                          );
      }
      else if(YAC_TRUE/*b_draw_border*/)
      {
         numVerts = 8u * 3u;

         Dexport_dl_vboffset32();
         Dexport_dl_i16(numVerts);
         Dexport_dl_i16(0x0004/*GL_TRIANGLES*/);

         emitRectBorderVertices(_centerX, _centerY,
                                _sizeX, _sizeY,
                                _strokeW,
                                _aaRange
                                );
      }

   }

   // <method.png>
   void setupRectStrokeVBO32(sF32 _centerX, sF32 _centerY,
                             sF32 _sizeX,   sF32 _sizeY,
                             sF32 _strokeW, sF32 _aaRange
                             ) {
      //  +0  i32 vbOffBorder
      //  +4  u16 numVertsBorder
      //  +6  u16 primTypeBorder

      const sBool bSingle = ((_sizeX*_sizeY) <= MINNIE_RECT_SINGLE_AREA_THRESHOLD);
      sUI numVerts;

      if(bSingle)
      {
         numVerts = 4u;

         Dexport_dl_vboffset32();
         Dexport_dl_i16(numVerts);
         Dexport_dl_i16(0x0006/*GL_TRIANGLE_FAN*/);

         emitQuadVertices(_centerX - _sizeX - _strokeW,
                          _centerY - _sizeY - _strokeW,
                          (_sizeX + _strokeW) * 2.0f,
                          (_sizeY + _strokeW) * 2.0f
                          );
      }
      else if(YAC_TRUE/*b_draw_border*/)
      {
         numVerts = 8u * 3u;

         Dexport_dl_vboffset32();
         Dexport_dl_i16(numVerts);
         Dexport_dl_i16(0x0004/*GL_TRIANGLES*/);

         emitRectBorderVertices(_centerX, _centerY,
                                _sizeX, _sizeY,
                                _strokeW,
                                _aaRange
                                );
      }

   }

   // <method.png>
   void setupEllipseFillVBO32(sF32 _centerX, sF32 _centerY,
                              sF32 _radiusX, sF32 _radiusY
                              ) {
      //  +0  i32 vbOffInner
      //  +4  i16 numVertsInner
      //  +6  i32 vbOffBorder
      //  +10 i16 numVertsBorder
      //  +12 u16 primTypeBorder
      //
      const sSI numSeg = MINNIE_ELLIPSE_NUM_SEG;
      const sF32 rxI = _radiusX - MINNIE_ELLIPSE_EXTRUDE_I;
      const sF32 rxO = _radiusX + MINNIE_ELLIPSE_EXTRUDE_O;
      const sF32 ryI = _radiusY - MINNIE_ELLIPSE_EXTRUDE_I;
      const sF32 ryO = _radiusY + MINNIE_ELLIPSE_EXTRUDE_O;
      const sF32 aStep = sF32(sM_2PI / numSeg);
      sF32 a;
      const sBool bSingle =
         (_radiusX < MINNIE_ELLIPSE_SINGLE_RADIUS_THRESHOLD) ||
         (_radiusY < MINNIE_ELLIPSE_SINGLE_RADIUS_THRESHOLD)
         ;
      sSI numVerts;

      // Inner
      if(!bSingle)
      {
         // Calc inner mesh
         a = aStep;
         numVerts = (2 + numSeg);

         Dexport_dl_vboffset32();
         Dexport_dl_i16(numVerts);

         Dexport_vb_f32(_centerX);
         Dexport_vb_f32(_centerY);
         Dexport_vb_f32(_centerX + rxI);
         Dexport_vb_f32(_centerY);

         for(sSI segIdx = 0; segIdx < numSeg; segIdx++)
         {
            Dexport_vb_f32(_centerX + rxI * ::cosf(a));
            Dexport_vb_f32(_centerY + ryI * ::sinf(a));
            a += aStep;
         }

         // // glDrawArrays(GL_TRIANGLE_FAN, 0, numVerts);
      }
      else
      {
         Dexport_dl_vboffset32();
         Dexport_dl_i16(0/*numVerts*/);
      }

      // Outer border
      if(bSingle)
      {
         numVerts = 4;

         Dexport_dl_vboffset32();
         Dexport_dl_i16(numVerts);
         Dexport_dl_i16(0x0006/*GL_TRIANGLE_FAN*/);

         const sF32 x = _centerX - _radiusX;
         const sF32 y = _centerY - _radiusY;
         const sF32 w = _radiusX * 2.0f;
         const sF32 h = _radiusY * 2.0f;

         Dexport_vb_f32(x);
         Dexport_vb_f32(y);

         Dexport_vb_f32(x + w);
         Dexport_vb_f32(y);

         Dexport_vb_f32(x + w);
         Dexport_vb_f32(y + h);

         Dexport_vb_f32(x);
         Dexport_vb_f32(y + h);

         // // glDrawArrays(GL_TRIANGLE_FAN, 0, numVerts);
      }
      else
      {
         a = aStep;
         numVerts = (2 + numSeg*2);

         Dexport_dl_vboffset32();
         Dexport_dl_i16(numVerts);
         Dexport_dl_i16(0x0005/*GL_TRIANGLE_STRIP*/);

         Dexport_vb_f32(_centerX + rxI);
         Dexport_vb_f32(_centerY);

         Dexport_vb_f32(_centerX + rxO);
         Dexport_vb_f32(_centerY);

         for(sSI segIdx = 0; segIdx < numSeg; segIdx++)
         {
            Dexport_vb_f32( _centerX + rxI * ::cosf(a) );
            Dexport_vb_f32( _centerY + ryI * ::sinf(a) );

            Dexport_vb_f32( _centerX + rxO * ::cosf(a) );
            Dexport_vb_f32( _centerY + ryO * ::sinf(a) );

            a += aStep;
         }

         // // glDrawArrays(GL_TRIANGLE_STRIP, 0, numVerts);
      }
   }

   // <method.png>
   void setupEllipseStrokeVBO32(sF32 _centerX, sF32 _centerY,
                                sF32 _radiusX, sF32 _radiusY,
                                sF32 _strokeW
                                ) {
      //  +0 i32 vbOffBorder
      //  +4 i16 numVertsBorder
      //  +6 u16 primTypeBorder
      //
      const sSI numSeg = MINNIE_ELLIPSE_NUM_SEG;
      const sF32 rxI = _radiusX - _strokeW - MINNIE_ELLIPSE_EXTRUDE_I;
      const sF32 rxO = _radiusX + _strokeW + MINNIE_ELLIPSE_EXTRUDE_O;
      const sF32 ryI = _radiusY - _strokeW - MINNIE_ELLIPSE_EXTRUDE_I;
      const sF32 ryO = _radiusY + _strokeW + MINNIE_ELLIPSE_EXTRUDE_O;
      const sF32 aStep = sF32(sM_2PI / numSeg);
      sF32 a;
      sBool bSingle =
         (_radiusX < MINNIE_ELLIPSE_SINGLE_RADIUS_THRESHOLD) ||
         (_radiusY < MINNIE_ELLIPSE_SINGLE_RADIUS_THRESHOLD)
         ;
      sSI numVerts;

      // Outer border
      if(bSingle)
      {
         numVerts = 4;

         Dexport_dl_vboffset32();
         Dexport_dl_i16(numVerts);
         Dexport_dl_i16(0x0006/*GL_TRIANGLE_FAN*/);

         sF32 x = _centerX - _radiusX - _strokeW;
         sF32 y = _centerY - _radiusY - _strokeW;
         sF32 w = (_radiusX + _strokeW) * 2.0f;
         sF32 h = (_radiusY + _strokeW) * 2.0f;

         Dexport_vb_f32(x);
         Dexport_vb_f32(y);

         Dexport_vb_f32(x + w);
         Dexport_vb_f32(y);

         Dexport_vb_f32(x + w);
         Dexport_vb_f32(y + h);

         Dexport_vb_f32(x);
         Dexport_vb_f32(y + h);
      }
      else
      {
         a = aStep;
         numVerts = (2 + numSeg*2);

         Dexport_dl_vboffset32();
         Dexport_dl_i16(numVerts);
         Dexport_dl_i16(0x0005/*GL_TRIANGLE_STRIP*/);

         Dexport_vb_f32(_centerX + rxI);
         Dexport_vb_f32(_centerY);

         Dexport_vb_f32(_centerX + rxO);
         Dexport_vb_f32(_centerY);

         for(sSI segIdx = 0; segIdx < numSeg; segIdx++)
         {
            Dexport_vb_f32( _centerX + rxI * ::cosf(a) );
            Dexport_vb_f32( _centerY + ryI * ::sinf(a) );

            Dexport_vb_f32( _centerX + rxO * ::cosf(a) );
            Dexport_vb_f32( _centerY + ryO * ::sinf(a) );

            a += aStep;
         }
      }
   }

   // <method.png>
   void setupEllipseFillStrokeVBO32(sF32 _centerX, sF32 _centerY,
                                    sF32 _radiusX, sF32 _radiusY,
                                    sF32 _strokeW
                                    ) {
      //  +0  i32 vbOffInner
      //  +4  i16 numVertsInner
      //  +6  i32 vbOffBorder
      //  +10 i16 numVertsBorder
      //  +12 u16 primTypeBorder
      //
      const sSI numSeg = MINNIE_ELLIPSE_NUM_SEG;
      const sF32 rxI = _radiusX - _strokeW - MINNIE_ELLIPSE_EXTRUDE_I;
      const sF32 rxO = _radiusX + _strokeW + MINNIE_ELLIPSE_EXTRUDE_O;
      const sF32 ryI = _radiusY - _strokeW - MINNIE_ELLIPSE_EXTRUDE_I;
      const sF32 ryO = _radiusY + _strokeW + MINNIE_ELLIPSE_EXTRUDE_O;
      const sF32 aStep = sF32(sM_2PI / numSeg);
      sF32 a;
      sBool bSingle =
         (_radiusX < MINNIE_ELLIPSE_SINGLE_RADIUS_THRESHOLD) ||
         (_radiusY < MINNIE_ELLIPSE_SINGLE_RADIUS_THRESHOLD)
         ;
      sSI numVerts;

      // Inner
      Dexport_dl_vboffset32();

      if(!bSingle)
      {
         // Calc inner mesh
         a = aStep;
         numVerts = (2 + numSeg);

         Dexport_dl_i16(numVerts);

         Dexport_vb_f32(_centerX);
         Dexport_vb_f32(_centerY);
         Dexport_vb_f32(_centerX + rxI);
         Dexport_vb_f32(_centerY);

         for(sSI segIdx = 0; segIdx < numSeg; segIdx++)
         {
            Dexport_vb_f32(_centerX + rxI * ::cosf(a));
            Dexport_vb_f32(_centerY + ryI * ::sinf(a));
            a += aStep;
         }
      }
      else
      {
         Dexport_dl_i16(0/*numVerts*/);
      }

      // Outer border
      if(bSingle)
      {
         numVerts = 4;

         Dexport_dl_vboffset32();
         Dexport_dl_i16(numVerts);
         Dexport_dl_i16(0x0006/*GL_TRIANGLE_FAN*/);

         const sF32 x = _centerX - _radiusX - _strokeW;
         const sF32 y = _centerY - _radiusY - _strokeW;
         const sF32 w = (_radiusX + _strokeW) * 2.0f;
         const sF32 h = (_radiusY + _strokeW) * 2.0f;

         Dexport_vb_f32(x);
         Dexport_vb_f32(y);

         Dexport_vb_f32(x + w);
         Dexport_vb_f32(y);

         Dexport_vb_f32(x + w);
         Dexport_vb_f32(y + h);

         Dexport_vb_f32(x);
         Dexport_vb_f32(y + h);
      }
      else
      {
         a = aStep;
         numVerts = (2 + numSeg*2);

         Dexport_dl_vboffset32();
         Dexport_dl_i16(numVerts);
         Dexport_dl_i16(0x0005/*GL_TRIANGLE_STRIP*/);

         Dexport_vb_f32(_centerX + rxI);
         Dexport_vb_f32(_centerY);

         Dexport_vb_f32(_centerX + rxO);
         Dexport_vb_f32(_centerY);

         for(sSI segIdx = 0; segIdx < numSeg; segIdx++)
         {
            Dexport_vb_f32( _centerX + rxI * ::cosf(a) );
            Dexport_vb_f32( _centerY + ryI * ::sinf(a) );

            Dexport_vb_f32( _centerX + rxO * ::cosf(a) );
            Dexport_vb_f32( _centerY + ryO * ::sinf(a) );

            a += aStep;
         }
      }
   }

   // <method.png>
   sUI emitRoundRectInnerVertices(const sF32 _centerX, const sF32 _centerY,
                                  const sF32 _sizeX,   const sF32 _sizeY,
                                  const sF32 _radiusX, const sF32 _radiusY,
                                  const sF32 _strokeW,
                                  const sF32 _aaRange
                                  ) {
      sUI retNumTris = 8u;  // 8..14 tris

      //  A_______B________C______D
      //  | E_____F________G____H |
      //  | |    /|      / |\   | |
      //  | |   / |    /   | \  | |
      //  | |  /  |  /     |  \ | |
      //  | | /   |/       |   \| |
      // I1 J/----K--------L----M I2
      //  | |     |  <var> |    | |  center area is omitted when (_sizeY <= _radiusY)
      // N1 O-----P--------Q----R N2
      //  | |\    |      / |   /| |
      //  | | \   |    /   |  / | |
      //  | |  \  |  /     | /  | |
      //  | |   \ |/       |/   | |
      //  | S----\T--------U----V |
      //  W_______X________Y______Z
      //

      const sF32 ex = _centerX - _sizeX + _strokeW + _aaRange;
      const sF32 ey = _centerY - _sizeY + _strokeW + _aaRange;

      const sF32 fx = _centerX - _sizeX + _radiusX;
      const sF32 fy = ey;

      const sF32 gx = _centerX + _sizeX - _radiusX;
      const sF32 gy = ey;

      const sF32 hx = _centerX + _sizeX - _strokeW - _aaRange;
      // const sF32 hy = ey;

      const sF32 jx = ex;
      const sF32 jy = _centerY - _sizeY + _radiusY;

      const sF32 kx = fx;
      const sF32 ky = jy;

      const sF32 lx = gx;
      const sF32 ly = jy;

      const sF32 mx = hx;
      const sF32 my = jy;

      const sF32 ox = jx;
      const sF32 oy = _centerY + _sizeY - _radiusY;

      const sF32 px = kx;
      const sF32 py = oy;

      const sF32 qx = lx;
      const sF32 qy = oy;

      const sF32 rx = mx;
      const sF32 ry = oy;

      // const sF32 sx = ex;
      const sF32 sy = _centerY + _sizeY - _strokeW - _aaRange;

      const sF32 tx = px;
      const sF32 ty = sy;

      const sF32 ux = qx;
      const sF32 uy = sy;

      // const sF32 vx = rx;
      // const sF32 vy = sy;

      // emit triangles
      Dexport_vb_add2f(jx, jy);  Dexport_vb_add2f(fx, fy);  Dexport_vb_add2f(kx, ky);
      Dexport_vb_add2f(kx, ky);  Dexport_vb_add2f(fx, fy);  Dexport_vb_add2f(gx, gy);
      Dexport_vb_add2f(gx, gy);  Dexport_vb_add2f(lx, ly);  Dexport_vb_add2f(kx, ky);
      Dexport_vb_add2f(gx, gy);  Dexport_vb_add2f(mx, my);  Dexport_vb_add2f(lx, ly);

      if(_sizeY > _radiusY)
      {
         // center area
         Dexport_vb_add2f(jx, jy);  Dexport_vb_add2f(kx, ky);  Dexport_vb_add2f(ox, oy);
         Dexport_vb_add2f(ox, oy);  Dexport_vb_add2f(kx, ky);  Dexport_vb_add2f(px, py);
         Dexport_vb_add2f(kx, ky);  Dexport_vb_add2f(lx, ly);  Dexport_vb_add2f(px, py);
         Dexport_vb_add2f(px, py);  Dexport_vb_add2f(lx, ly);  Dexport_vb_add2f(qx, qy);
         Dexport_vb_add2f(qx, qy);  Dexport_vb_add2f(lx, ly);  Dexport_vb_add2f(mx, my);
         Dexport_vb_add2f(mx, my);  Dexport_vb_add2f(rx, ry);  Dexport_vb_add2f(qx, qy);

         retNumTris += 6u;
      }

      Dexport_vb_add2f(ox, oy);  Dexport_vb_add2f(px, py);  Dexport_vb_add2f(tx, ty);
      Dexport_vb_add2f(tx, ty);  Dexport_vb_add2f(px, py);  Dexport_vb_add2f(qx, qy);
      Dexport_vb_add2f(qx, qy);  Dexport_vb_add2f(ux, uy);  Dexport_vb_add2f(tx, ty);
      Dexport_vb_add2f(qx, qy);  Dexport_vb_add2f(rx, ry);  Dexport_vb_add2f(ux, uy);

      return retNumTris;
   }

   // <method.png>
   sUI emitRoundRectBorderVertices(const sF32 _centerX, const sF32 _centerY,
                                   const sF32 _sizeX,   const sF32 _sizeY,
                                   const sF32 _radiusX, const sF32 _radiusY,
                                   const sF32 _strokeW,
                                   const sF32 _aaRange
                                   ) {
      sUI retNumTris = 24u;  // 24..28 tris

      //  A_______B________C______D
      //  | E_____F________G____H |
      //  | |    /|      / |\   | |
      //  | |   / |    /   | \  | |
      //  | |  /  |  /     |  \ | |
      //  | | /   |/       |   \| |
      // I1 J/----K--------L----M I2
      //  | |     |  <var> |    | |  center area is omitted when (_sizeY - _radiusY) <= 0.0f)
      // N1 O-----P--------Q----R N2
      //  | |\    |      / |   /| |
      //  | | \   |    /   |  / | |
      //  | |  \  |  /     | /  | |
      //  | |   \ |/       |/   | |
      //  | S----\T--------U----V |
      //  W_______X________Y______Z
      //

      const sF32 ax = _centerX - _sizeX - _strokeW;
      const sF32 ay = _centerY - _sizeY - _strokeW;

      const sF32 bx = _centerX - _sizeX + _radiusX;
      const sF32 by = ay;

      const sF32 cx = _centerX + _sizeX - _radiusX;
      const sF32 cy = ay;

      const sF32 dx = _centerX + _sizeX + _strokeW;
      const sF32 dy = ay;

      const sF32 ex = _centerX - _sizeX + _strokeW + _aaRange;
      const sF32 ey = _centerY - _sizeY + _strokeW + _aaRange;

      const sF32 fx = _centerX - _sizeX + _radiusX;
      const sF32 fy = ey;

      const sF32 gx = _centerX + _sizeX - _radiusX;
      const sF32 gy = ey;

      const sF32 hx = _centerX + _sizeX - _strokeW - _aaRange;
      const sF32 hy = ey;

      const sF32 i1x = ax;
      const sF32 i1y = _centerY - _sizeY + _radiusY;

      const sF32 jx = ex;
      const sF32 jy = i1y;

      const sF32 kx = fx;
      // const sF32 ky = jy;

      const sF32 lx = gx;
      // const sF32 ly = jy;

      const sF32 mx = hx;
      const sF32 my = jy;

      const sF32 i2x = dx;
      const sF32 i2y = my;

      const sF32 n1x = ax;
      const sF32 n1y = _centerY + _sizeY - _radiusY;

      const sF32 ox = jx;
      const sF32 oy = n1y;

      const sF32 px = kx;
      // const sF32 py = oy;

      const sF32 qx = lx;
      // const sF32 qy = oy;

      const sF32 rx = mx;
      const sF32 ry = oy;

      const sF32 n2x = i2x;
      const sF32 n2y = ry;

      const sF32 sx = ex;
      const sF32 sy = _centerY + _sizeY - _strokeW - _aaRange;

      const sF32 tx = px;
      const sF32 ty = sy;

      const sF32 ux = qx;
      const sF32 uy = sy;

      const sF32 vx = rx;
      const sF32 vy = sy;

      const sF32 wx = ax;
      const sF32 wy = _centerY + _sizeY + _strokeW;

      const sF32 xx = tx;
      const sF32 xy = wy;

      const sF32 yx = ux;
      const sF32 yy = wy;

      const sF32 zx = dx;
      const sF32 zy = wy;

      // top
      Dexport_vb_add2f(ax, ay);  Dexport_vb_add2f(bx, by);  Dexport_vb_add2f(ex, ey);
      Dexport_vb_add2f(ex, ey);  Dexport_vb_add2f(bx, by);  Dexport_vb_add2f(fx, fy);

      Dexport_vb_add2f(fx, fy);  Dexport_vb_add2f(bx, by);  Dexport_vb_add2f(cx, cy);
      Dexport_vb_add2f(cx, cy);  Dexport_vb_add2f(gx, gy);  Dexport_vb_add2f(fx, fy);

      Dexport_vb_add2f(cx, cy);  Dexport_vb_add2f(dx, dy);  Dexport_vb_add2f(gx, gy);
      Dexport_vb_add2f(gx, gy);  Dexport_vb_add2f(dx, dy);  Dexport_vb_add2f(hx, hy);

      // left top
      Dexport_vb_add2f(ax,  ay);  Dexport_vb_add2f(ex, ey);  Dexport_vb_add2f(i1x, i1y);
      Dexport_vb_add2f(i1x, i1y); Dexport_vb_add2f(ex, ey);  Dexport_vb_add2f(jx,  jy);

      Dexport_vb_add2f(hx,  hy);  Dexport_vb_add2f(dx, dy);  Dexport_vb_add2f(i2x, i2y);
      Dexport_vb_add2f(i2x, i2y); Dexport_vb_add2f(mx, my);  Dexport_vb_add2f(hx,  hy);

      if(_sizeY > _radiusY)
      {
         // center area borders
         Dexport_vb_add2f(i1x, i1y);  Dexport_vb_add2f(jx, jy);  Dexport_vb_add2f(n1x, n1y);
         Dexport_vb_add2f(n1x, n1y);  Dexport_vb_add2f(jx, jy);  Dexport_vb_add2f(ox,  oy);

         Dexport_vb_add2f(rx,  ry);   Dexport_vb_add2f(mx,  my);  Dexport_vb_add2f(i2x, i2y);
         Dexport_vb_add2f(i2x, i2y);  Dexport_vb_add2f(n2x, n2y); Dexport_vb_add2f(rx,  ry);

         retNumTris += 4u;
      }

      Dexport_vb_add2f(n1x, n1y);  Dexport_vb_add2f(ox, oy);  Dexport_vb_add2f(wx, wy);
      Dexport_vb_add2f(wx,  wy);   Dexport_vb_add2f(ox, oy);  Dexport_vb_add2f(sx, sy);

      Dexport_vb_add2f(wx,  wy);   Dexport_vb_add2f(sx, sy);  Dexport_vb_add2f(xx, xy);
      Dexport_vb_add2f(xx,  xy);   Dexport_vb_add2f(sx, sy);  Dexport_vb_add2f(tx, ty);

      Dexport_vb_add2f(tx,  ty);   Dexport_vb_add2f(ux, uy);  Dexport_vb_add2f(xx, xy);
      Dexport_vb_add2f(xx,  xy);   Dexport_vb_add2f(ux, uy);  Dexport_vb_add2f(yx, yy);

      Dexport_vb_add2f(ux,  uy);   Dexport_vb_add2f(vx, vy);  Dexport_vb_add2f(zx, zy);
      Dexport_vb_add2f(zx,  zy);   Dexport_vb_add2f(yx, yy);  Dexport_vb_add2f(ux, uy);

      Dexport_vb_add2f(vx,  vy);   Dexport_vb_add2f(rx, ry);  Dexport_vb_add2f(n2x, n2y);
      Dexport_vb_add2f(n2x, n2y);  Dexport_vb_add2f(zx, zy);  Dexport_vb_add2f(vx, vy);

      // corners / diagonals
      Dexport_vb_add2f(ex, ey);  Dexport_vb_add2f(fx, fy);  Dexport_vb_add2f(jx, jy);
      Dexport_vb_add2f(gx, gy);  Dexport_vb_add2f(hx, hy);  Dexport_vb_add2f(mx, my);
      Dexport_vb_add2f(ox, oy);  Dexport_vb_add2f(tx, ty);  Dexport_vb_add2f(sx, sy);
      Dexport_vb_add2f(rx, ry);  Dexport_vb_add2f(vx, vy);  Dexport_vb_add2f(ux, uy);

      return retNumTris;
   }

   void setupRoundRectFillVBO32(sF32 _centerX, sF32 _centerY,
                                sF32 _sizeX,   sF32 _sizeY,
                                sF32 _radiusX, sF32 _radiusY,
                                sF32 _aaRange
                                ) {
      //  +0  i32 vbOffInner
      //  +4  u16 numVertsInner  (GL_TRIANGLES)
      //  +6  i32 vbOffBorder
      //  +10 u16 numVertsBorder
      //  +12 u16 primTypeBorder (GL_TRIANGLE_FAN(0x0006) or GL_TRIANGLES(0x0004))

      Ddebugprintf("[trc] minnie::setupRoundRectFillVBO32: sz=(%f; %f) r=(%f; %f) aaRange=%f\n", _sizeX, _sizeY, _radiusX, _radiusY, _aaRange);

      if(_radiusX > _sizeX)
         _radiusX = _sizeX;

      if(_radiusY > _sizeY)
         _radiusY = _sizeY;

      sUI numVerts;
      sUI numTris;

      const sBool bSingle = ((_sizeX*_sizeY) <= MINNIE_ROUNDRECT_SINGLE_AREA_THRESHOLD);

      // Inner
      const sBool bInner = !bSingle;
      if(bInner)
      {
         numTris = 14u;

         const sU32 vbOff = Dexport_vb_get_offset();

         numTris = emitRoundRectInnerVertices(_centerX, _centerY,
                                              _sizeX,   _sizeY,
                                              _radiusX, _radiusY,
                                              0.0f/*strokeW*/,
                                              _aaRange
                                              );

         numVerts = numTris * 3u;

         Dexport_dl_i32(vbOff);
         Dexport_dl_i16(numVerts);
      }
      else
      {
         Dexport_dl_vboffset32();
         Dexport_dl_i16(0/*numVerts*/);
      }

      if(bSingle)
      {
         numVerts = 4u;

         Dexport_dl_vboffset32();
         Dexport_dl_i16(numVerts);
         Dexport_dl_i16(0x0006/*GL_TRIANGLE_FAN*/);

         emitQuadVertices(_centerX - _sizeX,
                          _centerY - _sizeY,
                          _sizeX * 2.0f,
                          _sizeY * 2.0f
                          );
      }
      else
      {
         // (note) 24..28 tris

         const sU32 vbOff = Dexport_vb_get_offset();

         numTris = emitRoundRectBorderVertices(_centerX, _centerY,
                                               _sizeX,   _sizeY,
                                               _radiusX, _radiusY,
                                               0.0f/*strokeW*/,
                                               _aaRange
                                               );
         numVerts = numTris * 3u;

         Dexport_dl_i32(vbOff);
         Dexport_dl_i16(numVerts);
         Dexport_dl_i16(0x0004/*GL_TRIANGLES*/);
      }
   }

   void setupRoundRectStrokeVBO32(sF32 _centerX, sF32 _centerY,
                                  sF32 _sizeX,   sF32 _sizeY,
                                  sF32 _radiusX, sF32 _radiusY,
                                  sF32 _strokeW, sF32 _aaRange
                                  ) {
      //  +0  i32 vbOffBorder
      //  +4  u16 numVertsBorder
      //  +6  u16 primTypeBorder (GL_TRIANGLE_FAN(0x0006) or GL_TRIANGLES(0x0004))

      if(_radiusX > _sizeX)
         _radiusX = _sizeX;

      if(_radiusY > _sizeY)
         _radiusY = _sizeY;

      sUI numVerts;
      sUI numTris;

      const sBool bSingle = ((_sizeX*_sizeY) <= MINNIE_ROUNDRECT_SINGLE_AREA_THRESHOLD);

      if(bSingle)
      {
         numVerts = 4u;

         Dexport_dl_vboffset32();
         Dexport_dl_i16(numVerts);
         Dexport_dl_i16(0x0006/*GL_TRIANGLE_FAN*/);

         emitQuadVertices(_centerX - _sizeX - _strokeW,
                          _centerY - _sizeY - _strokeW,
                          (_sizeX + _strokeW) * 2.0f,
                          (_sizeY + _strokeW) * 2.0f
                          );
      }
      else
      {
         // (note) 24..28 tris

         const sU32 vbOff = Dexport_vb_get_offset();

         numTris = emitRoundRectBorderVertices(_centerX, _centerY,
                                               _sizeX,   _sizeY,
                                               _radiusX, _radiusY,
                                               _strokeW,
                                               _aaRange
                                               );
         numVerts = numTris * 3u;

         Dexport_dl_i32(vbOff);
         Dexport_dl_i16(numVerts);
         Dexport_dl_i16(0x0004/*GL_TRIANGLES*/);
      }
   }

   void setupRoundRectFillStrokeVBO32(sF32 _centerX, sF32 _centerY,
                                      sF32 _sizeX,   sF32 _sizeY,
                                      sF32 _radiusX, sF32 _radiusY,
                                      sF32 _strokeW, sF32 _aaRange
                                      ) {
      //  +0  i32 vbOffInner
      //  +4  u16 numVertsInner  (GL_TRIANGLES)
      //  +6  i32 vbOffBorder
      //  +10 u16 numVertsBorder
      //  +12 u16 primTypeBorder (GL_TRIANGLE_FAN(0x0006) or GL_TRIANGLES(0x0004))

      if(_radiusX > _sizeX)
         _radiusX = _sizeX;

      if(_radiusY > _sizeY)
         _radiusY = _sizeY;

      sUI numVerts;
      sUI numTris;

      const sBool bSingle = ((_sizeX*_sizeY) <= MINNIE_ROUNDRECT_SINGLE_AREA_THRESHOLD);

      // Inner
      const sBool bInner = !bSingle;
      if(bInner)
      {
         numTris = 14u;

         const sU32 vbOff = Dexport_vb_get_offset();

         numTris = emitRoundRectInnerVertices(_centerX, _centerY,
                                              _sizeX,   _sizeY,
                                              _radiusX, _radiusY,
                                              _strokeW,
                                              _aaRange
                                              );

         numVerts = numTris * 3u;

         Dexport_dl_i32(vbOff);
         Dexport_dl_i16(numVerts);
      }
      else
      {
         Dexport_dl_vboffset32();
         Dexport_dl_i16(0/*numVerts*/);
      }

      if(bSingle)
      {
         numVerts = 4u;

         Dexport_dl_vboffset32();
         Dexport_dl_i16(numVerts);
         Dexport_dl_i16(0x0006/*GL_TRIANGLE_FAN*/);

         emitQuadVertices(_centerX - _sizeX - _strokeW,
                          _centerY - _sizeY - _strokeW,
                          (_sizeX + _strokeW) * 2.0f,
                          (_sizeY + _strokeW) * 2.0f
                          );
      }
      else
      {
         // (note) 24..28 tris

         const sU32 vbOff = Dexport_vb_get_offset();

         numTris = emitRoundRectBorderVertices(_centerX, _centerY,
                                               _sizeX,   _sizeY,
                                               _radiusX, _radiusY,
                                               _strokeW,
                                               _aaRange
                                               );
         numVerts = numTris * 3u;

         Dexport_dl_i32(vbOff);
         Dexport_dl_i16(numVerts);
         Dexport_dl_i16(0x0004/*GL_TRIANGLES*/);
      }
   }

   // <method.png>
#ifndef MINNIE_DRAWOP_INLINE_COLORS
   void lazyEmitColor(void) {
      Ddebugprintfv("[trc] MinnieSetup::lazyEmitColor: prev_dl_c32_fill=#%08x active_dl_c32_fill=#%08x\n", prev_dl_c32_fill, active_dl_c32_fill);
      if(active_dl_c32_fill != prev_dl_c32_fill)
      {
         if(active_dl_c32_stroke != prev_dl_c32_stroke)
         {
            if(active_dl_c32_stroke != active_dl_c32_fill)
            {
               // Both fill + stroke changed
               Dexport_dl_i16(MINNIE_DRAWOP_COLOR_FILL_STROKE);
               Dexport_dl_i32(active_dl_c32_fill);    // ARGB32
               Dexport_dl_i32(active_dl_c32_stroke);  // ARGB32
               prev_dl_c32_fill   = active_dl_c32_fill;
               prev_dl_c32_stroke = active_dl_c32_stroke;
            }
            else
            {
               // Both fill + stroke changed (same)
               Dexport_dl_i16(MINNIE_DRAWOP_COLOR);
               Dexport_dl_i32(active_dl_c32_fill);    // ARGB32
               prev_dl_c32_fill = prev_dl_c32_stroke = active_dl_c32_fill;
            }
         }
         else
         {
            // Fill color changed
            Dexport_dl_i16(MINNIE_DRAWOP_COLOR_FILL);
            Dexport_dl_i32(active_dl_c32_fill);    // ARGB32
            prev_dl_c32_fill = active_dl_c32_fill;
         }
      }
      else if(active_dl_c32_stroke != prev_dl_c32_stroke)
      {
         // Stroke color changed
         Dexport_dl_i16(MINNIE_DRAWOP_COLOR_STROKE);
         Dexport_dl_i32(active_dl_c32_stroke);    // ARGB32
         prev_dl_c32_stroke = active_dl_c32_stroke;
      }
   }
#endif // !MINNIE_DRAWOP_INLINE_COLORS

   // <method.png>
   void finishActiveDrawListOp(void) {

#ifndef MINNIE_DRAWOP_INLINE_COLORS
      lazyEmitColor();
#endif // !MINNIE_DRAWOP_INLINE_COLORS

      switch(active_dl_op)
      {
         default:
         case MINNIE_DRAWOP_END:
            break;

         case MINNIE_DRAWOP_TRIANGLES_FILL_FLAT_EDGEAA_32:
         case MINNIE_DRAWOP_TRIANGLES_FILL_FLAT_EDGEAA_14_2:
            Dexportprintf("[trc] minnie::MinnieSetup::finishActiveDrawListOp: op=0x%02x<tri_flat_edgeaa> start_offset=%u num_tris=%u c32Fill=#%08x\n", active_dl_op, active_dl_start_offset, active_dl_num_tris, active_dl_c32_fill);
            if(active_dl_num_tris >= 1u)
            {
               Dexport_dl_i16(active_dl_op);
               Dexport_dl_i32(active_dl_start_offset);
               Dexport_dl_i32(active_dl_num_tris * 3u);
#ifdef MINNIE_DRAWOP_INLINE_COLORS
               Dexport_dl_i32(active_dl_c32_fill);    // ARGB32
#endif // MINNIE_DRAWOP_INLINE_COLORS
            }
            break;

         case MINNIE_DRAWOP_TRIANGLES_FILL_FLAT_UNIFORM_32:
         case MINNIE_DRAWOP_TRIANGLES_FILL_FLAT_UNIFORM_14_2:
            Dexportprintf("[trc] minnie::MinnieSetup::finishActiveDrawListOp: op=0x%02x<tri_flat_uniform> start_offset=%u num_tris=%u c32Fill=#%08x c32Stroke=#%08x\n", active_dl_op, active_dl_start_offset, active_dl_num_tris, active_dl_c32_fill, active_dl_c32_stroke);
            if(active_dl_num_tris >= 1u)
            {
               Dexport_dl_i16(active_dl_op);
               Dexport_dl_i32(active_dl_start_offset);
               Dexport_dl_i32(active_dl_num_tris * 3u);
#ifdef MINNIE_DRAWOP_INLINE_COLORS
               Dexport_dl_i32(active_dl_c32_fill);    // ARGB32
               Dexport_dl_i32(active_dl_c32_stroke);  // ARGB32
#endif // MINNIE_DRAWOP_INLINE_COLORS
            }
            break;

         case MINNIE_DRAWOP_TRIANGLES_STROKE_FLAT_UNIFORM_32:
         case MINNIE_DRAWOP_TRIANGLES_STROKE_FLAT_UNIFORM_14_2:
            Dexportprintf("[trc] minnie::MinnieSetup::finishActiveDrawListOp: op=0x%02x<tri_stroke_flat_uniform> start_offset=%u num_tris=%u c32Fill=#%08x c32Stroke=#%08x\n", active_dl_op, active_dl_start_offset, active_dl_num_tris, active_dl_c32_fill, active_dl_c32_stroke);
            if(active_dl_num_tris >= 1u)
            {
               Dexport_dl_i16(active_dl_op);
               Dexport_dl_i32(active_dl_start_offset);
               Dexport_dl_i32(active_dl_num_tris * 3u);
#ifdef MINNIE_DRAWOP_INLINE_COLORS
               Dexport_dl_i32(active_dl_c32_fill);    // ARGB32
               Dexport_dl_i32(active_dl_c32_stroke);  // ARGB32
#endif // MINNIE_DRAWOP_INLINE_COLORS
            }
            break;

         case MINNIE_DRAWOP_TRIANGLES_FILL_FLAT_32:
         case MINNIE_DRAWOP_TRIANGLES_FILL_FLAT_14_2:
         case MINNIE_DRAWOP_TRIANGLES_FILL_GOURAUD_32:
         case MINNIE_DRAWOP_TRIANGLES_FILL_GOURAUD_14_2:
         case MINNIE_DRAWOP_TRIANGLES_FILL_GOURAUD_EDGEAA_32:
         case MINNIE_DRAWOP_TRIANGLES_FILL_GOURAUD_EDGEAA_14_2:
            Dexportprintf("[trc] minnie::MinnieSetup::finishActiveDrawListOp: op=0x%02x<tri> start_offset=%u num_tris=%u\n", active_dl_op, active_dl_start_offset, active_dl_num_tris);
            if(active_dl_num_tris >= 1u)
            {
               Dexport_dl_i16(active_dl_op);
               Dexport_dl_i32(active_dl_start_offset);
               Dexport_dl_i32(active_dl_num_tris * 3u);
            }
            break;

         case MINNIE_DRAWOP_POLYGON_FILL_FLAT_UNIFORM_32:
         case MINNIE_DRAWOP_POLYGON_FILL_FLAT_UNIFORM_14_2:
         case MINNIE_DRAWOP_POLYGON_FILL_FLAT_UNIFORM_32_AA:
         case MINNIE_DRAWOP_POLYGON_FILL_FLAT_UNIFORM_14_2_AA:
            Dexportprintf("[trc] minnie::MinnieSetup::finishActiveDrawListOp: op=0x%03x<poly%s> start_offset=%u num_verts=%u c32Fill=#%08x\n", active_dl_op,
                          (MINNIE_DRAWOP_POLYGON_FILL_FLAT_UNIFORM_32_AA == active_dl_op)
                          ? "_aa32"
                          : (MINNIE_DRAWOP_POLYGON_FILL_FLAT_UNIFORM_14_2_AA == active_dl_op)
                          ? "_aa14_2"
                          : ""
                          ,
                          active_dl_start_offset, active_dl_num_verts, active_dl_c32_fill
                          );
            if(active_dl_num_verts >= 3u)
            {
               Dexport_dl_i16(active_dl_op);
               Dexport_dl_i32(active_dl_start_offset);
               Dexport_dl_i32(active_dl_num_verts);
#ifdef MINNIE_DRAWOP_INLINE_COLORS
               Dexport_dl_i32(active_dl_c32_fill);    // ARGB32
               Dexport_dl_i32(active_dl_c32_stroke);  // ARGB32
#endif // MINNIE_DRAWOP_INLINE_COLORS
            }
            break;

         case MINNIE_DRAWOP_POLYGON_FILL_FLAT_UNIFORM_32_BEGIN:
         case MINNIE_DRAWOP_POLYGON_FILL_FLAT_UNIFORM_14_2_BEGIN:
            Dexportprintf("[trc] minnie::MinnieSetup::finishActiveDrawListOp: op=0x%03x<poly_fill_begin_%s> c32Fill=#%08x c32Stroke=#%08x\n",
                          active_dl_op,
                          ((MINNIE_DRAWOP_POLYGON_FILL_FLAT_UNIFORM_32_BEGIN == active_dl_op)
                           ?"32":"14_2"
                           ),
                          active_dl_c32_fill,
                          active_dl_c32_stroke
                          );
            Dexport_dl_i16(active_dl_op);
#ifdef MINNIE_DRAWOP_INLINE_COLORS
            Dexport_dl_i32(active_dl_c32_fill);    // ARGB32
            Dexport_dl_i32(active_dl_c32_stroke);  // ARGB32
#endif // MINNIE_DRAWOP_INLINE_COLORS
            break;

         case MINNIE_DRAWOP_POLYGON_FILL_FLAT_UNIFORM_32_SUB:
         case MINNIE_DRAWOP_POLYGON_FILL_FLAT_UNIFORM_14_2_SUB:
            Dexportprintf("[trc] minnie::MinnieSetup::finishActiveDrawListOp: op=0x%03x<poly_fill_sub_%s> start_offset=%u num_verts=%u\n",
                          active_dl_op,
                          (((MINNIE_DRAWOP_POLYGON_FILL_FLAT_UNIFORM_32_SUB == active_dl_op)
                            )
                            ?"32":"14_2"
                           ),
                          active_dl_start_offset,
                          active_dl_num_verts
                          );
            Dexport_dl_i16(active_dl_op);
            Dexport_dl_i32(active_dl_start_offset);
            Dexport_dl_i32(active_dl_num_verts);
            break;

         case MINNIE_DRAWOP_POLYGON_FILL_FLAT_UNIFORM_32_END:
         case MINNIE_DRAWOP_POLYGON_FILL_FLAT_UNIFORM_32_END_AA:
         case MINNIE_DRAWOP_POLYGON_FILL_FLAT_UNIFORM_14_2_END:
         case MINNIE_DRAWOP_POLYGON_FILL_FLAT_UNIFORM_14_2_END_AA:
            Dexportprintf("[trc] minnie::MinnieSetup::finishActiveDrawListOp: op=0x%03x<poly_fill_end%s_%s>\n",
                          active_dl_op,
                          (((MINNIE_DRAWOP_POLYGON_FILL_FLAT_UNIFORM_32_END_AA   == active_dl_op) ||
                            (MINNIE_DRAWOP_POLYGON_FILL_FLAT_UNIFORM_14_2_END_AA == active_dl_op)
                            )
                            ?"_aa":""
                            ),
                          (((MINNIE_DRAWOP_POLYGON_FILL_FLAT_UNIFORM_32_END    == active_dl_op) ||
                            (MINNIE_DRAWOP_POLYGON_FILL_FLAT_UNIFORM_32_END_AA == active_dl_op)
                            )
                           ?"32":"14_2"
                           )
                          );
            Dexport_dl_i16(active_dl_op);
            break;

         case MINNIE_DRAWOP_RECT_FILL:
            Dexportprintf("[trc] minnie::MinnieSetup::finishActiveDrawListOp: op=0x%03x<rect_fill> start_offset=%u c=(%f;%f) s=(%f;%f) c32Fill=#%08x\n", active_dl_op, active_dl_start_offset, active_dl_cx, active_dl_cy, active_dl_sx, active_dl_sy, active_dl_c32_fill);
            {
               Dexport_dl_i16(active_dl_op);
               // (note) ShaderVG renderer treats cx/cy as center and sx/sy as radii
               const sF32 sxh = active_dl_sx * 0.5f * geo_scale_x;
               const sF32 syh = active_dl_sy * 0.5f * geo_scale_y;
               const sF32 cxc = active_dl_cx * geo_scale_x + sxh;
               const sF32 cyc = active_dl_cy * geo_scale_y + syh;
               Dexport_dl_f32(cxc);
               Dexport_dl_f32(cyc);
               Dexport_dl_f32(sxh);
               Dexport_dl_f32(syh);
#ifdef MINNIE_DRAWOP_INLINE_COLORS
               Dexport_dl_i32(active_dl_c32_fill);    // ARGB32
               Dexport_dl_i32(active_dl_c32_stroke);  // ARGB32
#endif // MINNIE_DRAWOP_INLINE_COLORS
               const sF32 aaOff = 1/*b_aa*/ ? MINNIE_RECT_FILL_AA_SIZE_OFFSET : 0.0f;
               setupRectFillVBO32(cxc, cyc,
                                  sxh + aaOff, syh + aaOff,
                                  active_dl_aa_range
                                  );
            }
            total_num_rects++;
            break;

         case MINNIE_DRAWOP_RECT_STROKE:
            Dexportprintf("[trc] minnie::MinnieSetup::finishActiveDrawListOp: op=0x%03x<rect_stroke> start_offset=%u c=(%f;%f) s=(%f;%f) c32Stroke=#%08x strokeW=%f\n", active_dl_op, active_dl_start_offset, active_dl_cx, active_dl_cy, active_dl_sx, active_dl_sy, active_dl_c32_stroke, active_dl_stroke_w);
            {
               Dexport_dl_i16(active_dl_op);
               // (note) ShaderVG renderer treats cx/cy as center and sx/sy as radii
               const sF32 sxh = active_dl_sx * 0.5f * geo_scale_x;
               const sF32 syh = active_dl_sy * 0.5f * geo_scale_y;
               const sF32 cxc = active_dl_cx * geo_scale_x + sxh;
               const sF32 cyc = active_dl_cy * geo_scale_y + syh;
               Dexport_dl_f32(cxc);
               Dexport_dl_f32(cyc);
               Dexport_dl_f32(sxh);
               Dexport_dl_f32(syh);
#ifdef MINNIE_DRAWOP_INLINE_COLORS
               Dexport_dl_i32(active_dl_c32_fill);    // ARGB32
               Dexport_dl_i32(active_dl_c32_stroke);  // ARGB32
#endif // MINNIE_DRAWOP_INLINE_COLORS
               Dexport_dl_f32(active_dl_stroke_w);
               const sF32 aaOffSize   = 1/*b_aa*/ ? MINNIE_RECT_AA_SIZE_OFFSET   : 0.0f;
               const sF32 aaOffStroke = 1/*b_aa*/ ? MINNIE_RECT_AA_STROKE_OFFSET : 0.0f;
               setupRectStrokeVBO32(cxc, cyc,
                                    sxh + aaOffSize, syh + aaOffSize,
                                    active_dl_stroke_w + aaOffStroke,
                                    active_dl_aa_range
                                    );
            }
            total_num_rects++;
            break;

         case MINNIE_DRAWOP_RECT_FILL_STROKE:
            Dexportprintf("[trc] minnie::MinnieSetup::finishActiveDrawListOp: op=0x%03x<rect_fill_stroke> start_offset=%u c=(%f;%f) s=(%f;%f) c32Fill=#%08x c32Stroke=#%08x strokeW=%f\n", active_dl_op, active_dl_start_offset, active_dl_cx, active_dl_cy, active_dl_sx, active_dl_sy, active_dl_c32_fill, active_dl_c32_stroke, active_dl_stroke_w);
            {
               Dexport_dl_i16(active_dl_op);
               // (note) ShaderVG renderer treats cx/cy as center and sx/sy as radii
               const sF32 sxh = active_dl_sx * 0.5f * geo_scale_x;
               const sF32 syh = active_dl_sy * 0.5f * geo_scale_y;
               const sF32 cxc = active_dl_cx * geo_scale_x + sxh;
               const sF32 cyc = active_dl_cy * geo_scale_y + syh;
               Dexport_dl_f32(cxc);
               Dexport_dl_f32(cyc);
               Dexport_dl_f32(sxh);
               Dexport_dl_f32(syh);
#ifdef MINNIE_DRAWOP_INLINE_COLORS
               Dexport_dl_i32(active_dl_c32_fill);    // ARGB32
               Dexport_dl_i32(active_dl_c32_stroke);  // ARGB32
#endif // MINNIE_DRAWOP_INLINE_COLORS
               Dexport_dl_f32(active_dl_stroke_w);
               const sF32 aaOffSize   = 1/*b_aa*/ ? MINNIE_RECT_AA_SIZE_OFFSET   : 0.0f;
               const sF32 aaOffStroke = 1/*b_aa*/ ? MINNIE_RECT_AA_STROKE_OFFSET : 0.0f;
               setupRectFillStrokeVBO32(cxc, cyc,
                                        sxh + aaOffSize, syh + aaOffSize,
                                        active_dl_stroke_w + aaOffStroke,
                                        active_dl_aa_range
                                        );
            }
            total_num_rects++;
            break;

         case MINNIE_DRAWOP_ELLIPSE_FILL:
            Dexportprintf("[trc] minnie::MinnieSetup::finishActiveDrawListOp: op=0x%03x<ellipse_fill> start_offset=%u c=(%f;%f) r=(%f;%f) c32Fill=#%08x\n", active_dl_op, active_dl_start_offset, active_dl_cx, active_dl_cy, active_dl_rx, active_dl_ry, active_dl_c32_fill);
            {
               Dexport_dl_i16(active_dl_op);
               Dexport_dl_f32(active_dl_cx * geo_scale_x);
               Dexport_dl_f32(active_dl_cy * geo_scale_y);
               Dexport_dl_f32(active_dl_rx * geo_scale_x);
               Dexport_dl_f32(active_dl_ry * geo_scale_y);
#ifdef MINNIE_DRAWOP_INLINE_COLORS
               Dexport_dl_i32(active_dl_c32_fill);    // ARGB32
               Dexport_dl_i32(active_dl_c32_stroke);  // ARGB32
#endif // MINNIE_DRAWOP_INLINE_COLORS
               const sF32 aaOff = 1/*b_aa*/ ? MINNIE_ELLIPSE_FILL_AA_SIZE_OFFSET : 0.0f;
               setupEllipseFillVBO32(active_dl_cx * geo_scale_x,
                                     active_dl_cy * geo_scale_y,
                                     active_dl_rx * geo_scale_x + aaOff,
                                     active_dl_ry * geo_scale_y + aaOff
                                     );
            }
            total_num_ellipses++;
            break;

         case MINNIE_DRAWOP_ELLIPSE_STROKE:
            Dexportprintf("[trc] minnie::MinnieSetup::finishActiveDrawListOp: op=0x%03x<ellipse_stroke> start_offset=%u c=(%f;%f) r=(%f;%f) strokeW=%f c32Stroke=#%08x\n", active_dl_op, active_dl_start_offset, active_dl_cx, active_dl_cy, active_dl_rx, active_dl_ry, active_dl_stroke_w, active_dl_c32_stroke);
            {
               Dexport_dl_i16(active_dl_op);
               Dexport_dl_f32(active_dl_cx * geo_scale_x);
               Dexport_dl_f32(active_dl_cy * geo_scale_y);
               Dexport_dl_f32(active_dl_rx * geo_scale_x);
               Dexport_dl_f32(active_dl_ry * geo_scale_y);
#ifdef MINNIE_DRAWOP_INLINE_COLORS
               Dexport_dl_i32(active_dl_c32_fill);    // ARGB32
               Dexport_dl_i32(active_dl_c32_stroke);  // ARGB32
#endif // MINNIE_DRAWOP_INLINE_COLORS
               Dexport_dl_f32(active_dl_stroke_w);
               const sF32 aaOffSize   = 1/*b_aa*/ ? MINNIE_ELLIPSE_AA_SIZE_OFFSET   : 0.0f;
               const sF32 aaOffStroke = 1/*b_aa*/ ? MINNIE_ELLIPSE_AA_STROKE_OFFSET : 0.0f;
               setupEllipseStrokeVBO32(active_dl_cx * geo_scale_x,
                                       active_dl_cy * geo_scale_y,
                                       active_dl_rx * geo_scale_x + aaOffSize,
                                       active_dl_ry * geo_scale_y + aaOffSize,
                                       active_dl_stroke_w + aaOffStroke
                                       );
            }
            total_num_ellipses++;
            break;

         case MINNIE_DRAWOP_ELLIPSE_FILL_STROKE:
            Dexportprintf("[trc] minnie::MinnieSetup::finishActiveDrawListOp: op=0x%03x<ellipse_fill_stroke> start_offset=%u c=(%f;%f) r=(%f;%f) c32Fill=#%08x strokeW=%f c32Stroke=#%08x\n", active_dl_op, active_dl_start_offset, active_dl_cx, active_dl_cy, active_dl_rx, active_dl_ry, active_dl_c32_fill, active_dl_stroke_w, active_dl_c32_stroke);
            {
               Dexport_dl_i16(active_dl_op);
               Dexport_dl_f32(active_dl_cx * geo_scale_x);
               Dexport_dl_f32(active_dl_cy * geo_scale_y);
               Dexport_dl_f32(active_dl_rx * geo_scale_x);
               Dexport_dl_f32(active_dl_ry * geo_scale_y);
#ifdef MINNIE_DRAWOP_INLINE_COLORS
               Dexport_dl_i32(active_dl_c32_fill);    // ARGB32
               Dexport_dl_i32(active_dl_c32_stroke);  // ARGB32
#endif // MINNIE_DRAWOP_INLINE_COLORS
               Dexport_dl_f32(active_dl_stroke_w);
               const sF32 aaOffSize   = 1/*b_aa*/ ? MINNIE_ELLIPSE_AA_SIZE_OFFSET   : 0.0f;
               const sF32 aaOffStroke = 1/*b_aa*/ ? MINNIE_ELLIPSE_AA_STROKE_OFFSET : 0.0f;
               setupEllipseFillStrokeVBO32(active_dl_cx * geo_scale_x,
                                           active_dl_cy * geo_scale_y,
                                           active_dl_rx * geo_scale_x + aaOffSize,
                                           active_dl_ry * geo_scale_y + aaOffSize,
                                           active_dl_stroke_w + aaOffStroke
                                           );
            }
            total_num_ellipses++;
            break;

         case MINNIE_DRAWOP_ROUNDRECT_FILL:
            Dexportprintf("[trc] minnie::MinnieSetup::finishActiveDrawListOp: op=0x%03x<roundrect_fill> start_offset=%u c=(%f;%f) s=(%f;%f) r=(%f;%f) c32Fill=#%08x\n", active_dl_op, active_dl_start_offset, active_dl_cx, active_dl_cy, active_dl_sx, active_dl_sy, active_dl_rx, active_dl_ry, active_dl_c32_fill);
            {
               Dexport_dl_i16(active_dl_op);
               // (note) ShaderVG renderer treats cx/cy as center and sx/sy as radii
               const sF32 sxh = active_dl_sx * 0.5f * geo_scale_x;
               const sF32 syh = active_dl_sy * 0.5f * geo_scale_y;
               const sF32 cxc = active_dl_cx * geo_scale_x + sxh;
               const sF32 cyc = active_dl_cy * geo_scale_y + syh;
               Dexport_dl_f32(cxc);
               Dexport_dl_f32(cyc);
               Dexport_dl_f32(sxh);
               Dexport_dl_f32(syh);
               Dexport_dl_f32(active_dl_rx * geo_scale_x);
               Dexport_dl_f32(active_dl_ry * geo_scale_y);
#ifdef MINNIE_DRAWOP_INLINE_COLORS
               Dexport_dl_i32(active_dl_c32_fill);    // ARGB32
               Dexport_dl_i32(active_dl_c32_stroke);  // ARGB32
#endif // MINNIE_DRAWOP_INLINE_COLORS
               const sF32 aaOff = 1/*b_aa*/ ? MINNIE_ROUNDRECT_FILL_AA_SIZE_OFFSET : 0.0f;  // (todo) Dsdvg_pixel_scl
               setupRoundRectFillVBO32(cxc, cyc,
                                       sxh + aaOff, syh + aaOff,
                                       active_dl_rx * geo_scale_x,
                                       active_dl_ry * geo_scale_y,
                                       active_dl_aa_range  // (todo) Dsdvg_pixel_scl
                                       );
            }
            total_num_roundrects++;
            break;

         case MINNIE_DRAWOP_ROUNDRECT_STROKE:
            Dexportprintf("[trc] minnie::MinnieSetup::finishActiveDrawListOp: op=0x%03x<roundrect_stroke> start_offset=%u c=(%f;%f) s=(%f;%f) r=(%f;%f) c32Stroke=#%08x strokeW=%f\n", active_dl_op, active_dl_start_offset, active_dl_cx, active_dl_cy, active_dl_sx, active_dl_sy, active_dl_rx, active_dl_ry, active_dl_c32_stroke, active_dl_stroke_w);
            {
               Dexport_dl_i16(active_dl_op);
               // (note) ShaderVG renderer treats cx/cy as center and sx/sy as radii
               const sF32 sxh = active_dl_sx * 0.5f * geo_scale_x;
               const sF32 syh = active_dl_sy * 0.5f * geo_scale_y;
               const sF32 cxc = active_dl_cx * geo_scale_x + sxh;
               const sF32 cyc = active_dl_cy * geo_scale_y + syh;
               Dexport_dl_f32(cxc);
               Dexport_dl_f32(cyc);
               Dexport_dl_f32(sxh);
               Dexport_dl_f32(syh);
               Dexport_dl_f32(active_dl_rx * geo_scale_x);
               Dexport_dl_f32(active_dl_ry * geo_scale_y);
#ifdef MINNIE_DRAWOP_INLINE_COLORS
               Dexport_dl_i32(active_dl_c32_fill);    // ARGB32
               Dexport_dl_i32(active_dl_c32_stroke);  // ARGB32
#endif // MINNIE_DRAWOP_INLINE_COLORS
               Dexport_dl_f32(active_dl_stroke_w);
               const sF32 aaOffSize   = 1/*b_aa*/ ? MINNIE_ROUNDRECT_AA_SIZE_OFFSET   : 0.0f;
               const sF32 aaOffStroke = 1/*b_aa*/ ? MINNIE_ROUNDRECT_AA_STROKE_OFFSET : 0.0f;
               setupRoundRectStrokeVBO32(cxc, cyc,
                                         sxh + aaOffSize,
                                         syh + aaOffSize,
                                         active_dl_rx * geo_scale_x,
                                         active_dl_ry * geo_scale_y,
                                         active_dl_stroke_w + aaOffStroke,
                                         active_dl_aa_range
                                         );
            }
            total_num_roundrects++;
            break;

         case MINNIE_DRAWOP_ROUNDRECT_FILL_STROKE:
            Dexportprintf("[trc] minnie::MinnieSetup::finishActiveDrawListOp: op=0x%03x<roundrect_fill_stroke> start_offset=%u c=(%f;%f) s=(%f;%f) r=(%f;%f) c32Fill=#%08x c32Stroke=#%08x strokeW=%f\n", active_dl_op, active_dl_start_offset, active_dl_cx, active_dl_cy, active_dl_sx, active_dl_sy, active_dl_rx, active_dl_ry, active_dl_c32_fill, active_dl_c32_stroke, active_dl_stroke_w);
            {
               Dexport_dl_i16(active_dl_op);
               // (note) ShaderVG renderer treats cx/cy as center and sx/sy as radii
               const sF32 sxh = active_dl_sx * 0.5f * geo_scale_x;
               const sF32 syh = active_dl_sy * 0.5f * geo_scale_y;
               const sF32 cxc = active_dl_cx * geo_scale_x + sxh;
               const sF32 cyc = active_dl_cy * geo_scale_y + syh;
               Dexport_dl_f32(cxc);
               Dexport_dl_f32(cyc);
               Dexport_dl_f32(sxh);
               Dexport_dl_f32(syh);
               Dexport_dl_f32(active_dl_rx * geo_scale_x);
               Dexport_dl_f32(active_dl_ry * geo_scale_y);
#ifdef MINNIE_DRAWOP_INLINE_COLORS
               Dexport_dl_i32(active_dl_c32_fill);    // ARGB32
               Dexport_dl_i32(active_dl_c32_stroke);  // ARGB32
#endif // MINNIE_DRAWOP_INLINE_COLORS
               Dexport_dl_f32(active_dl_stroke_w);
               const sF32 aaOffSize   = 1/*b_aa*/ ? MINNIE_ROUNDRECT_AA_SIZE_OFFSET   : 0.0f;
               const sF32 aaOffStroke = 1/*b_aa*/ ? MINNIE_ROUNDRECT_AA_STROKE_OFFSET : 0.0f;
               setupRoundRectFillStrokeVBO32(cxc, cyc,
                                             sxh + aaOffSize,
                                             syh + aaOffSize,
                                             active_dl_rx * geo_scale_x,
                                             active_dl_ry * geo_scale_y,
                                             active_dl_stroke_w + aaOffStroke,
                                             active_dl_aa_range
                                             );
            }
            total_num_roundrects++;
            break;

         case MINNIE_DRAWOP_DECAL_ALPHA:
            Dexportprintf("[trc] minnie::MinnieSetup::finishActiveDrawListOp: op=0x%03x<decal_alpha> decal_alpha=%f\n", active_dl_op, active_dl_decal_alpha);
            Dexport_dl_i16(active_dl_op);
            Dexport_dl_f32(active_dl_decal_alpha);
            break;

         case MINNIE_DRAWOP_TRIANGLES_TEX_UV_FLAT_32:
            Dexportprintf("[trc] minnie::MinnieSetup::finishActiveDrawListOp: op=0x%03x<tri_tex_uv_flat> start_offset=%u num_tris=%u c32=#%08x texId=%d texRep=%d texFlt=%d\n", active_dl_op, active_dl_start_offset, active_dl_num_tris, active_dl_c32_fill, dl_tex_id, dl_tex_repeat, dl_tex_filter);
            if(active_dl_num_tris >= 1u)
            {
               Dexport_dl_i16(active_dl_op);
               Dexport_dl_i32(active_dl_start_offset);
               Dexport_dl_i32(active_dl_num_tris * 3u);
#ifdef MINNIE_DRAWOP_INLINE_COLORS
               Dexport_dl_i32(active_dl_c32_fill);  // ARGB32
#endif // MINNIE_DRAWOP_INLINE_COLORS
               total_num_tris_tex += active_dl_num_tris;
            }
            break;

         case MINNIE_DRAWOP_TRIANGLES_TEX_UV_FLAT_DECAL_32:
            Dexportprintf("[trc] minnie::MinnieSetup::finishActiveDrawListOp: op=0x%03x<tri_tex_uv_flat_decal> start_offset=%u num_tris=%u c32Fill=#%08x texId=%d texRep=%d texFlt=%d decalAlpha=%f\n", active_dl_op, active_dl_start_offset, active_dl_num_tris, active_dl_c32_fill, dl_tex_id, dl_tex_repeat, dl_tex_filter, active_dl_decal_alpha);
            if(active_dl_num_tris >= 1u)
            {
               Dexport_dl_i16(active_dl_op);
               Dexport_dl_i32(active_dl_start_offset);
               Dexport_dl_i32(active_dl_num_tris * 3u);
#ifdef MINNIE_DRAWOP_INLINE_COLORS
               Dexport_dl_i32(active_dl_c32_fill);    // ARGB32
               Dexport_dl_i32(active_dl_c32_stroke);  // ARGB32
#endif // MINNIE_DRAWOP_INLINE_COLORS
               total_num_tris_tex += active_dl_num_tris;
            }
            break;

         case MINNIE_DRAWOP_TRIANGLES_TEX_UV_GOURAUD_32:
            Dexportprintf("[trc] minnie::MinnieSetup::finishActiveDrawListOp: op=0x%03x<tri_tex_uv_gouraud> start_offset=%u num_tris=%u c32Fill=#%08x texId=%d texRep=%d texFlt=%d\n", active_dl_op, active_dl_start_offset, active_dl_num_tris, active_dl_c32_fill, dl_tex_id, dl_tex_repeat, dl_tex_filter);
            if(active_dl_num_tris >= 1u)
            {
               Dexport_dl_i16(active_dl_op);
               Dexport_dl_i32(active_dl_start_offset);
               Dexport_dl_i32(active_dl_num_tris * 3u);
#ifdef MINNIE_DRAWOP_INLINE_COLORS
               Dexport_dl_i32(active_dl_c32_fill);  // ARGB32
#endif // MINNIE_DRAWOP_INLINE_COLORS
               total_num_tris_tex += active_dl_num_tris;
            }
            break;

         case MINNIE_DRAWOP_TRIANGLES_TEX_UV_GOURAUD_DECAL_32:
            Dexportprintf("[trc] minnie::MinnieSetup::finishActiveDrawListOp: op=0x%03x<tri_tex_uv_gouraud_decal> start_offset=%u num_tris=%u c32Fill=#%08x texId=%d texRep=%d texFlt=%d decalAlpha=%f\n", active_dl_op, active_dl_start_offset, active_dl_num_tris, active_dl_c32_fill, dl_tex_id, dl_tex_repeat, dl_tex_filter, active_dl_decal_alpha);
            if(active_dl_num_tris >= 1u)
            {
               Dexport_dl_i16(active_dl_op);
               Dexport_dl_i32(active_dl_start_offset);
               Dexport_dl_i32(active_dl_num_tris * 3u);
#ifdef MINNIE_DRAWOP_INLINE_COLORS
               Dexport_dl_i32(active_dl_c32_fill);    // ARGB32
               Dexport_dl_i32(active_dl_c32_stroke);  // ARGB32
#endif // MINNIE_DRAWOP_INLINE_COLORS
               total_num_tris_tex += active_dl_num_tris;
            }
            break;

         case MINNIE_DRAWOP_LINE_STRIP_FLAT_32:
         case MINNIE_DRAWOP_LINE_STRIP_FLAT_14_2:
         case MINNIE_DRAWOP_LINE_STRIP_PATTERN_32:
         case MINNIE_DRAWOP_LINE_STRIP_PATTERN_14_2:
            Dexportprintf("[trc] minnie::MinnieSetup::finishActiveDrawListOp: op=0x%03x<line_strip_%s_%s> start_offset=%u num_verts=%u c32Fill=#%08x c32Stroke=#%08x\n",
                          active_dl_op,
                          (((MINNIE_DRAWOP_LINE_STRIP_PATTERN_32   == active_dl_op) ||
                            (MINNIE_DRAWOP_LINE_STRIP_PATTERN_14_2 == active_dl_op)
                            )
                           ? "pattern"
                           : "flat"
                           ),
                          (((MINNIE_DRAWOP_LINE_STRIP_FLAT_32    == active_dl_op) ||
                            (MINNIE_DRAWOP_LINE_STRIP_PATTERN_32 == active_dl_op)
                            )
                           ? "32"
                           : "14_2"
                           ),
                          active_dl_start_offset,
                          active_dl_num_verts,
                          active_dl_c32_fill,
                          active_dl_c32_stroke
                          );
            if(active_dl_num_verts >= 2u)
            {
               Dexport_dl_i16(active_dl_op);
               Dexport_dl_i32(active_dl_start_offset);
               Dexport_dl_i32(active_dl_num_verts);
#ifdef MINNIE_DRAWOP_INLINE_COLORS
               Dexport_dl_i32(active_dl_c32_fill);    // ARGB32
               Dexport_dl_i32(active_dl_c32_stroke);  // ARGB32
#endif // MINNIE_DRAWOP_INLINE_COLORS
               Dexport_dl_f32(active_dl_stroke_w);
               Dexport_dl_i8(active_dl_line_strip_flags);
               total_num_line_strips++;
            }
            break;

         case MINNIE_DRAWOP_LINE_STRIP_FLAT_BEVEL_32:
         case MINNIE_DRAWOP_LINE_STRIP_FLAT_BEVEL_14_2:
         case MINNIE_DRAWOP_LINE_STRIP_PATTERN_BEVEL_32:
         case MINNIE_DRAWOP_LINE_STRIP_PATTERN_BEVEL_14_2:
            Dexportprintf("[trc] minnie::MinnieSetup::finishActiveDrawListOp: op=0x%03x<line_strip_%s_bevel_%s_paint> start_offset=%u num_verts=%u c32Fill=#%08x c32Stroke=#%08x flags=0x%02x\n",
                          active_dl_op,
                          (((MINNIE_DRAWOP_LINE_STRIP_PATTERN_BEVEL_32   == active_dl_op) ||
                            (MINNIE_DRAWOP_LINE_STRIP_PATTERN_BEVEL_14_2 == active_dl_op)
                            )
                           ? "pattern"
                           : "flat"
                           ),
                          (((MINNIE_DRAWOP_LINE_STRIP_FLAT_BEVEL_32    == active_dl_op) ||
                            (MINNIE_DRAWOP_LINE_STRIP_PATTERN_BEVEL_32 == active_dl_op)
                            )
                           ? "32"
                           : "14_2"
                           ),
                          active_dl_start_offset,
                          active_dl_num_verts,
                          active_dl_c32_fill,
                          active_dl_c32_stroke,
                          active_dl_line_strip_flags
                          );
            if(active_dl_num_verts >= 2u)
            {
               Dexport_dl_i16(active_dl_op);
               Dexport_dl_i32(active_dl_start_offset);
               Dexport_dl_i32(active_dl_num_verts);
#ifdef MINNIE_DRAWOP_INLINE_COLORS
               Dexport_dl_i32(active_dl_c32_fill);    // ARGB32
               Dexport_dl_i32(active_dl_c32_stroke);  // ARGB32
#endif // MINNIE_DRAWOP_INLINE_COLORS
               Dexport_dl_f32(active_dl_stroke_w);
               Dexport_dl_i8(active_dl_line_strip_flags);
               total_num_line_strips++;
            }
            break;

         case MINNIE_DRAWOP_LINE_STRIP_FLAT_MITER_32:
         case MINNIE_DRAWOP_LINE_STRIP_FLAT_MITER_14_2:
            Dexportprintf("[trc] minnie::MinnieSetup::finishActiveDrawListOp: op=0x%03x<line_strip_flat_miter_%s> start_offset=%u num_verts=%u c32Stroke=#%08x flags=0x%02x\n",
                          active_dl_op,
                          (((MINNIE_DRAWOP_LINE_STRIP_FLAT_MITER_32  == active_dl_op)
                            )
                           ? "32"
                           : "14_2"
                           ),
                          active_dl_start_offset,
                          active_dl_num_verts,
                          active_dl_c32_stroke,
                          active_dl_line_strip_flags
                          );
            if(active_dl_num_verts >= 2u)
            {
               Dexport_dl_i16(active_dl_op);
               Dexport_dl_i32(active_dl_start_offset);
               Dexport_dl_i32(active_dl_num_verts);
#ifdef MINNIE_DRAWOP_INLINE_COLORS
               Dexport_dl_i32(active_dl_c32_stroke);  // ARGB32
#endif // MINNIE_DRAWOP_INLINE_COLORS
               Dexport_dl_f32(active_dl_stroke_w);
               Dexport_dl_f32(active_dl_miter_limit);
               Dexport_dl_i8(active_dl_line_strip_flags);
               total_num_line_strips++;
            }
            break;

         case MINNIE_DRAWOP_AA_RANGE:
            Dexportprintf("[trc] minnie::MinnieSetup::finishActiveDrawListOp: op=0x%03x<aa_range> aa_range=%f\n", active_dl_op, active_dl_aa_range);
            Dexport_dl_i16(active_dl_op);
            Dexport_dl_f32(active_dl_aa_range);
            break;

         case MINNIE_DRAWOP_FILLRULE_EVENODD:
            Dexportprintf("[trc] minnie::MinnieSetup::finishActiveDrawListOp: op=0x%03x<evenodd>\n", active_dl_op);
            Dexport_dl_i16(active_dl_op);
            break;

         case MINNIE_DRAWOP_FILLRULE_NONZERO:
            Dexportprintf("[trc] minnie::MinnieSetup::finishActiveDrawListOp: op=0x%03x<nonzero>\n", active_dl_op);
            Dexport_dl_i16(active_dl_op);
            break;

         case MINNIE_DRAWOP_LINE_PATTERN:
            Dexportprintf("[trc] minnie::MinnieSetup::finishActiveDrawListOp: op=0x%03x<line_pattern_tex>: len=%u bits=%u scl=%f off=%f bDecal=%d\n", active_dl_op, active_dl_linepattern_len, active_dl_linepattern_bits, active_dl_linepattern_scale, active_dl_linepattern_offset, active_dl_linepattern_decal);
            Dexport_dl_i16(active_dl_op);
            Dexport_dl_i8((sU8)active_dl_linepattern_len);
            Dexport_dl_i32(active_dl_linepattern_bits);
            Dexport_dl_f32(active_dl_linepattern_scale);
            Dexport_dl_f32(active_dl_linepattern_offset);
            break;
      }
      active_dl_op = 0x00u;
   }

   // <method.png>
   sBool canContinueDrawListOpTri(sUI _op) {
      return
         (active_dl_op == _op) &&
         (active_dl_paint_id == cur_paint_id) &&
         (!b_uniform_colors || ((active_dl_c32_fill == cur_c32_fill) && (active_dl_c32_stroke == cur_c32_stroke))) &&
         ((active_dl_op <= MINNIE_DRAWOP_TRIANGLES_FILL_GOURAUD_EDGEAA_14_2) ||
          (active_dl_op == MINNIE_DRAWOP_TRIANGLES_TEX_UV_FLAT_32)
          ) &&
         (active_dl_aa_range == cur_aa_range) &&
         (active_dl_fillrule_nonzero == cur_fillrule_nonzero)
         ;
   }

   // <method.png>
   sBool beginDrawListOp(sUI _op, sBool _bSwapFillStroke = YAC_FALSE) {
      if(NULL != dl_export_ofs && NULL != vb_export_ofs)
      {
         finishActiveDrawListOp();

         active_dl_op                 = _op;
         active_dl_start_offset       = Dexport_vb_get_offset();
         active_dl_num_tris           = 0u;
         active_dl_num_verts          = 0u;
         if(_bSwapFillStroke)
         {
            active_dl_c32_fill           = cur_c32_stroke;
            active_dl_c32_stroke         = cur_c32_fill;
         }
         else
         {
            active_dl_c32_fill           = cur_c32_fill;
            active_dl_c32_stroke         = cur_c32_stroke;
         }
         active_dl_stroke_w           = cur_stroke_w;
         active_dl_miter_limit        = cur_miter_limit;
         active_dl_paint_id           = cur_paint_id;
         active_dl_aa_range           = cur_aa_range;
         Ddebugprintfv("[trc] beginDrawListOp: active_dl_aa_range=%f\n", active_dl_aa_range);
         active_dl_fillrule_nonzero   = cur_fillrule_nonzero;

         return YAC_TRUE;
      }
      return YAC_FALSE;
   }

   void lazyUnbindLinePattern(void) {
      if(0u != active_dl_linepattern_len)
      {
         Ddebugprintfv("[trc] minnie::MinnieSetup::lazyUnbindLinePattern: active_dl_linepattern_len=%u\n", active_dl_linepattern_len);
         if(NULL != dl_export_ofs && NULL != vb_export_ofs)
         {
            finishActiveDrawListOp();
            active_dl_linepattern_len = 0u;
            active_dl_op = MINNIE_DRAWOP_LINE_PATTERN;
         }
      }
   }

   void lazyBeginDrawListOpDecalAlpha(void) {
      if(cur_decal_alpha != active_dl_decal_alpha)
      {
         finishActiveDrawListOp();
         active_dl_decal_alpha = cur_decal_alpha;
         active_dl_op = MINNIE_DRAWOP_DECAL_ALPHA;
      }
   }

   sBool beginDrawListOpTriFlat(void) {
      // (note) used for rendering fill and stroke areas (swap colors as required)
      sUI op = 0u;
      lazyUnbindLinePattern();
      sBool bSwapFillStroke = YAC_FALSE;

      if(b_uniform_colors)
      {
         if(cur_stroke_w > 0.0f)
         {
#if MINNIE_EXPORT_VERTEX_16BIT
            op = MINNIE_DRAWOP_TRIANGLES_STROKE_FLAT_UNIFORM_14_2;
#else
            op = MINNIE_DRAWOP_TRIANGLES_STROKE_FLAT_UNIFORM_32;
#endif // MINNIE_EXPORT_VERTEX_16BIT
            bSwapFillStroke = YAC_TRUE;
         }
         else
         {
#if MINNIE_EXPORT_VERTEX_16BIT
            op = MINNIE_DRAWOP_TRIANGLES_FILL_FLAT_UNIFORM_14_2;
#else
            op = MINNIE_DRAWOP_TRIANGLES_FILL_FLAT_UNIFORM_32;
#endif // MINNIE_EXPORT_VERTEX_16BIT
         }
      }
      else
      {
         if(cur_stroke_w > 0.0f)
         {
            // (todo) DRAWOP_TRIANGLES_STROKE_FLAT_*  (drawTint32())
#if MINNIE_EXPORT_VERTEX_16BIT
            op = MINNIE_DRAWOP_TRIANGLES_FILL_FLAT_14_2;
#else
            op = MINNIE_DRAWOP_TRIANGLES_FILL_FLAT_32;
#endif // MINNIE_EXPORT_VERTEX_16BIT
         }
         else
         {
#if MINNIE_EXPORT_VERTEX_16BIT
            op = MINNIE_DRAWOP_TRIANGLES_FILL_FLAT_14_2;
#else
            op = MINNIE_DRAWOP_TRIANGLES_FILL_FLAT_32;
#endif // MINNIE_EXPORT_VERTEX_16BIT
         }
      }

      if(canContinueDrawListOpTri(op))
      {
         // continue previous draw-triangles[-edgeAA] op
         return YAC_TRUE;
      }

      return beginDrawListOp(op, bSwapFillStroke);
   }

#if MINNIE_EXPORT_TRIS_EDGEAA
   sBool beginDrawListOpTriEdgeAA(void) {
      sUI op;
      lazyUnbindLinePattern();

#if MINNIE_EXPORT_VERTEX_16BIT
      op = MINNIE_DRAWOP_TRIANGLES_FILL_GOURAUD_EDGEAA_14_2;
#else
      op = MINNIE_DRAWOP_TRIANGLES_FILL_GOURAUD_EDGEAA_32;
#endif // MINNIE_EXPORT_VERTEX_16BIT

      if(canContinueDrawListOpTri(op))
      {
         // continue previous draw-triangles[-edgeAA] op
         return YAC_TRUE;
      }

      return beginDrawListOp(op);
   }
#endif // MINNIE_EXPORT_TRIS_EDGEAA

   sBool beginDrawListOpTriTex(sUI _op) {
      // called by minTriangleTexUVFlat()
      //           minTriangleTexUVFlatDecal()
      //           minRectTexUVFlat()
      //           minRectTexUVFlatDecal()
      lazyUnbindLinePattern();
      lazyBeginDrawListOpDecalAlpha();
      if(canContinueDrawListOpTri(_op))
         return YAC_TRUE;
      return beginDrawListOp(_op);
   }

   sBool beginDrawListOpTriGouraud(sUI _op) {
      // called by minTriangleTexUVGouraud()
      //           minTriangleTexUVGouraudDecal()
      lazyUnbindLinePattern();
      lazyBeginDrawListOpDecalAlpha();
      if(canContinueDrawListOpTri(_op))
         return YAC_TRUE;
      return beginDrawListOp(_op);
   }

   sBool beginDrawListOpPolygon(Path *p) {
      sUI op = 0u;
      lazyUnbindLinePattern();
#if MINNIE_EXPORT_VERTEX_16BIT
      op =
         b_polygon_aa
         ? MINNIE_DRAWOP_POLYGON_FILL_FLAT_UNIFORM_14_2_AA
         : MINNIE_DRAWOP_POLYGON_FILL_FLAT_UNIFORM_14_2
         ;
#else
      op =
         b_polygon_aa
         ? MINNIE_DRAWOP_POLYGON_FILL_FLAT_UNIFORM_32_AA
         : MINNIE_DRAWOP_POLYGON_FILL_FLAT_UNIFORM_32
         ;
#endif // MINNIE_EXPORT_VERTEX_16BIT

      sBool r = beginDrawListOp(op);
      if(r)
      {
         if(NULL != dl_export_ofs)
         {
            last_polygon_aa_path_id   = p->path_id;
            last_polygon_aa_dl_offset = Dexport_dl_get_offset();
            Dfixpolyaaprintf("[trc] minnie::MinnieSetup::beginDrawListOpPolygon: last_polygon_aa_path_id=%u last_polygon_aa_dl_offset=%u\n", last_polygon_aa_path_id, last_polygon_aa_dl_offset);
         }
      }
      return r;
   }

   sBool beginDrawListOpPolygonBegin(void) {
      lazyUnbindLinePattern();
#if MINNIE_EXPORT_VERTEX_16BIT
      return beginDrawListOp(MINNIE_DRAWOP_POLYGON_FILL_FLAT_UNIFORM_14_2_BEGIN);
#else
      return beginDrawListOp(MINNIE_DRAWOP_POLYGON_FILL_FLAT_UNIFORM_32_BEGIN);
#endif // MINNIE_EXPORT_VERTEX_16BIT
   }

   sBool beginDrawListOpPolygonSub(void) {
#if MINNIE_EXPORT_VERTEX_16BIT
      return beginDrawListOp(MINNIE_DRAWOP_POLYGON_FILL_FLAT_UNIFORM_14_2_SUB);
#else
      return beginDrawListOp(MINNIE_DRAWOP_POLYGON_FILL_FLAT_UNIFORM_32_SUB);
#endif // MINNIE_EXPORT_VERTEX_16BIT
   }

   sBool beginDrawListOpPolygonEnd(Path *p) {
      sBool r;
#if MINNIE_EXPORT_VERTEX_16BIT
      r = beginDrawListOp(b_polygon_aa
                          ? MINNIE_DRAWOP_POLYGON_FILL_FLAT_UNIFORM_14_2_END_AA
                          : MINNIE_DRAWOP_POLYGON_FILL_FLAT_UNIFORM_14_2_END
                          );
#else
      r = beginDrawListOp(b_polygon_aa
                          ? MINNIE_DRAWOP_POLYGON_FILL_FLAT_UNIFORM_32_END_AA
                          : MINNIE_DRAWOP_POLYGON_FILL_FLAT_UNIFORM_32_END
                          );
#endif // MINNIE_EXPORT_VERTEX_16BIT
      if(r)
      {
         if(NULL != dl_export_ofs)
         {
            last_polygon_aa_path_id   = p->path_id;
            last_polygon_aa_dl_offset = Dexport_dl_get_offset();
            Dfixpolyaaprintf("[trc] minnie::MinnieSetup::beginDrawListOpPolygonEnd: last_polygon_aa_path_id=%u last_polygon_aa_dl_offset=%u\n", last_polygon_aa_path_id, last_polygon_aa_dl_offset);
         }
      }
      return r;
   }

   // <method.png>
   sUI calcCurJoinCap(void) {
      // Dprintf("[trc] minnie::MinnieSetup::calcCurJoinCap: cur_stroke_w=%f stroke_w_line_join_threshold=%f\n", cur_stroke_w, stroke_w_line_join_threshold);
      if(cur_stroke_w <= stroke_w_line_join_threshold)
      {
         return (cur_join_cap & 0xF0u);
      }
      return cur_join_cap;
   }

   // <method.png>
   sBool beginDrawListOpLinePattern(void) {
      if(NULL != dl_export_ofs && NULL != vb_export_ofs)
      {
         finishActiveDrawListOp();
         active_dl_linepattern_len    = cur_linepattern_len;
         active_dl_linepattern_bits   = cur_linepattern_bits;
         active_dl_linepattern_scale  = cur_linepattern_scale;
         active_dl_linepattern_offset = cur_linepattern_offset;
         active_dl_op = MINNIE_DRAWOP_LINE_PATTERN;
         return YAC_TRUE;
      }
      return YAC_FALSE;
   }

   // <method.png>
   sBool beginDrawListOpLineStrip(sBool _bClosed) {
      Ddebugprintfv("[trc] minnie::MinnieSetup::beginDrawListOpLineStrip: bClosed=%d\n", _bClosed);

      if(active_dl_linepattern_len != cur_linepattern_len)
      {
         (void)beginDrawListOpLinePattern();
      }

      lazyBeginDrawListOpDecalAlpha();

      const sUI curJoinCap = calcCurJoinCap();
      // Dprintf("[trc] minnie::MinnieSetup::beginDrawListOpLineStrip: cur_stroke_w=%f\n", cur_stroke_w);
      active_dl_line_strip_flags = _bClosed ? MINNIE_DRAWOP_LINE_STRIP_FLAG_CLOSED : 0u;

      sUI op;
      switch(curJoinCap & 15u)
      {
         default:
         case MINNIE_LINEJOIN_NONE:
            if(0u != cur_linepattern_len)
            {
#if MINNIE_EXPORT_VERTEX_16BIT
               op = MINNIE_DRAWOP_LINE_STRIP_PATTERN_14_2;
#else
               op = MINNIE_DRAWOP_LINE_STRIP_PATTERN_32;
#endif // MINNIE_EXPORT_VERTEX_16BIT
            }
            else
            {
#if MINNIE_EXPORT_VERTEX_16BIT
               op = MINNIE_DRAWOP_LINE_STRIP_FLAT_14_2;
#else
               op = MINNIE_DRAWOP_LINE_STRIP_FLAT_32;
#endif // MINNIE_EXPORT_VERTEX_16BIT
            }
            break;

         case MINNIE_LINEJOIN_ROUND:
            if(0u != cur_linepattern_len)
            {
#if MINNIE_EXPORT_VERTEX_16BIT
               op = MINNIE_DRAWOP_LINE_STRIP_PATTERN_14_2;
#else
               op = MINNIE_DRAWOP_LINE_STRIP_PATTERN_32;
#endif // MINNIE_EXPORT_VERTEX_16BIT
            }
            else
            {
#if MINNIE_EXPORT_VERTEX_16BIT
               op = MINNIE_DRAWOP_LINE_STRIP_FLAT_14_2;
#else
               op = MINNIE_DRAWOP_LINE_STRIP_FLAT_32;
#endif // MINNIE_EXPORT_VERTEX_16BIT
            }
            active_dl_line_strip_flags |= MINNIE_DRAWOP_LINE_STRIP_FLAG_ROUND_JOIN;
            break;

         case MINNIE_LINEJOIN_BEVEL:
            if(0u != cur_linepattern_len)
            {
#if MINNIE_EXPORT_VERTEX_16BIT
               op = MINNIE_DRAWOP_LINE_STRIP_PATTERN_BEVEL_14_2;
#else
               op = MINNIE_DRAWOP_LINE_STRIP_PATTERN_BEVEL_32;
#endif // MINNIE_EXPORT_VERTEX_16BIT
            }
            else
            {
#if MINNIE_EXPORT_VERTEX_16BIT
               op = MINNIE_DRAWOP_LINE_STRIP_FLAT_BEVEL_14_2;
#else
               op = MINNIE_DRAWOP_LINE_STRIP_FLAT_BEVEL_32;
#endif // MINNIE_EXPORT_VERTEX_16BIT
            }
            break;

         case MINNIE_LINEJOIN_MITER:
            if(0u != cur_linepattern_len)
            {
#if MINNIE_EXPORT_VERTEX_16BIT
               op = MINNIE_DRAWOP_LINE_STRIP_PATTERN_MITER_14_2;
#else
               op = MINNIE_DRAWOP_LINE_STRIP_PATTERN_MITER_32;
#endif // MINNIE_EXPORT_VERTEX_16BIT
            }
            else
            {
#if MINNIE_EXPORT_VERTEX_16BIT
               op = MINNIE_DRAWOP_LINE_STRIP_FLAT_MITER_14_2;
#else
               op = MINNIE_DRAWOP_LINE_STRIP_FLAT_MITER_32;
#endif // MINNIE_EXPORT_VERTEX_16BIT
            }
            break;
      }

      if( !_bClosed && MINNIE_LINECAP_ROUND == (curJoinCap >> 4) )
         active_dl_line_strip_flags |= MINNIE_DRAWOP_LINE_STRIP_FLAG_ROUND_CAP;

      if(cur_linepattern_decal)
         active_dl_line_strip_flags |= MINNIE_DRAWOP_LINE_STRIP_FLAG_DECAL;

      return beginDrawListOp(op);
   }

   // <method.png>
   sBool beginDrawListOpRect(const sF32 _sx, const sF32 _sy) {
      if(NULL != dl_export_ofs && NULL != vb_export_ofs)
      {
         lazyUnbindLinePattern();

         if( (active_dl_op  == MINNIE_DRAWOP_RECT_FILL) &&
             (cur_x         == active_dl_cx) &&
             (cur_y         == active_dl_cy) &&
             (_sx           == active_dl_sx) &&
             (_sy           == active_dl_sy) &&
             (cur_stroke_w > 0.0f) &&
             (0u == cur_paint_id) &&
             (0u == cur_linepattern_len)
             )
         {
            // merge fill+stroke
            active_dl_c32_stroke = cur_c32_stroke;
            active_dl_stroke_w   = cur_stroke_w;
            active_dl_op = MINNIE_DRAWOP_RECT_FILL_STROKE;
            return YAC_TRUE;
         }

         finishActiveDrawListOp();

         active_dl_op           = (cur_stroke_w > 0.0f) ? MINNIE_DRAWOP_RECT_STROKE : MINNIE_DRAWOP_RECT_FILL;
         active_dl_start_offset = Dexport_vb_get_offset();
         active_dl_c32_fill     = cur_c32_fill;
         active_dl_c32_stroke   = cur_c32_stroke;
         active_dl_stroke_w     = cur_stroke_w;
         active_dl_cx           = cur_x;
         active_dl_cy           = cur_y;
         active_dl_sx           = _sx;
         active_dl_sy           = _sy;
         active_dl_paint_id     = cur_paint_id;
         active_dl_aa_range     = cur_aa_range;

         return YAC_TRUE;
      }
      return YAC_FALSE;
   }

   // <method.png>
   sBool beginDrawListOpEllipse(const sF32 _rx, const sF32 _ry) {
      if(NULL != dl_export_ofs && NULL != vb_export_ofs)
      {
         lazyUnbindLinePattern();

         if( (active_dl_op  == MINNIE_DRAWOP_ELLIPSE_FILL) &&
             (cur_x         == active_dl_cx) &&
             (cur_y         == active_dl_cy) &&
             (_rx           == active_dl_rx) &&
             (_ry           == active_dl_ry) &&
             (cur_stroke_w > 0.0f) &&
             (0u == cur_paint_id) &&
             (0u == cur_linepattern_len)
             )
         {
            // merge fill+stroke
            active_dl_c32_stroke = cur_c32_stroke;
            active_dl_stroke_w   = cur_stroke_w;
            active_dl_op = MINNIE_DRAWOP_ELLIPSE_FILL_STROKE;
            return YAC_TRUE;
         }

         finishActiveDrawListOp();

         active_dl_op           = (cur_stroke_w > 0.0f) ? MINNIE_DRAWOP_ELLIPSE_STROKE : MINNIE_DRAWOP_ELLIPSE_FILL;
         active_dl_start_offset = Dexport_vb_get_offset();
         active_dl_c32_fill     = cur_c32_fill;
         active_dl_c32_stroke   = cur_c32_stroke;
         active_dl_stroke_w     = cur_stroke_w;
         active_dl_cx           = cur_x;
         active_dl_cy           = cur_y;
         active_dl_rx           = _rx;
         active_dl_ry           = _ry;
         active_dl_paint_id     = cur_paint_id;
         active_dl_aa_range     = cur_aa_range;

         return YAC_TRUE;
      }
      return YAC_FALSE;
   }

   // <method.png>
   sBool beginDrawListOpRoundRect(const sF32 _sx, const sF32 _sy, const sF32 _rx, const sF32 _ry) {
      if(NULL != dl_export_ofs && NULL != vb_export_ofs)
      {
         lazyUnbindLinePattern();

         if( (active_dl_op  == MINNIE_DRAWOP_ROUNDRECT_FILL) &&
             (cur_x         == active_dl_cx) &&
             (cur_y         == active_dl_cy) &&
             (_sx           == active_dl_sx) &&
             (_sy           == active_dl_sy) &&
             (_rx           == active_dl_rx) &&
             (_ry           == active_dl_ry) &&
             (cur_stroke_w > 0.0f) &&
             (0u == cur_paint_id) &&
             (0u == cur_linepattern_len)
             )
         {
            // merge fill+stroke
            active_dl_c32_stroke = cur_c32_stroke;
            active_dl_stroke_w   = cur_stroke_w;
            active_dl_op = MINNIE_DRAWOP_ROUNDRECT_FILL_STROKE;
            return YAC_TRUE;
         }

         finishActiveDrawListOp();

         active_dl_op           = (cur_stroke_w > 0.0f) ? MINNIE_DRAWOP_ROUNDRECT_STROKE : MINNIE_DRAWOP_ROUNDRECT_FILL;
         active_dl_start_offset = Dexport_vb_get_offset();
         active_dl_c32_fill     = cur_c32_fill;
         active_dl_c32_stroke   = cur_c32_stroke;
         active_dl_stroke_w     = cur_stroke_w;
         active_dl_cx           = cur_x;
         active_dl_cy           = cur_y;
         active_dl_sx           = _sx;
         active_dl_sy           = _sy;
         active_dl_rx           = (_rx > _sx) ? _sx : _rx;
         active_dl_ry           = (_ry > _sy) ? _sy : _ry;
         active_dl_paint_id     = cur_paint_id;
         active_dl_aa_range     = cur_aa_range;

         return YAC_TRUE;
      }
      return YAC_FALSE;
   }

   // <method.png>
   void cancelFixPolygonAAStroke(void) {
      Dfixpolyaaprintf("[trc] minnie::MinnieSetup::cancelFixPolygonAAStroke: last_polygon_aa_path_id=%u last_polygon_aa_dl_offset=%u\n", last_polygon_aa_path_id, last_polygon_aa_dl_offset);
      last_polygon_aa_path_id = 0u;
      last_polygon_aa_dl_offset = 0u;
   }

   // <method.png>
   void fixPolygonAAStroke(Path *p) {
      Dfixpolyaaprintf("[trc] minnie::MinnieSetup::fixPolygonAAStroke: last_polygon_aa_path_id=%u p->path_id=%u\n", last_polygon_aa_path_id, p->path_id);
      if( last_polygon_aa_path_id == p->path_id &&
          0u == cur_linepattern_len &&
          NULL != dl_export_ofs
          )
      {
         Dfixpolyaaprintf("[trc] minnie::MinnieSetup::fixPolygonAAStroke:   last_polygon_aa_dl_offset=%u\n", last_polygon_aa_dl_offset);
         Dexport_dl_dec_i16(last_polygon_aa_dl_offset);  // AA => no-AA (polygon or polygon_sub)
      }
      last_polygon_aa_path_id = 0u;
      last_polygon_aa_dl_offset = 0u;
   }

   // <method.png>
#if MINNIE_EXPORT_TRIS_EDGEAA
   void edgeAABeginPath(void) {
      edgeaa_vertices_num = 0u;
   }

   void edgeAAAddVertex(sF32 _x, sF32 _y, sU32 _c32) {
      if(edgeaa_vertices_num < MINNIE_EDGEAA_MAX_VERTICES_PER_PATH)
      {
         //
         VertexAA *v = &edgeaa_vertices[edgeaa_vertices_num++];
         v->x = sS32(_x * 1024.0f);
         v->y = sS32(_y * 1024.0f);
         v->r = (_c32 >> 16) & 255u;  // r
         v->g = (_c32 >>  8) & 255u;  // g
         v->b = (_c32      ) & 255u;  // b
         v->a = (_c32 >> 24) & 255u;  // a
         v->b_edge_bc = YAC_FALSE;
         v->b_edge_ca = YAC_FALSE;
         v->b_edge_ab = YAC_FALSE;
#if 0
         v->scale_s = 1.0f;
         v->scale_t = 1.0f;
         v->scale_u = 1.0f;
#else
         // (note) plane dist calculated/updated later on in edgeAAEndPath()
         /* #define DMIN 0.005  */
         #define DMIN 0.02
         v->scale_s = (1.0f / DMIN);
         v->scale_t = (1.0f / DMIN);
         v->scale_u = (1.0f / DMIN);
#endif
         // Dprintf("[>>>] minnie::MinnieSetup::edgeAAAddVertex: p=(%f; %f) c32=#%08x\n", _x, _y, _c32);
      }
      else
      {
         Dprintf("[~~~] MINNIE_EDGEAA_MAX_VERTICES_PER_PATH(%u) exceeded\n", MINNIE_EDGEAA_MAX_VERTICES_PER_PATH);
      }
   }

   inline sBool edgeAAIsSharedEdge(const VertexAA *vC1, const VertexAA *vC2,
                                          const VertexAA *vO1, const VertexAA *vO2
                                          ) {
      return
         (vC1->x == vO1->x) && (vC1->y == vO1->y) &&
         (vC2->x == vO2->x) && (vC2->y == vO2->y)
         ;
   }

   void edgeAAEndPath(void) {
      if(edgeaa_vertices_num >= 3u)
      {
         if(NULL != vb_export_ofs)
         {
            // Find shared edges
#if MINNIE_EDGEAA_FIND_SHARED
            const sUI numTris = edgeaa_vertices_num / 3u;
            VertexAA *vC = edgeaa_vertices;
            for(sUI triIdxC = 0u; triIdxC < numTris; triIdxC++)
            {
               /* vC->b_edge_bc = 0; */
               /* vC->b_edge_ca = 0; */
               /* vC->b_edge_ab = 0; */

               VertexAA *vO = edgeaa_vertices;
               for(sUI triIdxO = 0u; triIdxO < numTris; triIdxO++)
               {
                  if(triIdxO != triIdxC)
                  {
                     // opposite from vtx A ('s')
                     if(!vC->b_edge_bc)
                     {
                        if(edgeAAIsSharedEdge(vC+1, vC+2, vO+0, vO+1))
                        {
                           vC->b_edge_bc = 1;
                           vO->b_edge_ab = 1;
                        }
                        else if(edgeAAIsSharedEdge(vC+1, vC+2, vO+1, vO+0))
                        {
                           vC->b_edge_bc = 1;
                           vO->b_edge_ab = 1;
                        }
                        else if(edgeAAIsSharedEdge(vC+1, vC+2, vO+1, vO+2))
                        {
                           vC->b_edge_bc = 1;
                           vO->b_edge_bc = 1;
                        }
                        else if(edgeAAIsSharedEdge(vC+1, vC+2, vO+2, vO+1))
                        {
                           vC->b_edge_bc = 1;
                           vO->b_edge_bc = 1;
                        }
                        else if(edgeAAIsSharedEdge(vC+1, vC+2, vO+2, vO+0))
                        {
                           vC->b_edge_bc = 1;
                           vO->b_edge_ca = 1;
                        }
                        else if(edgeAAIsSharedEdge(vC+1, vC+2, vO+0, vO+2))
                        {
                           vC->b_edge_bc = 1;
                           vO->b_edge_ca = 1;
                        }
                     }

                     // opposite from vtx B ('u')
                     if(!vC->b_edge_ca)
                     {
                        if(edgeAAIsSharedEdge(vC+2, vC+0, vO+0, vO+1))
                        {
                           vC->b_edge_ca = 1;
                           vO->b_edge_ab = 1;
                        }
                        else if(edgeAAIsSharedEdge(vC+2, vC+0, vO+1, vO+0))
                        {
                           vC->b_edge_ca = 1;
                           vO->b_edge_ab = 1;
                        }
                        else if(edgeAAIsSharedEdge(vC+2, vC+0, vO+1, vO+2))
                        {
                           vC->b_edge_ca = 1;
                           vO->b_edge_bc = 1;
                        }
                        else if(edgeAAIsSharedEdge(vC+2, vC+0, vO+2, vO+1))
                        {
                           vC->b_edge_ca = 1;
                           vO->b_edge_bc = 1;
                        }
                        else if(edgeAAIsSharedEdge(vC+2, vC+0, vO+2, vO+0))
                        {
                           vC->b_edge_ca = 1;
                           vO->b_edge_ca = 1;
                        }
                        else if(edgeAAIsSharedEdge(vC+2, vC+0, vO+0, vO+2))
                        {
                           vC->b_edge_ca = 1;
                           vO->b_edge_ca = 1;
                        }
                     }

                     // opposite from vtx C ('t')
                     if(!vC->b_edge_ab)
                     {
                        if(edgeAAIsSharedEdge(vC+0, vC+1, vO+0, vO+1))
                        {
                           vC->b_edge_ab = 1;
                           vO->b_edge_ab = 1;
                        }
                        else if(edgeAAIsSharedEdge(vC+0, vC+1, vO+1, vO+0))
                        {
                           vC->b_edge_ab = 1;
                           vO->b_edge_ab = 1;
                        }
                        else if(edgeAAIsSharedEdge(vC+0, vC+1, vO+1, vO+2))
                        {
                           vC->b_edge_ab = 1;
                           vO->b_edge_bc = 1;
                        }
                        else if(edgeAAIsSharedEdge(vC+0, vC+1, vO+2, vO+1))
                        {
                           vC->b_edge_ab = 1;
                           vO->b_edge_bc = 1;
                        }
                        else if(edgeAAIsSharedEdge(vC+0, vC+1, vO+2, vO+0))
                        {
                           vC->b_edge_ab = 1;
                           vO->b_edge_ca = 1;
                        }
                        else if(edgeAAIsSharedEdge(vC+0, vC+1, vO+0, vO+2))
                        {
                           vC->b_edge_ab = 1;
                           vO->b_edge_ca = 1;
                        }
                     }

                  }
                  // Next triangle
                  vO += 3;
               }

               // Replicate edge-flags (skip ?!)
               vC[1].b_edge_bc = vC[0].b_edge_bc;
               vC[2].b_edge_bc = vC[0].b_edge_bc;
               vC[1].b_edge_ca = vC[0].b_edge_ca;
               vC[2].b_edge_ca = vC[0].b_edge_ca;
               vC[1].b_edge_ab = vC[0].b_edge_ab;
               vC[2].b_edge_ab = vC[0].b_edge_ab;

               // Next triangle
               vC += 3;
            }
#endif // MINNIE_EDGEAA_FIND_SHARED

#if MINNIE_EDGEAA_CALC_FACTORS
            // Calc barycentric correction factors ('scale s|t|u')
            //  (note) based on 'edge_aa_planedist.tks'
            {
               VertexAA *vAA = edgeaa_vertices;
               const sF32 scaleY = aspect * (1.0f / 1024.0f);
#if 0
               const sF32 aaBorder = 0.5f;  // (todo) make configurable
#else
               const sF32 aaBorder = 0.5f;  // (todo) make configurable
#endif
               const sF32 aaBorderInv = (1.0f / aaBorder);
               for(sUI vtxIdx = 0u; vtxIdx < edgeaa_vertices_num; vtxIdx += 3u)
               {
                  Vector2f vA; vA.init(vAA[0].x*(1.0f/1024.0f), vAA[0].y*scaleY);
                  Vector2f vB; vB.init(vAA[1].x*(1.0f/1024.0f), vAA[1].y*scaleY);
                  Vector2f vC; vC.init(vAA[2].x*(1.0f/1024.0f), vAA[2].y*scaleY);

#if 0
                  // (todo) REMOVE
                  vA.init(-80+200, -10+200);
                  vB.init( 60+200, -90+200);
                  vC.init( 90+200,  70+200);
#endif

                  // Scale triangle by aaBorder width
                  //  (todo) REMOVE
                  if(0)
                  {
                     Vector2f vABP = vB; vABP.sub(&vA); vABP.rotateCW90(); vABP.unitScale(aaBorder);
                     Vector2f vBCP = vC; vBCP.sub(&vB); vBCP.rotateCW90(); vBCP.unitScale(aaBorder);
                     Vector2f vCAP = vA; vCAP.sub(&vC); vCAP.rotateCW90(); vCAP.unitScale(aaBorder);

                     Vector2f vA1 = vA; vA1.add(&vABP);
                     Vector2f vA2 = vB; vA2.add(&vABP);
                     Vector2f vB1 = vB; vB1.add(&vBCP);
                     Vector2f vB2 = vC; vB2.add(&vBCP);
                     Vector2f vC1 = vC; vC1.add(&vCAP);
                     Vector2f vC2 = vA; vC2.add(&vCAP);

                     sF32 is;
                     Vector2f vISAB;
                     Vector2f vISBC;
                     Vector2f vISCA;

                     is = vISAB.intersect(&vA1, &vA2, &vB1, &vB2, true/*bExtrapolate*/);
                     // Dprintf("[>>>] minnie::MinnieSetup::edgeAAEndPath: is vISAB = %f\n", is);
                     is = vISBC.intersect(&vB1, &vB2, &vC1, &vC2, true/*bExtrapolate*/);
                     // Dprintf("[>>>] minnie::MinnieSetup::edgeAAEndPath: is vISBC = %f\n", is);
                     is = vISCA.intersect(&vC1, &vC2, &vA1, &vA2, true/*bExtrapolate*/);
                     // Dprintf("[>>>] minnie::MinnieSetup::edgeAAEndPath: is vISCA = %f\n", is);
                     (void)is;

                     // Dprintf("[>>>] minnie::MinnieSetup::edgeAAEndPath: vA=(%f;%f) vB=(%f;%f) vC=(%f;%f)\n", vA.x, vA.y, vB.x, vB.y, vC.x, vC.y);
                     // Dprintf("[>>>] minnie::MinnieSetup::edgeAAEndPath:   => vA'=(%f;%f) vB'=(%f;%f) vC'=(%f;%f)\n", vISCA.x, vISCA.y, vISAB.x, vISAB.y, vISBC.x, vISBC.y);

                     vA = vISCA;
                     vB = vISAB;
                     vC = vISBC;
                  } // if(0)

                  if(0)
                  {
                     vAA[0].x = sS32(vA.x * 1024.0f);
                     vAA[0].y = sS32(vA.y * 1024.0f);

                     vAA[1].x = sS32(vB.x * 1024.0f);
                     vAA[1].y = sS32(vB.y * 1024.0f);

                     vAA[2].x = sS32(vC.x * 1024.0f);
                     vAA[2].y = sS32(vC.y * 1024.0f);
                  }

                  // Calc distances to edge planes
                  //  (todo) optimize/remove sABS() (winding)
                  Vector2f vN;

                  // dist A<>BC ('s')
                  vN.init(vC.x, vC.y);
                  vN.x -= vB.x;
                  vN.y -= vB.y;
                  vN.rotateCW90();
                  sF32 dBC = vA.distanceToPlane(&vB, &vN);
                  dBC = sABS(dBC);

                  // dist B<>CA ('u')
                  vN.init(vA.x, vA.y);
                  vN.x -= vC.x;
                  vN.y -= vC.y;
                  vN.rotateCW90();
                  sF32 dCA = vB.distanceToPlane(&vC, &vN);
                  dCA = sABS(dCA);

                  // dist C<>AB ('t')
                  vN.init(vB.x, vB.y);
                  vN.x -= vA.x;
                  vN.y -= vA.y;
                  vN.rotateCW90();
                  sF32 dAB = vC.distanceToPlane(&vB, &vN);
                  dAB = sABS(dAB);

                  Dedgeaaprintfv("[>>>] minnie::MinnieSetup::edgeAAEndPath: vA=(%f;%f) vB=(%f;%f) vC=(%f;%f) => dBC=%f dCA=%f dAB=%f\n", vA.x, vA.y, vB.x, vB.y, vC.x, vC.y, dBC, dCA, dAB);

                  vAA[0].scale_s = dBC * aaBorderInv;
                  vAA[0].scale_t = dAB * aaBorderInv;
                  vAA[0].scale_u = dCA * aaBorderInv;

                  // (todo) skip ?
                  vAA[1].scale_s = vAA[0].scale_s;
                  vAA[1].scale_t = vAA[0].scale_t;
                  vAA[1].scale_u = vAA[0].scale_u;
                  vAA[2].scale_s = vAA[0].scale_s;
                  vAA[2].scale_t = vAA[0].scale_t;
                  vAA[2].scale_u = vAA[0].scale_u;

                  // Next triangle
                  vAA += 3;
               }
            }
#endif // MINNIE_EDGEAA_CALC_FACTORS

            // Export to stream
            sUI numSharedEdges = 0u;
            {
               const VertexAA *v = edgeaa_vertices;
#if MINNIE_EXPORT_TRIS_EDGEAA_BC
               // 30 bytes per vertex (with barycentric coordinates)
               static const sU8 aBarycentric[2*3] = {
                  0u, 0u,     // A  glPointCoord.st = (0.0, 0.0)  => stu=(1.0, 0.0, 0.0)  (u=a.s-a.t; t=a.t; s=1-a.s;)
                  255u, 0u,   // B                    (1.0, 0.0)         (0.0, 0.0, 1.0)
                  255u, 255u  // C                    (1.0, 1.0)         (0.0, 1.0, 0.0)
               };
#else
               // 28 bytes per vertex (procedural barycentric coordinates, requires OpenGL ES 3.x / gl_VertexID)
#endif // MINNIE_EXPORT_TRIS_EDGEAA_BC

               active_dl_num_tris  += edgeaa_vertices_num / 3u;
               active_dl_num_verts += edgeaa_vertices_num;  // not used by draw-triangles ops, counting it anyway

               for(sUI vtxIdx = 0u; vtxIdx < edgeaa_vertices_num; vtxIdx++)
               {
#if MINNIE_EXPORT_VERTEX_16BIT
                  Dexport_vb_i16( sS16(v->x * (4.0f/1024.0f)) );
                  Dexport_vb_i16( sS16(v->y * (4.0f/1024.0f)) );
#else
                  Dexport_vb_f32(v->x * (1.0f/1024.0f));
                  Dexport_vb_f32(v->y * (1.0f/1024.0f));
#endif // MINNIE_EXPORT_VERTEX_16BIT
                  Dexport_vb_i8(v->r);
                  Dexport_vb_i8(v->g);
                  Dexport_vb_i8(v->b);
                  Dexport_vb_i8(v->a);
                  Dexport_vb_i8(v->b_edge_bc/*s*/ ? 255u/*noAA*/ : 0u/*AA*/);
                  Dexport_vb_i8(v->b_edge_ca/*u*/ ? 255u/*noAA*/ : 0u/*AA*/);
                  Dexport_vb_i8(v->b_edge_ab/*t*/ ? 255u/*noAA*/ : 0u/*AA*/);
                  Dexport_vb_i8(0u);  // __pad1
#if MINNIE_EXPORT_VERTEX_16BIT && MINNIE_EXPORT_TRIS_EDGEAA_SCALE_16BIT
                  // Dprintf("[>>>] minnie::MinnieSetup::edgeAAEndPath: v_scale s=%f t=%f u=%f\n", v->scale_s, v->scale_t, v->scale_u);
                  Dexport_vb_i16( sS16(v->scale_s*1024.0f) );
                  Dexport_vb_i16( sS16(v->scale_t*1024.0f) );
                  Dexport_vb_i16( sS16(v->scale_u*1024.0f) );
#else
                  Dexport_vb_f32(v->scale_s);
                  Dexport_vb_f32(v->scale_t);
                  Dexport_vb_f32(v->scale_u);
#endif // MINNIE_EXPORT_VERTEX_16BIT
#if MINNIE_EXPORT_TRIS_EDGEAA_BC
                  sUI bcOff = (vtxIdx % 3u) << 1;
                  Dexport_vb_i8(aBarycentric[bcOff + 0u]);
                  Dexport_vb_i8(aBarycentric[bcOff + 1u]);
#endif // MINNIE_EXPORT_TRIS_EDGEAA_BC
                  if(b_debug_edgeaa)
                  {
                     if(v->b_edge_bc)
                        numSharedEdges++;
                     if(v->b_edge_ca)
                        numSharedEdges++;
                     if(v->b_edge_ab)
                        numSharedEdges++;
                  }

                  // Next vertex
                  v++;
               }
            }

            if(b_debug_edgeaa)
            {
               numSharedEdges /= 3u;
               Dedgeaaprintf("[trc] edgeAAEndPath: edgeaa_vertices_num=%u numSharedEdges=%u\n", edgeaa_vertices_num, numSharedEdges);
            }

         } // if vb_export_ofs
      }
   }
#endif // MINNIE_EXPORT_TRIS_EDGEAA

   // <method.png>
   void drawTri(const Vector2f *_v1, const Vector2f *_v2, const Vector2f *_v3, sU32 _c32, sU32 _c32Mask) {
      if(b_draw_tri)
      {
         if(b_debug_fill >= 2)
         {
            Dprintf("[trc] minnie::MinnieSetup::drawTri: v1=(%f;%f) v2=(%f; %f) v3=(%f; %f) c32=#%08x c32Mask=#%08x b_aa=%d\n", _v1->x, _v1->y, _v2->x, _v2->y, _v3->x, _v3->y, _c32, _c32Mask, b_aa);
         }

         // Dprintf("[>>>] minnie::MinnieSetup::drawTri: b_edge_aa=%d\n", b_edge_aa);
         if(!b_edge_aa)
         {
#if MINNIE_EXPORT_TRIS_SIMPLE
            active_dl_num_tris  += 1u;
            active_dl_num_verts += 3u;  // not used by draw-triangles ops, counting it anyway

            if(!b_uniform_colors)
            {
               Dexport_vb_i8( (_c32 >> 16) & 255 );  // r
               Dexport_vb_i8( (_c32 >>  8) & 255 );  // g
               Dexport_vb_i8( (_c32      ) & 255 );  // b
               Dexport_vb_i8( (_c32 >> 24) & 255 );  // a
            }

#if MINNIE_EXPORT_VERTEX_16BIT
            // 8 bytes per vertex, 24 bytes per triangle
            Dexport_vb_i16(sS16(_v1->x * 4.0f));
            Dexport_vb_i16(sS16(_v1->y * 4.0f));
#else
            Dexport_vb_f32(_v1->x);
            Dexport_vb_f32(_v1->y);
#endif // MINNIE_EXPORT_VERTEX_16BIT

            if(!b_uniform_colors)
            {
               Dexport_vb_i8( (_c32 >> 16) & 255 );  // r
               Dexport_vb_i8( (_c32 >>  8) & 255 );  // g
               Dexport_vb_i8( (_c32      ) & 255 );  // b
               Dexport_vb_i8( (_c32 >> 24) & 255 );  // a
            }

#if MINNIE_EXPORT_VERTEX_16BIT
            Dexport_vb_i16(sS16(_v2->x * 4.0f));
            Dexport_vb_i16(sS16(_v2->y * 4.0f));
#else
            Dexport_vb_f32(_v2->x);
            Dexport_vb_f32(_v2->y);
#endif // MINNIE_EXPORT_VERTEX_16BIT

            if(!b_uniform_colors)
            {
               Dexport_vb_i8( (_c32 >> 16) & 255 );  // r
               Dexport_vb_i8( (_c32 >>  8) & 255 );  // g
               Dexport_vb_i8( (_c32      ) & 255 );  // b
               Dexport_vb_i8( (_c32 >> 24) & 255 );  // a
            }

#if MINNIE_EXPORT_VERTEX_16BIT
            Dexport_vb_i16( sS16(_v3->x * 4.0f) );
            Dexport_vb_i16( sS16(_v3->y * 4.0f) );
#else
            Dexport_vb_f32(_v3->x);
            Dexport_vb_f32(_v3->y);
#endif // MINNIE_EXPORT_VERTEX_16BIT

         }
#endif // MINNIE_EXPORT_TRIS_SIMPLE
#if MINNIE_EXPORT_TRIS_EDGEAA
         else
         {
            // Check winding and flip if CCW
            Vector2f vAB; vAB.init(_v2->x - _v1->x, _v2->y - _v1->y);
            Vector2f vBC; vBC.init(_v3->x - _v1->x, _v3->y - _v1->y);
            sF32 z = vAB.crossZ(&vBC);
            if(z >= 0.0f)
            {
               edgeAAAddVertex(_v1->x, _v1->y, _c32);
               edgeAAAddVertex(_v2->x, _v2->y, _c32);
               edgeAAAddVertex(_v3->x, _v3->y, _c32);
            }
            else
            {
               // Dprintf("[trc] minnie::MinnieSetup::drawTri: flipCCW vA=(%f;%f) vB=(%f;%f) vC=(%f;%f) => dot=%f\n", vA.x, vA.y, vB.x, vB.y, vC.x, vC.y, z);
               edgeAAAddVertex(_v1->x, _v1->y, _c32);
               edgeAAAddVertex(_v3->x, _v3->y, _c32);
               edgeAAAddVertex(_v2->x, _v2->y, _c32);
            }
         }
#endif // MINNIE_EXPORT_TRIS_SIMPLE

#if MINNIE_SW_RENDER
         if(b_draw_sw_tri)
         {
            if(b_aa)
            {
               TriRasterAAVec2f v1, v2, v3;
               v1.x = _v1->x; v1.y = _v1->y;
               v2.x = _v2->x; v2.y = _v2->y;
               v3.x = _v3->x; v3.y = _v3->y;

               const sUI numSamples = 16u;
               // (todo) support pitch
               renderTriToBitmap(&v1, &v2, &v3, _c32, &cur_fb->tri_aa_bitmap, numSamples, (numSamples>0)?2:0/*aaFixMode*/, aa_bias);
            }
            else
            {
               // Convert Vector2f to fixed point
               sU32 va[2*3];

               va[0*2+0] = sUI(_v1->x * FX_COORD_SCL_HSPAN);
               va[0*2+1] = sUI(_v1->y * FX_COORD_SCL_HSPAN);

               va[1*2+0] = sUI(_v2->x * FX_COORD_SCL_HSPAN);
               va[1*2+1] = sUI(_v2->y * FX_COORD_SCL_HSPAN);

               va[2*2+0] = sUI(_v3->x * FX_COORD_SCL_HSPAN);
               va[2*2+1] = sUI(_v3->y * FX_COORD_SCL_HSPAN);

               draw_tri_hspan(cur_fb->pixels.u32,
                              cur_fb->pitch>>2/*fbW=bytes to c32 px*/,
                              cur_fb->h,
                              va,
                              _c32,
                              _c32Mask
                              );
            }
         } // b_draw_sw_tri
#endif // MINNIE_SW_RENDER
      }
      total_num_tris++;
   }

   // <method.png>
   void drawPathFillConvex(Path *p) {
      if(b_debug_fill) { Dprintf("[dbg] minnie::MinnieSetup::drawPathFillConvex: path_id=%u #points=%u pal_idx=%u (c32Fill=#%08x) cur_mask_idx=%d\n", p->path_id, p->points.num_elements/2u, cur_pal_idx, cur_c32_fill, cur_mask_idx); }

      const sU32 c32Mask = (cur_mask_idx >= 0) ? palette.getU32(cur_mask_idx) : 0u;

      cancelFixPolygonAAStroke();

      /* if(b_debug_fill) trace "[trc] drawPathFillConvex: vertices:"; */
      Vector2f v1;
      Vector2f v2;
      Vector2f v3;
      FloatArray *va = &p->points;
      if(va->num_elements >= (3u*2u))
      {
         v1.init(va->get(0) + cur_x, va->get(1) + cur_y);
         v2.init(va->get(2) + cur_x, va->get(3) + cur_y);
         v1.mul2f(geo_scale_x, geo_scale_y);
         v2.mul2f(geo_scale_x, geo_scale_y);

         sUI vaOff = 4u;
         while(vaOff < va->num_elements)
         {
            v3.init(va->get(vaOff+0u) + cur_x, va->get(vaOff+1u) + cur_y);
            v3.mul2f(geo_scale_x, geo_scale_y);

            drawTri(&v1, &v2, &v3, cur_c32_fill, c32Mask);

            v2 = v3;
            vaOff += 2u;
         }
      }
   }

   // <method.png>
   void drawPathFillConvexClip(Path *p, const Path *pClip) {
      if(b_debug_fill) { Dprintf("[dbg] minnie::MinnieSetup::drawPathFillConvexClip: path_id=%u #points=%u pal_idx=%u (c32Fill=#%08x) cur_mask_idx=%d\n", p->path_id, p->points.num_elements/2u, cur_pal_idx, cur_c32_fill, cur_mask_idx); }

      // if(b_debug_fill >= 2) p->points.debugPrint2("[trc] drawPathFillConvexClip: points=");

      cancelFixPolygonAAStroke();

      FloatArray *vaPoints = &tmpfa_points2;
      translateAndScalePoints(&p->points, vaPoints/*out*/);

      FloatArray *vaClip = &tmpfa_clip2;
      Clip2D(vaPoints, &pClip->points, pClip->b_closed, vaClip/*out*/);

      // Dprintf("[>>>] minnie::MinnieSetup::drawPathFillConvexClip: vaClip->num_elements=%u\n", vaClip->num_elements);

      /* if(b_debug_fill) trace "[trc] drawPathFillConvexClip: vertices:"; */
      Vector2f v1;
      Vector2f v2;
      Vector2f v3;
      if(vaClip->num_elements >= (3u*2u))
      {
         const sU32 c32Mask = (cur_mask_idx >= 0) ? palette.getU32(cur_mask_idx) : 0u;

         v1.init(vaClip->get(0), vaClip->get(1));
         v2.init(vaClip->get(2), vaClip->get(3));

         sUI vaOff = 4u;
         while(vaOff < vaClip->num_elements)
         {
            v3.init(vaClip->get(vaOff+0u),
                    vaClip->get(vaOff+1u)
                    );

            drawTri(&v1, &v2, &v3, cur_c32_fill, c32Mask);

            v2 = v3;
            vaOff += 2u;
         }
      }

   }

   // <method.png>
   void drawPathFillConvexTransform2d(Path *p) {
      if(b_debug_fill) { Dprintf("[dbg] minnie::MinnieSetup::drawPathFillConvexTransform2d: path_id=%u #points=%u pal_idx=%u (c32Fill=#%08x) cur_mask_idx=%d\n", p->path_id, p->points.num_elements/2u, cur_pal_idx, cur_c32_fill, cur_mask_idx); }

      cancelFixPolygonAAStroke();

      const sU32 c32Mask = (cur_mask_idx >= 0) ? palette.getU32(cur_mask_idx) : 0u;

      /* if(b_debug_fill) trace "[trc] drawPathFillConvexTransform2d: vertices:"; */
      Vector2f v1;
      Vector2f v2;
      Vector2f v3;
      const FloatArray *va = &p->points;
      if(va->num_elements >= (3u*2u))
      {
         v1.init(va->get(0), va->get(1));
         cur_mat_2d.mulv(&v1);
         v1.x = v1.x + cur_x;
         v1.y = v1.y + cur_y;
         v1.mul2f(geo_scale_x, geo_scale_y);

         v2.init(va->get(2), va->get(3));
         cur_mat_2d.mulv(&v2);
         v2.x = v2.x + cur_x;
         v2.y = v2.y + cur_y;
         v2.mul2f(geo_scale_x, geo_scale_y);

         sUI vaOff = 4u;
         while(vaOff < va->num_elements)
         {
            v3.init(va->get(vaOff+0u), va->get(vaOff+1u));
            cur_mat_2d.mulv(&v3);
            v3.x = v3.x + cur_x;
            v3.y = v3.y + cur_y;
            v3.mul2f(geo_scale_x, geo_scale_y);

            drawTri(&v1, &v2, &v3, cur_c32_fill, c32Mask);

            v2 = v3;
            vaOff += 2u;
         }
      }

   }

   // <method.png>
   void drawPathFillConvexTransform2dClip(Path *p, const Path *pClip) {
      if(b_debug_fill) { Dprintf("[dbg] minnie::MinnieSetup::drawPathFillConvexTransform2dClip: path_id=%u #points=%u pal_idx=%u (c32Fill=#%08x) cur_mask_idx=%d\n", p->path_id, p->points.num_elements/2u, cur_pal_idx, cur_c32_fill, cur_mask_idx); }

      cancelFixPolygonAAStroke();

      FloatArray *vaPoints = &tmpfa_points2;
      transform2DAndTranslateAndScale(&p->points, vaPoints);

      FloatArray *vaClip = &tmpfa_clip2;
      Clip2D(vaPoints, &pClip->points, pClip->b_closed, vaClip/*out*/);

      const sU32 c32Mask = (cur_mask_idx >= 0) ? palette.getU32(cur_mask_idx) : 0u;

      /* if(b_debug_fill) trace "[trc] drawPathFillConvexTransform2d: vertices:"; */
      Vector2f v1;
      Vector2f v2;
      Vector2f v3;
      if(vaClip->num_elements >= (3u*2u))
      {
         v1.init(vaClip->get(0), vaClip->get(1));
         v2.init(vaClip->get(2), vaClip->get(3));

         sUI vaClipOff = 4u;
         while(vaClipOff < vaClip->num_elements)
         {
            v3.init(vaClip->get(vaClipOff+0u), vaClip->get(vaClipOff+1u));

            drawTri(&v1, &v2, &v3, cur_c32_fill, c32Mask);

            v2 = v3;
            vaClipOff += 2u;
         }
      }
   }

   // <method.png>
   void drawPathFillConvexTransform3d(Path *p) {
      if(b_debug_fill) { Dprintf("[dbg] minnie::MinnieSetup::drawPathFillConvexTransform3d: path_id=%u #points=%u pal_idx=%u (c32Fill=#%08x) cur_mask_idx=%d\n", p->path_id, p->points.num_elements/2u, cur_pal_idx, cur_c32_fill, cur_mask_idx); }

      cancelFixPolygonAAStroke();

      const sU32 c32Mask = (cur_mask_idx >= 0) ? palette.getU32(cur_mask_idx) : 0u;

      /* if(b_debug_fill) trace "[trc] drawPathFillConvexTransform3d: vertices:"; */
      Vector4f v1;
      Vector4f v2;
      Vector4f v3;
      Vector2f v1s;
      Vector2f v2s;
      Vector2f v3s;
      const FloatArray *va = &p->points;
      if(va->num_elements >= (3u*2u))
      {
         v1.init(va->get(0), va->get(1), 0.0f, 1.0f);
         cur_mat_3d.mulv(&v1);
         v1.divzTo(&v1s);
         v1s.x = v1s.x + cur_x;
         v1s.y = v1s.y + cur_y;
         v1s.mul2f(geo_scale_x, geo_scale_y);

         v2.init(va->get(2), va->get(3), 0.0f, 1.0f);
         cur_mat_3d.mulv(&v2);
         v2.divzTo(&v2s);
         v2s.x = v2s.x + cur_x;
         v2s.y = v2s.y + cur_y;
         v2s.mul2f(geo_scale_x, geo_scale_y);

         sUI vaOff = 4u;
         while(vaOff < va->num_elements)
         {
            v3.init(va->get(vaOff+0u), va->get(vaOff+1u), 0.0f, 1.0f);
            cur_mat_3d.mulv(&v3);
            v3.divzTo(&v3s);
            v3s.x = v3s.x + cur_x;
            v3s.y = v3s.y + cur_y;
            v3s.mul2f(geo_scale_x, geo_scale_y);

            drawTri(&v1s, &v2s, &v3s, cur_c32_fill, c32Mask);

            v2s = v3s;
            vaOff += 2u;
         }
      }
   }

   // <method.png>
   void drawPathFillConvexTransform3dClip(Path *p) {
      if(b_debug_fill) { Dprintf("[dbg] minnie::MinnieSetup::drawPathFillConvexTransform3dClip: path_id=%u #points=%u pal_idx=%u (c32Fill=#%08x) cur_mask_idx=%d\n", p->path_id, p->points.num_elements/2u, cur_pal_idx, cur_c32_fill, cur_mask_idx); }

      cancelFixPolygonAAStroke();

      // Transform points from 2D to 3D
      const FloatArray *vaPoints = &p->points;
      FloatArray *va3 = &tmpfa_va3;
      va3->empty();
      if(vaPoints->num_elements >= (3u*2u))
      {
         Vector4f v1;
         Vector4f v2;
         Vector4f v3;

         v1.init(vaPoints->get(0), vaPoints->get(1), 0.0f, 1.0f);
         v2.init(vaPoints->get(2), vaPoints->get(3), 0.0f, 1.0f);

         cur_mat_3d.mulv(&v1);
         cur_mat_3d.mulv(&v2);

         va3->add3(v1.x, v1.y, v1.z);
         va3->add3(v2.x, v2.y, v2.z);

         /* if(b_debug_fill >= 3) trace "xxx drawPathFillConvexTransform3dClip: v1="+v1+" cur_mat_3d="+cur_mat_3d; */
         /* if(b_debug_fill >= 3) trace "xxx drawPathFillConvexTransform3dClip: v1_3d="+v1; */

         sUI vaOff = 4u;
         while(vaOff < vaPoints->num_elements)
         {
            v3.init(vaPoints->get(vaOff+0u), vaPoints->get(vaOff+1u), 0.0f, 1.0f);
            cur_mat_3d.mulv(&v3);
            va3->add3(v3.x, v3.y, v3.z);

            // Next 2D point
            vaOff += 2u;
         }

         // Clip 3D points against near plane
         FloatArray *vaClip3 = &tmpfa_clip3;
         Clip3DZNear(va3, 0.01f/*znear*/, vaClip3);

         // Project to 2D
         FloatArray *vaProj = &tmpfa_proj2;
         vaProj->empty();
         vaOff = 0u;
         const sUI vaClip3Num = vaClip3->num_elements / 3;
         for(sUI loopVaClip3Idx = 0u; loopVaClip3Idx < vaClip3Num; loopVaClip3Idx++)
         {
            Vector3f vProj;
            vProj.init(vaClip3->get(vaOff+0u),
                       vaClip3->get(vaOff+1u),
                       vaClip3->get(vaOff+2u)
                       );

            Vector2f vProj2;
            vProj.divzTo(&vProj2);

            vaProj->add2( (vProj2.x + cur_x) * geo_scale_x,
                          (vProj2.y + cur_y) * geo_scale_y
                          );

            // Next clipped 3D vertex
            vaOff += 3u;
         }

         // Clip 2D
         const Path *pFB = updateAndGetPathFb();
         FloatArray *va = &tmpfa_clip2;
         va->empty();
         Clip2D(vaProj, &pFB->points, pFB->b_closed, va);

         if(va->num_elements >= (3u*2u))
         {
            const sU32 c32Mask = (cur_mask_idx >= 0) ? palette.getU32(cur_mask_idx) : 0u;

            Vector2f v1s;
            Vector2f v2s;
            v1s.init(va->get(0), va->get(1));
            v2s.init(va->get(2), va->get(3));

            vaOff = 4u;
            /* sUI triIdx = 0u; */
            while(vaOff < va->num_elements)
            {
               Vector2f v3s;
               v3s.init(va->get(vaOff+0u), va->get(vaOff+1u));

               /* if(b_debug_fill >= 2) */
               /*    c32 = palette.get( 1 + (triIdx & 3) ); */

               drawTri(&v1s, &v2s, &v3s, cur_c32_fill, c32Mask);

               v2s = v3s;
               vaOff += 2u;
               /* triIdx++; */
            }
         } // if #va >= 3

      } // if #points >= 3

   }

   // <method.png>
   sBool isDrawOpPolygon(void) {
#if 0
      return
         (active_dl_op == MINNIE_DRAWOP_POLYGON_FILL_FLAT_UNIFORM_14_2_AA) ||
         (active_dl_op == MINNIE_DRAWOP_POLYGON_FILL_FLAT_UNIFORM_32_AA)   ||
         (active_dl_op == MINNIE_DRAWOP_POLYGON_FILL_FLAT_UNIFORM_14_2)    ||
         (active_dl_op == MINNIE_DRAWOP_POLYGON_FILL_FLAT_UNIFORM_32)
         ;
#else
      return (active_dl_op >= MINNIE_DRAWOP_POLYGON_FIRST &&
              active_dl_op <= MINNIE_DRAWOP_POLYGON_LAST
              );
#endif
   }

   // <method.png>
   void drawPathFillConcave(Path *p) {
      if(b_debug_fill) { Dprintf("[dbg] minnie::MinnieSetup::drawPathFillConcave: path_id=%u #points=%u pal_idx=%u (c32Fill=#%08x) cur_mask_idx=%d b_tesselate_concave=%d\n", p->path_id, p->points.num_elements/2u, cur_pal_idx, cur_c32_fill, cur_mask_idx, b_tesselate_concave); }

      // Dprintf("[>>>] minnie::MinnieSetup::drawPathFillConcave: b_tesselate_concave=%d b_edge_aa=%d\n", b_tesselate_concave, b_edge_aa);
      if( !(b_tesselate_concave || b_edge_aa) && (NULL != vb_export_ofs) )
      {
         if(!isDrawOpPolygon())
         {
            Dprintf("[!!!] minnie::MinnieSetup::drawPathFillConcave: INTERNAL ERROR: active_dl_op(0x%02x) != MINNIE_DRAWOP_POLYGON_FILL_*\n", active_dl_op);
         }
         // (note) last point equals first point (add one extra when AA is enabled)
         const sUI numWrap = (b_polygon_aa ? 2u : 1u);
         Dexportprintfvv("[>>>] minnie::MinnieSetup::drawPathFillConcave: first vtx=(%f;%f) skip last vtx=(%f;%f)\n",
                         (p->points.elements.f32[0] + cur_x) * geo_scale_x,
                         (p->points.elements.f32[1] + cur_y) * geo_scale_y,
                         (p->points.elements.f32[(p->points.num_elements - 2u)+0] + cur_x) * geo_scale_x,
                         (p->points.elements.f32[(p->points.num_elements - 2u)+1] + cur_y) * geo_scale_y
                         );
         p->exportVertices(vb_export_ofs,
                           p->points.elements.f32,
                           p->points.num_elements - 2u,
                           cur_c32_fill,
                           cur_x,
                           cur_y,
                           geo_scale_x, geo_scale_y,
                           YAC_TRUE/*bUniformColors*/,
                           numWrap
                           );
         active_dl_num_verts += (p->points.num_elements >> 1u) - 1u + numWrap;
         return;
      }

      // (note) vertices remain unchanged, generates p.ia_fill
      if(!p->tesselateConcave(&p->points, &tmpia_tesselate_concave))
      {
         Derrorprintf("[---] minnie::MinnieSetup::drawPathFillConcave: tesselateConcave() failed\n");
         return;
      }

      const FloatArray *va = &p->points;
      const IntArray *ia = &p->ia_fill;

      const sU32 c32Mask = (cur_mask_idx >= 0) ? palette.getU32(cur_mask_idx) : 0u;

      Vector2f v1;
      Vector2f v2;
      Vector2f v3;
      sUI idxOff = 0u;
      /* sUI triIdx = 0u;  // debug color */
      while(idxOff < ia->num_elements)
      {
         /* if(-1 == debug_tri_idx || debug_tri_idx == triIdx) */
         {
            sSI vaOff1 = ia->get(idxOff+0u)*2;
            sSI vaOff2 = ia->get(idxOff+1u)*2;
            sSI vaOff3 = ia->get(idxOff+2u)*2;
            v1.init(va->get(vaOff1+0) + cur_x, va->get(vaOff1+1) + cur_y);
            v2.init(va->get(vaOff2+0) + cur_x, va->get(vaOff2+1) + cur_y);
            v3.init(va->get(vaOff3+0) + cur_x, va->get(vaOff3+1) + cur_y);
            v1.mul2f(geo_scale_x, geo_scale_y);
            v2.mul2f(geo_scale_x, geo_scale_y);
            v3.mul2f(geo_scale_x, geo_scale_y);

            /* if(b_debug_fill >= 2) */
            /*    c32 = palette.get( 1 + (triIdx & 3) ); */

            drawTri(&v1, &v2, &v3, cur_c32_fill, c32Mask);
         }
         idxOff += 3u;
         /* triIdx++;  // debugColor */
      }
   }

   // <method.png>
   void drawPathFillComplex(Path *p, sBool _bMultiPathHWPolygon) {
      if(b_debug_fill) { Dprintf("[dbg] minnie::MinnieSetup::drawPathFillComplex: path_id=%u #points=%u pal_idx=%u (c32Fill=#%08x) cur_mask_idx=%d\n", p->path_id, p->points.num_elements/2u, cur_pal_idx, cur_c32_fill, cur_mask_idx); }

      if(_bMultiPathHWPolygon)
      {
         if(!isDrawOpPolygon())
         {
            Dprintf("[!!!] minnie::MinnieSetup::drawPathFillComplex: INTERNAL ERROR: active_dl_op(0x%02x) != MINNIE_DRAWOP_POLYGON_FILL_*\n", active_dl_op);
         }
         beginDrawListOpPolygonSub();
         // (note) last point equals first point (add one extra when AA is enabled)
         const sUI numWrap = (b_polygon_aa ? 2u : 1u);
         p->exportVertices(vb_export_ofs,
                           p->points.elements.f32,
                           p->points.num_elements - 2u,
                           cur_c32_fill,
                           cur_x,
                           cur_y,
                           geo_scale_x, geo_scale_y,
                           YAC_TRUE/*bUniformColors*/,
                           numWrap
                           );
         active_dl_num_verts += (p->points.num_elements >> 1u) - 1u + numWrap;
         if(b_debug_multipath)
         {
            Dprintf("[trc] minnie::MinnieSetup::drawPathFillComplex: add sub #verts=%u\n", active_dl_num_verts);
         }
         return;
      }

      // (note) iterates parent+sub paths, generate vaPoints and p.ia_fill
      FloatArray *vaPoints = &tmpfa_points2;
      debug_num_swtess_paths++;
      if(!p->tesselateComplex(&p->points/*in*/, vaPoints/*out*/, cur_fillrule_nonzero))
      {
         if(b_debug_tess) { Derrorprintf("[---] minnie::MinnieSetup::drawPathFillComplex: tesselateComplex() failed\n"); }
         return;
      }

      const FloatArray *va = vaPoints;
      const IntArray   *ia = &p->ia_fill;

      const sU32 c32Mask = (cur_mask_idx >= 0) ? palette.getU32(cur_mask_idx) : 0u;

      Vector2f v1;
      Vector2f v2;
      Vector2f v3;
      sUI idxOff = 0u;
      /* sUI triIdx = 0u;  // debug color */
      while(idxOff < ia->num_elements)
      {
         /* if(-1 == debug_tri_idx || debug_tri_idx == triIdx) */
         {
            sSI vaOff1 = ia->get(idxOff+0u)*2;
            sSI vaOff2 = ia->get(idxOff+1u)*2;
            sSI vaOff3 = ia->get(idxOff+2u)*2;
            /* printf("xxx vaOff1=%d vaOff2=%d vaOff3=%d va->num_elements=%u\n", vaOff1, vaOff2, vaOff3, va->max_elements); */

            v1.init(va->get(vaOff1+0) + cur_x, va->get(vaOff1+1) + cur_y);
            v2.init(va->get(vaOff2+0) + cur_x, va->get(vaOff2+1) + cur_y);
            v3.init(va->get(vaOff3+0) + cur_x, va->get(vaOff3+1) + cur_y);
            v1.mul2f(geo_scale_x, geo_scale_y);
            v2.mul2f(geo_scale_x, geo_scale_y);
            v3.mul2f(geo_scale_x, geo_scale_y);

            /* if(b_debug_fill >= 2) */
            /*    c32 = palette.get( 1 + (triIdx & 3) ); */

            drawTri(&v1, &v2, &v3, cur_c32_fill, c32Mask);
         }
         idxOff += 3u;
         /* triIdx++;  // debugColor */
      }
      /* printf("xxx drawPathFillComplex: LEAVE\n"); */
   }

   // <method.png>
   void drawPathFillConcaveClipPre(Path *p, const Path *pClip) {
      if(b_debug_fill) { Dprintf("[dbg] minnie::MinnieSetup::drawPathFillConcaveClipPre: path_id=%u #points=%u pal_idx=%u (c32Fill=#%08x) cur_mask_idx=%d\n", p->path_id, p->points.num_elements/2u, cur_pal_idx, cur_c32_fill, cur_mask_idx); }

      FloatArray *vaPoints = &tmpfa_points2;
      translateAndScalePoints(&p->points, vaPoints/*out*/);

      FloatArray *va = &tmpfa_clip2;
      Clip2D(vaPoints, &pClip->points, pClip->b_closed, va);

      Ddebugprintf("xxx drawPathFillConcaveClipPre: post-clip va.num_elements=%u\n", va->num_elements);

      if(va->num_elements >= 2u)
      {
         if( !(b_tesselate_concave || b_edge_aa) && (NULL != vb_export_ofs) )
         {
            if(!isDrawOpPolygon())
            {
               Dprintf("[!!!] minnie::MinnieSetup::drawPathFillConcaveClipPre: INTERNAL ERROR: active_dl_op(0x%02x) != MINNIE_DRAWOP_POLYGON_FILL_*\n", active_dl_op);
            }
            // (note) translation + scaling already applied in translateAndScalePoints()
            // (note) last point does NOT equal first point
            const sUI numWrap = (b_polygon_aa ? 2u : 1u)/*numWrap*/;
            p->exportVertices(vb_export_ofs,
                              va->elements.f32,
                              va->num_elements - 0u,
                              cur_c32_fill,
                              0.0f/*tx*/,
                              0.0f/*ty*/,
                              1.0f/*geoScaleX*/, 1.0f/*geoScaleY*/,
                              YAC_TRUE/*bUniformColors*/,
                              numWrap
                              );
            active_dl_num_verts += (va->num_elements >> 1u) - 0u + numWrap;
            return;
         }

         // (note) vertices remain unchanged, generates p.ia_fill
         if(!p->tesselateConcave(va, &tmpia_tesselate_concave))
         {
            Derrorprintf("[---] minnie::MinnieSetup::drawPathFillConcaveClipPre: tesselateConcave() failed\n");
            return;
         }

         IntArray *ia = &p->ia_fill;

         const sU32 c32Mask = (cur_mask_idx >= 0) ? palette.getU32(cur_mask_idx) : 0u;

         Vector2f v1;
         Vector2f v2;
         Vector2f v3;
         sUI idxOff = 0u;
         /* sUI triIdx = 0u;  // debug color */
         while(idxOff < ia->num_elements)
         {
            /* if(-1 == debug_tri_idx || debug_tri_idx == triIdx) */
            {
               sUI vaOff1 = sUI(ia->get(idxOff+0))*2u;
               sUI vaOff2 = sUI(ia->get(idxOff+1))*2u;
               sUI vaOff3 = sUI(ia->get(idxOff+2))*2u;
               v1.init(va->get(vaOff1+0u), va->get(vaOff1+1u));
               v2.init(va->get(vaOff2+0u), va->get(vaOff2+1u));
               v3.init(va->get(vaOff3+0u), va->get(vaOff3+1u));

               /* if(b_debug_fill >= 2) */
               /*    c32 = palette.get( 1 + (triIdx & 3) ); */

               drawTri(&v1, &v2, &v3, cur_c32_fill, c32Mask);
            }
            idxOff += 3u;
            /* triIdx++;  // debugColor */
         }
      }
   }

   // <method.png>
   void drawPathFillComplexClipPre(Path *p, const Path *pClip, sBool _bMultiPathHWPolygon) {
      if(b_debug_fill) { Dprintf("[dbg] minnie::MinnieSetup::drawPathFillComplexClipPre: path_id=%u #points=%u pal_idx=%u (c32Fill=#%08x) cur_mask_idx=%d\n", p->path_id, p->points.num_elements/2u, cur_pal_idx, cur_c32_fill, cur_mask_idx); }

      FloatArray *vaPoints = &tmpfa_points2;
      translateAndScalePoints(&p->points, vaPoints/*out*/);

      FloatArray *va = &tmpfa_clip2;
      Clip2D(vaPoints, &pClip->points, pClip->b_closed, va);

      if(va->num_elements >= 2u)
      {
         if(_bMultiPathHWPolygon)
         {
            if(!isDrawOpPolygon())
            {
               Dprintf("[!!!] minnie::MinnieSetup::drawPathFillComplexClipPre: INTERNAL ERROR: active_dl_op(0x%02x) != MINNIE_DRAWOP_POLYGON_FILL_*\n", active_dl_op);
            }
            beginDrawListOpPolygonSub();
            // (note) last point does NOT equal first point (add one extra when AA is enabled)
            const sUI numWrap = (b_polygon_aa ? 2u : 1u);
            p->exportVertices(vb_export_ofs,
                              va->elements.f32,
                              va->num_elements - 0u,
                              cur_c32_fill,
                              0.0f/*cur_x*/,
                              0.0f/*cur_y*/,
                              1.0f/*geo_scale_x*/, 1.0f/*geo_scale_y*/,
                              YAC_TRUE/*bUniformColors*/,
                              numWrap
                              );
            active_dl_num_verts += (va->num_elements >> 1u) - 0u + numWrap;
            if(b_debug_multipath)
            {
               Dprintf("[trc] minnie::MinnieSetup::drawPathFillComplexClipPre: add sub #verts=%u\n", active_dl_num_verts);
            }
            return;
         }

         // (note) iterates parent+sub paths, replaces p->points, generates p->ia_fill
         debug_num_swtess_paths++;
         if(!p->tesselateComplex(va/*in*/, va/*out*/, cur_fillrule_nonzero))
         {
            if(b_debug_tess) { Derrorprintf("[---] drawPathFillComplexClipPre: tesselateComplex() failed\n"); }
            return;
         }

         IntArray *ia = &p->ia_fill;

         const sU32 c32Mask = (cur_mask_idx >= 0) ? palette.getU32(cur_mask_idx) : 0u;

         Vector2f v1;
         Vector2f v2;
         Vector2f v3;
         sUI idxOff = 0u;
         /* sUI triIdx = 0u;  // debug color */
         while(idxOff < ia->num_elements)
         {
            /* if(-1 == debug_tri_idx || debug_tri_idx == triIdx) */
            {
               sUI vaOff1 = sUI(ia->get(idxOff+0))*2u;
               sUI vaOff2 = sUI(ia->get(idxOff+1))*2u;
               sUI vaOff3 = sUI(ia->get(idxOff+2))*2u;
               v1.init(va->get(vaOff1+0u), va->get(vaOff1+1u));
               v2.init(va->get(vaOff2+0u), va->get(vaOff2+1u));
               v3.init(va->get(vaOff3+0u), va->get(vaOff3+1u));

               /* if(b_debug_fill >= 2) */
               /*    c32 = palette.get( 1 + (triIdx & 3) ); */

               drawTri(&v1, &v2, &v3, cur_c32_fill, c32Mask);
            }
            idxOff += 3u;
            /* triIdx++;  // debugColor */
         }
      }
   }

   // <method.png>
   void drawPathIndexedTris2D(const FloatArray *va, const IntArray *ia, sU32 _c32) {
      /* if(b_debug_fill) { Dprintf("[dbg] minnie::MinnieSetup::drawPathIndexedTris2D: path_id=%u pal_idx=%u cur_mask_idx=%d\n", p->path_id, cur_pal_idx, cur_mask_idx); } */

      const sU32 c32Mask = (cur_mask_idx >= 0) ? palette.getU32(cur_mask_idx) : 0u;

      Vector2f v1;
      Vector2f v2;
      Vector2f v3;
      sUI idxOff = 0u;
      /* sUI triIdx = 0u;  // debug color */
      while(idxOff < ia->num_elements)
      {
         sUI vaOff1 = sUI(ia->get(idxOff+0u))*2u;
         sUI vaOff2 = sUI(ia->get(idxOff+1u))*2u;
         sUI vaOff3 = sUI(ia->get(idxOff+2u))*2u;
         v1.init(va->get(vaOff1+0u), va->get(vaOff1+1u));
         v2.init(va->get(vaOff2+0u), va->get(vaOff2+1u));
         v3.init(va->get(vaOff3+0u), va->get(vaOff3+1u));
         /* if(b_debug_extrude >= 2) */
         /*    c32 = palette.get( (1 + triIdx) & 7 ); */

         drawTri(&v1, &v2, &v3, _c32, c32Mask);

         idxOff += 3u;
         /* triIdx++;  // debugColor */
      }
   }

   // <method.png>
   void drawPathFillConcaveClip(Path *p, const Path *pClip) {
      if(b_debug_fill) { Dprintf("[dbg] minnie::MinnieSetup::drawPathFillConcaveClip: path_id=%u #points=%u pal_idx=%u cur_mask_idx=%d\n", p->path_id, p->points.num_elements/2u, cur_pal_idx, cur_mask_idx); }

      FloatArray *vaPoints = &tmpfa_points2;
      translateAndScalePoints(&p->points, vaPoints/*out*/);

      // (note) vertices remain unchanged, generates p.ia_fill
      if(!p->tesselateConcave(vaPoints, &tmpia_tesselate_concave))
      {
         Derrorprintf("[---] minnie::MinnieSetup::drawPathFillConcaveClip: tesselateConcave() failed\n");
         return;
      }

      // (note) appends helper indices/vertices to vaPoints
      IntArray *ia = &tmpia_clip2; ia->empty();
      ClipIndexedTris2D(vaPoints, &p->ia_fill, &pClip->points, pClip->b_closed, ia/*out*/);

      drawPathIndexedTris2D(vaPoints, ia, cur_c32_fill);
   }

   // <method.png>
   void drawPathFillComplexClip(Path *p, const Path *pClip) {
      if(b_debug_fill) { Dprintf("[dbg] minnie::MinnieSetup::drawPathFillComplexClip: path_id=%u #points=%u pal_idx=%u cur_mask_idx=%d\n", p->path_id, p->points.num_elements/2u, cur_pal_idx, cur_mask_idx); }

      cancelFixPolygonAAStroke();

      FloatArray *vaPoints = &tmpfa_points2;
      translateAndScalePoints(&p->points, vaPoints/*out*/);

      // (note) vertices remain unchanged, generates p.ia_fill
      debug_num_swtess_paths++;
      if(!p->tesselateComplex(vaPoints/*in*/, vaPoints/*out*/, cur_fillrule_nonzero))
      {
         if(b_debug_tess) { Derrorprintf("[---] minnie::MinnieSetup::drawPathFillComplexClip: tesselateComplex() failed\n"); }
         return;
      }

      // (note) appends helper indices/vertices to vaPoints
      IntArray *ia = &tmpia_clip2; ia->empty();
      ClipIndexedTris2D(vaPoints, &p->ia_fill, &pClip->points, pClip->b_closed, ia/*out*/);

      drawPathIndexedTris2D(vaPoints, ia, cur_c32_fill);
   }

   // <method.png>
   void drawPathFillConcaveTransform2d(Path *p) {
      if(b_debug_fill) { Dprintf("[dbg] minnie::MinnieSetup::drawPathFillConcaveTransform2d: path_id=%u #points=%u pal_idx=%u (c32Fill=#%08x) cur_mask_idx=%d\n", p->path_id, p->points.num_elements/2u, cur_pal_idx, cur_c32_fill, cur_mask_idx); }

      if(p->points.num_elements >= 2u)  // (todo) already checked by caller
      {
         if( !(b_tesselate_concave || b_edge_aa) && (NULL != vb_export_ofs) )
         {
            if(!isDrawOpPolygon())
            {
               Dprintf("[!!!] minnie::MinnieSetup::drawPathFillConcaveTransform2d: INTERNAL ERROR: active_dl_op(0x%02x) != MINNIE_DRAWOP_POLYGON_FILL_*\n", active_dl_op);
            }
            // (note) last point equals first point (add one extra when AA is enabled)
            const sUI numWrap = (b_polygon_aa ? 2u : 1u);
            p->exportVerticesTransform2d(vb_export_ofs,
                                         p->points.elements.f32,
                                         p->points.num_elements - 2u,
                                         cur_c32_fill,
                                         &cur_mat_2d,
                                         cur_x,
                                         cur_y,
                                         geo_scale_x, geo_scale_y,
                                         YAC_TRUE/*bUniformColors*/,
                                         numWrap
                                         );
            active_dl_num_verts += (p->points.num_elements >> 1u) - 1u + numWrap;
            return;
         }

         // (note) vertices remain unchanged, generates p.ia_fill
         if(!p->tesselateConcave(&p->points, &tmpia_tesselate_concave))
         {
            Derrorprintf("[---] minnie::MinnieSetup::drawPathFillConcaveTransform2d: tesselateConcave() failed\n");
            return;
         }

         const sU32 c32Mask = (cur_mask_idx >= 0) ? palette.getU32(cur_mask_idx) : 0u;

         Vector2f v1;
         Vector2f v2;
         Vector2f v3;
         FloatArray *va = &p->points;
         IntArray *ia = &p->ia_fill;
         sUI idxOff = 0u;
         /* sUI triIdx = 0u;  // debug color */
         while(idxOff < ia->num_elements)
         {
            sUI vaOff1 = sUI(ia->get(idxOff+0u))*2u;
            sUI vaOff2 = sUI(ia->get(idxOff+1u))*2u;
            sUI vaOff3 = sUI(ia->get(idxOff+2u))*2u;
            v1.init(va->get(vaOff1+0u), va->get(vaOff1+1u));
            v2.init(va->get(vaOff2+0u), va->get(vaOff2+1u));
            v3.init(va->get(vaOff3+0u), va->get(vaOff3+1u));
            cur_mat_2d.mulv(&v1);
            cur_mat_2d.mulv(&v2);
            cur_mat_2d.mulv(&v3);
            v1.x = v1.x + cur_x;
            v1.y = v1.y + cur_y;
            v2.x = v2.x + cur_x;
            v2.y = v2.y + cur_y;
            v3.x = v3.x + cur_x;
            v3.y = v3.y + cur_y;
            v1.mul2f(geo_scale_x, geo_scale_y);
            v2.mul2f(geo_scale_x, geo_scale_y);
            v3.mul2f(geo_scale_x, geo_scale_y);

            /* if(b_debug_fill >= 2) */
            /*    c32 = palette.get( (1 + triIdx) & 7 ); */

            drawTri(&v1, &v2, &v3, cur_c32_fill, c32Mask);

            idxOff += 3u;
            /* triIdx++;  // debugColor */
         }
      }
   }

   // <method.png>
   void drawPathFillComplexTransform2d(Path *p, sBool _bMultiPathHWPolygon) {
      if(b_debug_fill) { Dprintf("[dbg] minnie::MinnieSetup::drawPathFillComplexTransform2d: path_id=%u #points=%u pal_idx=%u (c32Fill=#%08x) cur_mask_idx=%d\n", p->path_id, p->points.num_elements/2u, cur_pal_idx, cur_c32_fill, cur_mask_idx); }

      if(_bMultiPathHWPolygon)
      {
         if(!isDrawOpPolygon())
         {
            Dprintf("[!!!] minnie::MinnieSetup::drawPathFillComplexTransform2d: INTERNAL ERROR: active_dl_op(0x%02x) != MINNIE_DRAWOP_POLYGON_FILL_*\n", active_dl_op);
         }
         beginDrawListOpPolygonSub();
         // (note) last point equals first point (add one extra when AA is enabled)
         const sUI numWrap = (b_polygon_aa ? 2u : 1u);
         p->exportVerticesTransform2d(vb_export_ofs,
                                      p->points.elements.f32,
                                      p->points.num_elements - 2u,
                                      cur_c32_fill,
                                      &cur_mat_2d,
                                      cur_x,
                                      cur_y,
                                      geo_scale_x, geo_scale_y,
                                      YAC_TRUE/*bUniformColors*/,
                                      numWrap
                                      );
         active_dl_num_verts += (p->points.num_elements >> 1u) - 1u + numWrap;
         if(b_debug_multipath)
         {
            Dprintf("[trc] minnie::MinnieSetup::drawPathFillComplexTransform2d: add sub #verts=%u\n", active_dl_num_verts);
         }
         return;
      }

      // (note) iterates parent+sub paths, replaces p->points, generates p->ia_fill
      FloatArray *vaPoints = &tmpfa_points2;
      debug_num_swtess_paths++;
      if(!p->tesselateComplex(&p->points/*in*/, vaPoints/*out*/, cur_fillrule_nonzero))
      {
         if(b_debug_tess) { Derrorprintf("[---] minnie::MinnieSetup::drawPathFillComplexTransform2d: tesselateComplex() failed\n"); }
         return;
      }

      const sU32 c32Mask = (cur_mask_idx >= 0) ? palette.getU32(cur_mask_idx) : 0u;

      Vector2f v1;
      Vector2f v2;
      Vector2f v3;
      FloatArray *va = vaPoints;
      IntArray   *ia = &p->ia_fill;
      sUI idxOff = 0u;
      /* sUI triIdx = 0u;  // debug color */
      while(idxOff < ia->num_elements)
      {
         sUI vaOff1 = sUI(ia->get(idxOff+0u))*2u;
         sUI vaOff2 = sUI(ia->get(idxOff+1u))*2u;
         sUI vaOff3 = sUI(ia->get(idxOff+2u))*2u;
         v1.init(va->get(vaOff1+0u), va->get(vaOff1+1u));
         v2.init(va->get(vaOff2+0u), va->get(vaOff2+1u));
         v3.init(va->get(vaOff3+0u), va->get(vaOff3+1u));
         cur_mat_2d.mulv(&v1);
         cur_mat_2d.mulv(&v2);
         cur_mat_2d.mulv(&v3);
         v1.x = v1.x + cur_x;
         v1.y = v1.y + cur_y;
         v2.x = v2.x + cur_x;
         v2.y = v2.y + cur_y;
         v3.x = v3.x + cur_x;
         v3.y = v3.y + cur_y;
         v1.mul2f(geo_scale_x, geo_scale_y);
         v2.mul2f(geo_scale_x, geo_scale_y);
         v3.mul2f(geo_scale_x, geo_scale_y);

         /* if(b_debug_fill >= 2) */
         /*    c32 = palette.get( (1 + triIdx) & 7 ); */

         drawTri(&v1, &v2, &v3, cur_c32_fill, c32Mask);

         idxOff += 3u;
         /* triIdx++;  // debugColor */
      }
   }

   // <method.png>
   void drawPathFillConcaveTransform2dClipPre(Path *p, const Path *pClip) {
      if(b_debug_fill) { Dprintf("[dbg] minnie::MinnieSetup::drawPathFillConcaveTransform2dClipPre: path_id=%u #points=%u pal_idx=%u (c32Fill=#%08x) cur_mask_idx=%d\n", p->path_id, p->points.num_elements/2u, cur_pal_idx, cur_c32_fill, cur_mask_idx); }

      FloatArray *vaPoints = &tmpfa_points2;
      transform2DAndTranslateAndScale(&p->points, vaPoints);

      FloatArray *vaClip = &tmpfa_clip2;
      Clip2D(vaPoints, &pClip->points, pClip->b_closed, vaClip/*out*/);

      if(vaClip->num_elements >= 2u)
      {
         if( !(b_tesselate_concave || b_edge_aa) && (NULL != vb_export_ofs) )
         {
            if(!isDrawOpPolygon())
            {
               Dprintf("[!!!] minnie::MinnieSetup::drawPathFillConcaveTransform2dClipPre: INTERNAL ERROR: active_dl_op(0x%02x) != MINNIE_DRAWOP_POLYGON_FILL_*\n", active_dl_op);
            }
            // (note) translation and scaling already applied in transform2DAndTranslateAndScale()
            // (note) last point does NOT equal first point (add one extra when AA is enabled)
            const sUI numWrap = (b_polygon_aa ? 2u : 1u);
            p->exportVertices(vb_export_ofs,
                              vaClip->elements.f32,
                              vaClip->num_elements - 0u,
                              cur_c32_fill,
                              0.0f/*cur_x*/,
                              0.0f/*cur_y*/,
                              1.0f/*geo_scale_x*/, 1.0f/*geo_scale_y*/,
                              YAC_TRUE/*bUniformColors*/,
                              numWrap
                              );
            active_dl_num_verts += (vaClip->num_elements >> 1u) - 0u + numWrap;
            return;
         }

         // (note) vertices remain unchanged, generates p.ia_fill
         if(!p->tesselateConcave(vaClip, &tmpia_tesselate_concave))
         {
            Derrorprintf("[---] minnie::MinnieSetup::drawPathFillConcaveTransform2dClipPre: tesselateConcave() failed\n");
            return;
         }

         const sU32 c32Mask = (cur_mask_idx >= 0) ? palette.getU32(cur_mask_idx) : 0u;

         Vector2f v1;
         Vector2f v2;
         Vector2f v3;
         FloatArray *va = vaClip;
         IntArray *ia = &p->ia_fill;
         sUI idxOff = 0u;
         /* sUI triIdx = 0u;  // debug color */
         while(idxOff < ia->num_elements)
         {
            sUI vaOff1 = sUI(ia->get(idxOff+0u))*2u;
            sUI vaOff2 = sUI(ia->get(idxOff+1u))*2u;
            sUI vaOff3 = sUI(ia->get(idxOff+2u))*2u;
            v1.init(va->get(vaOff1+0u), va->get(vaOff1+1u));
            v2.init(va->get(vaOff2+0u), va->get(vaOff2+1u));
            v3.init(va->get(vaOff3+0u), va->get(vaOff3+1u));

            /* if(b_debug_fill >= 2) */
            /*    c32 = palette.get( (1 + triIdx) & 7 ); */

            drawTri(&v1, &v2, &v3, cur_c32_fill, c32Mask);

            idxOff += 3u;
            /* triIdx++;  // debugColor */
         }
      }
   }

   // <method.png>
   void drawPathFillComplexTransform2dClipPre(Path *p, const Path *pClip, sBool _bMultiPathHWPolygon) {
      if(b_debug_fill) { Dprintf("[dbg] minnie::MinnieSetup::drawPathFillComplexTransform2dClipPre: path_id=%u #points=%u pal_idx=%u (c32Fill=#%08x) cur_mask_idx=%d\n", p->path_id, p->points.num_elements/2u, cur_pal_idx, cur_c32_fill, cur_mask_idx); }

      FloatArray *vaPoints = &tmpfa_points2;
      transform2DAndTranslateAndScale(&p->points, vaPoints);

      FloatArray *vaClip = &tmpfa_clip2;
      Clip2D(vaPoints, &pClip->points, pClip->b_closed, vaClip/*out*/);

      if(vaClip->num_elements >= 2u)
      {
         if(_bMultiPathHWPolygon)
         {
            if(!isDrawOpPolygon())
            {
               Dprintf("[!!!] minnie::MinnieSetup::drawPathFillComplexTransform2dClipPre: INTERNAL ERROR: active_dl_op(0x%02x) != MINNIE_DRAWOP_POLYGON_FILL_*\n", active_dl_op);
            }
            beginDrawListOpPolygonSub();
            // (note) last point does NOT equal first point (add one extra when AA is enabled)
            const sUI numWrap = (b_polygon_aa ? 2u : 1u);
            p->exportVertices(vb_export_ofs,
                              vaClip->elements.f32,
                              vaClip->num_elements,
                              cur_c32_fill,
                              0.0f/*cur_x*/,
                              0.0f/*cur_y*/,
                              1.0f/*geo_scale_x*/, 1.0f/*geo_scale_y*/,
                              YAC_TRUE/*bUniformColors*/,
                              numWrap
                              );
            active_dl_num_verts += (vaClip->num_elements >> 1u) - 0u + numWrap;
            if(b_debug_multipath)
            {
               Dprintf("[trc] minnie::MinnieSetup::drawPathFillComplexTransform2dClipPre: add sub #verts=%u\n", active_dl_num_verts);
            }
            return;
         }

         // (note) iterates parent+sub paths, replaces p->points, generates p->ia_fill
         debug_num_swtess_paths++;
         if(!p->tesselateComplex(vaClip/*in*/, vaClip/*out*/, cur_fillrule_nonzero))
         {
            if(b_debug_tess) { Derrorprintf("[---] minnie::MinnieSetup::drawPathFillComplexTransform2dClipPre: tesselateComplex() failed\n"); }
            return;
         }

         const sU32 c32Mask = (cur_mask_idx >= 0) ? palette.getU32(cur_mask_idx) : 0u;

         Vector2f v1;
         Vector2f v2;
         Vector2f v3;
         FloatArray *va = vaClip;
         IntArray *ia = &p->ia_fill;
         sUI idxOff = 0u;
         /* sUI triIdx = 0u;  // debug color */
         while(idxOff < ia->num_elements)
         {
            sUI vaOff1 = sUI(ia->get(idxOff+0u))*2u;
            sUI vaOff2 = sUI(ia->get(idxOff+1u))*2u;
            sUI vaOff3 = sUI(ia->get(idxOff+2u))*2u;
            v1.init(va->get(vaOff1+0u), va->get(vaOff1+1u));
            v2.init(va->get(vaOff2+0u), va->get(vaOff2+1u));
            v3.init(va->get(vaOff3+0u), va->get(vaOff3+1u));

            /* if(b_debug_fill >= 2) */
            /*    c32 = palette.get( (1 + triIdx) & 7 ); */

            drawTri(&v1, &v2, &v3, cur_c32_fill, c32Mask);

            idxOff += 3u;
            /* triIdx++;  // debugColor */
         }
      }
   }

   // <method.png>
   void drawPathFillConcaveTransform2dClip(Path *p, const Path *pClip) {
      if(b_debug_fill) { Dprintf("[dbg] minnie::MinnieSetup::drawPathFillConcaveTransform2dClip: path_id=%u #points=%u pal_idx=%u cur_mask_idx=%d\n", p->path_id, p->points.num_elements/2u, cur_pal_idx, cur_mask_idx); }

      cancelFixPolygonAAStroke();

      FloatArray *vaPoints = &tmpfa_points2;
      transform2DAndTranslateAndScale(&p->points, vaPoints/*out*/);

      // (note) vertices remain unchanged, generates p.ia_fill
      if(!p->tesselateConcave(vaPoints, &tmpia_tesselate_concave))
      {
         Derrorprintf("[---] minnie::MinnieSetup::drawPathFillConcaveTransform2dClip: tesselateConcave() failed\n");
         return;
      }

      // (note) appends helper indices/vertices to vaPoints
      IntArray *ia = &tmpia_clip2; ia->empty();
      ClipIndexedTris2D(vaPoints, &p->ia_fill, &pClip->points, pClip->b_closed, ia/*out*/);

      drawPathIndexedTris2D(vaPoints, ia, cur_c32_fill);
   }

   // <method.png>
   void drawPathFillComplexTransform2dClip(Path *p, const Path *pClip) {
      if(b_debug_fill) { Dprintf("[dbg] minnie::MinnieSetup::drawPathFillComplexTransform2dClip: path_id=%u #points=%u pal_idx=%u cur_mask_idx=%d\n", p->path_id, p->points.num_elements/2u, cur_pal_idx, cur_mask_idx); }

      cancelFixPolygonAAStroke();

      FloatArray *vaPoints = &tmpfa_points2;
      transform2DAndTranslateAndScale(&p->points, vaPoints/*out*/);

      // (note) iterates parent+sub paths, replaces p->points, generates p->ia_fill
      debug_num_swtess_paths++;
      if(!p->tesselateComplex(vaPoints/*in*/, vaPoints/*out*/, cur_fillrule_nonzero))
      {
         if(b_debug_tess) { Derrorprintf("[---] minnie::MinnieSetup::drawPathFillComplexTransform2dClip: tesselateComplex() failed\n"); }
         return;
      }

      // (note) appends helper indices/vertices to vaPoints
      IntArray *ia = &tmpia_clip2; ia->empty();
      ClipIndexedTris2D(vaPoints, &p->ia_fill, &pClip->points, pClip->b_closed, ia/*out*/);

      drawPathIndexedTris2D(vaPoints, ia, cur_c32_fill);
   }

   // <method.png>
   void drawPathFillConcaveTransform3d(Path *p) {
      if(b_debug_fill) { Dprintf("[dbg] minnie::MinnieSetup::drawPathFillConcaveTransform3d: path_id=%u #points=%u pal_idx=%u (c32Fill=#%08x) cur_mask_idx=%d\n", p->path_id, p->points.num_elements/2u, cur_pal_idx, cur_c32_fill, cur_mask_idx); }

      cancelFixPolygonAAStroke();

      // (note) vertices remain unchanged, generates p.ia_fill
      if(!p->tesselateConcave(&p->points, &tmpia_tesselate_concave))
      {
         Derrorprintf("[---] minnie::MinnieSetup::drawPathFillConcaveTransform3d: tesselateConcave() failed\n");
         return;
      }

      const sU32 c32Mask = (cur_mask_idx >= 0) ? palette.getU32(cur_mask_idx) : 0u;

      Vector4f v1;
      Vector4f v2;
      Vector4f v3;
      Vector2f v1s;
      Vector2f v2s;
      Vector2f v3s;
      FloatArray *va = &p->points;
      IntArray *ia = &p->ia_fill;
      sUI idxOff = 0u;
      /* sUI triIdx = 0u;  // debug color */
      while(idxOff < ia->num_elements)
      {
         sUI vaOff1 = sUI(ia->get(idxOff+0))*2u;
         sUI vaOff2 = sUI(ia->get(idxOff+1))*2u;
         sUI vaOff3 = sUI(ia->get(idxOff+2))*2u;
         v1.init(va->get(vaOff1+0u), va->get(vaOff1+1u), 0.0f, 1.0f);
         v2.init(va->get(vaOff2+0u), va->get(vaOff2+1u), 0.0f, 1.0f);
         v3.init(va->get(vaOff3+0u), va->get(vaOff3+1u), 0.0f, 1.0f);
         cur_mat_3d.mulv(&v1);
         cur_mat_3d.mulv(&v2);
         cur_mat_3d.mulv(&v3);

         v1.divzTo(&v1s);
         v1s.x = v1s.x + cur_x;
         v1s.y = v1s.y + cur_y;
         v1s.mul2f(geo_scale_x, geo_scale_y);

         v2.divzTo(&v2s);
         v2s.x = v2s.x + cur_x;
         v2s.y = v2s.y + cur_y;
         v2s.mul2f(geo_scale_x, geo_scale_y);

         v3.divzTo(&v3s);
         v3s.x = v3s.x + cur_x;
         v3s.y = v3s.y + cur_y;
         v3s.mul2f(geo_scale_x, geo_scale_y);

         /* if(b_debug_fill >= 2) */
         /*    c32 = palette.get( (1 + triIdx) & 7 ); */

         drawTri(&v1s, &v2s, &v3s, cur_c32_fill, c32Mask);

         idxOff += 3u;
         /* triIdx++;  // debugColor */
      }
   }

   // <method.png>
   void drawPathFillComplexTransform3d(Path *p) {
      if(b_debug_fill) { Dprintf("[dbg] minnie::MinnieSetup::drawPathFillComplexTransform3d: path_id=%u #points=%u pal_idx=%u (c32Fill=#%08x) cur_mask_idx=%d\n", p->path_id, p->points.num_elements/2u, cur_pal_idx, cur_c32_fill, cur_mask_idx); }

      cancelFixPolygonAAStroke();

      // (note) iterates parent+sub paths, replaces p->points, generates p->ia_fill
      FloatArray *vaPoints = &tmpfa_points2;
      debug_num_swtess_paths++;
      if(!p->tesselateComplex(&p->points/*in*/, vaPoints/*out*/, cur_fillrule_nonzero))
      {
         if(b_debug_tess) { Derrorprintf("[---] minnie::MinnieSetup::drawPathFillComplexTransform3d: tesselateComplex() failed\n"); }
         return;
      }

      const sU32 c32Mask = (cur_mask_idx >= 0) ? palette.getU32(cur_mask_idx) : 0u;

      Vector4f v1;
      Vector4f v2;
      Vector4f v3;
      Vector2f v1s;
      Vector2f v2s;
      Vector2f v3s;
      FloatArray *va = vaPoints;
      IntArray   *ia = &p->ia_fill;
      sUI idxOff = 0u;
      /* sUI triIdx = 0u;  // debug color */
      while(idxOff < ia->num_elements)
      {
         sUI vaOff1 = sUI(ia->get(idxOff+0))*2u;
         sUI vaOff2 = sUI(ia->get(idxOff+1))*2u;
         sUI vaOff3 = sUI(ia->get(idxOff+2))*2u;
         v1.init(va->get(vaOff1+0u), va->get(vaOff1+1u), 0.0f, 1.0f);
         v2.init(va->get(vaOff2+0u), va->get(vaOff2+1u), 0.0f, 1.0f);
         v3.init(va->get(vaOff3+0u), va->get(vaOff3+1u), 0.0f, 1.0f);
         cur_mat_3d.mulv(&v1);
         cur_mat_3d.mulv(&v2);
         cur_mat_3d.mulv(&v3);

         v1.divzTo(&v1s);
         v1s.x = v1s.x + cur_x;
         v1s.y = v1s.y + cur_y;
         v1s.mul2f(geo_scale_x, geo_scale_y);

         v2.divzTo(&v2s);
         v2s.x = v2s.x + cur_x;
         v2s.y = v2s.y + cur_y;
         v2s.mul2f(geo_scale_x, geo_scale_y);

         v3.divzTo(&v3s);
         v3s.x = v3s.x + cur_x;
         v3s.y = v3s.y + cur_y;
         v3s.mul2f(geo_scale_x, geo_scale_y);

         /* if(b_debug_fill >= 2) */
         /*    c32 = palette.get( (1 + triIdx) & 7 ); */

         drawTri(&v1s, &v2s, &v3s, cur_c32_fill, c32Mask);

         idxOff += 3u;
         /* triIdx++;  // debugColor */
      }
   }

   // <method.png>
   void drawPathFillConcaveTransform3dClip(Path *p) {
      if(b_debug_fill) { Dprintf("[dbg] minnie::MinnieSetup::drawPathFillConcaveTransform3dClip: path_id=%u #points=%u pal_idx=%u (c32Fill=#%08x) cur_mask_idx=%d\n", p->path_id, p->points.num_elements/2u, cur_pal_idx, cur_c32_fill, cur_mask_idx); }

      cancelFixPolygonAAStroke();

      // Transform points from 2D to 3D
      FloatArray *vaPoints = &p->points;
      FloatArray *va3 = &tmpfa_va3;
      va3->empty();
      if(vaPoints->num_elements >= (3u*2u))
      {
         Vector4f v1;
         Vector4f v2;
         Vector4f v3;

         v1.init(vaPoints->get(0), vaPoints->get(1), 0, 1);
         v2.init(vaPoints->get(2), vaPoints->get(3), 0, 1);

         cur_mat_3d.mulv(&v1);
         cur_mat_3d.mulv(&v2);

         va3->add3(v1.x, v1.y, v1.z);
         va3->add3(v2.x, v2.y, v2.z);

         /* if(b_debug_fill >= 3) trace "xxx drawPathFillConcaveTransform3dClip: v1="+v1+" cur_mat_3d="+cur_mat_3d; */
         /* if(b_debug_fill >= 3) trace "xxx drawPathFillConcaveTransform3dClip: v1_3d="+v1; */

         sUI vaOff = 4u;
         while(vaOff < vaPoints->num_elements)
         {
            v3.init(vaPoints->get(vaOff+0u), vaPoints->get(vaOff+1u), 0.0f, 1.0f);
            cur_mat_3d.mulv(&v3);
            va3->add3(v3.x, v3.y, v3.z);

            // Next 2D point
            vaOff += 2u;
         }

         // Clip 3D points against near plane
         FloatArray *vaClip3 = &tmpfa_clip3;
         vaClip3->empty();
         /* if(b_debug_clip3d >= 3) trace "xxx drawPathFillConcaveTransform3dClip: va3="+va3.string3; */
         Clip3DZNear(va3, 0.01f/*znear*/, vaClip3);
         /* if(b_debug_clip3d >= 3) trace "xxx drawPathFillConcaveTransform3dClip: vaClip3="+vaClip3.string3; */

         // Project to 2D
         FloatArray *vaProj = &tmpfa_proj2;
         vaProj->empty();
         vaOff = 0u;
         const sUI vaClip3NumVerts = vaClip3->num_elements / 3u;
         for(sUI loopVaClip3Idx = 0u; loopVaClip3Idx < vaClip3NumVerts; loopVaClip3Idx++)
         {
            Vector3f vProj;
            Vector2f vProj2;
            vProj.init(vaClip3->get(vaOff+0u),
                       vaClip3->get(vaOff+1u),
                       vaClip3->get(vaOff+2u)
                       );

            vProj.divzTo(&vProj2);
            // // trace "xxx va["+(vaOff/2)+"] = "+v3+" (xform) mat_2d="+cur_mat_2d;

            vaProj->add2( (vProj2.x + cur_x) * geo_scale_x,
                          (vProj2.y + cur_y) * geo_scale_y
                          );

            // Next clipped 3D vertex
            vaOff += 3u;
         }

         // if(b_debug_clip3d >= 3) trace "[>>] minnie::MinnieSetup::drawPathFillConcaveTransform3dClip: cur=("+cur_x+";"+cur_y+") geo_scale="+geo_scale+" vaProj="+vaProj.string2;

         // Clip 2D
         Path *pFB = updateAndGetPathFb();
         FloatArray *va = &tmpfa_clip2;
         va->empty();
         // trace "xxx vaProj="+vaProj+" pFB.points="+(pFB.points.getString2());
         Clip2D(vaProj, &pFB->points, pFB->b_closed, va);

         /* if(b_debug_clip3d >= 2) trace "xxx drawPathFillConcaveTransform3dClip: va="+va; */

         // (note) vertices remain unchanged, generates p.ia_fill
         if(!p->tesselateConcave(va, &tmpia_tesselate_concave))
         {
            Derrorprintf("[---] minnie::MinnieSetup::drawPathFillConcaveTransform3dClip: tesselateConcave() failed\n");
            return;
         }

         if(va->num_elements >= (3u*2u))
         {
            IntArray *ia = &p->ia_fill;

            const sU32 c32Mask = (cur_mask_idx >= 0) ? palette.getU32(cur_mask_idx) : 0u;

            sUI iaOff = 0u;
            /* sUI triIdx = 0u; */
            const sUI numTris = ia->num_elements / 3u;
            for(sUI loopTriIdx = 0u; loopTriIdx < numTris; loopTriIdx++)
            {
               Vector2f v1s;
               Vector2f v2s;
               Vector2f v3s;
               v1s.init(va->get(sUI(ia->get(iaOff+0u))*2u+0u),
                        va->get(sUI(ia->get(iaOff+0u))*2u+1u)
                        );
               v2s.init(va->get(sUI(ia->get(iaOff+1u))*2u+0u),
                        va->get(sUI(ia->get(iaOff+1u))*2u+1u)
                        );
               v3s.init(va->get(sUI(ia->get(iaOff+2u))*2u+0u),
                        va->get(sUI(ia->get(iaOff+2u))*2u+1u)
                        );

               /* if(b_debug_fill >= 2) */
               /*    c32 = palette.get( 1 + (triIdx & 3) ); */

               drawTri(&v1s, &v2s, &v3s, cur_c32_fill, c32Mask);

               // Next triangle
               iaOff += 3u;
               /* triIdx++; */
            }

         } // if #va >= 3

      } // if #points >= 3

   }

   // <method.png>
   void drawPathFillComplexTransform3dClip(Path *p) {
      if(b_debug_fill) { Dprintf("[dbg] minnie::MinnieSetup::drawPathFillComplexTransform3dClip: path_id=%u #points=%u pal_idx=%u (c32Fill=#%08x) cur_mask_idx=%d\n", p->path_id, p->points.num_elements/2u, cur_pal_idx, cur_c32_fill, cur_mask_idx); }

      cancelFixPolygonAAStroke();

      // Transform points from 2D to 3D
      FloatArray *vaPoints = &p->points;
      FloatArray *va3 = &tmpfa_va3;
      va3->empty();
      if(vaPoints->num_elements >= (3u*2u))
      {
         Vector4f v1;
         Vector4f v2;
         Vector4f v3;

         v1.init(vaPoints->get(0), vaPoints->get(1), 0, 1);
         v2.init(vaPoints->get(2), vaPoints->get(3), 0, 1);

         cur_mat_3d.mulv(&v1);
         cur_mat_3d.mulv(&v2);

         va3->add3(v1.x, v1.y, v1.z);
         va3->add3(v2.x, v2.y, v2.z);

         /* if(b_debug_fill >= 3) trace "xxx drawPathFillComplexTransform3dClip: v1="+v1+" cur_mat_3d="+cur_mat_3d; */
         /* if(b_debug_fill >= 3) trace "xxx drawPathFillComplexTransform3dClip: v1_3d="+v1; */

         sUI vaOff = 4u;
         while(vaOff < vaPoints->num_elements)
         {
            v3.init(vaPoints->get(vaOff+0u), vaPoints->get(vaOff+1u), 0.0f, 1.0f);
            cur_mat_3d.mulv(&v3);
            va3->add3(v3.x, v3.y, v3.z);

            // Next 2D point
            vaOff += 2u;
         }

         // Clip 3D points against near plane
         FloatArray *vaClip3 = &tmpfa_clip3;
         vaClip3->empty();
         /* if(b_debug_clip3d >= 3) trace "xxx drawPathFillComplexTransform3dClip: va3="+va3.string3; */
         Clip3DZNear(va3, 0.01f/*znear*/, vaClip3);
         /* if(b_debug_clip3d >= 3) trace "xxx drawPathFillConcaveTransform3dClip: vaClip3="+vaClip3.string3; */

         // Project to 2D
         FloatArray *vaProj = &tmpfa_proj2;
         vaProj->empty();
         vaOff = 0u;
         const sUI vaClip3NumVerts = vaClip3->num_elements / 3u;
         for(sUI loopVaClip3Idx = 0u; loopVaClip3Idx < vaClip3NumVerts; loopVaClip3Idx++)
         {
            Vector3f vProj;
            Vector2f vProj2;
            vProj.init(vaClip3->get(vaOff+0u),
                       vaClip3->get(vaOff+1u),
                       vaClip3->get(vaOff+2u)
                       );

            vProj.divzTo(&vProj2);
            // // trace "xxx va["+(vaOff/2)+"] = "+v3+" (xform) mat_2d="+cur_mat_2d;

            vaProj->add2( (vProj2.x + cur_x) * geo_scale_x,
                          (vProj2.y + cur_y) * geo_scale_y
                          );

            // Next clipped 3D vertex
            vaOff += 3u;
         }

         /* if(b_debug_clip3d >= 3) trace "xxx drawPathFillConcaveTransform3dClip: cur=("+cur_x+";"+cur_y+") geo_scale="+geo_scale+" vaProj="+vaProj.string2; */

         // Clip 2D
         Path *pFB = updateAndGetPathFb();
         FloatArray *va = &tmpfa_clip2;
         va->empty();
         // trace "xxx vaProj="+vaProj+" pFB.points="+(pFB.points.getString2());
         Clip2D(vaProj, &pFB->points, pFB->b_closed, va);

         /* if(b_debug_clip3d >= 2) trace "xxx drawPathFillConcaveTransform3dClip: va="+va; */

         // (note) iterates parent+sub paths, replaces p->points, generates p->ia_fill
         debug_num_swtess_paths++;
         if(!p->tesselateComplex(va/*in*/, va/*out*/, cur_fillrule_nonzero))
         {
            if(b_debug_tess) { Derrorprintf("[---] minnie::MinnieSetup::drawPathFillComplexTransform3dClip: tesselateComplex() failed\n"); }
            return;
         }

         if(va->num_elements >= (3u*2u))
         {
            IntArray *ia = &p->ia_fill;

            const sU32 c32Mask = (cur_mask_idx >= 0) ? palette.getU32(cur_mask_idx) : 0u;

            sUI iaOff = 0u;
            /* sUI triIdx = 0u; */
            const sUI numTris = ia->num_elements / 3u;
            for(sUI loopTriIdx = 0u; loopTriIdx < numTris; loopTriIdx++)
            {
               Vector2f v1s;
               Vector2f v2s;
               Vector2f v3s;
               v1s.init(va->get(sUI(ia->get(iaOff+0u))*2u+0u),
                        va->get(sUI(ia->get(iaOff+0u))*2u+1u)
                        );
               v2s.init(va->get(sUI(ia->get(iaOff+1u))*2u+0u),
                        va->get(sUI(ia->get(iaOff+1u))*2u+1u)
                        );
               v3s.init(va->get(sUI(ia->get(iaOff+2u))*2u+0u),
                        va->get(sUI(ia->get(iaOff+2u))*2u+1u)
                        );

               /* if(b_debug_fill >= 2) */
               /*    c32 = palette.get( 1 + (triIdx & 3) ); */

               drawTri(&v1s, &v2s, &v3s, cur_c32_fill, c32Mask);

               // Next triangle
               iaOff += 3u;
               /* triIdx++; */
            }

         } // if #va >= 3

      } // if #points >= 3

   }

   // <method.png>
   void drawPathLine(Path *p) {
      if(b_debug_fill) { Dprintf("[dbg] minnie::MinnieSetup::drawPathLine: path_id=%u #points=%u pal_idx=%u (c32=#%08x) cur_mask_idx=%d\n", p->path_id, p->points.num_elements, cur_pal_idx, cur_c32_stroke, cur_mask_idx); }

      cancelFixPolygonAAStroke();

      const FloatArray *va = &p->points;
      if(va->num_elements >= 4u)
      {
         /* if(b_debug_line >= 2) trace "[trc] drawPathLine: points="+va.string2; */
         sF32 lx = va->get(0) + cur_x;
         sF32 ly = va->get(1) + cur_y;
         lx *= geo_scale_x;
         ly *= geo_scale_y;
         sF32 firstX = lx;
         sF32 firstY = ly;
         sUI vaOff = 2u;
         const sUI numVertsM1 = (va->num_elements / 2u) - 1u;
         for(sUI loopVaIdx = 0u; loopVaIdx < numVertsM1; loopVaIdx++)
         {
            sF32 cx = va->get(vaOff+0u) + cur_x;
            sF32 cy = va->get(vaOff+1u) + cur_y;
            cx *= geo_scale_x;
            cy *= geo_scale_y;
            /* if(b_debug_line >= 2) */
            /*    trace "[trc] drawPathLine: l=("+lx+";"+ly+") c=("+cx+";"+cy+")"; */
            opLine(lx, ly, cx, cy);
            lx = cx;
            ly = cy;
            vaOff += 2u;
         }
         if(p->b_closed)
            opLine(lx, ly, firstX, firstY);
      }
   }

   // <method.png>
   void drawPathLineClip(Path *p, const Path *pClip) {
      if(b_debug_fill) { Dprintf("[dbg] minnie::MinnieSetup::drawPathLineClip: path_id=%u pal_idx=%u cur_mask_idx=%d\n", p->path_id, cur_pal_idx, cur_mask_idx); }

      cancelFixPolygonAAStroke();

      if(p->points.num_elements >= 4u)
      {
         FloatArray *vaPoints = &tmpfa_points2;
         translateAndScalePoints(&p->points, vaPoints/*out*/);

         FloatArray *vaClip = &tmpfa_clip2;
         Clip2D(vaPoints, &pClip->points, pClip->b_closed, vaClip);

         /* if(b_debug_line >= 2) trace "[trc] drawPathLineClip: points="+vaClip.string2; */
         sF32 lx = vaClip->get(0);
         sF32 ly = vaClip->get(1);
         sF32 firstX = lx;
         sF32 firstY = ly;
         sUI vaOff = 2u;
         const sUI vaClipNumVerts = (vaClip->num_elements / 2u) - 1u;
         for(sUI loopVaClipIdx = 0u; loopVaClipIdx < vaClipNumVerts; loopVaClipIdx++)
         {
            sF32 cx = vaClip->get(vaOff+0u);
            sF32 cy = vaClip->get(vaOff+1u);
            /* if(b_debug_line >= 2) */
            /*    trace "[trc] drawPathLineClip: l=("+lx+";"+ly+") c=("+cx+";"+cy+")"; */
            opLine(lx, ly, cx, cy);
            lx = cx;
            ly = cy;
            vaOff += 2u;
         }
         if(p->b_closed)
            opLine(lx, ly, firstX, firstY);
      }
   }

   // <method.png>
   void drawPathLineTransform2d(Path *p) {
      if(b_debug_fill) { Dprintf("[dbg] minnie::MinnieSetup::drawPathLineTransform2d: path_id=%u pal_idx=%u cur_mask_idx=%d\n", p->path_id, cur_pal_idx, cur_mask_idx); }

      cancelFixPolygonAAStroke();

      FloatArray *va = &p->points;
      /* if(b_debug_line >= 2) trace "[trc] drawPathLineTransform2d: points="+va.string2; */
      Vector2f vl;
      Vector2f vFirst;
      vl.init(va->get(0) + cur_x, va->get(1) + cur_y);
      /* if(b_debug_line >= 3) */
      /*    trace "[trc] drawPathLineTransform2d: vfirst raw="+vl; */
      cur_mat_2d.mulv(&vl);
      vl.mul2f(geo_scale_x, geo_scale_y);
      vFirst = vl;
      sUI vaOff = 2u;
      const sUI vaNumVertsM1 = (va->num_elements / 2u) - 1u;
      for(sUI loopVaIdx = 0u; loopVaIdx < vaNumVertsM1; loopVaIdx++)
      {
         Vector2f vc; vc.init(va->get(vaOff+0), va->get(vaOff+1));
         /* if(b_debug_line >= 3) */
         /*    trace "[trc] drawPathLineTransform2d: vc raw="+vc; */
         cur_mat_2d.mulv(&vc);
         vc.x = vc.x + cur_x;
         vc.y = vc.y + cur_y;
         vc.mul2f(geo_scale_x, geo_scale_y);
         /* if(b_debug_line >= 2) */
         /*    trace "[trc] drawPathLineTransform2d: l="+vl+" c="+vc; */
         opLine(vl.x, vl.y, vc.x, vc.y);
         vl = vc;
         vaOff += 2u;
      }
      if(p->b_closed)
      {
         /* if(b_debug_line >= 2) */
         /*    trace "[trc] drawPathLineTransform2d: close l="+vl+" first="+vFirst; */
         opLine(vl.x, vl.y, vFirst.x, vFirst.y);
      }
   }

   // <method.png>
   void drawPathLineTransform2dClip(Path *p, const Path *pClip) {
      if(b_debug_fill) { Dprintf("[dbg] minnie::MinnieSetup::drawPathLineTransform2dClip: path_id=%u pal_idx=%u cur_mask_idx=%d\n", p->path_id, cur_pal_idx, cur_mask_idx); }

      cancelFixPolygonAAStroke();

      FloatArray *vaPoints = &tmpfa_points2;
      transform2DAndTranslateAndScale(&p->points, vaPoints);

      FloatArray *vaClip = &tmpfa_clip2;
      Clip2D(vaPoints, &pClip->points, pClip->b_closed, vaClip/*out*/);

      /* if(b_debug_line >= 2) trace "[trc] drawPathLineTransform2dClip: vaClip="+vaClip.string2; */
      Vector2f vl;
      Vector2f vFirst;
      vl.init(vaClip->get(0), vaClip->get(1));
      /* if(b_debug_line >= 3) */
      /*    trace "[trc] drawPathLineTransform2dClip: vfirst raw="+vl; */
      vFirst = vl;
      sUI vaOff = 2u;
      const sUI vaClipNumVertsM1 = (vaClip->num_elements / 2u) - 1u;
      for(sUI loopVaIdx = 0u; loopVaIdx < vaClipNumVertsM1; loopVaIdx++)
      {
         Vector2f vc; vc.init(vaClip->get(vaOff+0u), vaClip->get(vaOff+1u));
         /* if(b_debug_line >= 3) */
         /*    trace "[trc] drawPathLineTransform2dClip: vc raw="+vc; */
         /* if(b_debug_line >= 2) */
         /*    trace "[trc] drawPathLineTransform2dClip: l="+vl+" c="+vc; */
         opLine(vl.x, vl.y, vc.x, vc.y);
         vl = vc;
         vaOff += 2u;
      }
      if(p->b_closed)
      {
         /* if(b_debug_line >= 2) */
         /*    trace "[trc] drawPathLineTransform2dClip: close l="+vl+" first="+vFirst; */
         opLine(vl.x, vl.y, vFirst.x, vFirst.y);
      }
   }

   // <method.png>
   void drawPathLineTransform3d(Path *p) {
      if(b_debug_fill) { Dprintf("[dbg] minnie::MinnieSetup::drawPathLineTransform3d: path_id=%u pal_idx=%u cur_mask_idx=%d\n", p->path_id, cur_pal_idx, cur_mask_idx); }

      cancelFixPolygonAAStroke();

      FloatArray *va = &p->points;
      /* if(b_debug_line >= 2) trace "[trc] drawPathLineTransform3d: points="+va.string2; */
      Vector4f vFirst;
      Vector2f vFirsts;
      Vector2f vls;
      vFirst.init(va->get(0) + cur_x, va->get(1) + cur_y, 0.0f, 1.0f);
      /* if(b_debug_line >= 3) */
      /*    trace "[trc] drawPathLineTransform3d: vfirst raw="+vFirst; */
      cur_mat_3d.mulv(&vFirst);
      vFirst.divzTo(&vFirsts);
      vFirsts.x = vFirsts.x + cur_x;
      vFirsts.y = vFirsts.y + cur_y;
      vFirsts.mul2f(geo_scale_x, geo_scale_y);
      vls = vFirsts;
      sUI vaOff = 2u;
      const sUI vaNumVertsM1 = (va->num_elements / 2u) - 1u;
      for(sUI loopVaIdx = 0u; loopVaIdx < vaNumVertsM1; loopVaIdx++)
      {
         Vector4f vc; vc.init(va->get(vaOff+0u), va->get(vaOff+1u), 0.0f, 1.0f);
         /* if(b_debug_line >= 3) */
         /*    trace "[trc] drawPathLineTransform3d: vc raw="+vc; */
         cur_mat_3d.mulv(&vc);
         Vector2f vcs;
         vc.divzTo(&vcs);
         vcs.x = vcs.x + cur_x;
         vcs.y = vcs.y + cur_y;
         vcs.mul2f(geo_scale_x, geo_scale_y);
         /* if(b_debug_line >= 2) */
         /*    trace "[trc] drawPathLineTransform3d: l="+vls+" c="+vcs; */
         opLine(vls.x, vls.y, vcs.x, vcs.y);
         vls = vcs;
         vaOff += 2u;
      }
      if(p->b_closed)
      {
         /* if(b_debug_line >= 2) */
         /*    trace "[trc] drawPathLineTransform3d: close l="+vls+" first="+vFirsts; */
         opLine(vls.x, vls.y, vFirsts.x, vFirsts.y);
      }
   }

   // <method.png>
   sBool isLineJoinBevelOrMiter(void) {
      const sUI curJoin = calcCurJoinCap() & 15u;
      return (MINNIE_LINEJOIN_BEVEL == curJoin) || (MINNIE_LINEJOIN_MITER == curJoin);
   }

   // <method.png>
   void exportLineStripPoints(const FloatArray *_va, sBool _bClosed) {
      // (note) when path is closed, last vertex may equal first vertex (=> skip it)
      // (todo) this is the case for regular paths but currently not for ellipses
      sUI vaNum = (_va->num_elements >> 1);
      if(_bClosed)
      {
         if(vaNum >= 2u)
         {
            if(sSI(round(_va->elements.f32[_va->num_elements-2u] * 16.0f)) == sSI(round(_va->elements.f32[0u] * 16.0f)) &&
               sSI(round(_va->elements.f32[_va->num_elements-1u] * 16.0f)) == sSI(round(_va->elements.f32[1u] * 16.0f))
               )
            {
               vaNum--;
            }
         }
      }
      const sUI vaWrap = (vaNum << 1);
      const sBool bBevelOrMiter = isLineJoinBevelOrMiter();
      sUI num = vaNum + sUI(bBevelOrMiter) + sUI(_bClosed);
      active_dl_num_verts += num;
      num = (num << 1);
      sUI vtxIdx = 0u;
      for(sUI idxOffM = 0u; idxOffM < num; idxOffM += 2u)
      {
         const sUI idxOff = (idxOffM >= vaWrap) ? (idxOffM - vaWrap) : idxOffM;
         const sF32 x = _va->elements.f32[idxOff + 0u];
         const sF32 y = _va->elements.f32[idxOff + 1u];
         Dexportprintfvv("[>>>] minnie::MinnieSetup::exportLineStripPoints: va[%u]=(%f;%f)\n", vtxIdx++, x, y);
#ifdef SHADERVG_GL_VERTEX_ID
#if MINNIE_EXPORT_VERTEX_16BIT
         Dexport_vb_i16(sSI(x * 4.0f));
         Dexport_vb_i16(sSI(y * 4.0f));
#else
         Dexport_vb_f32(x);
         Dexport_vb_f32(y);
#endif // MINNIE_EXPORT_VERTEX_16BIT
#else
         for(sU16 idx = 0u; idx < 6u; idx++)
         {
            Dexport_vb_i16(idx);
#if MINNIE_EXPORT_VERTEX_16BIT
            Dexport_vb_i16(sSI(x * 4.0f));
            Dexport_vb_i16(sSI(y * 4.0f));
#else
            Dexport_vb_f32(x);
            Dexport_vb_f32(y);
#endif // MINNIE_EXPORT_VERTEX_16BIT
         }
#endif // SHADERVG_GL_VERTEX_ID
      }
   }

   // <method.png>
   void exportLineStripPointsTranslateScale(const FloatArray *_va, sBool _bClosed) {
      // (note) when path is closed, last vertex may equal first vertex (=> skip it)
      // (todo) this is the case for regular paths but currently not for ellipses
      sUI vaNum = (_va->num_elements >> 1);
      if(_bClosed)
      {
         if(vaNum >= 2u)
         {
            if(sSI(round(_va->elements.f32[_va->num_elements-2u] * 16.0f)) == sSI(round(_va->elements.f32[0u] * 16.0f)) &&
               sSI(round(_va->elements.f32[_va->num_elements-1u] * 16.0f)) == sSI(round(_va->elements.f32[1u] * 16.0f))
               )
            {
               vaNum--;
            }
         }
      }
      const sUI vaWrap = (vaNum << 1);
      const sBool bBevelOrMiter = isLineJoinBevelOrMiter();
      sUI num = vaNum + sUI(bBevelOrMiter) + sUI(_bClosed);
      // Dprintf("[>>>] minnie::MinnieSetup::exportLineStripPointsTranslateScale: bClosed=%d bBevelOrMiter=%d vaNum=%u => num=%u\n", _bClosed, bBevelOrMiter, vaNum, num);
      active_dl_num_verts += num;
      num = (num << 1);
      sUI vtxIdx = 0u;
      for(sUI idxOffM = 0u; idxOffM < num; idxOffM += 2u)
      {
         const sUI idxOff = (idxOffM >= vaWrap) ? (idxOffM - vaWrap) : idxOffM;
         const sF32 x = (_va->elements.f32[idxOff + 0u] + cur_x) * geo_scale_x;
         const sF32 y = (_va->elements.f32[idxOff + 1u] + cur_y) * geo_scale_y;
         Dexportprintfvv("[>>>] minnie::MinnieSetup::exportLineStripPointsTranslateScale: va[%u]=(%f;%f)\n", vtxIdx++, x, y);

#ifdef SHADERVG_GL_VERTEX_ID
#if MINNIE_EXPORT_VERTEX_16BIT
         Dexport_vb_i16(sSI(x * 4.0f));
         Dexport_vb_i16(sSI(y * 4.0f));
#else
         Dexport_vb_f32(x);
         Dexport_vb_f32(y);
#endif // MINNIE_EXPORT_VERTEX_16BIT
#else
         for(sU16 idx = 0u; idx < 6u; idx++)
         {
            Dexport_vb_i16(idx);
#if MINNIE_EXPORT_VERTEX_16BIT
            Dexport_vb_i16(sSI(x * 4.0f));
            Dexport_vb_i16(sSI(y * 4.0f));
#else
            Dexport_vb_f32(x);
            Dexport_vb_f32(y);
#endif // MINNIE_EXPORT_VERTEX_16BIT
         }
#endif // SHADERVG_GL_VERTEX_ID
      }
   }

   // <method.png>
   void exportLineStripPointsPattern(const FloatArray *_va, sBool _bClosed) {
      // (note) when path is closed, last vertex may equal first vertex (=> skip it)
      // (todo) this is the case for regular paths but currently not for ellipses
      sUI vaNum = (_va->num_elements >> 1);
      if(_bClosed)
      {
         if(vaNum >= 2u)
         {
            if(sSI(round(_va->elements.f32[_va->num_elements-2u] * 16.0f)) == sSI(round(_va->elements.f32[0u] * 16.0f)) &&
               sSI(round(_va->elements.f32[_va->num_elements-1u] * 16.0f)) == sSI(round(_va->elements.f32[1u] * 16.0f))
               )
            {
               vaNum--;
            }
         }
      }
      const sUI vaWrap = (vaNum << 1);
      const sBool bBevelOrMiter = isLineJoinBevelOrMiter();
      const sUI numClosed = vaNum + sUI(_bClosed);
      sUI num = numClosed + sUI(bBevelOrMiter);
      active_dl_num_verts += num + 2u/*pattern line-cap*/;
      Dexportprintfvv("[>>>] minnie::MinnieSetup::exportLineStripPointsPattern: vaNum=%u num=%u #verts=%u\n", vaNum, num, active_dl_num_verts);
      num = (num << 1);
      sUI vtxIdx = 0u;
      sF32 lastX = 0.0f;
      sF32 lastY = 0.0f;
      sF32 patOff = 0.0f;
      sF32 pointLastX = 0.0f;
      sF32 pointLastY = 0.0f;
      sF32 pointLastXPrev = 0.0f;
      sF32 pointLastYPrev = 0.0f;
      sF32 pointPatOff = 0.0f;
      for(sUI idxOffM = 0u; idxOffM < num; idxOffM += 2u, vtxIdx++)
      {
         const sUI idxOff = (idxOffM >= vaWrap) ? (idxOffM - vaWrap) : idxOffM;
         const sF32 x = _va->elements.f32[idxOff + 0u];
         const sF32 y = _va->elements.f32[idxOff + 1u];
         if(vtxIdx > 0u)
         {
            sF32 dx = x - lastX;
            sF32 dy = y - lastY;
            sF32 d = sqrtf(dx*dx + dy*dy);
            patOff += d;
         }
         Dexportprintfvv("[>>>] minnie::MinnieSetup::exportLineStripPointsPattern: va[%u]=(%f;%f) patOff=%f\n", vtxIdx, x, y, patOff);

#ifdef SHADERVG_GL_VERTEX_ID
#if MINNIE_EXPORT_VERTEX_16BIT
         Dexport_vb_i16(sSI(x * 4.0f));
         Dexport_vb_i16(sSI(y * 4.0f));
         Dexport_vb_i16(sSI(patOff * 4.0f));
#else
         Dexport_vb_f32(x);
         Dexport_vb_f32(y);
         Dexport_vb_f32(patOff);
#endif // MINNIE_EXPORT_VERTEX_16BIT
#else
         for(sU16 idx = 0u; idx < 6u; idx++)
         {
            Dexport_vb_i16(idx);
#if MINNIE_EXPORT_VERTEX_16BIT
            Dexport_vb_i16(sSI(x * 4.0f));
            Dexport_vb_i16(sSI(y * 4.0f));
            Dexport_vb_i16(sSI(patOff * 4.0f));
#else
            Dexport_vb_f32(x);
            Dexport_vb_f32(y);
            Dexport_vb_f32(patOff);
#endif // MINNIE_EXPORT_VERTEX_16BIT
         }
#endif // SHADERVG_GL_VERTEX_ID

         lastX = x;
         lastY = y;
         /* /\* if(vtxIdx < numClosed) *\/ */
         if(vtxIdx < vaNum)
         {
            pointLastXPrev = pointLastX;
            pointLastYPrev = pointLastY;
            pointLastX = x;
            pointLastY = y;
            pointPatOff = patOff;
         }
      }
      // add 2 extra pattern line-cap vertices
      {
#if MINNIE_EXPORT_VERTEX_16BIT
         Dexport_vb_i16(sSI(pointLastX * 4.0f));
         Dexport_vb_i16(sSI(pointLastY * 4.0f));
         Dexport_vb_i16(sSI(pointPatOff * 4.0f));
#else
         Dexport_vb_f32(pointLastX);
         Dexport_vb_f32(pointLastY);
         Dexport_vb_f32(pointPatOff);
#endif // MINNIE_EXPORT_VERTEX_16BIT
         Dexportprintfvv("[>>>] minnie::MinnieSetup::exportLineStripPointsPattern<cap>: va[%u]=(%f;%f) patOff=%f\n", vtxIdx++, pointLastX, pointLastY, pointPatOff);
         const sF32 dx = (pointLastX - pointLastXPrev);
         const sF32 dy = (pointLastY - pointLastYPrev);
         const sF32 x = pointLastX + dx;
         const sF32 y = pointLastY + dy;
#ifdef SHADERVG_GL_VERTEX_ID
#if MINNIE_EXPORT_VERTEX_16BIT
         Dexport_vb_i16(sSI(x * 4.0f));
         Dexport_vb_i16(sSI(y * 4.0f));
         Dexport_vb_i16(sSI(pointPatOff * 4.0f));
#else
         Dexport_vb_f32(x);
         Dexport_vb_f32(y);
         Dexport_vb_f32(pointPatOff);
#endif // MINNIE_EXPORT_VERTEX_16BIT
#else
         for(sU16 idx = 0u; idx < 6u; idx++)
         {
            Dexport_vb_i16(idx);
#if MINNIE_EXPORT_VERTEX_16BIT
            Dexport_vb_i16(sSI(x * 4.0f));
            Dexport_vb_i16(sSI(y * 4.0f));
            Dexport_vb_i16(sSI(pointPatOff * 4.0f));
#else
            Dexport_vb_f32(x);
            Dexport_vb_f32(y);
            Dexport_vb_f32(pointPatOff);
#endif // MINNIE_EXPORT_VERTEX_16BIT
         }
#endif // SHADERVG_GL_VERTEX_ID
         Dexportprintfvv("[>>>] minnie::exportLineStripPointsPattern<cap>: va[%u]=(%f;%f) patOff=%f\n", vtxIdx, x, y, pointPatOff);
      }
   }

   // <method.png>
   void exportLineStripPointsTranslateScalePattern(const FloatArray *_va, sBool _bClosed) {
      // (note) when path is closed, last vertex may equal first vertex (=> skip it)
      // (todo) this is the case for regular paths but currently not for ellipses
      sUI vaNum = (_va->num_elements >> 1);
      if(_bClosed)
      {
         if(vaNum >= 2u)
         {
            if(sSI(round(_va->elements.f32[_va->num_elements-2u] * 16.0f)) == sSI(round(_va->elements.f32[0u] * 16.0f)) &&
               sSI(round(_va->elements.f32[_va->num_elements-1u] * 16.0f)) == sSI(round(_va->elements.f32[1u] * 16.0f))
               )
            {
               vaNum--;
            }
         }
      }
      const sUI vaWrap = (vaNum << 1);
      const sBool bBevelOrMiter = isLineJoinBevelOrMiter();
      const sUI numClosed = vaNum + sUI(_bClosed);
      sUI num = numClosed + sUI(bBevelOrMiter);
      // Dprintf("[>>>] minnie::MinnieSetup::exportLineStripPointsTranslateScalePattern: bClosed=%d bBevelOrMiter=%d vaNum=%u => num=%u\n", _bClosed, bBevelOrMiter, vaNum, num);
      active_dl_num_verts += num + 2u/*pattern line-cap*/;
      Dexportprintfvv("[>>>] minnie::MinnieSetup::exportLineStripPointsTranslateScalePattern: vaNum=%u numClosed=%u num=%u #verts=%u\n", vaNum, numClosed, num, active_dl_num_verts);
      num = (num << 1);
      sUI vtxIdx = 0u;
      sF32 lastX = 0.0f;
      sF32 lastY = 0.0f;
      sF32 patOff = 0.0f;
      sF32 pointLastX = 0.0f;
      sF32 pointLastY = 0.0f;
      sF32 pointLastXPrev = 0.0f;
      sF32 pointLastYPrev = 0.0f;
      sF32 pointPatOff = 0.0f;
      for(sUI idxOffM = 0u; idxOffM < num; idxOffM += 2u, vtxIdx++)
      {
         const sUI idxOff = (idxOffM >= vaWrap) ? (idxOffM - vaWrap) : idxOffM;
         const sF32 x = (_va->elements.f32[idxOff + 0u] + cur_x) * geo_scale_x;
         const sF32 y = (_va->elements.f32[idxOff + 1u] + cur_y) * geo_scale_y;
         if(idxOffM > 0u)
         {
            sF32 dx = x - lastX;
            sF32 dy = y - lastY;
            sF32 d = sqrtf(dx*dx + dy*dy);
            patOff += d;
         }
         Dexportprintfvv("[>>>] minnie::MinnieSetup::exportLineStripPointsTranslateScalePattern: va[%u]=(%f;%f) patOff=%f\n", vtxIdx, x, y, patOff);

#ifdef SHADERVG_GL_VERTEX_ID
#if MINNIE_EXPORT_VERTEX_16BIT
         Dexport_vb_i16(sSI(x * 4.0f));
         Dexport_vb_i16(sSI(y * 4.0f));
         Dexport_vb_i16(sSI(patOff * 4.0f));
#else
         Dexport_vb_f32(x);
         Dexport_vb_f32(y);
         Dexport_vb_f32(patOff);
#endif // MINNIE_EXPORT_VERTEX_16BIT
#else
         for(sU16 idx = 0u; idx < 6u; idx++)
         {
            Dexport_vb_i16(idx);
#if MINNIE_EXPORT_VERTEX_16BIT
            Dexport_vb_i16(sSI(x * 4.0f));
            Dexport_vb_i16(sSI(y * 4.0f));
            Dexport_vb_i16(sSI(patOff * 4.0f));
#else
            Dexport_vb_f32(x);
            Dexport_vb_f32(y);
            Dexport_vb_f32(patOff);
#endif // MINNIE_EXPORT_VERTEX_16BIT
         }
#endif // SHADERVG_GL_VERTEX_ID

         lastX = x;
         lastY = y;
         /* /\* if(vtxIdx < numClosed) *\/ */
         if(vtxIdx < vaNum)
         {
            pointLastXPrev = pointLastX;
            pointLastYPrev = pointLastY;
            pointLastX = x;
            pointLastY = y;
            pointPatOff = patOff;
         }
      }
      // add 2 extra pattern line-cap vertices
      {
#ifdef SHADERVG_GL_VERTEX_ID
#if MINNIE_EXPORT_VERTEX_16BIT
         Dexport_vb_i16(sSI(pointLastX * 4.0f));
         Dexport_vb_i16(sSI(pointLastY * 4.0f));
         Dexport_vb_i16(sSI(pointPatOff * 4.0f));
#else
         Dexport_vb_f32(pointLastX);
         Dexport_vb_f32(pointLastY);
         Dexport_vb_f32(pointPatOff);
#endif // MINNIE_EXPORT_VERTEX_16BIT
#else
         for(sU16 idx = 0u; idx < 6u; idx++)
         {
            Dexport_vb_i16(idx);
#if MINNIE_EXPORT_VERTEX_16BIT
            Dexport_vb_i16(sSI(pointLastX * 4.0f));
            Dexport_vb_i16(sSI(pointLastY * 4.0f));
            Dexport_vb_i16(sSI(pointPatOff * 4.0f));
#else
            Dexport_vb_f32(pointLastX);
            Dexport_vb_f32(pointLastY);
            Dexport_vb_f32(pointPatOff);
#endif // MINNIE_EXPORT_VERTEX_16BIT
         }
#endif // SHADERVG_GL_VERTEX_ID
         Dexportprintfvv("[>>>] minnie::MinnieSetup::exportLineStripPointsTranslateScalePattern<cap>: va[%u]=(%f;%f) patOff=%f\n", vtxIdx++, pointLastX, pointLastY, pointPatOff);
         const sF32 dx = (pointLastX - pointLastXPrev);
         const sF32 dy = (pointLastY - pointLastYPrev);
         const sF32 x = pointLastX + dx;
         const sF32 y = pointLastY + dy;
#ifdef SHADERVG_GL_VERTEX_ID
#if MINNIE_EXPORT_VERTEX_16BIT
         Dexport_vb_i16(sSI(x * 4.0f));
         Dexport_vb_i16(sSI(y * 4.0f));
         Dexport_vb_i16(sSI(pointPatOff * 4.0f));
#else
         Dexport_vb_f32(x);
         Dexport_vb_f32(y);
         Dexport_vb_f32(pointPatOff);
#endif // MINNIE_EXPORT_VERTEX_16BIT
#else
         for(sU16 idx = 0u; idx < 6u; idx++)
         {
            Dexport_vb_i16(idx);
#if MINNIE_EXPORT_VERTEX_16BIT
            Dexport_vb_i16(sSI(x * 4.0f));
            Dexport_vb_i16(sSI(y * 4.0f));
            Dexport_vb_i16(sSI(pointPatOff * 4.0f));
#else
            Dexport_vb_f32(x);
            Dexport_vb_f32(y);
            Dexport_vb_f32(pointPatOff);
#endif // MINNIE_EXPORT_VERTEX_16BIT
         }
#endif // SHADERVG_GL_VERTEX_ID
         Dexportprintfvv("[>>>] minnie::MinnieSetup::exportLineStripPointsTranslateScalePattern<cap>: va[%u]=(%f;%f) patOff=%f\n", vtxIdx, x, y, pointPatOff);
      }
   }

   // <method.png>
   void drawPathLineStrip(Path *p) {
      if(b_debug_line_strip) { Dprintf("[dbg] minnie::MinnieSetup::drawPathLineStrip: path_id=%u #points=%u pal_idx=%u (c32Stroke=#%08x) cur_mask_idx=%d\n", p->path_id, p->points.num_elements/2u, cur_pal_idx, cur_c32_stroke, cur_mask_idx); }

      fixPolygonAAStroke(p);

      if(0u == cur_linepattern_len)
         exportLineStripPointsTranslateScale(&p->points, p->b_closed);
      else
         exportLineStripPointsTranslateScalePattern(&p->points, p->b_closed);
   }

   // <method.png>
   void drawPathExtrudeShape(Path *p) {
      if(b_debug_extrude) { Dprintf("[dbg] minnie::MinnieSetup::drawPathExtrudeShape: path_id=%u #points=%u pal_idx=%u (c32Stroke=#%08x) cur_mask_idx=%d\n", p->path_id, p->points.num_elements/2u, cur_pal_idx, cur_c32_stroke, cur_mask_idx); }

      // Dprintf("xxx drawPathExtrudeShape: cur_stroke_w=%f stroke_w_line_join_threshold=%f\n", cur_stroke_w, stroke_w_line_join_threshold);

      fixPolygonAAStroke(p);

      const sUI curJoinCap = calcCurJoinCap();
      p->extrudeShape(&p->points, cur_stroke_w, curJoinCap, cur_num_seg/*roundNumSeg*/, cur_miter_limit);

      const sU32 c32Mask = (cur_mask_idx >= 0) ? palette.getU32(cur_mask_idx) : 0u;

      Vector2f v1;
      Vector2f v2;
      Vector2f v3;
      FloatArray *va = &p->va_extrude;
      IntArray *ia = &p->ia_extrude;
      if(b_debug_extrude) { Dprintf("[dbg] minnie::MinnieSetup::drawPathExtrudeShape: va_extrude.num_elements=%u ia_extrude.num_elements=%u\n", va->num_elements, ia->num_elements); }
      sUI idxOff = 0u;
      /* sUI triIdx = 0u;  // debug color */
      while(idxOff < ia->num_elements)
      {
         sUI vaOff1 = sUI(ia->get(idxOff+0u))*2u;
         sUI vaOff2 = sUI(ia->get(idxOff+1u))*2u;
         sUI vaOff3 = sUI(ia->get(idxOff+2u))*2u;
         v1.init(va->get(vaOff1+0u) + cur_x, va->get(vaOff1+1u) + cur_y);
         v2.init(va->get(vaOff2+0u) + cur_x, va->get(vaOff2+1u) + cur_y);
         v3.init(va->get(vaOff3+0u) + cur_x, va->get(vaOff3+1u) + cur_y);
         v1.mul2f(geo_scale_x, geo_scale_y);
         v2.mul2f(geo_scale_x, geo_scale_y);
         v3.mul2f(geo_scale_x, geo_scale_y);
         /* if(b_debug_extrude >= 2) */
         /*    c32 = palette.get( (1 + triIdx) & 7 ); */

         drawTri(&v1, &v2, &v3, cur_c32_stroke, c32Mask);

         idxOff += 3u;
         /* triIdx++;  // debugColor */
      }
   }

   // <method.png>
   void drawPathLineStripClipPre(Path *p, const Path *pClip) {
      if(b_debug_line_strip) { Dprintf("[dbg] minnie::MinnieSetup::drawPathLineStripClipPre: path_id=%u #points=%u pal_idx=%u (c32Stroke=#%08x) cur_mask_idx=%d\n", p->path_id, p->points.num_elements/2u, cur_pal_idx, cur_c32_stroke, cur_mask_idx); }

      if(NULL != vb_export_ofs)
      {
         fixPolygonAAStroke(p);  // (note) assumes that fill area was clipped against same path

         FloatArray *vaPoints = &tmpfa_points2;
         translateAndScalePoints(&p->points, vaPoints/*out*/);

         FloatArray *vaOut = &tmpfa_clip2;
         Clip2D(vaPoints, &pClip->points, pClip->b_closed, vaOut);

         if(0u == cur_linepattern_len)
            exportLineStripPoints(vaOut, p->b_closed);
         else
            exportLineStripPointsPattern(vaOut, p->b_closed);
      }
   }

   // <method.png>
   void drawPathExtrudeShapeClipPre(Path *p, const Path *pClip) {
      if(b_debug_extrude) { Dprintf("[dbg] minnie::MinnieSetup::drawPathExtrudeShapeClipPre: path_id=%u #points=%u pal_idx=%u (c32Stroke=#%08x) cur_mask_idx=%d\n", p->path_id, p->points.num_elements/2u, cur_pal_idx, cur_c32_stroke, cur_mask_idx); }

      fixPolygonAAStroke(p);  // (note) assumes that fill area was clipped against same path

      FloatArray *vaPoints = &tmpfa_points2;
      translateAndScalePoints(&p->points, vaPoints/*out*/);

      FloatArray *vaOut = &tmpfa_clip2;
      Clip2D(vaPoints, &pClip->points, pClip->b_closed, vaOut);

      const sUI curJoinCap = calcCurJoinCap();
      p->extrudeShape(vaOut, cur_stroke_w, curJoinCap, cur_num_seg/*roundNumSeg*/, cur_miter_limit);

      const sU32 c32Mask = (cur_mask_idx >= 0) ? palette.getU32(cur_mask_idx) : 0u;

      Vector2f v1;
      Vector2f v2;
      Vector2f v3;
      FloatArray *va = &p->va_extrude;
      IntArray *ia = &p->ia_extrude;
      // Dprintf("[>>>] minnie::MinnieSetup::drawPathExtrudeShapeClipPre: va->num_elements=%u ia->num_elements=%u\n", va->num_elements, ia->num_elements);
      sUI idxOff = 0u;
      /* sUI triIdx = 0u;  // debug color */
      while(idxOff < ia->num_elements)
      {
         sUI vaOff1 = sUI(ia->get(idxOff+0))*2u;
         sUI vaOff2 = sUI(ia->get(idxOff+1))*2u;
         sUI vaOff3 = sUI(ia->get(idxOff+2))*2u;
         v1.init(va->get(vaOff1+0u), va->get(vaOff1+1u));
         v2.init(va->get(vaOff2+0u), va->get(vaOff2+1u));
         v3.init(va->get(vaOff3+0u), va->get(vaOff3+1u));
         /* if(b_debug_extrude >= 2) */
         /*    c32 = palette.get( (1 + triIdx) & 7 ); */

         drawTri(&v1, &v2, &v3, cur_c32_stroke, c32Mask);

         idxOff += 3u;
         /* triIdx++;  // debugColor */
      }
   }

   // <method.png>
   void drawPathExtrudeShapeClip(Path *p, const Path *pClip) {
      if(b_debug_extrude) { Dprintf("[dbg] minnie::MinnieSetup::drawPathExtrudeShapeClip: path_id=%u #points=%u pal_idx=%u (c32Stroke=#%08x) cur_mask_idx=%d\n", p->path_id, p->points.num_elements/2u, cur_pal_idx, cur_c32_stroke, cur_mask_idx); }

      cancelFixPolygonAAStroke();

      IntArray *ia = &tmpia_clip2;
      ia->empty();

      FloatArray *vaPoints = &tmpfa_points2;
      translateAndScalePoints(&p->points, vaPoints/*out*/);

      // Dprintf("[>>>] minnie::MinnieSetup::drawPathExtrudeShapeClip: vaPoints->num_elements=%u\n", vaPoints->num_elements);

      const sUI curJoinCap = calcCurJoinCap();
      p->extrudeShape(vaPoints, cur_stroke_w, curJoinCap, cur_num_seg/*roundNumSeg*/, cur_miter_limit);

      // Dprintf("[>>>] minnie::MinnieSetup::drawPathExtrudeShapeClip: ia_extrude.num_elements=%u\n", p->ia_extrude.num_elements);
      // Dprintf("[>>>] minnie::MinnieSetup::drawPathExtrudeShapeClip: _vaClip->num_elements=%u\n", _vaClip->num_elements);

      // (note) appends helper indices/vertices to p.va_extrude
      ClipIndexedTris2D(&p->va_extrude, &p->ia_extrude, &pClip->points, pClip->b_closed, ia/*out*/);

      // Dprintf("[>>>] minnie::MinnieSetup::drawPathExtrudeShapeClip: ia->num_elements=%u\n", ia->num_elements);

      drawPathIndexedTris2D(&p->va_extrude, ia, cur_c32_stroke);
   }

   // <method.png>
   void drawPathLineStripTransform2d(Path *p) {
      if(b_debug_line_strip) { Dprintf("[dbg] minnie::MinnieSetup::drawPathLineStripTransform2d: path_id=%u #points=%u pal_idx=%u (c32Stroke=#%08x) cur_mask_idx=%d\n", p->path_id, p->points.num_elements/2u, cur_pal_idx, cur_c32_stroke, cur_mask_idx); }

      if(NULL != vb_export_ofs)
      {
         fixPolygonAAStroke(p);

         FloatArray *vaPoints = &tmpfa_points2;
         transform2DAndTranslateAndScale(&p->points, vaPoints);

         if(0u == cur_linepattern_len)
            exportLineStripPoints(vaPoints, p->b_closed);
         else
            exportLineStripPointsPattern(vaPoints, p->b_closed);
      }
   }

   // <method.png>
   void drawPathExtrudeShapeTransform2d(Path *p) {
      if(b_debug_extrude) { Dprintf("[dbg] minnie::MinnieSetup::drawPathExtrudeShapeTransform2d: path_id=%u pal_idx=%u (c32Stroke=#%08x) cur_mask_idx=%d\n", p->path_id, cur_pal_idx, cur_c32_stroke, cur_mask_idx); }

      fixPolygonAAStroke(p);

      const sUI curJoinCap = calcCurJoinCap();
      p->extrudeShape(&p->points, cur_stroke_w, curJoinCap, cur_num_seg/*roundNumSeg*/, cur_miter_limit);

      const sU32 c32Mask = (cur_mask_idx >= 0) ? palette.getU32(cur_mask_idx) : 0u;

      Vector2f v1;
      Vector2f v2;
      Vector2f v3;
      FloatArray *va = &p->va_extrude;
      IntArray *ia = &p->ia_extrude;
      sUI idxOff = 0u;
      /* sUI triIdx = 0u;  // debug color */
      while(idxOff < ia->num_elements)
      {
         sUI vaOff1 = sUI(ia->get(idxOff+0u))*2u;
         sUI vaOff2 = sUI(ia->get(idxOff+1u))*2u;
         sUI vaOff3 = sUI(ia->get(idxOff+2u))*2u;
         v1.init(va->get(vaOff1+0u), va->get(vaOff1+1u));
         v2.init(va->get(vaOff2+0u), va->get(vaOff2+1u));
         v3.init(va->get(vaOff3+0u), va->get(vaOff3+1u));
         cur_mat_2d.mulv(&v1);
         cur_mat_2d.mulv(&v2);
         cur_mat_2d.mulv(&v3);
         v1.x = v1.x + cur_x;
         v1.y = v1.y + cur_y;
         v2.x = v2.x + cur_x;
         v2.y = v2.y + cur_y;
         v3.x = v3.x + cur_x;
         v3.y = v3.y + cur_y;
         v1.mul2f(geo_scale_x, geo_scale_y);
         v2.mul2f(geo_scale_x, geo_scale_y);
         v3.mul2f(geo_scale_x, geo_scale_y);

         /* if(b_debug_extrude >= 2) */
         /*    c32 = palette.get( (1 + triIdx) & 7 ); */

         drawTri(&v1, &v2, &v3, cur_c32_stroke, c32Mask);

         idxOff += 3u;
         /* triIdx++;  // debugColor */
      }
   }

   // <method.png>
   void drawPathLineStripTransform2dClipPre(Path *p, const Path *pClip) {
      if(b_debug_line_strip) { Dprintf("[dbg] minnie::MinnieSetup::drawPathLineStripTransform2dClipPre: path_id=%u #points=%u pal_idx=%u (c32Stroke=#%08x) cur_mask_idx=%d\n", p->path_id, p->points.num_elements/2u, cur_pal_idx, cur_c32_stroke, cur_mask_idx); }

      if(NULL != vb_export_ofs)
      {
         fixPolygonAAStroke(p);  // (note) assumes that fill area was clipped against same path

         FloatArray *vaPoints = &tmpfa_points2;
         transform2DAndTranslateAndScale(&p->points, vaPoints);

         FloatArray *vaClip = &tmpfa_clip2;
         Clip2D(vaPoints, &pClip->points, pClip->b_closed, vaClip/*out*/);

         if(0u == cur_linepattern_len)
            exportLineStripPoints(vaClip, p->b_closed);
         else
            exportLineStripPointsPattern(vaClip, p->b_closed);
      }
   }

   // <method.png>
   void drawPathExtrudeShapeTransform2dClipPre(Path *p, const Path *pClip) {
      if(b_debug_extrude) { Dprintf("[dbg] minnie::MinnieSetup::drawPathExtrudeShapeTransform2dClipPre: path_id=%u pal_idx=%u (c32Stroke=#%08x) cur_mask_idx=%d\n", p->path_id, cur_pal_idx, cur_c32_stroke, cur_mask_idx); }

      fixPolygonAAStroke(p);  // (note) assumes that fill area was clipped against same path

      FloatArray *vaPoints = &tmpfa_points2;
      transform2DAndTranslateAndScale(&p->points, vaPoints);

      FloatArray *vaClip = &tmpfa_clip2;
      Clip2D(vaPoints, &pClip->points, pClip->b_closed, vaClip/*out*/);

      const sUI curJoinCap = calcCurJoinCap();
      p->extrudeShape(vaClip, cur_stroke_w, curJoinCap, cur_num_seg/*roundNumSeg*/, cur_miter_limit);

      const sU32 c32Mask = (cur_mask_idx >= 0) ? palette.getU32(cur_mask_idx) : 0u;

      Vector2f v1;
      Vector2f v2;
      Vector2f v3;
      FloatArray *va = &p->va_extrude;
      const IntArray *ia = &p->ia_extrude;
      sUI idxOff = 0u;
      /* sUI triIdx = 0u;  // debug color */
      while(idxOff < ia->num_elements)
      {
         sUI vaOff1 = sUI(ia->get(idxOff+0u))*2u;
         sUI vaOff2 = sUI(ia->get(idxOff+1u))*2u;
         sUI vaOff3 = sUI(ia->get(idxOff+2u))*2u;
         v1.init(va->get(vaOff1+0u), va->get(vaOff1+1u));
         v2.init(va->get(vaOff2+0u), va->get(vaOff2+1u));
         v3.init(va->get(vaOff3+0u), va->get(vaOff3+1u));

         /* if(b_debug_extrude >= 2) */
         /*    c32 = palette.get( (1 + triIdx) & 7 ); */

         drawTri(&v1, &v2, &v3, cur_c32_stroke, c32Mask);

         idxOff += 3u;
         /* triIdx++;  // debugColor */
      }
   }

   // <method.png>
   void drawPathExtrudeShapeTransform2dClip(Path *p, const Path *pClip) {
      if(b_debug_extrude) { Dprintf("[dbg] minnie::MinnieSetup::drawPathExtrudeShapeTransform2dClip: path_id=%u pal_idx=%u (c32Stroke=#%08x) cur_mask_idx=%d\n", p->path_id, cur_pal_idx, cur_c32_stroke, cur_mask_idx); }

      cancelFixPolygonAAStroke();

      // Create va_extrude / ia_extrude
      const sUI curJoinCap = calcCurJoinCap();
      p->extrudeShape(&p->points, cur_stroke_w, curJoinCap, cur_num_seg/*roundNumSeg*/, cur_miter_limit);

      // Transform points from 2D to 3D
      FloatArray *va = &p->va_extrude;
      const IntArray *iaIn = &p->ia_extrude;

      // (note) appends helper vertices to 'va'
      IntArray *ia = &tmpia_clip2;
      ClipIndexedTris2D(va, iaIn, &pClip->points, pClip->b_closed, ia/*out*/);

      const sU32 c32Mask = (cur_mask_idx >= 0) ? palette.getU32(cur_mask_idx) : 0u;

      Vector2f v1s;
      Vector2f v2s;
      Vector2f v3s;
      sUI idxOff = 0u;
      /* sUI triIdx = 0u;  // debug color */
      while(idxOff < ia->num_elements)
      {
         sUI vaOff1 = sUI(ia->get(idxOff+0u))*2u;
         sUI vaOff2 = sUI(ia->get(idxOff+1u))*2u;
         sUI vaOff3 = sUI(ia->get(idxOff+2u))*2u;
         v1s.init(va->get(vaOff1+0u), va->get(vaOff1+1u));
         v2s.init(va->get(vaOff2+0u), va->get(vaOff2+1u));
         v3s.init(va->get(vaOff3+0u), va->get(vaOff3+1u));

         /* if(b_debug_extrude >= 2) */
         /*    c32 = palette.get( (1 + triIdx) & 7 ); */

         drawTri(&v1s, &v2s, &v3s, cur_c32_stroke, c32Mask);

         idxOff += 3u;
         /* triIdx++;  // debugColor */
      }
   }

   // <method.png>
   void drawPathExtrudeShapeTransform3d(Path *p) {
      if(b_debug_extrude) { Dprintf("[dbg] minnie::MinnieSetup::drawPathExtrudeShapeTransform3d: path_id=%u pal_idx=%u (c32Stroke=#%08x) cur_mask_idx=%d\n", p->path_id, cur_pal_idx, cur_c32_stroke, cur_mask_idx); }

      cancelFixPolygonAAStroke();

      const sUI curJoinCap = calcCurJoinCap();
      p->extrudeShape(&p->points, cur_stroke_w, curJoinCap, cur_num_seg/*roundNumSeg*/, cur_miter_limit);

      const sU32 c32Mask = (cur_mask_idx >= 0) ? palette.getU32(cur_mask_idx) : 0u;

      Vector4f v1;
      Vector4f v2;
      Vector4f v3;
      Vector2f v1s;
      Vector2f v2s;
      Vector2f v3s;
      FloatArray *va = &p->va_extrude;
      IntArray *ia = &p->ia_extrude;
      sUI idxOff = 0u;
      /* sUI triIdx = 0u;  // debug color */
      while(idxOff < ia->num_elements)
      {
         sUI vaOff1 = sUI(ia->get(idxOff+0u))*2u;
         sUI vaOff2 = sUI(ia->get(idxOff+1u))*2u;
         sUI vaOff3 = sUI(ia->get(idxOff+2u))*2u;
         v1.init(va->get(vaOff1+0u), va->get(vaOff1+1u), 0.0f, 1.0f);
         v2.init(va->get(vaOff2+0u), va->get(vaOff2+1u), 0.0f, 1.0f);
         v3.init(va->get(vaOff3+0u), va->get(vaOff3+1u), 0.0f, 1.0f);
         cur_mat_3d.mulv(&v1);
         cur_mat_3d.mulv(&v2);
         cur_mat_3d.mulv(&v3);

         v1.divzTo(&v1s);
         v2.divzTo(&v2s);
         v3.divzTo(&v3s);

         v1s.x = v1s.x + cur_x;
         v2s.x = v2s.x + cur_x;
         v3s.x = v3s.x + cur_x;

         v1s.y = v1s.y + cur_y;
         v2s.y = v2s.y + cur_y;
         v3s.y = v3s.y + cur_y;

         v1s.mul2f(geo_scale_x, geo_scale_y);
         v2s.mul2f(geo_scale_x, geo_scale_y);
         v3s.mul2f(geo_scale_x, geo_scale_y);

         /* if(b_debug_extrude >= 2) */
         /*    c32 = palette.get( (1 + triIdx) & 7 ); */

         drawTri(&v1s, &v2s, &v3s, cur_c32_stroke, c32Mask);

         idxOff += 3u;
         /* triIdx++;  // debugColor */
      }
   }

   // <method.png>
   void drawPathExtrudeShapeTransform3dClip(Path *p) {
      if(b_debug_extrude) { Dprintf("[dbg] minnie::MinnieSetup::drawPathExtrudeShapeTransform3dClip: path_id=%u pal_idx=%u (c32Stroke=#%08x) cur_mask_idx=%d\n", p->path_id, cur_pal_idx, cur_c32_stroke, cur_mask_idx); }

      cancelFixPolygonAAStroke();

      // Create va_extrude / ia_extrude
      const sUI curJoinCap = calcCurJoinCap();
      p->extrudeShape(&p->points, cur_stroke_w, curJoinCap, cur_num_seg/*roundNumSeg*/, cur_miter_limit);

      // Transform points from 2D to 3D
      FloatArray *vaPoints = &p->va_extrude;
      IntArray *iaPoints = &p->ia_extrude;
      FloatArray *va3 = &tmpfa_va3;
      va3->empty();
      sUI vaOff;
      Vector4f v;
      if(vaPoints->num_elements >= (3u*2u))
      {
         vaOff = 0u;
         while(vaOff < vaPoints->num_elements)
         {
            v.init(vaPoints->get(vaOff+0u),
                   vaPoints->get(vaOff+1u),
                   0.0f,
                   1.0f
                   );

            cur_mat_3d.mulv(&v);
            va3->add3(v.x, v.y, v.z);

            /* if(b_debug_fill >= 3) trace "[>>>] minnie::MinnieSetup::drawPathExtrudeShapeTransform3dClip: v="+v+" cur_mat_3d="+cur_mat_3d; */
            /* if(b_debug_fill >= 3) trace "[>>>] minnie::MinnieSetup::drawPathExtrudeShapeTransform3dClip: v_3d="+v; */

            // Next 2D point
            vaOff += 2u;
         }

         // Clip 3D points against near plane
         //  (note) appends intersection vertices to 'va3'
         IntArray *iaClip3 = &tmpia_clip3;
         iaClip3->empty();
         ClipIndexedTris3DZNear(va3, iaPoints, 0.01f/*znear*/, iaClip3);

         // Project to 2D
         FloatArray *vaProj = &tmpfa_proj2;
         vaProj->empty();
         vaOff = 0u;
         const sUI va3NumVerts = va3->num_elements / 3u;
         for(sUI loopVa3Idx = 0u; loopVa3Idx < va3NumVerts; loopVa3Idx++)
         {
            Vector3f vProj;
            Vector2f vProj2;
            vProj.init(va3->get(vaOff+0u),
                       va3->get(vaOff+1u),
                       va3->get(vaOff+2u)
                       );

            vProj.divzTo(&vProj2);
            // // trace "xxx va["+(vaOff/2)+"] = "+v3+" (xform) mat_2d="+cur_mat_2d;

            vaProj->add2( (vProj2.x + cur_x) * geo_scale_x,
                          (vProj2.y + cur_y) * geo_scale_y
                          );

            // Next clipped 3D vertex
            vaOff += 3u;
         }

         // (note) appends helper vertices to 'vaProj'
         IntArray *ia = &tmpia_clip2;
         ia->empty();
         Path *pFB = updateAndGetPathFb();
         ClipIndexedTris2D(vaProj, iaClip3, &pFB->points, pFB->b_closed, ia/*out*/);

         const sU32 c32Mask = (cur_mask_idx >= 0) ? palette.getU32(cur_mask_idx) : 0;

         Vector2f v1s;
         Vector2f v2s;
         Vector2f v3s;
         sUI idxOff = 0u;
         /* sUI triIdx = 0u;  // debug color */
         while(idxOff < ia->num_elements)
         {
            sUI vaOff1 = sUI(ia->get(idxOff+0))*2u;
            sUI vaOff2 = sUI(ia->get(idxOff+1))*2u;
            sUI vaOff3 = sUI(ia->get(idxOff+2))*2u;
            v1s.init(vaProj->get(vaOff1+0u), vaProj->get(vaOff1+1u));
            v2s.init(vaProj->get(vaOff2+0u), vaProj->get(vaOff2+1u));
            v3s.init(vaProj->get(vaOff3+0u), vaProj->get(vaOff3+1u));

            /* if(b_debug_extrude >= 2) */
            /*    c32 = palette.get( (1 + triIdx) & 7 ); */

            drawTri(&v1s, &v2s, &v3s, cur_c32_stroke, c32Mask);

            idxOff += 3u;
            /* triIdx++;  // debugColor */
         }
      }
   }

   // <method.png>
   void drawPath(Path *p, sSI mode, const sUI _forcedPathTypeOr0, sBool _bMultiPathHWPolygon) {
      Dpathprintf("[dbg] minnie::MinnieSetup::drawPath: mode=%d p->path_id=%u p->type=%u #points=%u cur_stroke_w=%f bMultiPathHWPolygon=%d\n", mode, p->path_id, p->type, p->points.num_elements/2u, cur_stroke_w, _bMultiPathHWPolygon);

      if(p->points.num_elements >= (2u*2u))
      {
         if(!_bMultiPathHWPolygon)
         {
            // Start or continue draw-triangles op
#if MINNIE_EXPORT_TRIS_EDGEAA
            // Dprintf("[>>>] minnie::MinnieSetup::drawPath: b_edge_aa=%d\n", b_edge_aa);
            if(b_edge_aa)
            {
               // edgeAA
               edgeAABeginPath();

               (void)beginDrawListOpTriEdgeAA();
            }
            else
#endif // MINNIE_EXPORT_TRIS_EDGEAA
            {
               // MSAA / noAA
               (void)beginDrawListOpTriFlat();
            }
         }

         const sUI pathType = (0u != _forcedPathTypeOr0) ? _forcedPathTypeOr0 : p->type;

         // Dprintf("[>>>] minnie::MinnieSetup::drawPath: pathType=%u (forced=%u) mode=%u cur_stroke_w=%f\n", pathType, _forcedPathTypeOr0, mode, cur_stroke_w);

         switch(mode)
         {
            case 0:
               // no transform
               if(0.0f == cur_stroke_w)
               {
                  // fill
                  if(MINNIE_PATH_TYPE_COMPLEX == pathType)
                  {
                     if(b_render_fill_complex)
                     {
                        if(NULL != cur_clip2d_path)
                        {
                           if(b_cur_clip2d_pre)
                           {
                              drawPathFillComplexClipPre(p, cur_clip2d_path, _bMultiPathHWPolygon);
                           }
                           else
                           {
                              if(!_bMultiPathHWPolygon)
                              {
                                 drawPathFillComplexClip(p, cur_clip2d_path);
                              }
                              else
                              {
                                 // (todo) implement me
                                 Derrorprintf("[---] minnie::MinnieSetup::drawPath: drawPathFillComplexClip() not supported for HW polygons\n");
                              }
                           }
                        }
                        else
                        {
                           drawPathFillComplex(p, _bMultiPathHWPolygon);
                        }
                     }
                  }
                  else if(MINNIE_PATH_TYPE_CONCAVE == pathType)
                  {
                     if(b_render_fill_concave)
                     {
                        if(NULL != cur_clip2d_path)
                        {
                           if(b_cur_clip2d_pre)
                           {
                              if( !(b_tesselate_concave || b_edge_aa) )
                              {
                                 // Start draw-concave op
                                 (void)beginDrawListOpPolygon(p);
                              }

                              drawPathFillConcaveClipPre(p, cur_clip2d_path);
                           }
                           else
                           {
                              drawPathFillConcaveClip(p, cur_clip2d_path);
                           }
                        }
                        else
                        {
                           // Dprintf("[>>>] minnie::MinnieSetup::drawPath: b_tesselate_concave=%d b_edge_aa=%d\n", b_tesselate_concave, b_edge_aa);
                           if( !(b_tesselate_concave || b_edge_aa) )
                           {
                              // Start draw-concave op
                              (void)beginDrawListOpPolygon(p);
                           }
                           drawPathFillConcave(p);
                        }
                     }
                  }
                  else
                  {  // MINNIE_PATH_TYPE CONVEX
                     if(NULL != cur_clip2d_path)
                     {
                        drawPathFillConvexClip(p, cur_clip2d_path);  // (note) same for pre/post clip
                     }
                     else
                     {
                        drawPathFillConvex(p);
                     }
                  }
               }
               else if(b_render_strokes)
               {
                  if(p->b_closed)
                  {
                     debug_num_stroke_closed_paths++;
                     debug_num_stroke_closed_path_points += (p->points.num_elements >> 1);
                  }
                  else
                  {
                     debug_num_stroke_open_paths++;
                     debug_num_stroke_open_path_points += (p->points.num_elements >> 1);
                  }

                  if(b_allow_line_opt && cur_stroke_w <= 0.25f)
                  {
                     if(NULL != cur_clip2d_path)
                        drawPathLineClip(p, cur_clip2d_path);
                     else
                        drawPathLine(p);
                  }
                  else
                  {
                     if(NULL != cur_clip2d_path)
                     {
                        if(b_cur_clip2d_pre)
                        {
                           if(cur_stroke_w < stroke_w_line_strip_threshold)
                           {
                              (void)beginDrawListOpLineStrip(p->b_closed);
                              drawPathLineStripClipPre(p, cur_clip2d_path);
                           }
                           else
                           {
                              drawPathExtrudeShapeClipPre(p, cur_clip2d_path);
                           }
                        }
                        else
                        {
                           drawPathExtrudeShapeClip(p, cur_clip2d_path);
                        }
                     }
                     else
                     {
                        if(cur_stroke_w < stroke_w_line_strip_threshold)
                        {
                           (void)beginDrawListOpLineStrip(p->b_closed);
                           drawPathLineStrip(p);
                           // // // finishActiveDrawListOp();
                        }
                        else
                        {
                           drawPathExtrudeShape(p);
                        }
                     }
                  }
               }
               break;

            case 1:
               // transform 2d
               if(0.0f == cur_stroke_w)
               {
                  // fill
                  if(MINNIE_PATH_TYPE_COMPLEX == pathType)
                  {
                     if(b_render_fill_complex)
                     {
                        if(NULL != cur_clip2d_path)
                        {
                           if(b_cur_clip2d_pre)
                           {
                              drawPathFillComplexTransform2dClipPre(p, cur_clip2d_path, _bMultiPathHWPolygon);
                           }
                           else if(!_bMultiPathHWPolygon)
                           {
                              drawPathFillComplexTransform2dClip(p, cur_clip2d_path);
                           }
                           else
                           {
                              // (todo) implement me
                              Derrorprintf("[---] minnie::MinnieSetup::drawPath: drawPathFillComplexTransform2dClip() not supported for HW polygons\n");
                           }
                        }
                        else
                           drawPathFillComplexTransform2d(p, _bMultiPathHWPolygon);
                     }
                  }
                  else if(MINNIE_PATH_TYPE_CONCAVE == pathType)
                  {
                     if(b_render_fill_concave)
                     {
                        if(NULL != cur_clip2d_path)
                        {
                           if(b_cur_clip2d_pre)
                           {
                              // clip path points
                              if( !(b_tesselate_concave || b_edge_aa) )
                              {
                                 // Start draw-concave op
                                 (void)beginDrawListOpPolygon(p);
                              }
                              drawPathFillConcaveTransform2dClipPre(p, cur_clip2d_path);
                           }
                           else
                           {
                              // clip triangles
                              drawPathFillConcaveTransform2dClip(p, cur_clip2d_path);
                           }
                        }
                        else
                        {
                           if( !(b_tesselate_concave || b_edge_aa) )
                           {
                              // Start draw-concave op
                              (void)beginDrawListOpPolygon(p);
                           }
                           drawPathFillConcaveTransform2d(p);
                        }
                     }
                  }
                  else
                  {
                     if(NULL != cur_clip2d_path)
                     {
                        drawPathFillConvexTransform2dClip(p, cur_clip2d_path);  // (note) same for pre/post
                     }
                     else
                        drawPathFillConvexTransform2d(p);
                  }
               }
               else if(b_render_strokes)
               {
                  if(p->b_closed)
                  {
                     debug_num_stroke_closed_paths++;
                     debug_num_stroke_closed_path_points += (p->points.num_elements >> 1);
                  }
                  else
                  {
                     debug_num_stroke_open_paths++;
                     debug_num_stroke_open_path_points += (p->points.num_elements >> 1);
                  }

                  if(b_allow_line_opt && cur_stroke_w <= 0.25f)
                  {
                     if(NULL != cur_clip2d_path)
                     {
                        drawPathLineTransform2dClip(p, cur_clip2d_path);
                     }
                     else
                        drawPathLineTransform2d(p);
                  }
                  else
                  {
                     if(NULL != cur_clip2d_path)
                     {
                        if(b_cur_clip2d_pre)
                        {
                           if(cur_stroke_w < stroke_w_line_strip_threshold)
                           {
                              (void)beginDrawListOpLineStrip(p->b_closed);
                              drawPathLineStripTransform2dClipPre(p, cur_clip2d_path);
                           }
                           else
                           {
                              drawPathExtrudeShapeTransform2dClipPre(p, cur_clip2d_path);
                           }
                        }
                        else
                        {
                           drawPathExtrudeShapeTransform2dClip(p, cur_clip2d_path);
                        }
                     }
                     else
                     {
                        if(cur_stroke_w < stroke_w_line_strip_threshold)
                        {
                           (void)beginDrawListOpLineStrip(p->b_closed);
                           drawPathLineStripTransform2d(p);
                           // // // finishActiveDrawListOp();
                        }
                        else
                        {
                           drawPathExtrudeShapeTransform2d(p);
                        }
                     }
                  }
               }
               break;

            case 2:
               // transform 3d
               if(_bMultiPathHWPolygon)
               {
                  // (todo) implement me
                  Derrorprintf("[---] minnie::MinnieSetup::drawPath: TRANSFORM_3D not supported for HW polygons\n");
                  return;
               }
               if(0.0f == cur_stroke_w)
               {
                  if(MINNIE_PATH_TYPE_COMPLEX == pathType)
                  {
                     if(b_render_fill_complex)
                     {
                        if(b_cur_clip_3d)
                        {
                           drawPathFillComplexTransform3dClip(p);
                        }
                        else
                        {
                           drawPathFillComplexTransform3d(p);
                        }
                     }
                  }
                  else if(MINNIE_PATH_TYPE_CONCAVE == pathType)
                  {
                     if(b_render_fill_concave)
                     {
                        // triangles
                        if(b_cur_clip_3d)
                        {
                           drawPathFillConcaveTransform3dClip(p);
                        }
                        else
                        {
                           drawPathFillConcaveTransform3d(p);
                        }
                     }
                  }
                  else
                  {
                     if(b_cur_clip_3d)
                     {
                        drawPathFillConvexTransform3dClip(p);
                     }
                     else
                     {
                        drawPathFillConvexTransform3d(p);
                     }
                  }
               }
               else if(b_render_strokes)
               {
                  if(p->b_closed)
                  {
                     debug_num_stroke_closed_paths++;
                     debug_num_stroke_closed_path_points += (p->points.num_elements >> 1);
                  }
                  else
                  {
                     debug_num_stroke_open_paths++;
                     debug_num_stroke_open_path_points += (p->points.num_elements >> 1);
                  }

                  if(b_allow_line_opt && cur_stroke_w <= 0.25f)
                  {
                     if(b_cur_clip_3d)
                     {
                        // (todo) drawPathLineTransform3dClip(p);
                     }
                     else
                     {
                        drawPathLineTransform3d(p);
                     }
                  }
                  else
                  {
                     if(b_cur_clip_3d)
                     {
                        drawPathExtrudeShapeTransform3dClip(p);
                     }
                     else
                     {
                        drawPathExtrudeShapeTransform3d(p);
                     }
                  }
               }
               break;
         }

#if MINNIE_EXPORT_TRIS_EDGEAA
         if(b_edge_aa)
         {
            edgeAAEndPath();
         }
#endif // MINNIE_EXPORT_TRIS_EDGEAA

      }  // if #points >= 2
   }

   // <method.png>
   void drawMultiPath(Path *p, sSI mode) {
      // mode 0: notransform
      //      1: transform2d
      //      2: transform3d

      Dpathprintf("[trc] minnie::MinnieSetup::drawMultiPath: p->type=%d #points=%u #sub=%u mode=%d b_tesselate_concave=%d sw_tesselate_size_threshold=%u\n", p->type, p->points.num_elements, p->sub_paths.num_elements, mode, b_tesselate_concave, sw_tesselate_size_threshold);

      debug_num_paths++;

      if(b_multipath_hw_polygons && !b_edge_aa && p->sub_paths.num_elements > 0u && cur_stroke_w < 0.001f/*fill?*/)
      {
         if(b_debug_multipath)
         {
            Dprintf("[trc] minnie::MinnieSetup::drawMultiPath: HW polygon #sub=%u mode=%d\n", p->sub_paths.num_elements, mode);
         }

         beginDrawListOpPolygonBegin();

         drawPath(p, mode, 0u/*forcedPathTypeOr0*/, YAC_TRUE/*bMultiPathHWPolygon*/);

         for(sUI spIdx = 0u; spIdx < p->sub_paths.num_elements; spIdx++)
         {
            Path *sp = p->sub_paths.elements[spIdx];
            drawPath(sp, mode, 0u/*forcedPathTypeOr0*/, YAC_TRUE/*bMultiPathHWPolygon*/);
         }

         beginDrawListOpPolygonEnd(p);
         return;
      }

      // concave (n-polygon) GPU tesselation enabled and auto-redirect
      //  PATH_TYPE_COMPLEX(without subpaths) to PATH_TYPE_CONCAVE ?
      if( !(b_tesselate_concave || b_edge_aa) && sw_tesselate_size_threshold > 0u )
      {
         if(cur_stroke_w < 0.001f) // fill ?
         {
            if(0u == p->sub_paths.num_elements)
            {
               // Dprintf("[>>>] minnie::MinnieSetup::drawMultiPath: p->type=%d\n", p->type);
               if(MINNIE_PATH_TYPE_COMPLEX == p->type || MINNIE_PATH_TYPE_CONCAVE == p->type)
               {
                  sBool bConcave = b_force_complex_concave;
                  if(!bConcave)
                  {
                     const sUI bbNumPixels = Path::CalcBBoxNumPixels(&p->points);
                     bConcave =  (bbNumPixels <= sw_tesselate_size_threshold);
                     // Dprintf("[>>>] minnie::MinnieSetup::drawMultiPath: bbNumPixels=%u bConcave=%d sw_tesselate_size_threshold=%u\n", bbNumPixels, bConcave, sw_tesselate_size_threshold);
                  }
                  if(bConcave)
                  {
                     debug_num_small_paths++;
                     debug_num_small_path_points += (p->points.num_elements >> 1);
                     drawPath(p, mode, MINNIE_PATH_TYPE_CONCAVE, YAC_FALSE/*bMultiPathHWPolygon*/);
                     return;
                  }
                  else
                  {
                     debug_num_large_paths++;
                     debug_num_large_path_points += (p->points.num_elements >> 1);
                     drawPath(p, mode, MINNIE_PATH_TYPE_COMPLEX, YAC_FALSE/*bMultiPathHWPolygon*/);
                     return;
                  }
               }
            }
            else if(b_force_complex_concave)
            {
               // (todo) join paths
               for(sUI spIdx = 0u; spIdx < p->sub_paths.num_elements; spIdx++)
               {
                  Path *sp = p->sub_paths.elements[spIdx];
                  drawPath(sp, mode, MINNIE_PATH_TYPE_CONCAVE/*forcedPathTypeOr0*/, YAC_FALSE/*bMultiPathHWPolygon*/);
               }
               return;
            }
            else
            {
#if 0
               Dprintf("[>>>] minnie::MinnieSetup::drawMultiPath: p->sub_paths.num_elements=%u\n", p->sub_paths.num_elements);
#endif
            }
         }
      }

      drawPath(p, mode, 0u/*forcedPathTypeOr0*/, YAC_FALSE/*bMultiPathHWPolygon*/);

      if(MINNIE_PATH_TYPE_COMPLEX != p->type || cur_stroke_w > 0.0f)
      {
         // stroked sub paths
         if(b_debug_fill && (p->sub_paths.num_elements > 0u))
         {
            Dprintf("[trc] minnie::MinnieSetup::drawMultiPath: #sub=%u mode=%d\n", p->sub_paths.num_elements, mode);
         }

         for(sUI spIdx = 0u; spIdx < p->sub_paths.num_elements; spIdx++)
         {
            Path *sp = p->sub_paths.elements[spIdx];
            drawPath(sp, mode, 0u/*forcedPathTypeOr0*/, YAC_FALSE/*bMultiPathHWPolygon*/);
         }
      }
   }

   // <method.png>
   void readPalette12(StreamReader *ifs) {
      const sUI numColors = ifs->getU8() + 1u;
      if(b_debug_pal)
      {
         Dprintf("[dbg] minnie::MinnieSetup::readPalette12: numColors=%u\n", numColors);
      }
      StreamReader4 ifs4; ifs4.begin(ifs);
      palette.empty();
      for(sUI colorIdx = 0u; colorIdx < numColors; colorIdx++)
      {
         sU8 r = ifs4.read4();
         sU8 g = ifs4.read4();
         sU8 b = ifs4.read4();
         if(b_debug_pal)
         {
            Dprintf("[dbg] minnie::MinnieSetup::readPalette12: [%3u]=(#%02x, #%02x, #%02x)\n", palette.num_elements, r, g, b);
         }
         r |= (r << 4);
         g |= (g << 4);
         b |= (b << 4);
         palette.addU32( 0xff000000u | ((r << 16) | (g << 8) | b) );
      }
      ifs4.end();
      cur_c32_fill = palette.get(cur_pal_idx);
      cur_c32_stroke = cur_c32_fill;
   }

   // <method.png>
   void readPalette24(StreamReader *ifs) {
      const sUI numColors = ifs->getU8() + 1u;
      if(b_debug_pal)
      {
         Dprintf("[dbg] minnie::MinnieSetup::readPalette24: numColors=%u\n", numColors);
      }
      palette.empty();
      for(sUI colorIdx = 0u; colorIdx < numColors; colorIdx++)
      {
         const sU8 r = ifs->getU8();
         const sU8 g = ifs->getU8();
         const sU8 b = ifs->getU8();
         if(b_debug_pal)
         {
            Dprintf("[dbg] minnie::MinnieSetup::readPalette24: [%u] = (#%02x,#%02x,#%02x)\n", palette.num_elements, r, g, b);
         }
         palette.add( 0xff000000u | ((r << 16) | (g << 8) | b) );
      }
      cur_c32_fill = palette.get(cur_pal_idx);
      cur_c32_stroke = cur_c32_fill;
   }

   // <method.png>
   void readFramebuffers(StreamReader *ifs) {
      sUI numFb = ifs->getU8();
      for(sUI fbIdx = 1u; fbIdx <= numFb; fbIdx++)
      {
         const sUI w = sUI((ifs->getU8() * 8u) * fb_scale + 0.5f);
         const sUI h = sUI((ifs->getU8() * 8u) * fb_scale + 0.5f);

         if(fbIdx < MINNIE_MAX_FRAMEBUFFERS)
         {
            Framebuffer *fb = framebuffers.addNew();
            FramebufferOverride *fbOver = &framebuffer_overrides[fbIdx];
            if(NULL != fbOver->pixels.any)
            {
               if(b_debug_fb)
               {
                  Dprintf("[dbg] minnie::MinnieSetup::readFramebuffers: add framebuffer override sz=%ux%u pitch=%u ptr=%p\n", fbOver->w, fbOver->h, fbOver->pitch, fbOver->pixels.any);
               }
               fb->init(allocator, framebuffers.num_elements - 1u, fbOver->w, fbOver->h, fbOver->pitch, fbOver->pixels.any);
            }
            else
            {
               if(b_debug_fb)
               {
                  Dprintf("[dbg] minnie::MinnieSetup::readFramebuffers: add framebuffer %ux%u (fb_scale=%f)\n", w, h, fb_scale);
               }
               fb->init(allocator, framebuffers.num_elements - 1u, w, h, 0u/*pitch=auto*/, NULL/*pixelsOrNull*/);
            }
         }
         else
         {
            Derrorprintf("[---] minnie::MinnieSetup::readFramebuffers: fbIdx=%u out of bounds (max=%u), skipping..\n", fbIdx, MINNIE_MAX_FRAMEBUFFERS);
         }
      }
   }

   // <method.png>
   void readMatrices2D(StreamReader *ifs) {
      const sUI numMat = ifs->getU16() + 1u;
      for(sUI matIdx = 0u; matIdx < numMat; matIdx++)
      {
         Matrix2x3f *mat = matrices_2d.addNew();
         for(sUI i = 0u; i < 2u*3u; i++)
            mat->floats[i] = f32_from_f16(ifs->getU16());

         if(b_debug_fb)
         {
            Dprintf("[dbg] minnie::MinnieSetup::readMatrices2D: add mat_2d idx=%u mat=([%f %f %f] [%f %f %f])\n", matIdx, mat->floats[0], mat->floats[1], mat->floats[2], mat->floats[3], mat->floats[4], mat->floats[5]);
         }
      }
   }

   // <method.png>
   void readMatrices3D(StreamReader *ifs) {
      const sUI numMat = ifs->getU16() + 1u;
      for(sUI matIdx = 0u; matIdx < numMat; matIdx++)
      {
         Matrix4f *mat = matrices_3d.addNew();
         for(sUI i = 0u; i < 4u*4u; i++)
            mat->floats[i] = f32_from_f16(ifs->getU16());

         if(b_debug_fb)
         {
            Dprintf("[dbg] minnie::MinnieSetup::readMatrices3D: add mat_3d idx=%u mat=([%f %f %f %f] [%f %f %f %f] [%f %f %f %f] [%f %f %f %f])\n", matIdx, mat->floats[0], mat->floats[1], mat->floats[2], mat->floats[3], mat->floats[4], mat->floats[5], mat->floats[6], mat->floats[7], mat->floats[8], mat->floats[9], mat->floats[10], mat->floats[11], mat->floats[12], mat->floats[13], mat->floats[14], mat->floats[15]);
         }
      }
   }

   // <method.png>
   void begin(void) {
      // Dprintf("[>>>] minnie::MinnieSetup::begin: parseBuffer call path_fb.init\n");

      path_fb.init(NULL/*_allocator*/, 0u/*pathIdx*/, MINNIE_PATH_TYPE_CONVEX/*type*/,
                   (void*)path_fb_data/*pointsData*/, 5u*2u/*pointsMaxElements*/,
                   NULL/*_vaExtrudeData*/, 0u/*maxExtrudedElements*/
                   );

      // Dprintf("[>>>] minnie::MinnieSetup::begin: parseBuffer path_fb.init done\n");

      palette     .init(allocator, MINNIE_MAX_COLORS,       NULL/*elementsOrNull*/);
      framebuffers.init(allocator, MINNIE_MAX_FRAMEBUFFERS, NULL/*elementsOrNull*/);
      paths       .init(allocator, MINNIE_MAX_PATHS,        NULL/*elementsOrNull*/);
      matrices_2d .init(allocator, MINNIE_MAX_MAT_2D,       NULL/*elementsOrNull*/);
      matrices_3d .init(allocator, MINNIE_MAX_MAT_3D,       NULL/*elementsOrNull*/);
      paints      .init(allocator, MINNIE_MAX_PAINTS,       NULL/*elementsOrNull*/);

      // Dprintf("[>>>] minnie::MinnieSetup::begin: parseBuffer: after pal/fb/paths/mat init\n");

      // Create main path (no points but sets renderstates and draws other paths)
      cur_path = paths.addNew();

      // Dprintf("[>>>] minnie::MinnieSetup::begin: call path->init cur_path=%p\n", cur_path);
      cur_path->init(allocator, 0u/*pathIdx*/, MINNIE_PATH_TYPE_DRAW/*type*/,
                     NULL/*pointsData*/, 0u/*pointsMaxElements*/,
                     NULL/*vaExtrudeData*/, 0u/*maxExtrudedElements*/
                     );

      cur_mirror_x = 0.0f;
      cur_mirror_y = 0.0f;

      cur_paint = NULL;
      cur_paint_id = 0u;
   }

   // <method.png>
   void end(void) {
      finishActiveDrawListOp();
   }

   // <method.png>
   void beginGeo(void) {
      // Add default framebuffer
      cur_fb = framebuffers.addNew();
      {
         FramebufferOverride *fbOver = &framebuffer_overrides[0];
         if(NULL != fbOver->pixels.any)
         {
            if(b_debug_fb)
            {
               Dprintf("[dbg] minnie::MinnieSetup::beginGeo: main framebuffer override sz=%ux%u pitch=%u ptr=%p\n", fbOver->w, fbOver->h, fbOver->pitch, fbOver->pixels.any);
               geo_w = fbOver->w;
               geo_h = fbOver->h;
            }
            cur_fb->init(allocator, 0u/*fbIdx*/, fbOver->w, fbOver->h, fbOver->pitch, fbOver->pixels.any);
         }
         else
         {
            cur_fb->init(allocator, 0u/*fbIdx*/, geo_w, geo_h, 0u/*pitch=auto*/, NULL/*pixelsOrNull*/);
         }
      }

      aspect = (geo_w > 0u) ? (geo_h / sF32(geo_w)) : 1.0f;

      // (note) workaround for test059_abstractbike / test066_cat
      sF32 whMax = (sF32)sMAX(geo_w, geo_h);
      if(whMax > 0.0f)
      {
         cubic_min_dist_sqr = 4.0f * (640.0f / whMax);
         // Dprintf("[>>>] minnie::MinnieSetup::beginGeo: cubic_min_dist_sqr=%f\n", cubic_min_dist_sqr);
      }

      cur_src_fb = cur_fb;
      aa_bias = -0.01f * (160.0f / cur_fb->w);
      // // // zglInit2D(geo_w, geo_h);
   }

   // <method.png>
   sBool newPath(sUI _type, const char *_debugCmd, const char *_debugName) {
      // type: MINNIE_PATH_TYPE_CONVEX|CONCAVE|COMPLEX
      sUI pathId = 0u;
      cur_path = NULL;
      {
         // Try to reallocate previously freed path
         Path *p;
         for(sUI i = 1u; i < paths.num_elements; i++)
         {
            p = paths.elements[i];
            if(!p->isAllocated())
            {
               cur_path = p;
               pathId = i;
               Dpathprintf("[dbg] minnie::MinnieSetup::newPath: reallocate pathId=%u (num=%u) type=%u debugName=\"%s\"\n", pathId, paths.num_elements, _type, _debugName);
               break;
            }
         }
      }
      if(NULL == cur_path)
      {
         // Append new path
         cur_path = paths.addNew();
         if(NULL != cur_path)
         {
            pathId = paths.num_elements - 1u;
            Dpathprintf("[dbg] minnie::MinnieSetup::newPath: add pathId=%u type=%u debugName=\"%s\"\n", pathId, _type, _debugName);
         }
      }
      if(NULL != cur_path)
      {
         // Dprintf("[>>>] minnie::MinnieSetup::newPath: 0x84: def_points_per_path=%u\n", def_points_per_path);
         cur_path->init(allocator, pathId, _type/*type*/,
                        NULL/*pointsData*/, def_points_per_path*2u/*pointsMaxElements*/,
                        tmpfa_extrude.elements.any, max_extruded_vertices_per_path*2u/*maxExtrudedElements*/
                        );
         last_parent_path = cur_path;
         cur_x = 0.0f;
         cur_y = 0.0f;
         cur_mirror_x = 0.0f;
         cur_mirror_y = 0.0f;
         if(b_debug_op) { Dprintf("[dbg] minnie::MinnieSetup::newPath: %s %u  (%s)\n", _debugCmd, cur_path->path_id, _debugName); }
         return YAC_TRUE;
      }
      else
      {
         Derrorprintf("[---] minnie::MinnieSetup::newPath: max paths(%u) exceeded (%s)\n", paths.max_elements, _debugCmd);
         return YAC_FALSE;
      }
   }

   // <method.png>
   void endPath(sBool _bClosed) {
      if(NULL != cur_path)
      {
         Dpathprintf("[dbg] minnie::MinnieSetup::endPath: pathId=%u bClosed=%u\n", cur_path->path_id, _bClosed);
         total_num_points += cur_path->end(_bClosed);
         cur_path = paths.getRev(0);
         cur_x = 0.0f;
         cur_y = 0.0f;
      }
   }

   // <method.png>
   sBool parseBuffer(minnie_allocator_handle_t _allocator, void *_data, sU32 _dataSz) {
      // Dprintf("[>>>] minnie::MinnieSetup::parseBuffer: dataSz=%u\n", _dataSz);
      allocator = _allocator;

      reset();
      begin();

      // Dprintf("[>>>] minnie::MinnieSetup::parseBuffer: after reset\n");

      StreamReader ifs;
      ifs.init(_data, _dataSz);

      sU8 palIdx;
      sS16 blitDstX;
      sS16 blitDstY;
      sU16 blitW;
      sU16 blitH;
      sU16 blitSrcX;
      sU16 blitSrcY;
      sF32 dstX;
      sF32 dstY;
      sF32 w;
      sF32 h;
      sF32 c1x;
      sF32 c1y;
      sF32 c2x;
      sF32 c2y;
      sF32 rx;
      sF32 ry;
      sF32 r;
      sF32 xrot;
      sU16 rotAndFlags;
      sBool bLargeArc;
      sBool bArcSweep;
      Path *oPath;  // tmp insert / draw path
      /* sF32 sx; */
      /* sF32 sy; */
      /* sF32 ang; */
      /* Framebuffer *fb; */
      /* Texture *tex; */
      sUI pathIdx;
      StreamReader4 ifs4;
      /* sUI i; */
      sUI matIdx;

      // Read header (flags)
      sU8 flags = ifs.getU8();  // ver MSB6, endianness bit7, AA bit6
      sU8 ver   = (flags & 0x3Fu);
      if(1u != ver)
      {
         Derrorprintf("[---] minnie::MinnieSetup::parseBuffer: invalid ver=%u\n", ver);
         return YAC_FALSE;
      }
      sBool bBE = (flags & 0x80u) ? YAC_TRUE : YAC_FALSE;
      b_aa      = (flags & 0x40u) ? YAC_TRUE : YAC_FALSE;

      // (todo) check that data byte order equals host byte order
      if(bBE && !MINNIE_BIG_ENDIAN)
      {
         Derrorprintf("[---] minnie::MinnieSetup::parseBuffer: byte order mismatch (data is big endian, host is little endian)\n");
         return YAC_FALSE;
      }
      // // ifs.byteOrder = bBE ? YAC_BIG_ENDIAN : YAC_LITTLE_ENDIAN;

      for(;;)
      {
         sU8 op = ifs.getU8();

#if 0
         if(b_debug_op)
         {
            Dprintf("[trc] minnie::MinnieSetup::parseBuffer: op=0x%02x\n", op);
         }
#endif

         switch(op)
         {
            default:
               Derrorprintf("[---] minnie::MinnieSetup::parseBuffer: unhandled op 0x%02x\n", op);
               return YAC_FALSE;

            case 0xE0u:  // end
               if(b_debug_op) { Dprintf("[dbg] end\n"); }
               // if(b_debug_prims) { Dprintf("[dbg] #points=%u #lines=%u #tris=%u\n", total_num_points, total_num_lines, total_num_tris); }
               end();

               // Succeeded
               return YAC_TRUE;

            case 0xE1:  // geo (u16)
               if(0u == framebuffers.num_elements)
               {
                  geo_w = (sUI)( ifs.getU16() * fb_scale + 0.5f );
                  geo_h = (sUI)( ifs.getU16() * fb_scale + 0.5f );
                  beginGeo();
                  if(b_debug_op) { Dprintf("\n~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~\n[dbg] geo=(%u,%u) (u16)\n", geo_w, geo_h); }
               }
               else
               {
                  Dprintf("[~~~] minnie::MinnieSetup::parseBuffer: multiple GEO attributes (0xE1), ignoring..\n");
               }
               break;

            case 0xE2u:  // geo (u8)
               if(0u == framebuffers.num_elements)
               {
                  geo_w = (sUI)( (ifs.getU8() * 8) * fb_scale + 0.5f );
                  geo_h = (sUI)( (ifs.getU8() * 8) * fb_scale + 0.5f );
                  beginGeo();
                  if(b_debug_op) { Dprintf("\n~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~\n[dbg] geo=(%u,%u) (u8)\n", geo_w, geo_h); }
               }
               else
               {
                  Dprintf("[~~~] minnie::MinnieSetup::parseBuffer: multiple GEO attributes (0xE2), ignoring..\n");
               }
               break;

            case 0xE3u:  // pal12
               readPalette12(&ifs);
               break;

            case 0xE4u:  // pal16 (RESVD)
               /* die "(todo) implement pal16"; */
               break;

            case 0xE5u:  // pal24
               readPalette24(&ifs);
               break;

            case 0xE7u:  // additional draw buffers
               readFramebuffers(&ifs);
               break;

            case 0xE8u:
               readMatrices2D(&ifs);
               break;

            case 0xE9u:
               readMatrices3D(&ifs);
               break;

            case 0xEAu:
               /* die "(todo) implement VM num_consts"; */
               break;

            case 0xEBu:
               /* die "(todo) implement VM num_vars"; */
               break;

            case 0xECu:
               /* die "(todo) implement VM stack"; */
               break;

            case 0xEDu:
               /* die "(todo) implement call_stack"; */
               break;

            case 0xEEu:
               /* die "(todo) implement VM max_ops"; */
               break;

            case 0x01u:
               /* die "(todo) implement VM x"; */
               break;

            case 0x02u:  // n <mat2x3>
               matIdx = ifs.getU8();
               cur_mat_2d.copyFrom(matrices_2d.get(matIdx));
               if(b_debug_op) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: n %u m=([%f %f %f] [%f %f %f])  (u8)\n", matIdx, cur_mat_2d.floats[0], cur_mat_2d.floats[1], cur_mat_2d.floats[2], cur_mat_2d.floats[3], cur_mat_2d.floats[4], cur_mat_2d.floats[5]); }
               break;

            case 0x03u:  // q <mat4x4>
               matIdx = ifs.getU8();
               cur_mat_3d.copyFrom(matrices_3d.get(matIdx));
               if(b_debug_op) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: q %u m=[(%f %f %f %f) (%f %f %f %f) (%f %f %f %f) (%f %f %f %f)]  (u8)\n", matIdx, cur_mat_3d.floats[0], cur_mat_3d.floats[1], cur_mat_3d.floats[2], cur_mat_3d.floats[3], cur_mat_3d.floats[4], cur_mat_3d.floats[5], cur_mat_3d.floats[6], cur_mat_3d.floats[7], cur_mat_3d.floats[8], cur_mat_3d.floats[9], cur_mat_3d.floats[10], cur_mat_3d.floats[11], cur_mat_3d.floats[12], cur_mat_3d.floats[13], cur_mat_3d.floats[14], cur_mat_3d.floats[15]); }
               break;

            case 0x04u:  // n <mat2x3>
               matIdx = ifs.getU16();
               cur_mat_2d.copyFrom(matrices_2d.get(matIdx));
               if(b_debug_op) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: n %u m=([%f %f %f] [%f %f %f])  (u16)\n", matIdx, cur_mat_2d.floats[0], cur_mat_2d.floats[1], cur_mat_2d.floats[2], cur_mat_2d.floats[3], cur_mat_2d.floats[4], cur_mat_2d.floats[5]); }
               break;

            case 0x05u:  // q <mat4x4>
               matIdx = ifs.getU16();
               cur_mat_3d.copyFrom(matrices_3d.get(matIdx));
               if(b_debug_op) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: q %u m=[(%f %f %f %f) (%f %f %f %f) (%f %f %f %f) (%f %f %f %f)]  (u16)\n", matIdx, cur_mat_3d.floats[0], cur_mat_3d.floats[1], cur_mat_3d.floats[2], cur_mat_3d.floats[3], cur_mat_3d.floats[4], cur_mat_3d.floats[5], cur_mat_3d.floats[6], cur_mat_3d.floats[7], cur_mat_3d.floats[8], cur_mat_3d.floats[9], cur_mat_3d.floats[10], cur_mat_3d.floats[11], cur_mat_3d.floats[12], cur_mat_3d.floats[13], cur_mat_3d.floats[14], cur_mat_3d.floats[15]); }
               break;

            case 0x0Eu:  // h <join> <cap>
               cur_join_cap = ifs.getU8();
               if(b_force_miter_to_bevel && (cur_join_cap & 15u) == MINNIE_LINEJOIN_MITER)
                  cur_join_cap = (cur_join_cap & 0xF0u) | MINNIE_LINEJOIN_BEVEL;
               // Dprintf("[>>>] minnie::MinnieSetup::parseBuffer: h joincap=0x%02x\n", cur_join_cap);
               if(!b_render_join_cap)
                  cur_join_cap = 0u;
               {
                  const char *sJoin;
                  switch(cur_join_cap & 15u)
                  {
                     case MINNIE_LINEJOIN_NONE:  sJoin = "none";  break;
                     case MINNIE_LINEJOIN_MITER: sJoin = "miter"; break;
                     case MINNIE_LINEJOIN_ROUND: sJoin = "round"; break;
                     case MINNIE_LINEJOIN_BEVEL: sJoin = "bevel"; break;
                     default:                    sJoin = "?";     break;
                  }
                  const char *sCap;
                  switch( (cur_join_cap>>4) & 15u )
                  {
                     case MINNIE_LINECAP_NONE:   sCap = "none";   break;
                     case MINNIE_LINECAP_BUTT:   sCap = "butt";   break;
                     case MINNIE_LINECAP_ROUND:  sCap = "round";  break;
                     case MINNIE_LINECAP_SQUARE: sCap = "square"; break;
                     default:                    sCap = "?";      break;
                  }
                  if(b_debug_op) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: h %s %s\n", sJoin, sCap); }
               }
               break;

            case 0x0Fu:  // eo / nz
               cur_fillrule_nonzero = ifs.getU8();
               if(cur_fillrule_nonzero)
               {
                  beginDrawListOp(MINNIE_DRAWOP_FILLRULE_NONZERO);
                  if(b_debug_op) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: nz\n"); }
               }
               else
               {
                  beginDrawListOp(MINNIE_DRAWOP_FILLRULE_EVENODD);
                  if(b_debug_op) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: eo\n"); }
               }
               break;

            case 0x10u:
            case 0x11u:
            case 0x12u:
            case 0x13u:
            case 0x14u:
            case 0x15u:
            case 0x16u:
            case 0x17u:
            case 0x18u:
            case 0x19u:
            case 0x1Au:
            case 0x1Bu:
            case 0x1Cu:
            case 0x1Du:
            case 0x1Eu:
            case 0x1Fu:
               cur_pal_idx = (op & 15u);
               cur_c32_fill = palette.getU32(cur_pal_idx);
               cur_c32_stroke = cur_c32_fill;
               if(b_debug_op) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: c %u  (IMM)  (c32=#%08x)\n", cur_pal_idx, cur_c32_fill); }
               break;

            case 0x20u:
               cur_pal_idx = ifs.getU8();
               cur_c32_fill = palette.getU32(cur_pal_idx);
               cur_c32_stroke = cur_c32_fill;
               if(b_debug_op) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: c %u  (U8)  (c32=#%08x)\n", cur_pal_idx, cur_c32_fill); }
               break;

            case 0x21u:  // m f32
               cur_x += ifs.getF32();
               cur_y += ifs.getF32();
               if(b_debug_op) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: m %f;%f  (f32)\n", cur_x, cur_y); }
               break;

            case 0x22u:  // M f32
               cur_x = ifs.getF32();
               cur_y = ifs.getF32();
               if(b_debug_op) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: M %f;%f  (f32)\n", cur_x, cur_y); }
               break;

            case 0x23u:  // cubic spline (f32)
               c1x     = cur_x + ifs.getF32();
               c1y     = cur_y + ifs.getF32();
               cur_mirror_x = ifs.getF32();
               cur_mirror_y = ifs.getF32();
               dstX    = cur_x + ifs.getF32();
               dstY    = cur_y + ifs.getF32();
               c2x     = dstX - cur_mirror_x;
               c2y     = dstY - cur_mirror_y;
               if(b_debug_op >= 2) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: c %f %f %f %f %f %f  (f32)\n", c1x, c1y, c2x, c2y, dstX, dstY); }
               cur_path->lazyBegin(cur_x, cur_y);
               cur_path->cubicTo(cur_x, cur_y,
                                 c1x,   c1y,
                                 c2x,   c2y,
                                 dstX,  dstY,
                                 cur_num_seg,
                                 cubic_min_dist_sqr
                                 );
               cur_x   = dstX;
               cur_y   = dstY;
               break;

            case 0x24u: {
                 // (todo) remove ?
                 sU8 logicOp = ifs.getU8();
                 if(b_debug_op) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: g %u\n", logicOp); }
               }
               break;

            case 0x25u:  // cubic spline mirror (f32)
               c1x     = cur_x + cur_mirror_x;
               c1y     = cur_y + cur_mirror_y;
               cur_mirror_x = ifs.getF32();
               cur_mirror_y = ifs.getF32();
               dstX    = cur_x + ifs.getF32();
               dstY    = cur_y + ifs.getF32();
               c2x     = dstX - cur_mirror_x;
               c2y     = dstY - cur_mirror_y;
               if(b_debug_op >= 2) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: s %f %f %f %f %f %f  (f32)\n", c1x, c1y, c2x, c2y, dstX, dstY); }
               cur_path->lazyBegin(cur_x, cur_y);
               cur_path->cubicTo(cur_x, cur_y,
                                 c1x,   c1y,
                                 c2x,   c2y,
                                 dstX,  dstY,
                                 cur_num_seg,
                                 cubic_min_dist_sqr
                                 );
               cur_x   = dstX;
               cur_y   = dstY;
               break;

            case 0x26u:  // l dx dy (f32)
               last_x = cur_x;
               last_y = cur_y;
               cur_x += ifs.getF32();
               cur_y += ifs.getF32();
               if(b_debug_op >= 2) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: l %f %f  (f32)\n", cur_x, cur_y); }
               cur_path->lazyBegin(last_x, last_y);
               cur_path->lineTo(cur_x, cur_y);
               cur_mirror_x = 0.0f;
               cur_mirror_y = 0.0f;
               break;

            case 0x27u:  // miter limit (u8)
               cur_miter_limit = (sF32)ifs.getU8();
               if(b_debug_op) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: ml %f\n", cur_miter_limit); }
               break;

            case 0x28u:  // m signed 6.2
               cur_x += ifs.getS8() * (1.0f / 4.0f);
               cur_y += ifs.getS8() * (1.0f / 4.0f);
               if(b_debug_op) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: m %f;%f  (s6.2)\n", cur_x, cur_y); }
               break;

            case 0x29u:  // m signed 14.2
               cur_x += ifs.getS16() * (1.0f / 4.0f);
               cur_y += ifs.getS16() * (1.0f / 4.0f);
               if(b_debug_op) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: m %f;%f  (s14.2)\n", cur_x, cur_y); }
               break;

            case 0x2Au:  // m signed 8.0
               cur_x += ifs.getS8();
               cur_y += ifs.getS8();
               if(b_debug_op) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: m %f;%f  (s8.0)\n", cur_x, cur_y); }
               break;

            case 0x2Bu:  // m unsigned 8.0
               cur_x += ifs.getU8();
               cur_y += ifs.getU8();
               if(b_debug_op) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: m %f;%f  (u8.0)\n", cur_x, cur_y); }
               break;

            case 0x2Cu:  // M unsigned 8.0
               cur_x = ifs.getU8();
               cur_y = ifs.getU8();
               if(b_debug_op) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: M %f;%f  (u8.0)\n", cur_x, cur_y); }
               break;

            case 0x2Du:  // M unsigned 8.0 even
               cur_x = (sF32)( (ifs.getU8() << 1) );
               cur_y = (sF32)( (ifs.getU8() << 1) );
               if(b_debug_op) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: M %f;%f  (u8.0*2)\n", cur_x, cur_y); }
               break;

            case 0x2Eu:  // M unsigned 8.0 mul4
               cur_x = (sF32)( (ifs.getU8() << 2) );
               cur_y = (sF32)( (ifs.getU8() << 2) );
               if(b_debug_op) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: M %f;%f  (u8.0*4)\n", cur_x, cur_y); }
               break;

            case 0x2Fu:  // M signed 14.2
               cur_x = ifs.getS16() * (1.0f / 4.0f);
               cur_y = ifs.getS16() * (1.0f / 4.0f);
               if(b_debug_op) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: M %f;%f  (s14.2)\n", cur_x, cur_y); }
               break;

            case 0x30u:  // t 0
            case 0x31u:  // t 1
            case 0x32u:  // t 2
            case 0x33u:  // t 3
            case 0x34u:  // t 4
            case 0x35u:  // t 5
            case 0x36u:  // t 6
               cur_fb = framebuffers.get(op - 0x30u);
               aa_bias = -0.01f * (160.0f / cur_fb->w);
               if(b_debug_op) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: t %u  (=> %ux%u)  (IMM)\n", cur_fb->fb_idx, cur_fb->w, cur_fb->h); }
               break;

            case 0x37u:  // t ubyte
               cur_fb = framebuffers.get(ifs.getU8());
               aa_bias = -0.01f * (160.0f / cur_fb->w);
               if(b_debug_op) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: t %u  (=> %ux%u)  (u8)\n", cur_fb->fb_idx, cur_fb->w, cur_fb->h); }
               break;

            case 0x38u:  // u 0
            case 0x39u:  // u 1
            case 0x3Au:  // u 2
            case 0x3Bu:  // u 3
            case 0x3Cu:  // u 4
            case 0x3Du:  // u 5
            case 0x3Eu:  // u 6
               cur_src_fb = framebuffers.get(op - 0x38u);
               if(b_debug_op) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: u %u  (=> %ux%u)  (IMM)\n", cur_src_fb->fb_idx, cur_src_fb->w, cur_src_fb->h); }
               break;

            case 0x3Fu:  // u ubyte
               cur_src_fb = framebuffers.get(ifs.getU8());
               if(b_debug_op) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: u %u  (=> %ux%u)  (u8)\n", cur_src_fb->fb_idx, cur_src_fb->w, cur_src_fb->h); }
               break;

            case 0x40u:  // f 0
            case 0x41u:  // f 1
            case 0x42u:  // f 2
            case 0x43u:  // f 3
            case 0x44u:  // f 4
            case 0x45u:  // f 5
            case 0x46u:  // f 6
            case 0x47u:  // f 7
            case 0x48u:  // f 8
            case 0x49u:  // f 9
            case 0x4Au:  // f 10
            case 0x4Bu:  // f 11
            case 0x4Cu:  // f 12
            case 0x4Du:  // f 13
               palIdx = (op - 0x40u);
               if(b_debug_op) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: f %u  (IMM)\n", palIdx); }
#if MINNIE_SW_RENDER
               if(b_draw_sw_fill)
                  opFill(palIdx);
#endif // MINNIE_SW_RENDER
               break;

            case 0x4Eu:  // f ubyte
               palIdx = ifs.getU8();
               if(b_debug_op) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: f %u  (u8)\n", palIdx); }
#if MINNIE_SW_RENDER
               if(b_draw_sw_fill)
                  opFill(palIdx);
#endif // MINNIE_SW_RENDER
               break;

            case 0x4Fu:  // clear coverage alpha (AA)
               if(b_debug_op) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: f aa\n"); }
#if MINNIE_SW_RENDER
               if(b_draw_sw_fill)
                  opFillCoverageAA();
#endif // MINNIE_SW_RENDER
               break;

            case 0x50u:  // w2off
               cur_clip2d_path  = NULL;
               b_cur_clip2d_pre = YAC_FALSE;
               b_cur_clip_3d    = YAC_FALSE;
               if(b_debug_op) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: w2off\n"); }
               break;

            case 0x51u:  // w2fb
               cur_clip2d_path  = updateAndGetPathFb();
               b_cur_clip2d_pre = YAC_FALSE;
               b_cur_clip_3d    = YAC_FALSE;
               if(b_debug_op) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: w2fb\n"); }
               break;

            case 0x52u:  // w2p <pathIdx.u8>
               cur_clip2d_path = paths.getRev(ifs.getU8() + 1);
               b_cur_clip2d_pre = YAC_TRUE;
               b_cur_clip_3d    = YAC_FALSE;
               if(b_debug_op) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: w2p %u  (u8)\n", cur_clip2d_path->path_id); }
               break;

            case 0x53u:  // w2p <pathIdx.u16>
               cur_clip2d_path  = paths.getRev(ifs.getU16() + 1u);
               b_cur_clip2d_pre = YAC_TRUE;
               b_cur_clip_3d    = YAC_FALSE;
               if(b_debug_op) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: w2p %u  (u16)\n", cur_clip2d_path->path_id); }
               break;

            case 0x54u:  // w2 <pathIdx.u8>
               cur_clip2d_path  = paths.getRev(ifs.getU8() + 1u);
               b_cur_clip2d_pre = YAC_FALSE;
               b_cur_clip_3d    = YAC_FALSE;
               if(b_debug_op) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: w2 %u  (u8)\n", cur_clip2d_path->path_id); }
               break;

            case 0x55u:  // w2 <pathIdx.u16>
               cur_clip2d_path  = paths.getRev(ifs.getU16() + 1u);
               b_cur_clip2d_pre = YAC_FALSE;
               b_cur_clip_3d    = YAC_FALSE;
               if(b_debug_op) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: w2 %u  (u16)\n", cur_clip2d_path->path_id); }
               break;

            case 0x56u:  // w3fb
               cur_clip2d_path  = NULL;
               b_cur_clip2d_pre = YAC_FALSE;
               b_cur_clip_3d    = YAC_TRUE;
               if(b_debug_op) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: w3fb\n"); }
               break;

            case 0x5Fu:  // fp
               if(b_debug_op >= 2) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: fp\n"); }
               if(NULL != last_drawn_path)
               {
                  last_drawn_path->free();
               }
               break;

            case 0x60u:  // b dstX dstY
               blitDstX = sS16((ifs.getS16() * (1.0f / 4.0f)) * geo_scale_x);
               blitDstY = sS16((ifs.getS16() * (1.0f / 4.0f)) * geo_scale_y);
               if(b_debug_op >= 2) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: b %d %d [%u %u 0 0]\n", blitDstX, blitDstY, cur_src_fb->w, cur_src_fb->h); }
               break;

            case 0x61u:  // b dstX dstY w h srcX srcY (u8)
               blitDstX = sS16((ifs.getS16() * (1.0f / 4.0f)) * geo_scale_x);
               blitDstY = sS16((ifs.getS16() * (1.0f / 4.0f)) * geo_scale_y);
               blitW = sU16(ifs.getU8() * geo_scale_x);
               blitH = sU16(ifs.getU8() * geo_scale_y);
               blitSrcX = sU16(ifs.getU8() * geo_scale_x);
               blitSrcY = sU16(ifs.getU8() * geo_scale_y);
               if(b_debug_op >= 2) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: b %d %d %u %u %u %u  (u8)\n", blitDstX, blitDstY, blitW, blitH, blitSrcX, blitSrcY); }
               break;

            case 0x62u:  // b dstX dstY w h srcX srcY (u16)
               blitDstX = sS16((ifs.getS16() * (1.0f / 4.0f)) * geo_scale_x);
               blitDstY = sS16((ifs.getS16() * (1.0f / 4.0f)) * geo_scale_y);
               blitW = sU16(ifs.getU16() * geo_scale_x);
               blitH = sU16(ifs.getU16() * geo_scale_y);
               blitSrcX = sU16(ifs.getU16() * geo_scale_x);
               blitSrcY = sU16(ifs.getU16() * geo_scale_y);
               if(b_debug_op >= 2) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: b %d %d %u %u %u %u  (u16)\n", blitDstX, blitDstY, blitW, blitH, blitSrcX, blitSrcY); }
               break;

            // 0x63..0x6F: RESVD

            case 0x70u:  // mask 0
            case 0x71u:  // mask 1
            case 0x72u:  // mask 2
            case 0x73u:  // mask 3
            case 0x74u:  // mask 4
            case 0x75u:  // mask 5
            case 0x76u:  // mask 6
            case 0x77u:  // mask 7
            case 0x78u:  // mask 8
            case 0x79u:  // mask 9
            case 0x7Au:  // mask 10
            case 0x7Bu:  // mask 11
            case 0x7Cu:  // mask 12
            case 0x7Du:  // mask 13
            case 0x7Eu:  // mask 14
            case 0x7Fu:  // mask 15
               cur_mask_idx = (op - 0x70u);
               if(b_debug_op) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: a %d  (IMM)\n", cur_mask_idx); }
               break;

            case 0x80u:  // mask <u8>
               cur_mask_idx = ifs.getU8();
               if(b_debug_op) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: a %d  (u8)\n", cur_mask_idx); }
               break;

            case 0x81u:  // mask off
               cur_mask_idx = -1;
               if(b_debug_op) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: a off\n"); }
               break;

            case 0x82u:  // k / stroke_w
               cur_stroke_w = (ifs.getU8() * (1.0f / 4.0f)) * stroke_scale + stroke_offset;
               // Dprintf("[>>>] minnie::MinnieSetup::parseBuffer: set cur_stroke_w=%f  stroke_scale=%f stroke_offset=%f\n", cur_stroke_w, stroke_scale, stroke_offset);
               if(b_debug_op)
               {
                  if(cur_stroke_w <= 0.001f)
                  {
                     Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: k fill  (u8)\n");
                  }
                  else if(cur_stroke_w <= 0.25f)
                  {
                     Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: k line  (u8)\n");
                  }
                  else
                  {
                     Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: k %f\n", cur_stroke_w);
                  }
               }
               break;

            case 0x83u:  // k 0    /    k fill
               cur_stroke_w = 0.0f;
               if(b_debug_op) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: k fill\n"); }
               break;

            case 0x84u:  // p <idx>  (convex)
               if(b_polygon_aa)
               {
                  // force concave path when anti-aliasing is enabled
                  //  (note) may considerably increase the number of draw calls (3 per path/polygon)
                  //  (note) this could be optimized to two per path (+ skip stencil)
                  if(!newPath(MINNIE_PATH_TYPE_CONCAVE, "pt", "concave"))
                     return YAC_FALSE;
               }
               else
               {
                  if(!newPath(MINNIE_PATH_TYPE_CONVEX, "p", "convex"))
                     return YAC_FALSE;
               }
               break;

            case 0x85u:  // pt <idx>  (concave)
               if(b_force_concave_complex)
               {
                  if(!newPath(MINNIE_PATH_TYPE_COMPLEX, "ph", "complex"))
                     return YAC_FALSE;
               }
               else
               {
                  if(!newPath(MINNIE_PATH_TYPE_CONCAVE, "pt", "concave"))
                     return YAC_FALSE;
               }
               break;

            case 0x86u: // psub
               if(NULL != last_parent_path)
               {
                  cur_path = last_parent_path->sub_paths.addNew();
                  if(NULL != cur_path)
                  {
                     cur_path->init(allocator, 999999u/*pathIdx*/, last_parent_path->type,
                                    NULL/*pointsData*/, def_points_per_path*2u/*pointsMaxElements*/,
                                    tmpfa_extrude.elements.any, max_extruded_vertices_per_path*2u/*maxExtrudedElements*/
                                    );
                     cur_path->parent_path = last_parent_path;
                     cur_x = 0.0f;
                     cur_y = 0.0f;
                     cur_mirror_x = 0.0f;
                     cur_mirror_y = 0.0f;
                     if(b_debug_op) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: psub   (parent_path_id=%u)\n", last_parent_path->path_id); }
                  }
                  else
                  {
                     Derrorprintf("[---] minnie::MinnieSetup::parseBuffer: max sub paths(%u) exceeded\n", last_parent_path->sub_paths.max_elements);
                     return YAC_FALSE;
                  }
               }
               else
               {
                  Derrorprintf("[---] minnie::MinnieSetup::parseBuffer: 'psub' op w/o parent path\n");
                  return YAC_FALSE;
               }
               break;

            case 0x87u:  // ph <idx>  (evenodd/nonzero)
               if(!newPath(MINNIE_PATH_TYPE_COMPLEX, "ph", "complex"))
                  return YAC_FALSE;
               break;

            case 0x88u:  // l x y (unsigned 6.2)
               last_x = cur_x;
               last_y = cur_y;
               cur_x += ifs.getU8() * (1.0f / 4.0f);
               cur_y += ifs.getU8() * (1.0f / 4.0f);
               if(b_debug_op >= 2) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: l %f %f  (u6.2)\n", cur_x, cur_y); }
               cur_path->lazyBegin(last_x, last_y);
               cur_path->lineTo(cur_x, cur_y);
               cur_mirror_x = 0.0f;
               cur_mirror_y = 0.0f;
               break;

            case 0x89u:  // l x y (signed 14.2 shorts)
               last_x = cur_x;
               last_y = cur_y;
               cur_x += ifs.getS16() * (1.0f / 4.0f);
               cur_y += ifs.getS16() * (1.0f / 4.0f);
               if(b_debug_op >= 2) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: l %f %f  (s14.2)\n", cur_x, cur_y); }
               cur_path->lazyBegin(last_x, last_y);
               cur_path->lineTo(cur_x, cur_y);
               cur_mirror_x = 0.0f;
               cur_mirror_y = 0.0f;
               break;

            case 0x8Au:  // l x y (u8)
               last_x = cur_x;
               last_y = cur_y;
               // Dprintf("[>>>] minnie::MinnieSetup::parseBuffer: 0x8A l  last=(%f; %f)\n", last_x, last_y);
               cur_x += ifs.getU8();
               cur_y += ifs.getU8();
               if(b_debug_op >= 2) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: %f %f  (u8)\n", cur_x, cur_y); }
               cur_path->lazyBegin(last_x, last_y);
               cur_path->lineTo(cur_x, cur_y);
               cur_mirror_x = 0.0f;
               cur_mirror_y = 0.0f;
               break;

            case 0x8Bu:  // l x y (s6.2)
               last_x = cur_x;
               last_y = cur_y;
               cur_x += ifs.getS8() * (1.0f / 4.0f);
               cur_y += ifs.getS8() * (1.0f / 4.0f);
               if(b_debug_op >= 2) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: l %f %f  (s6.2)\n", cur_x, cur_y); }
               cur_path->lazyBegin(last_x, last_y);
               cur_path->lineTo(cur_x, cur_y);
               cur_mirror_x = 0.0f;
               cur_mirror_y = 0.0f;
               break;

            case 0x8Cu:  // l x y (s10.2)
               ifs4.begin(&ifs);
               last_x = cur_x;
               last_y = cur_y;
               cur_x += ifs4.read12s() * (1.0f / 4.0f);
               cur_y += ifs4.read12s() * (1.0f / 4.0f);
               ifs4.end();
               if(b_debug_op >= 2) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: l %f %f  (s10.2)\n", cur_x, cur_y); }
               cur_path->lazyBegin(last_x, last_y);
               cur_path->lineTo(cur_x, cur_y);
               break;

            case 0x8Du:  // pi  (immediate)
               if(!newPath(MINNIE_PATH_TYPE_IMMEDIATE, "pi", "immediate"))
                  return YAC_FALSE;
               break;

            case 0x8Eu:  // num_seg (u8)
               cur_num_seg = ifs.getU8();
               if(b_debug_op) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: j %u\n", cur_num_seg); }
               break;

            case 0x8Fu:  // num_seg (u16)
               cur_num_seg = ifs.getU16();
               if(b_debug_op) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: j %u\n", cur_num_seg); }
               break;

            case 0x90u:  // cubic spline (s6.2)
               c1x     = cur_x + (ifs.getS8() * (1.0f / 4.0f));
               c1y     = cur_y + (ifs.getS8() * (1.0f / 4.0f));
               cur_mirror_x = (ifs.getS8() * (1.0f / 4.0f));
               cur_mirror_y = (ifs.getS8() * (1.0f / 4.0f));
               dstX    = cur_x + (ifs.getS8() * (1.0f / 4.0f));
               dstY    = cur_y + (ifs.getS8() * (1.0f / 4.0f));
               c2x     = dstX - cur_mirror_x;
               c2y     = dstY - cur_mirror_y;
               if(b_debug_op >= 2) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: c %f %f %f %f %f %f  (s6.2)\n", c1x, c1y, c2x, c2y, dstX, dstY); }
               cur_path->lazyBegin(cur_x, cur_y);
               cur_path->cubicTo(cur_x, cur_y,
                                 c1x,   c1y,
                                 c2x,   c2y,
                                 dstX,  dstY,
                                 cur_num_seg,
                                 cubic_min_dist_sqr
                                 );
               cur_x   = dstX;
               cur_y   = dstY;
               break;

            case 0x91u:  // cubic spline (s8.0)
               c1x     = cur_x + ifs.getS8();
               c1y     = cur_y + ifs.getS8();
               cur_mirror_x = ifs.getS8();
               cur_mirror_y = ifs.getS8();
               dstX    = cur_x + ifs.getS8();
               dstY    = cur_y + ifs.getS8();
               c2x     = dstX - cur_mirror_x;
               c2y     = dstY - cur_mirror_y;
               if(b_debug_op >= 2) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: c %f %f %f %f %f %f  (s8.0)\n", c1x, c1y, c2x, c2y, dstX, dstY); }
               cur_path->lazyBegin(cur_x, cur_y);
               cur_path->cubicTo(cur_x, cur_y,
                                 c1x,   c1y,
                                 c2x,   c2y,
                                 dstX,  dstY,
                                 cur_num_seg,
                                 cubic_min_dist_sqr
                                 );
               cur_x   = dstX;
               cur_y   = dstY;
               break;

            case 0x92u:  // cubic spline (u8.0)
               c1x     = cur_x + ifs.getU8();
               c1y     = cur_y + ifs.getU8();
               cur_mirror_x = ifs.getU8();
               cur_mirror_y = ifs.getU8();
               dstX    = cur_x + ifs.getU8();
               dstY    = cur_y + ifs.getU8();
               c2x     = dstX - cur_mirror_x;
               c2y     = dstY - cur_mirror_y;
               if(b_debug_op >= 2) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: c %f %f %f %f %f %f  (u8.0)\n", c1x, c1y, c2x, c2y, dstX, dstY); }
               cur_path->lazyBegin(cur_x, cur_y);
               cur_path->cubicTo(cur_x, cur_y,
                                 c1x,   c1y,
                                 c2x,   c2y,
                                 dstX,  dstY,
                                 cur_num_seg,
                                 cubic_min_dist_sqr
                                 );
               cur_x   = dstX;
               cur_y   = dstY;
               break;

            case 0x93u:  // cubic spline (s14.2)
               c1x     = cur_x + (ifs.getS16() * (1.0f / 4.0f));
               c1y     = cur_y + (ifs.getS16() * (1.0f / 4.0f));
               cur_mirror_x = (ifs.getS16() * (1.0f / 4.0f));
               cur_mirror_y = (ifs.getS16() * (1.0f / 4.0f));
               if(b_debug_cubic) { Dprintf("[trc] minnie::MinnieSetup::parseBuffer: cur=(%f;%f) mirror=(%f;%f)", cur_x, cur_y, cur_mirror_x, cur_mirror_y); }
               dstX    = cur_x + (ifs.getS16() * (1.0f / 4.0f));
               dstY    = cur_y + (ifs.getS16() * (1.0f / 4.0f));
               c2x     = dstX - cur_mirror_x;
               c2y     = dstY - cur_mirror_y;
               if(b_debug_op >= 2) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: c %f %f %f %f %f %f  (s14.2)\n", c1x, c1y, c2x, c2y, dstX, dstY); }
               cur_path->lazyBegin(cur_x, cur_y);
               cur_path->cubicTo(cur_x, cur_y,
                                 c1x,   c1y,
                                 c2x,   c2y,
                                 dstX,  dstY,
                                 cur_num_seg,
                                 cubic_min_dist_sqr
                                 );
               cur_x   = dstX;
               cur_y   = dstY;
               break;

            case 0x94u:  // cubic spline (s10.2)
               ifs4.begin(&ifs);
               c1x     = cur_x + (ifs4.read12s() * (1.0f / 4.0f));
               c1y     = cur_y + (ifs4.read12s() * (1.0f / 4.0f));
               cur_mirror_x = (ifs4.read12s() * (1.0f / 4.0f));
               cur_mirror_y = (ifs4.read12s() * (1.0f / 4.0f));
               if(b_debug_cubic) { Dprintf("[trc] minnie::MinnieSetup::parseBuffer: cur=(%f;%f) mirror=(%f;%f)", cur_x, cur_y, cur_mirror_x, cur_mirror_y); }
               dstX    = cur_x + (ifs4.read12s() * (1.0f / 4.0f));
               dstY    = cur_y + (ifs4.read12s() * (1.0f / 4.0f));
               ifs4.end();
               c2x     = dstX - cur_mirror_x;
               c2y     = dstY - cur_mirror_y;
               if(b_debug_op >= 2) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: c %f %f %f %f %f %f  (s10.2)\n", c1x, c1y, c2x, c2y, dstX, dstY); }
               cur_path->lazyBegin(cur_x, cur_y);
               cur_path->cubicTo(cur_x, cur_y,
                                 c1x,   c1y,
                                 c2x,   c2y,
                                 dstX,  dstY,
                                 cur_num_seg,
                                 cubic_min_dist_sqr
                                 );
               cur_x   = dstX;
               cur_y   = dstY;
               break;

            case 0x95u:  // m -(unsigned 8.0)
               cur_x -= ifs.getU8();
               cur_y -= ifs.getU8();
               if(b_debug_op) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: m %f;%f  (-u8.0)\n", cur_x, cur_y); }
               break;

            case 0x96u:  // m (unsigned 8.0 * 2)
               cur_x += (ifs.getU8() + 1u) * 2.0f;
               cur_y += (ifs.getU8() + 1u) * 2.0f;
               if(b_debug_op) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: m %f;%f  (u8.0*2)\n", cur_x, cur_y); }
               break;

            // 0x95..0x97: RESVD

            case 0x98u:  // cubic spline mirror (s6.2)
               c1x     = cur_x + cur_mirror_x;
               c1y     = cur_y + cur_mirror_y;
               cur_mirror_x = (ifs.getS8() * (1.0f / 4.0f));
               cur_mirror_y = (ifs.getS8() * (1.0f / 4.0f));
               dstX    = cur_x + (ifs.getS8() * (1.0f / 4.0f));
               dstY    = cur_y + (ifs.getS8() * (1.0f / 4.0f));
               c2x     = dstX - cur_mirror_x;
               c2y     = dstY - cur_mirror_y;
               if(b_debug_op >= 2) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: s %f %f %f %f %f %f  (s6.2)\n", c1x, c1y, c2x, c2y, dstX, dstY); }
               cur_path->lazyBegin(cur_x, cur_y);
               cur_path->cubicTo(cur_x, cur_y,
                                 c1x,   c1y,
                                 c2x,   c2y,
                                 dstX,  dstY,
                                 cur_num_seg,
                                 cubic_min_dist_sqr
                                 );
               cur_x   = dstX;
               cur_y   = dstY;
               break;

            case 0x99u:  // cubic spline mirror (s8.0)
               c1x     = cur_x + cur_mirror_x;
               c1y     = cur_y + cur_mirror_y;
               cur_mirror_x = ifs.getS8();
               cur_mirror_y = ifs.getS8();
               dstX    = cur_x + ifs.getS8();
               dstY    = cur_y + ifs.getS8();
               c2x     = dstX - cur_mirror_x;
               c2y     = dstY - cur_mirror_y;
               if(b_debug_op >= 2) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: s %f %f %f %f %f %f  (s8.0)\n", c1x, c1y, c2x, c2y, dstX, dstY); }
               cur_path->lazyBegin(cur_x, cur_y);
               cur_path->cubicTo(cur_x, cur_y,
                                 c1x,   c1y,
                                 c2x,   c2y,
                                 dstX,  dstY,
                                 cur_num_seg,
                                 cubic_min_dist_sqr
                                 );
               cur_x   = dstX;
               cur_y   = dstY;
               break;

            case 0x9Au:  // cubic spline mirror (u8.0)
               c1x     = cur_x + cur_mirror_x;
               c1y     = cur_y + cur_mirror_y;
               cur_mirror_x = ifs.getU8();
               cur_mirror_y = ifs.getU8();
               dstX    = cur_x + ifs.getU8();
               dstY    = cur_y + ifs.getU8();
               c2x     = dstX - cur_mirror_x;
               c2y     = dstY - cur_mirror_y;
               if(b_debug_op >= 2) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: s %f %f %f %f %f %f  (u8.0)\n", c1x, c1y, c2x, c2y, dstX, dstY); }
               cur_path->lazyBegin(cur_x, cur_y);
               cur_path->cubicTo(cur_x, cur_y,
                                 c1x,   c1y,
                                 c2x,   c2y,
                                 dstX,  dstY,
                                 cur_num_seg,
                                 cubic_min_dist_sqr
                                 );
               cur_x   = dstX;
               cur_y   = dstY;
               break;

            case 0x9Bu:  // cubic spline mirror (s14.2)
               c1x     = cur_x + cur_mirror_x;
               c1y     = cur_y + cur_mirror_y;
               cur_mirror_x = (ifs.getS16() * (1.0f / 4.0f));
               cur_mirror_y = (ifs.getS16() * (1.0f / 4.0f));
               dstX    = cur_x + (ifs.getS16() * (1.0f / 4.0f));
               dstY    = cur_y + (ifs.getS16() * (1.0f / 4.0f));
               c2x     = dstX - cur_mirror_x;
               c2y     = dstY - cur_mirror_y;
               if(b_debug_op >= 2) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: s %f %f %f %f %f %f  (s14.2)\n", c1x, c1y, c2x, c2y, dstX, dstY); }
               cur_path->lazyBegin(cur_x, cur_y);
               cur_path->cubicTo(cur_x, cur_y,
                                 c1x,   c1y,
                                 c2x,   c2y,
                                 dstX,  dstY,
                                 cur_num_seg,
                                 cubic_min_dist_sqr
                                 );
               cur_x   = dstX;
               cur_y   = dstY;
               break;

            // 0x9C..0x9D: RESVD

            case 0x9Eu:  // arc (s14.2)
               rx        = ifs.getS16() * (1.0f / 4.0f);
               ry        = ifs.getS16() * (1.0f / 4.0f);
               rotAndFlags = ifs.getU16();
               xrot      = ((rotAndFlags >> 2)&16383u) * ((sF32)sM_2PI / (512.0f*32));
               if(b_debug_arc >= 2 && (xrot != 0.0f)) { Dprintf("[trc] minnie::MinnieSetup::parseBuffer: arc rotAndFlags=%u xrot=%f\n", rotAndFlags, (xrot*(360.0f/sM_2PI))); }
               bLargeArc = rotAndFlags & (1u << 0);
               bArcSweep = (rotAndFlags & (1u << 1)) >> 1;
               dstX      = cur_x + (ifs.getS16() * (1.0f / 4.0f));
               dstY      = cur_y + (ifs.getS16() * (1.0f / 4.0f));
               if(b_debug_op) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: arc %f %f %f %d %d %f %f (#seg=%u) (s14.2)\n", rx, ry, xrot, bLargeArc, bArcSweep, dstX, dstY, cur_num_seg); }
               cur_path->lazyBegin(cur_x, cur_y);
               cur_path->arcTo(cur_x, cur_y,
                               rx, ry,
                               xrot,
                               bLargeArc,
                               bArcSweep,
                               dstX, dstY,
                               cur_num_seg
                               );
               cur_x   = dstX;
               cur_y   = dstY;
               break;

            case 0x9Fu:  // arc (f32)
               rx        = ifs.getF32();
               ry        = ifs.getF32();
               rotAndFlags = ifs.getU16();
               xrot      = ((rotAndFlags >> 2)&16383u) * ((sF32)sM_2PI / (512.0f*32));
               if(b_debug_arc >= 2 && (xrot != 0.0f)) { Dprintf("[trc] minnie::MinnieSetup::parseBuffer: arc rotAndFlags=%u xrot=%f\n", rotAndFlags, (xrot*(360.0f/sM_2PI))); }
               bLargeArc = rotAndFlags & (1u << 0);
               bArcSweep = (rotAndFlags & (1u << 1)) >> 1;
               dstX      = cur_x + ifs.getF32();
               dstY      = cur_y + ifs.getF32();
               if(b_debug_op) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: arc %f %f %f %d %d %f %f (#seg=%u) (f32)\n", rx, ry, xrot, bLargeArc, bArcSweep, dstX, dstY, cur_num_seg); }
               cur_path->lazyBegin(cur_x, cur_y);
               cur_path->arcTo(cur_x, cur_y,
                               rx, ry,
                               xrot,
                               bLargeArc,
                               bArcSweep,
                               dstX, dstY,
                               cur_num_seg
                               );
               cur_x   = dstX;
               cur_y   = dstY;
               break;

            case 0xA0u:  // r (u6.2)
               w = ifs.getU8() * (1.0f / 4.0f);
               h = ifs.getU8() * (1.0f / 4.0f);
               if(b_debug_op) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: r %f %f  (u6.2)\n", w, h); }
               if(MINNIE_PATH_TYPE_IMMEDIATE == cur_path->type)
               {
                  (void)beginDrawListOpRect(w, h);
               }
               else
               {
                  cur_path->rect(cur_x, cur_y, w, h);
               }
               break;

            case 0xA1u:  // r (u14.2)
               w = ifs.getU16() * (1.0f / 4.0f);
               h = ifs.getU16() * (1.0f / 4.0f);
               if(b_debug_op) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: r %f %f  (u14.2)\n", w, h); }
               if(MINNIE_PATH_TYPE_IMMEDIATE == cur_path->type)
               {
                  (void)beginDrawListOpRect(w, h);
               }
               else
               {
                  cur_path->rect(cur_x, cur_y, w, h);
               }
               break;

            case 0xA2u:  // r (u8.0)
               w = ifs.getU8();
               h = ifs.getU8();
               if(b_debug_op) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: r %f %f  (u8.0)\n", w, h); }
               if(MINNIE_PATH_TYPE_IMMEDIATE == cur_path->type)
               {
                  (void)beginDrawListOpRect(w, h);
               }
               else
               {
                  cur_path->rect(cur_x, cur_y, w, h);
               }
               break;

            case 0xA3u:  // r (u8.0 even)
               w = (sF32)( (ifs.getU8() << 1) );
               h = (sF32)( (ifs.getU8() << 1) );
               if(b_debug_op) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: r %f %f  (u8.0*2)\n", w, h); }
               if(MINNIE_PATH_TYPE_IMMEDIATE == cur_path->type)
               {
                  (void)beginDrawListOpRect(w, h);
               }
               else
               {
                  cur_path->rect(cur_x, cur_y, w, h);
               }
               break;

            case 0xA4:  // r (f32)
               w = ifs.getF32();
               h = ifs.getF32();
               rx = ifs.getF32();
               ry = ifs.getF32();
               if(b_debug_op) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: r %f %f %f %f  (f32)\n", w, h, rx, ry); }
               if(MINNIE_PATH_TYPE_IMMEDIATE == cur_path->type)
               {
                  (void)beginDrawListOpRoundRect(w, h, rx, ry);
               }
               else
               {
                  cur_path->roundRect(cur_x, cur_y, w, h, rx, ry, cur_num_seg, cubic_min_dist_sqr);
               }
               break;

            case 0xA5:  // r (u14.2)
               w = ifs.getU16() * (1.0f / 4.0f);
               h = ifs.getU16() * (1.0f / 4.0f);
               rx = ifs.getU16() * (1.0f / 4.0f);
               ry = ifs.getU16() * (1.0f / 4.0f);
               if(b_debug_op) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: r %f %f %f %f  (u14.2)\n", w, h, rx, ry); }
               if(MINNIE_PATH_TYPE_IMMEDIATE == cur_path->type)
               {
                  (void)beginDrawListOpRoundRect(w, h, rx, ry);
               }
               else
               {
                  cur_path->roundRect(cur_x, cur_y, w, h, rx, ry, cur_num_seg, cubic_min_dist_sqr);
               }
               break;

            case 0xA6:  // r (u8*2)
               w = ifs.getU8() * 2.0f;
               h = ifs.getU8() * 2.0f;
               rx = ifs.getU8() * 2.0f;
               ry = ifs.getU8() * 2.0f;
               if(b_debug_op) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: r %f %f %f %f  (u8*2)\n", w, h, rx, ry); }
               if(MINNIE_PATH_TYPE_IMMEDIATE == cur_path->type)
               {
                  (void)beginDrawListOpRoundRect(w, h, rx, ry);
               }
               else
               {
                  cur_path->roundRect(cur_x, cur_y, w, h, rx, ry, cur_num_seg, cubic_min_dist_sqr);
               }
               break;

            case 0xB0u:  // e (u6.2)
               rx = ifs.getU8() * (1.0f / 4.0f);
               ry = ifs.getU8() * (1.0f / 4.0f);
               if(b_debug_op) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: e %f %f  (u6.2)\n", rx, ry); }
               if(MINNIE_PATH_TYPE_IMMEDIATE == cur_path->type)
               {
                  (void)beginDrawListOpEllipse(rx, ry);
               }
               else
               {
                  cur_path->ellipse(cur_x, cur_y, rx, ry, cur_num_seg);
               }
               break;

            case 0xB1u:  // e (u14.2)
               rx = ifs.getU16() * (1.0f / 4.0f);
               ry = ifs.getU16() * (1.0f / 4.0f);
               if(b_debug_op) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: e %f %f  (u14.2)\n", rx, ry); }
               // Dprintf("[>>>] minnie::MinnieSetup::parseBuffer: ellipse cur_path->type=%d\n", cur_path->type);
               if(MINNIE_PATH_TYPE_IMMEDIATE == cur_path->type)
               {
                  (void)beginDrawListOpEllipse(rx, ry);
               }
               else
               {
                  cur_path->ellipse(cur_x, cur_y, rx, ry, cur_num_seg);
               }
               break;

            case 0xB2u:  // e (u8.0)
               rx = (sF32)( ifs.getU8() );
               ry = (sF32)( ifs.getU8() );
               if(b_debug_op) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: e %f %f  (u8.0)\n", rx, ry); }
               if(MINNIE_PATH_TYPE_IMMEDIATE == cur_path->type)
               {
                  (void)beginDrawListOpEllipse(rx, ry);
               }
               else
               {
                  cur_path->ellipse(cur_x, cur_y, rx, ry, cur_num_seg);
               }
               break;

            case 0xB3u:  // e (u8.0 even)
               rx = (sF32)( (ifs.getU8() << 1) );
               ry = (sF32)( (ifs.getU8() << 1) );
               if(b_debug_op) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: e %f %f  (u8.0*2)\n", rx, ry); }
               if(MINNIE_PATH_TYPE_IMMEDIATE == cur_path->type)
               {
                  (void)beginDrawListOpEllipse(rx, ry);
               }
               else
               {
                  cur_path->ellipse(cur_x, cur_y, rx, ry, cur_num_seg);
               }
               break;

            case 0xB4u:  // circle (u14.2)
               r = ifs.getU16() * (1.0f / 4.0f);
               if(b_debug_op) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: circle %f  (u14.2)\n", r); }
               if(MINNIE_PATH_TYPE_IMMEDIATE == cur_path->type)
               {
                  (void)beginDrawListOpEllipse(r, r);
               }
               else
               {
                  cur_path->circle(cur_x, cur_y, r, cur_num_seg);
               }
               break;

            case 0xC0u: // v <pathIdx> <sx> <sy> <ang> (scale+rotate)
               // (todo) remove
               /* oPath <= paths.get(ifs.getU8()); */
               /* sx  =  ifs.getS16() / 4096.0f; */
               /* sy  =  ifs.getS16() / 4096.0f; */
               /* ang = (ifs.getU16() & 16383) * (360.0f / 16384.0f); */
               /* if(b_debug_op) trace "[dbg] v "+opath->path_id+" "+sx+" "+sy+" "+ang+"  (u8)"; */
               break;

            case 0xC1u: // v <pathIdx> <sx> <sy> <ang> (scale+rotate)
               // (todo) remove
               /* oPath <= paths.get(ifs.getU16()); */
               /* sx  =  ifs.getS16() / 4096.0f; */
               /* sy  =  ifs.getS16() / 4096.0f; */
               /* ang = (ifs.getU16() & 16383) * (360.0f / 16384.0f); */
               /* if(b_debug_op) trace "[dbg] v "+opath->path_id+" "+sx+" "+sy+" "+ang+"  (u16)"; */
               break;

            case 0xC2u: // v <pathIdx>
               // (todo) remove
               /* oPath <= paths.get(ifs.getU8()); */
               /* if(b_debug_op) trace "[dbg] v "+opath->path_id+" "+sx+" "+sy+" "+ang+"  (u8)"; */
               break;

            case 0xC3u: // v <pathIdx>
               // (todo) remove
               /* oPath <= paths.get(ifs.getU16()); */
               /* if(b_debug_op) trace "[dbg] v "+opath->path_id+" "+sx+" "+sy+" "+ang+"  (u16)"; */
               break;

            case 0xD0u: // d <pathIdx>
               pathIdx = ifs.getU8();
               oPath = paths.getRev(pathIdx);
               last_drawn_path = oPath;
               if(NULL != oPath)
               {
                  if(b_debug_op) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: d %u  (u8)\n", pathIdx); }
                  drawMultiPath(oPath, 0/*mode=notransform*/);
               }
               else
               {
                  Derrorprintf("[---] minnie::MinnieSetup::parseBuffer: 0xD0: pathIdx=%u oPath=NULL!!\n", pathIdx);
               }
               break;

            case 0xD1u: // d <pathIdx>
               pathIdx = ifs.getU16();
               oPath = paths.getRev(pathIdx);
               last_drawn_path = oPath;
               if(NULL != oPath)
               {
                  if(b_debug_op) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: d %u  (u16)\n", pathIdx); }
                  drawMultiPath(oPath, 0/*mode=no transform*/);
               }
               else
               {
                  Derrorprintf("[---] minnie::MinnieSetup::parseBuffer: 0xD1: pathIdx=%u oPath=NULL!!\n", pathIdx);
               }
               break;

            case 0xD2u: // d2 <pathIdx>
               pathIdx = ifs.getU8();
               oPath = paths.getRev(pathIdx);
               last_drawn_path = oPath;
               if(NULL != oPath)
               {
                  if(b_debug_op) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: d2 %u  (u8)\n", pathIdx); }
                  drawMultiPath(oPath, 1/*mode=transform2d*/);
               }
               else
               {
                  Derrorprintf("[---] 0xD2: minnie::MinnieSetup::parseBuffer: pathIdx=%u oPath=NULL!!\n", pathIdx);
               }
               break;

            case 0xD3u: // d3 <pathIdx>
               pathIdx = ifs.getU8();
               oPath = paths.getRev(pathIdx);
               last_drawn_path = oPath;
               if(NULL != oPath)
               {
                  if(b_debug_op) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: d3 %u  (u8)\n", pathIdx); }
                  drawMultiPath(oPath, 2/*mode=transform3d*/);
               }
               else
               {
                  Derrorprintf("[---] minnie::MinnieSetup::parseBuffer: 0xD3: pathIdx=%u oPath=NULL!!\n", pathIdx);
               }
               break;

            case 0xD4: // d2 <pathIdx>
               pathIdx = ifs.getU16();
               oPath = paths.getRev(pathIdx);
               last_drawn_path = oPath;
               if(NULL != oPath)
               {
                  if(b_debug_op) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: d2 %u  (u16)\n", pathIdx); }
                  drawMultiPath(oPath, 1/*mode=transform2d*/);
               }
               else
               {
                  Derrorprintf("[---] minnie::MinnieSetup::parseBuffer: 0xD4: pathIdx=%u oPath=NULL!!\n", pathIdx);
               }
               break;

            case 0xD5: // d3 <pathIdx>
               pathIdx = ifs.getU16();
               oPath = paths.getRev(pathIdx);
               last_drawn_path = oPath;
               if(NULL != oPath)
               {
                  if(b_debug_op) { Dprintf("[dbg] minnie::MinnieSetup::parseBuffer: d3 %u  (u16)\n", pathIdx); }
                  drawMultiPath(oPath, 2/*mode=transform3d*/);
               }
               else
               {
                  Derrorprintf("[---] minnie::MinnieSetup::parseBuffer: 0xD5: pathIdx=%u oPath=NULL!!\n", pathIdx);
               }
               break;

            case 0xFEu: // y
               if(b_debug_op) { Dprintf("[dbg] y\n"); }
               endPath(YAC_FALSE/*bClosed*/);
               break;

            case 0xFFu: // z
               if(b_debug_op) { Dprintf("[dbg] z\n"); }
               endPath(YAC_TRUE/*bClosed*/);
               break;

         }
      }

      return YAC_FALSE;
   }

   // <method.png>
#ifdef SHADERVG_SCRIPT_API
   void setFramebufferOverride(const sUI _fbIdx, void *_pixelData, const sUI _w, const sUI _h, const sUI _pitch) {
      Dprintf("[dbg] minnie::MinnieSetup::setFramebufferOverride: fbIdx=%u pixels=%p w=%u h=%u pitch=%u\n", _fbIdx, _pixelData, _w, _h, _pitch);
      FramebufferOverride *fbOver = &framebuffer_overrides[_fbIdx];
      fbOver->pixels.any = _pixelData;
      fbOver->w     = _w;
      fbOver->h     = _h;
      fbOver->pitch = _pitch;
   }
#endif // SHADERVG_SCRIPT_API

   // <method.png>
   sU32 initScratchBuffers(void *_data, sU32 _dataSz,
                           sU32 _defPointsPerPath           =  200u,
                           sU32 _maxPointsPerPath           =  200u,
                           sU32 _maxClippedPointsPerPath    =  260u,
                           sU32 _maxExtrudedVerticesPerPath =  768u,
                           sU32 _maxClippedTrisPerPath      =  768u
                           ) {
      memptr_t m; m.any = _data;
      memptr_t mStart = m;
      Dprintf("[trc] minnie::MinnieSetup::initScratchBuffers: data=%p dataSz=%u\n", _data, _dataSz);

      def_points_per_path            = _defPointsPerPath;
      max_extruded_vertices_per_path = _maxExtrudedVerticesPerPath;

      // (todo) identify scratchbuffers that can be shared (i.e. not needed simultaneously)

      tmpfa_extrude.init(NULL/*allocator*/, _maxExtrudedVerticesPerPath * 2u, m.any);
      m.f32 += tmpfa_extrude.max_elements;
      // Dprintf("[>>>] minnie::MinnieSetup::initScratchBuffers: tmpfa_extrude=%p elements=%p max=%u\n", &tmpfa_extrude, tmpfa_extrude.elements.any, tmpfa_extrude.max_elements);

      tmpfa_points2.init(NULL/*allocator*/, _maxPointsPerPath * 2u, m.any);
      m.f32 += tmpfa_points2.max_elements;

      tmpia_tesselate_concave.init(NULL/*allocator*/, _maxPointsPerPath, m.any);
      m.s32 += tmpia_tesselate_concave.max_elements;

      tmpfa_clip2.init(NULL/*allocator*/, _maxClippedPointsPerPath * 2u, m.any);
      m.f32 += tmpfa_clip2.max_elements;

      tmpfa_clip2d_tmp1.init(NULL/*allocator*/, _maxClippedPointsPerPath * 2u, m.any);
      m.f32 += tmpfa_clip2d_tmp1.max_elements;

      tmpfa_va3.init(NULL/*allocator*/, _maxClippedPointsPerPath * 3u, m.any);
      m.f32 += tmpfa_va3.max_elements;

      tmpfa_clip3.init(NULL/*allocator*/, _maxClippedPointsPerPath * 3u, m.any);
      m.f32 += tmpfa_clip3.max_elements;

      tmpia_clip3.init(NULL/*allocator*/, _maxClippedTrisPerPath * 3u, m.any);
      m.s32 += tmpia_clip3.max_elements;

      tmpia_clip2.init(NULL/*allocator*/, _maxClippedTrisPerPath * 3u, m.any);
      m.s32 += tmpia_clip2.max_elements;

      tmpia_clip_ia_tri_in.init(NULL/*allocator*/, 3*4, m.any);
      m.s32 += tmpia_clip_ia_tri_in.max_elements;

      tmpia_clip_ia_tri_out.init(NULL/*allocator*/, 3*4, m.any);
      m.s32 += tmpia_clip_ia_tri_out.max_elements;

      tmpfa_proj2.init(NULL/*allocator*/, _maxClippedTrisPerPath * 2u*3u, m.any);
      m.f32 += tmpfa_proj2.max_elements;

      // Dprintf("[>>>] minnie::MinnieSetup::initScratchBuffers: m.any=%p mStart.any=%p => reqSz=%u\n", m.any, mStart.any, (sU32)(m.u8 - mStart.u8));

#if MINNIE_ALLOC_DEBUG
      if(NULL != _data) // not probing ?
         minnie_alloc_debug_print_stats();
#endif // MINNIE_ALLOC_DEBUG

      // (note) caller must check that scratch buffer is large enough
      return (sU32)(m.u8 - mStart.u8);
   }

}; // end MinnieSetup

} // end namespace minnie

#endif // MINNIE_IMPLEMENTATION ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~


#if MINNIE_PROCEDURAL_API

// --------------------------------------------------------------------------
// -                                                                        -
// -                            procedural API                              -
// -                                                                        -
// --------------------------------------------------------------------------

// forward declarations
#ifdef __cplusplus
extern "C" {
#endif // __cplusplus

#ifdef MINNIE_USE_CONTEXT_ARG
#define Dmin_fxn_decl(ret, name, ...) ret YAC_CALL name##Impl (minnie_context_t _ctx, __VA_ARGS__)
#define Dmin_fxn_decl_void(ret, name) ret YAC_CALL name##Impl (minnie_context_t _ctx)
#define Dmin_fxn_impl(ret, name, ...) ret name##Impl (minnie_context_t _ctx, __VA_ARGS__)
#define Dmin_fxn_impl_void(ret, name) ret name##Impl (minnie_context_t _ctx)
#define Dmin_fxn_ctx minnie::MinnieSetup *ctx = (minnie::MinnieSetup*)_ctx
#define Dmin_context_local minnie_context_t minnie_context = _ctx; (void)minnie_context
#else
#define Dmin_fxn_decl(ret, name, ...) ret name (__VA_ARGS__)
#define Dmin_fxn_decl_void(ret, name) ret name (void)
#define Dmin_fxn_impl(ret, name, ...) ret name (__VA_ARGS__)
#define Dmin_fxn_impl_void(ret, name) ret name (void)
#define Dmin_fxn_ctx minnie::MinnieSetup *ctx = (minnie::MinnieSetup*)minnie_context; (void)ctx
#define Dmin_context_local while(0)
#endif // MINNIE_USE_CONTEXT_ARG

minnie_context_t YAC_CALL minContextCreate (void);
void YAC_CALL minContextBind (minnie_context_t _context);
void YAC_CALL minContextDestroy (minnie_context_t _context);

#ifdef SHADERVG_SCRIPT_API
// (todo) use ids
YF YAC_Object *YAC_CALL _minContextCreate (void);
YF void YAC_CALL _minContextBind (YAC_Object *_context);
YF void YAC_CALL _minContextDestroy (YAC_Object *_context);
#endif // SHADERVG_SCRIPT_API

// YF void YAC_CALL minOnOpen (void);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minOnOpen() minOnOpenImpl(minnie_context)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl_void(void, minOnOpen);

// YF void YAC_CALL minBegin(void);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minBegin() minBeginImpl(minnie_context)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl_void(void, minBegin);

// YF void YAC_CALL minEnd(void);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minEnd() minEndImpl(minnie_context)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl_void(void, minEnd);

// YF void YAC_CALL minFreeDynamic(void);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minFreeDynamic() minFreeDynamicImpl(minnie_context)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl_void(void, minFreeDynamic);

// YF void YAC_CALL minSetStrokeScale(sF32 _scale);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minSetStrokeScale(...) minSetStrokeScaleImpl(minnie_context, __VA_ARGS__)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl(void, minSetStrokeScale, sF32 _scale);

// YF void YAC_CALL minSetStrokeOffset(sF32 _offset);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minSetStrokeOffset(...) minSetStrokeOffsetImpl(minnie_context, __VA_ARGS__)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl(void, minSetStrokeOffset, sF32 _offset);

// YF sUI YAC_CALL minGetWidth(void);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minGetWidth() minGetWidthImpl(minnie_context)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl_void(sUI, minGetWidth);

// YF sUI YAC_CALL minGetHeight(void);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minGetHeight() minGetHeightImpl(minnie_context)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl_void(sUI, minGetHeight);

// YF sUI YAC_CALL minGetColorByIndex(sUI _idx);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minGetColorByIndex(...) minGetColorByIndexImpl(minnie_context, __VA_ARGS__)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl(sUI, minGetColorByIndex, sUI _idx);

#ifdef SHADERVG_SCRIPT_API
// MINNIE_SW_RENDER
// YF sBool YAC_CALL minSetFramebufferOverride (sUI _fbIdx, YAC_Object *_pixels, sUI _w, sUI _h, sUI _pitch);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minSetFramebufferOverride(...) minSetFramebufferOverrideImpl(minnie_context, __VA_ARGS__)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl(sBool, minSetFramebufferOverride, sUI _fbIdx, YAC_Object *_pixels, sUI _w, sUI _h, sUI _pitch);
#endif // SHADERVG_SCRIPT_API

// YF sUI YAC_CALL minInitScratchBuffers (YAC_Buffer *_buf, sUI _defPointsPerPath, sUI _maxPointsPerPath, sUI _maxClippedPointsPerPath, sUI _maxExtrudedVerticesPerPath, sUI _maxClippedTrisPerPath);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minInitScratchBuffers(...) minInitScratchBuffersImpl(minnie_context, __VA_ARGS__)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl(sUI, minInitScratchBuffers, YAC_Buffer *_buf, sUI _defPointsPerPath, sUI _maxPointsPerPath, sUI _maxClippedPointsPerPath, sUI _maxExtrudedVerticesPerPath, sUI _maxClippedTrisPerPath);

// YF sBool YAC_CALL minParseBuffer(YAC_Buffer *_buf);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minParseBuffer(...) minParseBufferImpl(minnie_context, __VA_ARGS__)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl(sBool, minParseBuffer, YAC_Buffer *_buf);

// YF void YAC_CALL minDebugPrintAllocStats(void);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minDebugPrintAllocStats() minDebugPrintAllocStatsImpl(minnie_context)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl_void(void, minDebugPrintAllocStats);

// YF void YAC_CALL minDebugPrintPathStats(void);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minDebugPrintPathStats() minDebugPrintPathStatsImpl(minnie_context)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl_void(void, minDebugPrintPathStats);

// YF void YAC_CALL minResetAllocStats(void);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minResetAllocStats() minResetAllocStatsImpl(minnie_context)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl_void(void, minResetAllocStats);

// YF sUI YAC_CALL minGetTotalNumPoints(void);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minGetTotalNumPoints() minGetTotalNumPointsImpl(minnie_context)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl_void(sUI, minGetTotalNumPoints);

// YF sUI YAC_CALL minGetTotalNumLines(void);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minGetTotalNumLines() minGetTotalNumLinesImpl(minnie_context)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl_void(sUI, minGetTotalNumLines);

// YF sUI YAC_CALL minGetTotalNumLineStrips(void);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minGetTotalNumLineStrips() minGetTotalNumLineStripsImpl(minnie_context)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl_void(sUI, minGetTotalNumLineStrips);

// YF sUI YAC_CALL minGetTotalNumTris(void);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minGetTotalNumTris() minGetTotalNumTrisImpl(minnie_context)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl_void(sUI, minGetTotalNumTris);

// YF sUI YAC_CALL minGetTotalNumTrisTex(void);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minGetTotalNumTrisTex() minGetTotalNumTrisTexImpl(minnie_context)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl_void(sUI, minGetTotalNumTrisTex);

// YF sUI YAC_CALL minGetTotalNumRects(void);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minGetTotalNumRects() minGetTotalNumRectsImpl(minnie_context)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl_void(sUI, minGetTotalNumRects);

// YF sUI YAC_CALL minGetTotalNumEllipses(void);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minGetTotalNumEllipses() minGetTotalNumEllipsesImpl(minnie_context)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl_void(sUI, minGetTotalNumEllipses);

// YF void YAC_CALL minSetEnableDraw(sBool _bEnable);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minSetEnableDraw(...) minSetEnableDrawImpl(minnie_context, __VA_ARGS__)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl(void, minSetEnableDraw, sBool _bEnable);

// YF void YAC_CALL minSetEnableDrawSW(sBool _bEnable);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minSetEnableDrawSW(...) minSetEnableDrawSWImpl(minnie_context, __VA_ARGS__)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl(void, minSetEnableDrawSW, sBool _bEnable);

// YF void YAC_CALL minSetEnableRenderStrokes(sBool _bEnable);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minSetEnableRenderStrokes(...) minSetEnableRenderStrokesImpl(minnie_context, __VA_ARGS__)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl(void, minSetEnableRenderStrokes, sBool _bEnable);

// YF sBool YAC_CALL minGetEnableRenderStrokes(void);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minGetEnableRenderStrokes() minGetEnableRenderStrokesImpl(minnie_context)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl_void(sBool, minGetEnableRenderStrokes);

// YF void YAC_CALL minSetEnableRenderJoinCap(sBool _bEnable);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minSetEnableRenderJoinCap(...) minSetEnableRenderJoinCapImpl(minnie_context, __VA_ARGS__)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl(void, minSetEnableRenderJoinCap, sBool _bEnable);

// YF sBool YAC_CALL minGetEnableRenderJoinCap(void);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minGetEnableRenderJoinCap() minGetEnableRenderJoinCapImpl(minnie_context)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl_void(sBool, minGetEnableRenderJoinCap);

// YF void YAC_CALL minSetEnableRenderFillConcave(sBool _bEnable);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minSetEnableRenderFillConcave(...) minSetEnableRenderFillConcaveImpl(minnie_context, __VA_ARGS__)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl(void, minSetEnableRenderFillConcave, sBool _bEnable);

// YF sBool YAC_CALL minGetEnableRenderFillConcave(void);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minGetEnableRenderFillConcave() minGetEnableRenderFillConcaveImpl(minnie_context)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl_void(sBool, minGetEnableRenderFillConcave);

// YF void YAC_CALL minSetEnableRenderFillComplex(sBool _bEnable);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minSetEnableRenderFillComplex(...) minSetEnableRenderFillComplexImpl(minnie_context, __VA_ARGS__)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl(void, minSetEnableRenderFillComplex, sBool _bEnable);

// YF sBool YAC_CALL minGetEnableRenderFillComplex(void);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minGetEnableRenderFillComplex() minGetEnableRenderFillComplexImpl(minnie_context)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl_void(sBool, minGetEnableRenderFillComplex);

// YF void YAC_CALL minSetEnableEdgeAA(sBool _bEnable);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minSetEnableEdgeAA(...) minSetEnableEdgeAAImpl(minnie_context, __VA_ARGS__)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl(void, minSetEnableEdgeAA, sBool _bEnable);

// YF sBool YAC_CALL minGetEnableEdgeAA(void);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minGetEnableEdgeAA() minGetEnableEdgeAAImpl(minnie_context)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl_void(sBool, minGetEnableEdgeAA);

// YF void YAC_CALL minSetEnableTesselateConcave(sBool _bEnable);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minSetEnableTesselateConcave(...) minSetEnableTesselateConcaveImpl(minnie_context, __VA_ARGS__)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl(void, minSetEnableTesselateConcave, sBool _bEnable);

// YF sBool YAC_CALL minGetEnableTesselateConcave(void);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minGetEnableTesselateConcave() minGetEnableTesselateConcaveImpl(minnie_context)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl_void(sBool, minGetEnableTesselateConcave);

// YF void YAC_CALL minSetSwTesselateSizeThreshold(sUI _sizeThreshold);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minSetSwTesselateSizeThreshold(...) minSetSwTesselateSizeThresholdImpl(minnie_context, __VA_ARGS__)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl(void, minSetSwTesselateSizeThreshold, sUI _sizeThreshold);

// YF sUI YAC_CALL minGetSwTesselateSizeThreshold(void);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minGetSwTesselateSizeThreshold() minGetSwTesselateSizeThresholdImpl(minnie_context)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl_void(sUI, minGetSwTesselateSizeThreshold);

// YF void YAC_CALL minSetEnableForceConcaveComplex(sBool _bEnable);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minSetEnableForceConcaveComplex(...) minSetEnableForceConcaveComplexImpl(minnie_context, __VA_ARGS__)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl(void, minSetEnableForceConcaveComplex, sBool _bEnable);

// YF sBool YAC_CALL minGetEnableForceConcaveComplex(void);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minGetEnableForceConcaveComplex() minGetEnableForceConcaveComplexImpl(minnie_context)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl_void(sBool, minGetEnableForceConcaveComplex);

// YF void YAC_CALL minSetEnableForceComplexConcave(sBool _bEnable);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minSetEnableForceComplexConcave(...) minSetEnableForceComplexConcaveImpl(minnie_context, __VA_ARGS__)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl(void, minSetEnableForceComplexConcave, sBool _bEnable);

// YF sBool YAC_CALL minGetEnableForceComplexConcave(void);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minGetEnableForceComplexConcave() minGetEnableForceComplexConcaveImpl(minnie_context)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl_void(sBool, minGetEnableForceComplexConcave);

// YF void YAC_CALL minSetEnableUniformColors(sBool _bEnable);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minSetEnableUniformColors(...) minSetEnableUniformColorsImpl(minnie_context, __VA_ARGS__)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl(void, minSetEnableUniformColors, sBool _bEnable);

// YF sBool YAC_CALL minGetEnableUniformColors(void);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minGetEnableUniformColors() minGetEnableUniformColorsImpl(minnie_context)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl_void(sBool, minGetEnableUniformColors);

// YF void YAC_CALL minSetEnablePolygonAA(sBool _bEnable);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minSetEnablePolygonAA(...) minSetEnablePolygonAAImpl(minnie_context, __VA_ARGS__)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl(void, minSetEnablePolygonAA, sBool _bEnable);

// YF sBool YAC_CALL minGetEnablePolygonAA(void);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minGetEnablePolygonAA() minGetEnablePolygonAAImpl(minnie_context)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl_void(sBool, minGetEnablePolygonAA);

// YF void YAC_CALL minSetEnableMultiPathHWPolygons(sBool _bEnable);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minSetEnableMultiPathHWPolygons(...) minSetEnableMultiPathHWPolygonsImpl(minnie_context, __VA_ARGS__)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl(void, minSetEnableMultiPathHWPolygons, sBool _bEnable);

// YF sBool YAC_CALL minGetEnableMultiPathHWPolygons(void);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minGetEnableMultiPathHWPolygons() minGetEnableMultiPathHWPolygonsImpl(minnie_context)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl_void(sBool, minGetEnableMultiPathHWPolygons);

// YF void YAC_CALL minSetEnableForceMiterToBevel(sBool _bEnable);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minSetEnableForceMiterToBevel(...) minSetEnableForceMiterToBevelImpl(minnie_context, __VA_ARGS__)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl(void, minSetEnableForceMiterToBevel, sBool _bEnable);

// YF sBool YAC_CALL minGetEnableForceMiterToBevel(void);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minGetEnableForceMiterToBevel() minGetEnableForceMiterToBevelImpl(minnie_context)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl_void(sBool, minGetEnableForceMiterToBevel);

// YF void YAC_CALL minSetStrokeWLineStripThreshold(sF32 _threshold);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minSetStrokeWLineStripThreshold(...) minSetStrokeWLineStripThresholdImpl(minnie_context, __VA_ARGS__)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl(void, minSetStrokeWLineStripThreshold, sF32 _threshold);

// YF sF32 YAC_CALL minGetStrokeWLineStripThreshold(void);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minGetStrokeWLineStripThreshold() minGetStrokeWLineStripThresholdImpl(minnie_context)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl_void(sF32, minGetStrokeWLineStripThreshold);

// YF void YAC_CALL minSetStrokeWLineJoinThreshold(sF32 _threshold);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minSetStrokeWLineJoinThreshold(...) minSetStrokeWLineJoinThresholdImpl(minnie_context, __VA_ARGS__)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl(void, minSetStrokeWLineJoinThreshold, sF32 _threshold);

// YF sF32 YAC_CALL minGetStrokeWLineJoinThreshold(void);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minGetStrokeWLineJoinThreshold() minGetStrokeWLineJoinThresholdImpl(minnie_context)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl_void(sF32, minGetStrokeWLineJoinThreshold);

// YF void YAC_CALL minSetVertexBufferExportOFS(YAC_Buffer *_ofs);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minSetVertexBufferExportOFS(...) minSetVertexBufferExportOFSImpl(minnie_context, __VA_ARGS__)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl(void, minSetVertexBufferExportOFS, YAC_Buffer *_ofs);

// YF void YAC_CALL minSetDrawListExportOFS(YAC_Buffer *_ofs);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minSetDrawListExportOFS(...) minSetDrawListExportOFSImpl(minnie_context, __VA_ARGS__)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl(void, minSetDrawListExportOFS, YAC_Buffer *_ofs);

// YF sBool YAC_CALL minIsEdgeAA(void);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minIsEdgeAA() minIsEdgeAAImpl(minnie_context)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl_void(sBool, minIsEdgeAA);

// YF sBool YAC_CALL minIsVertexFix16(void);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minIsVertexFix16() minIsVertexFix16Impl(minnie_context)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl_void(sBool, minIsVertexFix16);

// YF sBool YAC_CALL minIsEdgeAAScaleFix16(void);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minIsEdgeAAScaleFix16() minIsEdgeAAScaleFix16Impl(minnie_context)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl_void(sBool, minIsEdgeAAScaleFix16);

// YF void YAC_CALL minSeg(sUI _numSeg);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minSeg(...) minSegImpl(minnie_context, __VA_ARGS__)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl(void, minSeg, sUI _numSeg);

// YF void YAC_CALL minMoveTo(sF32 _x, sF32 _y);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minMoveTo(...) minMoveToImpl(minnie_context, __VA_ARGS__)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl(void, minMoveTo, sF32 _x, sF32 _y);

// YF void YAC_CALL minLineTo(sF32 _dstX, sF32 _dstY);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minLineTo(...) minLineToImpl(minnie_context, __VA_ARGS__)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl(void, minLineTo, sF32 _dstX, sF32 _dstY);

// YF void YAC_CALL minCubicTo(sF32 _c1x, sF32 _c1y, sF32 _c2x, sF32 _c2y, sF32 _dstX, sF32 _dstY);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minCubicTo(...) minCubicToImpl(minnie_context, __VA_ARGS__)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl(void, minCubicTo, sF32 _c1x, sF32 _c1y, sF32 _c2x, sF32 _c2y, sF32 _dstX, sF32 _dstY);

// YF void YAC_CALL minCubicMirrorTo(sF32 _c2x, sF32 _c2y, sF32 _dstX, sF32 _dstY);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minCubicMirrorTo(...) minCubicMirrorToImpl(minnie_context, __VA_ARGS__)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl(void, minCubicMirrorTo, sF32 _c2x, sF32 _c2y, sF32 _dstX, sF32 _dstY);

// YF void YAC_CALL minArcTo(sF32 _rx, sF32 _ry, sF32 _rot, sBool _bLargeArc, sBool _bArcSweep, sF32 _dstX, sF32 _dstY);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minArcTo(...) minArcToImpl(minnie_context, __VA_ARGS__)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl(void, minArcTo, sF32 _rx, sF32 _ry, sF32 _rot, sBool _bLargeArc, sBool _bArcSweep, sF32 _dstX, sF32 _dstY);

// YF void YAC_CALL minRect(sF32 _w, sF32 _h);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minRect(...) minRectImpl(minnie_context, __VA_ARGS__)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl(void, minRect, sF32 _w, sF32 _h);

// YF void YAC_CALL minRoundRect(sF32 _w, sF32 _h, sF32 _rx, sF32 _ry);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minRoundRect(...) minRoundRectImpl(minnie_context, __VA_ARGS__)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl(void, minRoundRect, sF32 _w, sF32 _h, sF32 _rx, sF32 _ry);

// YF void YAC_CALL minEllipse(sF32 _rx, sF32 _ry);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minEllipse(...) minEllipseImpl(minnie_context, __VA_ARGS__)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl(void, minEllipse, sF32 _rx, sF32 _ry);

// YF void YAC_CALL minCircle(sF32 _r);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minCircle(...) minCircleImpl(minnie_context, __VA_ARGS__)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl(void, minCircle, sF32 _r);

// YF sUI YAC_CALL minBeginPathEx(sSI _pathType);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minBeginPathEx(...) minBeginPathExImpl(minnie_context, __VA_ARGS__)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl(sUI, minBeginPathEx, sSI _pathType);

// YF sUI YAC_CALL minBeginPath(void);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minBeginPath() minBeginPathImpl(minnie_context)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl_void(sUI, minBeginPath);

// YF sUI YAC_CALL minBeginPathConvex(void);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minBeginPathConvex() minBeginPathConvexImpl(minnie_context)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl_void(sUI, minBeginPathConvex);

// YF sUI YAC_CALL minBeginPathConcave(void);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minBeginPathConcave() minBeginPathConcaveImpl(minnie_context)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl_void(sUI, minBeginPathConcave);

// YF sUI YAC_CALL minBeginPathComplex(void);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minBeginPathComplex() minBeginPathComplexImpl(minnie_context)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl_void(sUI, minBeginPathComplex);

// YF void YAC_CALL minBeginImmediate(void);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minBeginImmediate() minBeginImmediateImpl(minnie_context)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl_void(void, minBeginImmediate);

// YF void YAC_CALL minEndImmediate(void);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minEndImmediate() minEndImmediateImpl(minnie_context)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl_void(void, minEndImmediate);

// YF void YAC_CALL minEndPath(sBool _bClosed);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minEndPath(...) minEndPathImpl(minnie_context, __VA_ARGS__)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl(void, minEndPath, sBool _bClosed);

// YF void YAC_CALL minEndPathOpen(void);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minEndPathOpen() minEndPathOpenImpl(minnie_context)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl_void(void, minEndPathOpen);

// YF void YAC_CALL minEndPathClosed(void);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minEndPathClosed() minEndPathClosedImpl(minnie_context)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl_void(void, minEndPathClosed);

// YF sUI YAC_CALL minBeginSubEx(sSI _pathType);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minBeginSubEx(...) minBeginSubExImpl(minnie_context, __VA_ARGS__)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl(sUI, minBeginSubEx, sSI _pathType);

// YF sUI YAC_CALL minBeginSub(void);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minBeginSub() minBeginSubImpl(minnie_context)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl_void(sUI, minBeginSub);

// YF sUI YAC_CALL minBeginSubConvex(void);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minBeginSubConvex() minBeginSubConvexImpl(minnie_context)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl_void(sUI, minBeginSubConvex);

// YF sUI YAC_CALL minBeginSubConcave(void);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minBeginSubConcave() minBeginSubConcaveImpl(minnie_context)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl_void(sUI, minBeginSubConcave);

// YF sUI YAC_CALL minBeginSubComplex(void);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minBeginSubComplex() minBeginSubComplexImpl(minnie_context)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl_void(sUI, minBeginSubComplex);

// YF void YAC_CALL minEndSub(sBool _bClosed);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minEndSub(...) minEndSubImpl(minnie_context, __VA_ARGS__)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl(void, minEndSub, sBool _bClosed);

// YF void YAC_CALL minEndSubOpen(void);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minEndSubOpen() minEndSubOpenImpl(minnie_context)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl_void(void, minEndSubOpen);

// YF void YAC_CALL minEndSubClosed(void);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minEndSubClosed() minEndSubClosedImpl(minnie_context)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl_void(void, minEndSubClosed);

// YF void YAC_CALL minStrokeWidth(sF32 _w);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minStrokeWidth(...) minStrokeWidthImpl(minnie_context, __VA_ARGS__)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl(void, minStrokeWidth, sF32 _w);

// YF void YAC_CALL minFill(void);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minFill() minFillImpl(minnie_context)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl_void(void, minFill);

// YF void YAC_CALL minFillRuleEvenOdd(void);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minFillRuleEvenOdd() minFillRuleEvenOddImpl(minnie_context)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl_void(void, minFillRuleEvenOdd);

// YF void YAC_CALL minFillRuleNonZero(void);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minFillRuleNonZero() minFillRuleNonZeroImpl(minnie_context)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl_void(void, minFillRuleNonZero);

// YF void YAC_CALL minMiterLimit(sF32 _l);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minMiterLimit(...) minMiterLimitImpl(minnie_context, __VA_ARGS__)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl(void, minMiterLimit, sF32 _l);

// YF void YAC_CALL minLinePattern(sUI _patternLen, sUI _patternBits, sF32 _patternScale, sF32 _patternOffset, sBool _bDecal);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minLinePattern(...) minLinePatternImpl(minnie_context, __VA_ARGS__)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl(void, minLinePattern, sUI _patternLen, sUI _patternBits, sF32 _patternScale, sF32 _patternOffset, sBool _bDecal);

// YF void YAC_CALL minColor(sUI _c32);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minColor(...) minColorImpl(minnie_context, __VA_ARGS__)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl(void, minColor, sUI _c32);

// YF void YAC_CALL minColorFill(sUI _c32);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minColorFill(...) minColorFillImpl(minnie_context, __VA_ARGS__)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl(void, minColorFill, sUI _c32);

// YF void YAC_CALL minColorStroke(sUI _c32);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minColorStroke(...) minColorStrokeImpl(minnie_context, __VA_ARGS__)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl(void, minColorStroke, sUI _c32);

// YF void YAC_CALL minDecalAlpha(sF32 _decalAlpha);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minDecalAlpha(...) minDecalAlphaImpl(minnie_context, __VA_ARGS__)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl(void, minDecalAlpha, sF32 _decalAlpha);

// YF void YAC_CALL minJoinCap(sUI _joinCap);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minJoinCap(...) minJoinCapImpl(minnie_context, __VA_ARGS__)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl(void, minJoinCap, sUI _joinCap);

// YF void YAC_CALL minJoin(sUI _joinType);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minJoin(...) minJoinImpl(minnie_context, __VA_ARGS__)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl(void, minJoin, sUI _joinType);

// YF void YAC_CALL minJoinNone(void);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minJoinNone() minJoinNoneImpl(minnie_context)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl_void(void, minJoinNone);

// YF void YAC_CALL minJoinMiter(void);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minJoinMiter() minJoinMiterImpl(minnie_context)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl_void(void, minJoinMiter);

// YF void YAC_CALL minJoinRound(void);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minJoinRound() minJoinRoundImpl(minnie_context)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl_void(void, minJoinRound);

// YF void YAC_CALL minJoinBevel(void);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minJoinBevel() minJoinBevelImpl(minnie_context)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl_void(void, minJoinBevel);

// YF void YAC_CALL minCap(sUI _capType);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minCap(...) minCapImpl(minnie_context, __VA_ARGS__)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl(void, minCap, sUI _capType);

// YF void YAC_CALL minCapNone(void);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minCapNone() minCapNoneImpl(minnie_context)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl_void(void, minCapNone);

// YF void YAC_CALL minCapRound(void);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minCapRound() minCapRoundImpl(minnie_context)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl_void(void, minCapRound);

// YF void YAC_CALL minCapButt(void);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minCapButt() minCapButtImpl(minnie_context)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl_void(void, minCapButt);

// YF void YAC_CALL minSetGeoScale2f(sF32 _sx, sF32 _sy);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minSetGeoScale2f(...) minSetGeoScale2fImpl(minnie_context, __VA_ARGS__)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl(void, minSetGeoScale2f, sF32 _sx, sF32 _sy);

// YF void YAC_CALL minDrawPath(sUI _pathId);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minDrawPath(...) minDrawPathImpl(minnie_context, __VA_ARGS__)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl(void, minDrawPath, sUI _pathId);

// YF void YAC_CALL minFreePath(sUI _pathId);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minFreePath(...) minFreePathImpl(minnie_context, __VA_ARGS__)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl(void, minFreePath, sUI _pathId);

// YF void YAC_CALL minAARange(sF32 _range);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minAARange(...) minAARangeImpl(minnie_context, __VA_ARGS__)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl(void, minAARange, sF32 _range);

// YF void YAC_CALL minBindTexture(sSI _texId, sBool _bRepeat, sBool _bFilter);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minBindTexture(...) minBindTextureImpl(minnie_context, __VA_ARGS__)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl(void, minBindTexture, sSI _texId, sBool _bRepeat, sBool _bFilter);

// YF void YAC_CALL minUnbindTexture(void);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minUnbindTexture() minUnbindTextureImpl(minnie_context)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl_void(void, minUnbindTexture);

// YF void YAC_CALL minTriangleTexUVFlat(sF32 _x1, sF32 _y1, sF32 _u1, sF32 _v1, sF32 _x2, sF32 _y2, sF32 _u2, sF32 _v2, sF32 _x3, sF32 _y3, sF32 _u3, sF32 _v3);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minTriangleTexUVFlat(...) minTriangleTexUVFlatImpl(minnie_context, __VA_ARGS__)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl(void, minTriangleTexUVFlat, sF32 _x1, sF32 _y1, sF32 _u1, sF32 _v1, sF32 _x2, sF32 _y2, sF32 _u2, sF32 _v2, sF32 _x3, sF32 _y3, sF32 _u3, sF32 _v3);

// YF void YAC_CALL minTriangleTexUVFlatDecal(sF32 _x1, sF32 _y1, sF32 _u1, sF32 _v1, sF32 _x2, sF32 _y2, sF32 _u2, sF32 _v2, sF32 _x3, sF32 _y3, sF32 _u3, sF32 _v3);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minTriangleTexUVFlatDecal(...) minTriangleTexUVFlatDecalImpl(minnie_context, __VA_ARGS__)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl(void, minTriangleTexUVFlatDecal, sF32 _x1, sF32 _y1, sF32 _u1, sF32 _v1, sF32 _x2, sF32 _y2, sF32 _u2, sF32 _v2, sF32 _x3, sF32 _y3, sF32 _u3, sF32 _v3);

// YF void YAC_CALL minTriangleTexUVGouraud(sF32 _x1, sF32 _y1, sF32 _u1, sF32 _v1, sU32 _c32v1, sF32 _x2, sF32 _y2, sF32 _u2, sF32 _v2, sU32 _c32v2, sF32 _x3, sF32 _y3, sF32 _u3, sF32 _v3, sU32 _c32v3);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minTriangleTexUVGouraud(...) minTriangleTexUVGouraudImpl(minnie_context, __VA_ARGS__)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl(void, minTriangleTexUVGouraud, sF32 _x1, sF32 _y1, sF32 _u1, sF32 _v1, sU32 _c32v1, sF32 _x2, sF32 _y2, sF32 _u2, sF32 _v2, sU32 _c32v2, sF32 _x3, sF32 _y3, sF32 _u3, sF32 _v3, sU32 _c32v3);

// YF void YAC_CALL minTriangleTexUVGouraudDecal(sF32 _x1, sF32 _y1, sF32 _u1, sF32 _v1, sU32 _c32v1, sF32 _x2, sF32 _y2, sF32 _u2, sF32 _v2, sU32 _c32v2, sF32 _x3, sF32 _y3, sF32 _u3, sF32 _v3, sU32 _c32v3);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minTriangleTexUVGouraudDecal(...) minTriangleTexUVGouraudDecalImpl(minnie_context, __VA_ARGS__)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl(void, minTriangleTexUVGouraudDecal, sF32 _x1, sF32 _y1, sF32 _u1, sF32 _v1, sU32 _c32v1, sF32 _x2, sF32 _y2, sF32 _u2, sF32 _v2, sU32 _c32v2, sF32 _x3, sF32 _y3, sF32 _u3, sF32 _v3, sU32 _c32v3);

// YF void YAC_CALL minRectTexUVFlat(sF32 _x, sF32 _y, sF32 _w, sF32 _h, sF32 _ul, sF32 _vt, sF32 _ur, sF32 _vb);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minRectTexUVFlat(...) minRectTexUVFlatImpl(minnie_context, __VA_ARGS__)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl(void, minRectTexUVFlat, sF32 _x, sF32 _y, sF32 _w, sF32 _h, sF32 _ul, sF32 _vt, sF32 _ur, sF32 _vb);

// YF void YAC_CALL minRectTexUVFlatDecal(sF32 _x, sF32 _y, sF32 _w, sF32 _h, sF32 _ul, sF32 _vt, sF32 _ur, sF32 _vb);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minRectTexUVFlatDecal(...) minRectTexUVFlatDecalImpl(minnie_context, __VA_ARGS__)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl(void, minRectTexUVFlatDecal, sF32 _x, sF32 _y, sF32 _w, sF32 _h, sF32 _ul, sF32 _vt, sF32 _ur, sF32 _vb);

// YF void YAC_CALL minRectTexUVGouraud(sF32 _x, sF32 _y, sF32 _w, sF32 _h, sF32 _ul, sF32 _vt, sF32 _ur, sF32 _vb, sU32 _c32lt, sU32 _c32rt, sU32 _c32rb, sU32 _c32lb);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minRectTexUVGouraud(...) minRectTexUVGouraudImpl(minnie_context, __VA_ARGS__)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl(void, minRectTexUVGouraud, sF32 _x, sF32 _y, sF32 _w, sF32 _h, sF32 _ul, sF32 _vt, sF32 _ur, sF32 _vb, sU32 _c32lt, sU32 _c32rt, sU32 _c32rb, sU32 _c32lb);

// YF void YAC_CALL minRectTexUVGouraudDecal(sF32 _x, sF32 _y, sF32 _w, sF32 _h, sF32 _ul, sF32 _vt, sF32 _ur, sF32 _vb, sU32 _c32lt, sU32 _c32rt, sU32 _c32rb, sU32 _c32lb);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minRectTexUVGouraudDecal(...) minRectTexUVGouraudDecalImpl(minnie_context, __VA_ARGS__)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl(void, minRectTexUVGouraudDecal, sF32 _x, sF32 _y, sF32 _w, sF32 _h, sF32 _ul, sF32 _vt, sF32 _ur, sF32 _vb, sU32 _c32lt, sU32 _c32rt, sU32 _c32rb, sU32 _c32lb);

// YF sUI YAC_CALL minPaintCreate(void);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minPaintCreate() minPaintCreateImpl(minnie_context)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl_void(sUI, minPaintCreate);

// YF void YAC_CALL minPaintSolid(void);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minPaintSolid() minPaintSolidImpl(minnie_context)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl_void(void, minPaintSolid);

// YF void YAC_CALL minPaintLinear(sF32 _startX, sF32 _startY, sF32 _dirX, sF32 _dirY);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minPaintLinear(...) minPaintLinearImpl(minnie_context, __VA_ARGS__)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl(void, minPaintLinear, sF32 _startX, sF32 _startY, sF32 _dirX, sF32 _dirY);

// YF void YAC_CALL minPaintRadial(sF32 _startX, sF32 _startY, sF32 _radiusX, sF32 _radiusY);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minPaintRadial(...) minPaintRadialImpl(minnie_context, __VA_ARGS__)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl(void, minPaintRadial, sF32 _startX, sF32 _startY, sF32 _radiusX, sF32 _radiusY);

// YF void YAC_CALL minPaintConic(sF32 _startX, sF32 _startY, sF32 _radiusX, sF32 _radiusY, sF32 _angle01);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minPaintConic(...) minPaintConicImpl(minnie_context, __VA_ARGS__)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl(void, minPaintConic, sF32 _startX, sF32 _startY, sF32 _radiusX, sF32 _radiusY, sF32 _angle01);

// YF void YAC_CALL minPaintPattern(sF32 _startX, sF32 _startY, sF32 _dirX, sF32 _dirY, sF32 _sizeX, sF32 _sizeY);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minPaintPattern(...) minPaintPatternImpl(minnie_context, __VA_ARGS__)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl(void, minPaintPattern, sF32 _startX, sF32 _startY, sF32 _dirX, sF32 _dirY, sF32 _sizeX, sF32 _sizeY);

// YF void YAC_CALL minPaintPatternAlpha(sF32 _startX, sF32 _startY, sF32 _dirX, sF32 _dirY, sF32 _sizeX, sF32 _sizeY);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minPaintPatternAlpha(...) minPaintPatternAlphaImpl(minnie_context, __VA_ARGS__)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl(void, minPaintPatternAlpha, sF32 _startX, sF32 _startY, sF32 _dirX, sF32 _dirY, sF32 _sizeX, sF32 _sizeY);

// YF void YAC_CALL minPaintPatternDecal(sF32 _startX, sF32 _startY, sF32 _dirX, sF32 _dirY, sF32 _sizeX, sF32 _sizeY);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minPaintPatternDecal(...) minPaintPatternDecalImpl(minnie_context, __VA_ARGS__)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl(void, minPaintPatternDecal, sF32 _startX, sF32 _startY, sF32 _dirX, sF32 _dirY, sF32 _sizeX, sF32 _sizeY);

// YF void YAC_CALL minPaintPatternDecalAlpha(sF32 _startX, sF32 _startY, sF32 _dirX, sF32 _dirY, sF32 _sizeX, sF32 _sizeY);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minPaintPatternDecalAlpha(...) minPaintPatternDecalAlphaImpl(minnie_context, __VA_ARGS__)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl(void, minPaintPatternDecalAlpha, sF32 _startX, sF32 _startY, sF32 _dirX, sF32 _dirY, sF32 _sizeX, sF32 _sizeY);

// YF void YAC_CALL minPaintDefault(void);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minPaintDefault() minPaintDefaultImpl(minnie_context)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl_void(void, minPaintDefault);

// YF void YAC_CALL minPaintUpdate(sUI _paintId);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minPaintUpdate(...) minPaintUpdateImpl(minnie_context, __VA_ARGS__)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl(void, minPaintUpdate, sUI _paintId);

// YF void YAC_CALL minPaint(sUI _paintId);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minPaint(...) minPaintImpl(minnie_context, __VA_ARGS__)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl(void, minPaint, sUI _paintId);

// YF void YAC_CALL minExecDrawListEx(YAC_Buffer *_bufDraw, sUI _vboId, sBool _bDebug, sU32 _tint32Fill, sU32 _tint32Stroke);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minExecDrawListEx(...) minExecDrawListExImpl(minnie_context, __VA_ARGS__)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl(void, minExecDrawListEx, YAC_Buffer *_bufDraw, sUI _vboId, sBool _bDebug, sU32 _tint32Fill, sU32 _tint32Stroke);

// YF void YAC_CALL minExecDrawList(YAC_Buffer *_bufDraw, sUI _vboId);
#ifdef MINNIE_USE_CONTEXT_ARG
#define minExecDrawList(...) minExecDrawListImpl(minnie_context, __VA_ARGS__)
#endif // MINNIE_USE_CONTEXT_ARG
Dmin_fxn_decl(void, minExecDrawList, YAC_Buffer *_bufDraw, sUI _vboId);

#ifdef __cplusplus
} // extern "C"
#endif // __cplusplus

#ifdef MINNIE_IMPLEMENTATION  // ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

YAC_TLS minnie_context_t minnie_context;

namespace minnie {
static MinnieSetup minnie_setup_inst;  // default context
void loc_minnie_setup_default(void) {
   minnie_context = (minnie_context_t)&minnie_setup_inst;
}
}

#ifdef __cplusplus
extern "C" {
#endif // __cplusplus

/* @function minContextCreate:Object
Create new Minnie context.

Contexts are used for building MinnieDrawable objects, *not* for rendering them.


An application may use worker threads to build drawables, then pass them to the main render thread.


Creating contexts is optional. A default (single-threaded) context is created when Minnie is initialized (StaticInit()).


@return new Minnie context

@group Context
 */
minnie_context_t YAC_CALL minContextCreate(void) {
   minnie::MinnieSetup *min =
      (minnie::MinnieSetup *)
      minnie_alloc(NULL/*allocatorHandle*/, sizeof(minnie::MinnieSetup))
      ;
   if(NULL != min)
   {
      min->init();
      return min;
   }
   return NULL;
}

/* @function minContextBind,Object context
Bind Minnie context.

The context pointer is stored in a thread-local-storage (TLS) variable.

@arg context Minnie context or NULL (default context)

@group Context
*/
void YAC_CALL minContextBind(minnie_context_t _context) {
   // (note) 'NULL' binds default context (already done in StaticInit())
   if(NULL != _context)
      minnie_context = _context;
   else
      minnie::loc_minnie_setup_default();
}

/* @function minContextDestroy,Object context
Destroy Minnie context

If the context to be destroyed is the current context, the default context will be bound.

@arg context Minnie context

@group Context
*/
void YAC_CALL minContextDestroy(minnie_context_t _context) {
   if(NULL != _context)
   {
      minnie::MinnieSetup *min = (minnie::MinnieSetup *)_context;
      if(((minnie_context_t)min) == minnie_context)
         minnie::loc_minnie_setup_default();
      min->exit();
      minnie_free(NULL/*allocatorHandle*/, (void*)min);
   }
}

#ifdef SHADERVG_SCRIPT_API
YAC_Object *YAC_CALL _minContextCreate(void) {
   // (todo) use ids
   return (YAC_Object*)minContextCreate();
}

void YAC_CALL _minContextBind(YAC_Object *_context) {
   // (todo) use ids
   minContextBind((minnie_context_t)_context);
}

void YAC_CALL _minContextDestroy(YAC_Object *_context) {
   // (todo) use ids
   minContextDestroy((minnie_context_t)_context);
}
#endif // SHADERVG_SCRIPT_API

/* @function minBegin
Free paths, reset state and start new drawing.

Called by %MinnieDrawable.begin and %minParseBuffer.

@see minEnd
@group Drawable
@groupref Path
*/
Dmin_fxn_impl_void(void, minBegin) {
   Dmin_fxn_ctx;
   ctx->reset();
   ctx->begin();
}

/* @function minEnd
End drawing.

Called by %MinnieDrawable.end and %minParseBuffer (0xE0 end op).

@see minBegin
@group Drawable
@groupref Path
*/
Dmin_fxn_impl_void(void, minEnd) {
   Dmin_fxn_ctx;
   ctx->end();
}

/* @function minFreeDynamic
Free dynamically allocated memory (paths)

@see minBegin
@group Drawable
*/
Dmin_fxn_impl_void(void, minFreeDynamic) {
   Dmin_fxn_ctx;
   ctx->freeDynamic();
}

/* @function minSetStrokeScale,float scale
Set stroke width scaling factor. Applied to next path draw calls.

@groupref Attrib
@group Config
*/
Dmin_fxn_impl(void, minSetStrokeScale, sF32 _scale) {
   Dmin_fxn_ctx;
   ctx->stroke_scale = _scale;
}

/* @function minSetStrokeOffset,float offset
Set stroke width offset. Applied to next path draw calls.

@groupref Attrib
@group Config
*/
Dmin_fxn_impl(void, minSetStrokeOffset, sF32 _offset) {
   Dmin_fxn_ctx;
   ctx->stroke_offset = _offset;
}

/* @function minGetWidth:int
Get canvas width (pixels)

@group Drawable
*/
Dmin_fxn_impl_void(sUI, minGetWidth) {
   Dmin_fxn_ctx;
   return ctx->geo_w;
}

/* @function minGetHeight:int
Get canvas height (pixels)

@group Drawable
*/
Dmin_fxn_impl_void(sUI, minGetHeight) {
   Dmin_fxn_ctx;
   return ctx->geo_h;
}

/* @function minGetColorByIndex,int idx:int
Get ARGB32 color from current palette.

Can e.g. be used to query the background color of an imported SVG object.

@group Drawable
@group Color
*/
Dmin_fxn_impl(sUI, minGetColorByIndex, sUI _idx) {
   Dmin_fxn_ctx;
   if(_idx < ctx->palette.num_elements)
      return ctx->palette.elements.u32[_idx];
   return 0u;
}

/* @function minSetFramebufferOverride,int fbIdx,Texture tex,int w,int h,int pitch:boolean
Override framebuffer geometry and storage. Only applies to SW render mode.

@group Drawable
*/
#ifdef SHADERVG_SCRIPT_API
Dmin_fxn_impl(sBool, minSetFramebufferOverride,
              sUI         _fbIdx,
              YAC_Object *_pixels,
              sUI         _w,
              sUI         _h,
              sUI         _pitch
              ) {
   Dmin_fxn_ctx;
   // override framebuffer
   if(_fbIdx < MINNIE_MAX_FRAMEBUFFERS)
   {
      if(YAC_VALID(_pixels))
      {
         void *pixelData = _pixels->yacArrayGetPointer();
         if(NULL != pixelData)
         {
            const sUI elemByteSz = _pixels->yacArrayGetElementByteSize();
            const sUI pixelW = _pixels->yacArrayGetWidth();
            sUI pixelH = _pixels->yacArrayGetHeight();
            if(pixelH < 1u)
               pixelH = 1u;
            const sUI pixelDataAvail = elemByteSz * pixelW * pixelH;
            if(0 == _pitch)
               _pitch = (_w * sizeof(sU32));
            const sUI pixelDataReq = (_h * _pitch);
            if(pixelDataReq <= pixelDataAvail)
            {
               ctx->setFramebufferOverride(_fbIdx, pixelData, _w, _h, _pitch);
               return YAC_TRUE;
            }
            else
            {
               Dprintf("[---] Minnie::setFramebuffer: fb geometry(%ux%u pitch=%u) out of bounds (pixelDataAvail=%u need=%u)\n", _w, _h, _pitch, pixelDataAvail, pixelDataReq);
            }
         }
         else
         {
            Dprintf("[---] Minnie::setFramebuffer: fbIdx=%u out of bounds (max=%u)\n", _fbIdx, MINNIE_MAX_FRAMEBUFFERS);
         }
      }
      else
      {
         Dprintf("[---] Minnie::setFramebuffer: invalid pixels object\n");
      }
   }
   else
   {
      Dprintf("[---] Minnie::setFramebuffer: fbIdx=%u out of bounds (max=%u)\n", _fbIdx, MINNIE_MAX_FRAMEBUFFERS);
   }
   return YAC_FALSE;
}
#endif // SHADERVG_SCRIPT_API

//   int _defPointsPerPath           =  200u,
//   int _maxPointsPerPath           =  200u,
//   int _maxClippedPointsPerPath    =  300u,
//   int _maxExtrudedVerticesPerPath = 1024u,
//   int _maxClippedTrisPerPath      = 1024u
// returns required scratch buffer size (must be <= buf.size)
/* @function minInitScratchBuffers,Buffer buf,int defPointsPerPath,int maxPointsPerPath,int maxClippedPointsPerPath,int maxExtrudedVerticesPerPath,int maxClippedTrisPerPath:int
Initialize scratchbuffer or calculate required scratch buffer memory.
@arg Buffer Scratch buffer storage. null=don't initialize and simply return required buffer size
@arg defPointsPerPath Typical number of control points per path
@arg maxPointsPerPath Maximum number of control points per path
@arg maxClippedPointsPerPath Maximum number of clipped points per path
@arg maxExtrudedVerticesPerPath Maximum number of extruded (line-)vertices per path
@arg maxClippedTrisPerPath Maximum number of clipped triangles per path

@group Init
*/
Dmin_fxn_impl(sUI, minInitScratchBuffers,
              YAC_Buffer *_buf,
              sUI        _defPointsPerPath,
              sUI        _maxPointsPerPath,
              sUI        _maxClippedPointsPerPath,
              sUI        _maxExtrudedVerticesPerPath,
              sUI        _maxClippedTrisPerPath
              ) {
   Dmin_fxn_ctx;
   void *bufPtr;
   sUI bufSz;
   if(YAC_Is_Buffer(_buf))
   {
      YAC_CAST_ARG(YAC_Buffer, buf, _buf);
      bufPtr = (void*)buf->buffer;
      bufSz  = buf->size;
   }
   else
   {
      // Probe
      bufPtr = NULL;
      bufSz  = 0u;
   }
   return ctx->initScratchBuffers(bufPtr, bufSz,
                                  _defPointsPerPath,
                                  _maxPointsPerPath,
                                  _maxClippedPointsPerPath,
                                  _maxExtrudedVerticesPerPath,
                                  _maxClippedTrisPerPath
                                  );
}

/* @function minParseBuffer,Buffer buf:boolean
Parse MIB stream.

The MIB data can either be generated by the application, or be converted from e.g. an SVG file via an offline preprocessor.

Calls %minBegin.

@arg buf %File or %Buffer stream

@group Drawable
*/
Dmin_fxn_impl(sBool, minParseBuffer, YAC_Buffer *_buf) {
   if(YAC_Is_Buffer(_buf))
   {
      YAC_CAST_ARG(YAC_Buffer, buf, _buf);
      Dmin_fxn_ctx;
      return ctx->parseBuffer(NULL/*allocator*/, (void*)buf->buffer, buf->size);
   }
   return YAC_FALSE;
}

/* @function minDebugPrintAllocStats
Debug-print allocation statistics to the console

@group Debug
@groupref Config
*/
Dmin_fxn_impl_void(void, minDebugPrintAllocStats) {
   // Dmin_fxn_ctx;
#if MINNIE_ALLOC_DEBUG
   minnie::minnie_alloc_debug_print_stats();
#endif // MINNIE_ALLOC_DEBUG
}

/* @function minDebugPrintPathStats
Debug-print path statistics to the console

@group Debug
@groupref Config
*/
Dmin_fxn_impl_void(void, minDebugPrintPathStats) {
   Dmin_fxn_ctx;
   Dprintf("[dbg] Minnie::debugPrintPathStats: ~~~~~~~~~~~~~ #paths=%u #strokeC=%u(%u pts) #strokeO=%u(%u pts) #fillSmall=%u(%u pts) #fillLarge=%u(%u pts) #swTess=%u\n", ctx->debug_num_paths, ctx->debug_num_stroke_closed_paths, ctx->debug_num_stroke_closed_path_points, ctx->debug_num_stroke_open_paths, ctx->debug_num_stroke_open_path_points, ctx->debug_num_small_paths, ctx->debug_num_small_path_points, ctx->debug_num_large_paths, ctx->debug_num_large_path_points, ctx->debug_num_swtess_paths);
}

/* @function minResetAllocStats
Reset allocation debug statistics

@group Debug
@groupref Config
*/
Dmin_fxn_impl_void(void, minResetAllocStats) {
   // Dmin_fxn_ctx;
#if MINNIE_ALLOC_DEBUG
   minnie::minnie_reset_alloc_stats();
#endif // MINNIE_ALLOC_DEBUG
}

/* @function minGetTotalNumPoints:int
Query total number of points (debug)

@group Debug
@groupref Config
*/
Dmin_fxn_impl_void(sUI, minGetTotalNumPoints) {
   Dmin_fxn_ctx;
   return ctx->total_num_points;
}

/* @function minGetTotalNumLines:int
Query total number of lines (debug)

@group Debug
@groupref Config
*/
Dmin_fxn_impl_void(sUI, minGetTotalNumLines) {
   Dmin_fxn_ctx;
   return ctx->total_num_lines;
}

/* @function minGetTotalNumLineStrips:int
Query total number of line strips (debug)

@group Debug
@groupref Config
*/
Dmin_fxn_impl_void(sUI, minGetTotalNumLineStrips) {
   Dmin_fxn_ctx;
   return ctx->total_num_line_strips;
}

/* @function minGetTotalNumTris:int
Query total number of triangles (debug)

@group Debug
@groupref Config
*/
Dmin_fxn_impl_void(sUI, minGetTotalNumTris) {
   Dmin_fxn_ctx;
   return ctx->total_num_tris;
}

/* @function minGetTotalNumTrisTex:int
Query total number of textured triangles (debug)

@group Debug
@groupref Config
*/
Dmin_fxn_impl_void(sUI, minGetTotalNumTrisTex) {
   Dmin_fxn_ctx;
   return ctx->total_num_tris_tex;
}

/* @function minGetTotalNumRects:int
Query total number of rectangles (debug)

@group Debug
@groupref Config
*/
Dmin_fxn_impl_void(sUI, minGetTotalNumRects) {
   Dmin_fxn_ctx;
   return ctx->total_num_rects;
}

/* @function minGetTotalNumEllipses:int
Query total number of ellipses and circles (debug)

@group Debug
@groupref Config
*/
Dmin_fxn_impl_void(sUI, minGetTotalNumEllipses) {
   Dmin_fxn_ctx;
   return ctx->total_num_ellipses;
}

/* @function minSetEnableDraw,boolean bEnable
Enable or disable path drawing (debug)

@group Debug
@groupref Config
*/
Dmin_fxn_impl(void, minSetEnableDraw, sBool _bEnable) {
   Dmin_fxn_ctx;
   ctx->setEnableDraw(_bEnable);
}

/* @function minSetEnableDrawSW,boolean bEnable
Enable or disable software rasterizer (debug)

@group Debug
@groupref Config
*/
Dmin_fxn_impl(void, minSetEnableDrawSW, sBool _bEnable) {
   Dmin_fxn_ctx;
   ctx->setEnableDrawSW(_bEnable);
}

/* @function minSetEnableRenderStrokes,boolean bEnable
Enable or disable stroked path rendering (debug)

@groupref Debug
@group Config
*/
Dmin_fxn_impl(void, minSetEnableRenderStrokes, sBool _bEnable) {
   Dmin_fxn_ctx;
   ctx->setEnableRenderStrokes(_bEnable);
}

/* @function minGetEnableRenderStrokes:boolean
Query stroked path rendering enable-state (debug)

@groupref Debug
@group Config
*/
Dmin_fxn_impl_void(sBool, minGetEnableRenderStrokes) {
   Dmin_fxn_ctx;
   return ctx->getEnableRenderStrokes();
}

/* @function minSetEnableRenderJoinCap,boolean bEnable
Enable or disable line joints and caps (debug)

@groupref Debug
@group Config
*/
Dmin_fxn_impl(void, minSetEnableRenderJoinCap, sBool _bEnable) {
   Dmin_fxn_ctx;
   ctx->setEnableRenderJoinCap(_bEnable);
}

/* @function minGetEnableRenderJoinCap:boolean
Query line join and cap enable-state (debug)

@groupref Debug
@group Config
*/
Dmin_fxn_impl_void(sBool, minGetEnableRenderJoinCap) {
   Dmin_fxn_ctx;
   return ctx->getEnableRenderJoinCap();
}

/* @function minSetEnableRenderFillConcave,boolean bEnable
Enable or disable concave path rendering (debug)

@groupref Debug
@group Config
*/
Dmin_fxn_impl(void, minSetEnableRenderFillConcave, sBool _bEnable) {
   Dmin_fxn_ctx;
   ctx->setEnableRenderFillConcave(_bEnable);
}

/* @function minGetEnableRenderFillConcave:boolean
Query concave path rendering enable-state (debug)

@groupref Debug
@group Config
*/
Dmin_fxn_impl_void(sBool, minGetEnableRenderFillConcave) {
   Dmin_fxn_ctx;
   return ctx->getEnableRenderFillConcave();
}

/* @function minSetEnableRenderFillComplex,boolean bEnable
Enable or disable even-odd path rendering (debug)

@groupref Debug
@group Config
*/
Dmin_fxn_impl(void, minSetEnableRenderFillComplex, sBool _bEnable) {
   Dmin_fxn_ctx;
   ctx->setEnableRenderFillComplex(_bEnable);
}

/* @function minGetEnableRenderFillComplex:boolean
Query even-odd path rendering enable-state (debug)

@groupref Debug
@group Config
*/
Dmin_fxn_impl_void(sBool, minGetEnableRenderFillComplex) {
   Dmin_fxn_ctx;
   return ctx->getEnableRenderFillComplex();
}

/* @function minSetEnableEdgeAA,boolean bEnable
Enable or disable edge AA triangle rendering (experimental)

@see minGetEnableEdgeAA
@group Config
*/
Dmin_fxn_impl(void, minSetEnableEdgeAA, sBool _bEnable) {
   Dmin_fxn_ctx;
   ctx->setEnableEdgeAA(_bEnable);
}

/* @function minGetEnableEdgeAA:boolean
Query edge AA triangle rendering enable-state (experimental)

@see minSetEnableEdgeAA
@group Config
*/
Dmin_fxn_impl_void(sBool, minGetEnableEdgeAA) {
   Dmin_fxn_ctx;
   return ctx->getEnableEdgeAA();
}

/* @function minSetEnableTesselateConcave,boolean bEnable
Enable or disable concave polygon software tesselation (false=use HW accelerated polygons)

@see minGetEnableTesselateConcave
@group Config
*/
Dmin_fxn_impl(void, minSetEnableTesselateConcave, sBool _bEnable) {
   Dmin_fxn_ctx;
   ctx->setEnableTesselateConcave(_bEnable);
}

/* @function minGetEnableTesselateConcave:boolean
Query concave polygon software tesselation enable-state

@see minSetEnableTesselateConcave
@group Config
*/
Dmin_fxn_impl_void(sBool, minGetEnableTesselateConcave) {
   Dmin_fxn_ctx;
   return ctx->getEnableTesselateConcave();
}

/* @function minSetSwTesselateSizeThreshold,int sizeThreshold
Bounding box area threshold for polygon software tesselation. 0=disable SW tesselation

@see minGetSwTesselateSizeThreshold
@group Config
*/
Dmin_fxn_impl(void, minSetSwTesselateSizeThreshold, sUI _sizeThreshold) {
   Dmin_fxn_ctx;
   ctx->setSwTesselateSizeThreshold(_sizeThreshold);
}

/* @function minGetSwTesselateSizeThreshold:int
Query software tesselation polygon bounding box area threshold.

@see minSetSwTesselateSizeThreshold
@group Config
*/
Dmin_fxn_impl_void(sUI, minGetSwTesselateSizeThreshold) {
   Dmin_fxn_ctx;
   return ctx->getSwTesselateSizeThreshold();
}

/* @function minSetEnableForceConcaveComplex,boolean bEnable
Force concave polygons to be rendered using the even-odd code paths

@see minGetEnableForceConcaveComplex
@group Config
*/
Dmin_fxn_impl(void, minSetEnableForceConcaveComplex, sBool _bEnable) {
   Dmin_fxn_ctx;
   ctx->setEnableForceConcaveComplex(_bEnable);
}

/* @function minGetEnableForceConcaveComplex:boolean
Query concave-polygons-via-even-odd-code-path enable-state

@see minSetEnableForceConcaveComplex
@group Config
*/
Dmin_fxn_impl_void(sBool, minGetEnableForceConcaveComplex) {
   Dmin_fxn_ctx;
   return ctx->getEnableForceConcaveComplex();
}

/* @function minSetEnableForceComplexConcave,boolean bEnable
Force even-odd polygons to be rendered using the concave code paths

@see minGetEnableForceComplexConcave
@group Config
*/
Dmin_fxn_impl(void, minSetEnableForceComplexConcave, sBool _bEnable) {
   Dmin_fxn_ctx;
   ctx->setEnableForceComplexConcave(_bEnable);
}

/* @function minGetEnableForceComplexConcave:boolean
Query concave-polygons-via-concave-code-path enable-state

@see minSetEnableForceComplexConcave
@group Config
*/
Dmin_fxn_impl_void(sBool, minGetEnableForceComplexConcave) {
   Dmin_fxn_ctx;
   return ctx->getEnableForceComplexConcave();
}

/* @function minSetEnableUniformColors,boolean bEnable
Enable or disable uniform colors.

When enabled, colors are passed via shader uniforms (constant for the duration of a draw call, decreases memory usage).
When disabled, colors are passed via shader attributes, which allows multiple (triangle) draw calls to be merged (but increases memory usage).

@see minGetEnableUniformColors
@group Config
*/
Dmin_fxn_impl(void, minSetEnableUniformColors, sBool _bEnable) {
   Dmin_fxn_ctx;
   ctx->setEnableUniformColors(_bEnable);
}

/* @function minGetEnableUniformColors:boolean
Query uniform-colors enable-state.

@see minSetEnableUniformColors
@group Config
*/
Dmin_fxn_impl_void(sBool, minGetEnableUniformColors) {
   Dmin_fxn_ctx;
   return ctx->getEnableUniformColors();
}

/* @function minSetEnablePolygonAA,boolean bEnable
Enable or disable anti-aliased polygons.

@see minGetEnablePolygonAA
@group Config
*/
Dmin_fxn_impl(void, minSetEnablePolygonAA, sBool _bEnable) {
   Dmin_fxn_ctx;
   ctx->setEnablePolygonAA(_bEnable);
}

/* @function minGetEnablePolygonAA:boolean
Query antialiased-polygons enable-state.

@see minSetEnablePolygonAA
@group Config
*/
Dmin_fxn_impl_void(sBool, minGetEnablePolygonAA) {
   Dmin_fxn_ctx;
   return ctx->getEnablePolygonAA();
}

/* @function minSetEnableMultiPathHWPolygons,boolean bEnable
Enable or disable GPU-accelerated filled multipath polygons.

@see minGetEnableMultiPathHWPolygons
@group Config
*/
Dmin_fxn_impl(void, minSetEnableMultiPathHWPolygons, sBool _bEnable) {
   Dmin_fxn_ctx;
   ctx->setEnableMultiPathHWPolygons(_bEnable);
}

/* @function minGetEnableMultiPathHWPolygons:boolean
Query GPU-accelerated-filled-multipath-polygons enable-state.

@see minSetEnableMultiPathHWPolygons
@group Config
*/
Dmin_fxn_impl_void(sBool, minGetEnableMultiPathHWPolygons) {
   Dmin_fxn_ctx;
   return ctx->getEnableMultiPathHWPolygons();
}

/* @function minSetEnableForceMiterToBevel,boolean bEnable
Force miter to bevel line joints

@see minGetEnableForceMiterToBevel
@group Config
*/
Dmin_fxn_impl(void, minSetEnableForceMiterToBevel, sBool _bEnable) {
   Dmin_fxn_ctx;
   ctx->setEnableForceMiterToBevel(_bEnable);
}

/* @function minGetEnableForceMiterToBevel:boolean
Query force-miter-to-bevel enable-state

@see minSetEnableForceMiterToBevel
@group Config
*/
Dmin_fxn_impl_void(sBool, minGetEnableForceMiterToBevel) {
   Dmin_fxn_ctx;
   return ctx->getEnableForceMiterToBevel();
}

/* @function minSetStrokeWLineStripThreshold,float threshold
Set line stroke width software tesselation threshold (999999=disable SW tesselation).

Fall back to software tesselation if the stroke width exceeds the thresold.

@see minGetStrokeWLineStripThreshold
@group Config
*/
Dmin_fxn_impl(void, minSetStrokeWLineStripThreshold, sF32 _threshold) {
   Dmin_fxn_ctx;
   ctx->setStrokeWLineStripThreshold(_threshold);
}

/* @function minGetStrokeWLineStripThreshold:float
Query line stroke width software tesselation threshold

@see minSetStrokeWLineStripThreshold
@group Config
*/
Dmin_fxn_impl_void(sF32, minGetStrokeWLineStripThreshold) {
   Dmin_fxn_ctx;
   return ctx->getStrokeWLineStripThreshold();
}

/* @function minSetStrokeWLineJoinThreshold,float threshold
Set stroke width line-join-auto-disable threshold.

Allows line joints to be disabled for narrow lines.

@see minGetStrokeWLineJoinThreshold
@group Config
*/
Dmin_fxn_impl(void, minSetStrokeWLineJoinThreshold, sF32 _threshold) {
   Dmin_fxn_ctx;
   ctx->setStrokeWLineJoinThreshold(_threshold);
}

/* @function minGetStrokeWLineJoinThreshold:float
Query line-join-auto-disable threshold.

@see minSetStrokeWLineJoinThreshold
@group Config
*/
Dmin_fxn_impl_void(sF32, minGetStrokeWLineJoinThreshold) {
   Dmin_fxn_ctx;
   return ctx->getStrokeWLineJoinThreshold();
}

/* @function minSetVertexBufferExportOFS,Stream ofs
Set vertex attribute output stream.

@arg ofs Output stream (usually a %Buffer)

@see minSetDrawListExportOFS
@group IO
*/
Dmin_fxn_impl(void, minSetVertexBufferExportOFS, YAC_Buffer *_ofs) {
   Dmin_fxn_ctx;
   if(YAC_VALID(_ofs))
      ctx->setVertexBufferExportOFS((void*)_ofs);
   else
      ctx->setVertexBufferExportOFS(NULL);
}

/* @function minSetDrawListExportOFS,Stream ofs
Set draw list output stream.

@arg ofs Output stream (usually a %Buffer)

@see minSetVertexBufferExportOFS
@group IO
*/
Dmin_fxn_impl(void, minSetDrawListExportOFS, YAC_Buffer *_ofs) {
   Dmin_fxn_ctx;
   if(YAC_VALID(_ofs))
      ctx->setDrawListExportOFS((void*)_ofs);
   else
      ctx->setDrawListExportOFS(NULL);
}

/* @function minIsEdgeAA:boolean
experimental
@group Config
*/
Dmin_fxn_impl_void(sBool, minIsEdgeAA) {
#if MINNIE_EXPORT_TRIS_EDGEAA
   return YAC_TRUE;
#else
   return YAC_FALSE;
#endif // MINNIE_EXPORT_TRIS_EDGEAA
}

/* @function minIsVertexFix16:boolean
Query whether 14:2 fixed point vertex attribute mode was enabled at compile time

@group Config
*/
Dmin_fxn_impl_void(sBool, minIsVertexFix16) {
#if MINNIE_EXPORT_VERTEX_16BIT
   return YAC_TRUE;
#else
   return YAC_FALSE;
#endif // MINNIE_EXPORT_VERTEX_16BIT
}

/* @function minIsEdgeAAScaleFix16:boolean
experimental

@group Config
*/
Dmin_fxn_impl_void(sBool, minIsEdgeAAScaleFix16) {
#if MINNIE_EXPORT_VERTEX_16BIT && MINNIE_EXPORT_TRIS_EDGEAA_SCALE_16BIT
   return YAC_TRUE;
#else
   return YAC_FALSE;
#endif // MINNIE_EXPORT_VERTEX_16BIT && MINNIE_EXPORT_TRIS_EDGEAA_SCALE_16BIT
}

/* @function minSeg,int numSeg
Set number of subdivisions for next bezier curve / arc path segments

@group Element
@groupref Path
@groupref Attrib
*/
Dmin_fxn_impl(void, minSeg, sUI _numSeg) {
   Dmin_fxn_ctx;
   ctx->cur_num_seg = _numSeg;
}

/* @function minMoveTo,float x,float y
Move path cursor to absolute position

@arg x X position (abs)
@arg y Y position (abs)

@groupref Path
@group Element
*/
Dmin_fxn_impl(void, minMoveTo, sF32 _x, sF32 _y) {
   Dmin_fxn_ctx;
   // (note) WIP
   // 0x22  M f32
   ctx->cur_x = _x;
   ctx->cur_y = _y;
}

/* @function minLineTo,float dstX,float dstY
Add line segment to current path

@arg dstX Destination X (abs)
@arg dstY Destination Y (abs)

@groupref Path
@group Element
*/
Dmin_fxn_impl(void, minLineTo, sF32 _dstX, sF32 _dstY) {
   Dmin_fxn_ctx;
   if(NULL != ctx->cur_path)
   {
      ctx->last_x = ctx->cur_x;
      ctx->last_y = ctx->cur_y;
      ctx->cur_x = _dstX;
      ctx->cur_y = _dstY;
      ctx->cur_path->lazyBegin(ctx->last_x, ctx->last_y);
      ctx->cur_path->lineTo(ctx->cur_x, ctx->cur_y);
      ctx->cur_mirror_x = 0.0f;
      ctx->cur_mirror_y = 0.0f;
   }
   else
   {
      Dapierror("[---] Minnie::apiLineTo: cur_path is NULL\n");
   }
}

/* @function minCubicTo,float c1x,float c1y,float c2x,float c2y,float dstX,float dstY
Add cubic spline segment to current path

@arg c1x Control point 1 X (abs)
@arg c1y Control point 1 Y (abs)
@arg c2x Control point 2 X (abs)
@arg c2y Control point 2 Y (abs)
@arg dstX Destination X (abs)
@arg dstY Destination Y (abs)

@see minCubicMirrorTo
@groupref Path
@group Element
*/
Dmin_fxn_impl(void, minCubicTo, sF32 _c1x, sF32 _c1y, sF32 _c2x, sF32 _c2y, sF32 _dstX, sF32 _dstY) {
   Dmin_fxn_ctx;
   if(NULL != ctx->cur_path)
   {
      ctx->cur_mirror_x = _dstX - _c2x;
      ctx->cur_mirror_y = _dstY - _c2y;
      ctx->cur_path->lazyBegin(ctx->cur_x, ctx->cur_y);
      ctx->cur_path->cubicTo(ctx->cur_x, ctx->cur_y,
                             _c1x,   _c1y,
                             _c2x,   _c2y,
                             _dstX,  _dstY,
                             ctx->cur_num_seg,
                             ctx->cubic_min_dist_sqr
                             );
      ctx->cur_x = _dstX;
      ctx->cur_y = _dstY;
   }
   else
   {
      Dapierror("[---] Minnie::apiCubicTo: cur_path is NULL\n");
   }
}

/* @function minCubicMirrorTo,float c2x,float c2y,float dstX,float dstY
Add smoothed / mirrored cubic spline segment to current path.

The implicite control point 1 is calculated by mirroring the previous segment's control point 2.

@arg c2x Control point 2 X (abs)
@arg c2y Control point 2 Y (abs)
@arg dstX Destination X (abs)
@arg dstY Destination Y (abs)

@see minCubicTo
@groupref Path
@group Element
*/
Dmin_fxn_impl(void, minCubicMirrorTo, sF32 _c2x, sF32 _c2y, sF32 _dstX, sF32 _dstY) {
   Dmin_fxn_ctx;
   if(NULL != ctx->cur_path)
   {
      sF32 c1x     = ctx->cur_x + ctx->cur_mirror_x;
      sF32 c1y     = ctx->cur_y + ctx->cur_mirror_y;
      ctx->cur_mirror_x = _dstX - _c2x;
      ctx->cur_mirror_y = _dstY - _c2y;
      ctx->cur_path->lazyBegin(ctx->cur_x, ctx->cur_y);
      ctx->cur_path->cubicTo(ctx->cur_x, ctx->cur_y,
                             c1x,   c1y,
                             _c2x,  _c2y,
                             _dstX, _dstY,
                             ctx->cur_num_seg,
                             ctx->cubic_min_dist_sqr
                             );
      ctx->cur_x   = _dstX;
      ctx->cur_y   = _dstY;
   }
   else
   {
      Dapierror("[---] Minnie::apiCubicMirrorTo: cur_path is NULL\n");
   }
}

/* @function minArcTo,float rx,float ry,float rot,boolean bLargeArc,boolean bArcSweep,float dstX,float dstY
Add elliptic arc segment to current path

@arg rx Radius x
@arg ry Radius y
@arg rot Rotation (radian measure)
@arg bLargeArc Large arc flag
@arg bArcSweep Arc sweep flag
@arg dstX Destination X (abs)
@arg dstY Destination Y (abs)

@groupref Path
@group Element
*/
Dmin_fxn_impl(void, minArcTo,
              sF32 _rx, sF32 _ry,
              sF32 _rot,
              sBool _bLargeArc,
              sBool _bArcSweep,
              sF32 _dstX, sF32 _dstY
              ) {
   Dmin_fxn_ctx;
   if(NULL != ctx->cur_path)
   {
      ctx->last_x = ctx->cur_x;
      ctx->last_y = ctx->cur_y;
      ctx->cur_path->lazyBegin(ctx->last_x, ctx->last_y);
      ctx->cur_path->arcTo(ctx->cur_x, ctx->cur_y,
                           _rx, _ry,
                           _rot,
                           _bLargeArc, _bArcSweep,
                           _dstX, _dstY,
                           ctx->cur_num_seg
                           );
      ctx->cur_x = _dstX;
      ctx->cur_y = _dstY;
   }
   else
   {
      Dapierror("[---] Minnie::apiArcTo: cur_path is NULL\n");
   }
}

/* @function minRect,float w,float h
Add rectangle segment to current path (cursor position denotes left / top corner)
@arg w Width
@arg h Height

@see minRoundRect
@groupref Path
@group Element
*/
Dmin_fxn_impl(void, minRect, sF32 _w, sF32 _h) {
   Dmin_fxn_ctx;
   if(NULL != ctx->cur_path)
   {
      if(MINNIE_PATH_TYPE_IMMEDIATE == ctx->cur_path->type)
      {
         (void)ctx->beginDrawListOpRect(_w, _h);
      }
      else
      {
         ctx->cur_path->rect(ctx->cur_x, ctx->cur_y, _w, _h);
      }
   }
   else
   {
      Dapierror("[---] Minnie::apiRect: cur_path is NULL\n");
   }
}

/* @function minRoundRect,float w,float h,float rx,float ry
Add rounded rectangle segment to current path (cursor position denotes left / top corner).
@arg w Width
@arg h Height
@arg rx Corner radius x
@arg ry Corner radius y

@see minRect
@groupref Path
@group Element
*/
Dmin_fxn_impl(void, minRoundRect, sF32 _w, sF32 _h, sF32 _rx, sF32 _ry) {
   Dmin_fxn_ctx;
   if(NULL != ctx->cur_path)
   {
      if(MINNIE_PATH_TYPE_IMMEDIATE == ctx->cur_path->type)
      {
         (void)ctx->beginDrawListOpRoundRect(_w, _h, _rx, _ry);
      }
      else
      {
         ctx->cur_path->roundRect(ctx->cur_x, ctx->cur_y,
                                           _w, _h, _rx, _ry,
                                           ctx->cur_num_seg,
                                           ctx->cubic_min_dist_sqr
                                           );
      }
   }
   else
   {
      Dapierror("[---] Minnie::apiRoundRect: cur_path is NULL\n");
   }
}

/* @function minEllipse,float rx,float ry
Add ellipse segment to current path (cursor position denotes center)
@arg rx Radius x
@arg ry Radius y

@see minCircle
@groupref Path
@group Element
*/
Dmin_fxn_impl(void, minEllipse, sF32 _rx, sF32 _ry) {
   Dmin_fxn_ctx;
   if(NULL != ctx->cur_path)
   {
      if(MINNIE_PATH_TYPE_IMMEDIATE == ctx->cur_path->type)
      {
         (void)ctx->beginDrawListOpEllipse(_rx, _ry);
      }
      else
      {
         ctx->cur_path->ellipse(ctx->cur_x, ctx->cur_y,
                                _rx, _ry,
                                ctx->cur_num_seg
                                );
         // (note) endPath() moves pen back to (0;0)
      }
   }
   else
   {
      Dapierror("[---] Minnie::apiEllipse: cur_path is NULL\n");
   }
}

/* @function minCircle
Add circle segment to current path (cursor position denotes center)
@arg r Radius

@see minEllipse
@groupref Path
@group Element
*/
Dmin_fxn_impl(void, minCircle, sF32 _r) {
   Dmin_fxn_ctx;
   if(NULL != ctx->cur_path)
   {
      if(MINNIE_PATH_TYPE_IMMEDIATE == ctx->cur_path->type)
      {
         (void)ctx->beginDrawListOpEllipse(_r, _r);
      }
      else
      {
         ctx->cur_path->ellipse(ctx->cur_x, ctx->cur_y,
                                _r, _r,
                                ctx->cur_num_seg
                                );
         // (note) endPath() moves pen back to (0;0)
      }
   }
   else
   {
      Dapierror("[---] Minnie::apiCircle: cur_path is NULL\n");
   }
}

/* @function minBeginPathEx,int pathType:int
Begin new path definition.

@arg pathType See %MINNIE_PATH_TYPE_CONVEX, %MINNIE_PATH_TYPE_CONCAVE, %MINNIE_PATH_TYPE_COMPLEX, %MINNIE_PATH_TYPE_IMMEDIATE

@return Path id (1..n), or 0 when an error occured

@see minBeginPath, minBeginPathConvex, minBeginPathConcave, minBeginPathComplex, minEndPath

@group Path
@groupref Element
*/
Dmin_fxn_impl(sUI, minBeginPathEx, sSI _pathType) {
   Dmin_fxn_ctx;
   // begin new path declaration. returns path_id (1..n) or <=0 (error)
   //   pathType: MINNIE_PATH_TYPE_xxx (CONVEX|CONCAVE|COMPLEX|IMMEDIATE)
   if(ctx->newPath(_pathType, "api"/*debugCmd*/, "apiPathBegin"/*debugName*/))
   {
      return sSI(ctx->cur_path->path_id);
   }
   return 0u;
}

/* @function minBeginPath:int
Begin new Even-Odd path definition

@return Path id (1..n), or 0 when an error occured

@see minEndPath
@group Path
@groupref Element
*/
Dmin_fxn_impl_void(sUI, minBeginPath) {
   Dmin_context_local;
   return minBeginPathEx(MINNIE_PATH_TYPE_COMPLEX);
}

/* @function minBeginPathConvex:int
Begin new Convex path definition

@return Path id (1..n), or 0 when an error occured

@see minEndPath
@group Path
@groupref Element
*/
Dmin_fxn_impl_void(sUI, minBeginPathConvex) {
   Dmin_context_local;
   return minBeginPathEx(MINNIE_PATH_TYPE_CONVEX);
}

/* @function minBeginPathConcave:int
Begin new Concave path definition

@return Path id (1..n), or 0 when an error occured

@see minEndPath
@group Path
@groupref Element
*/
Dmin_fxn_impl_void(sUI, minBeginPathConcave) {
   Dmin_context_local;
   return minBeginPathEx(MINNIE_PATH_TYPE_CONCAVE);
}

/* @function minBeginPathComplex:int
Begin new Even-Odd path definition

@return Path id (1..n), or 0 when an error occured

@see minEndPath
@group Path
@groupref Element
*/
Dmin_fxn_impl_void(sUI, minBeginPathComplex) {
   Dmin_context_local;
   return minBeginPathEx(MINNIE_PATH_TYPE_COMPLEX);
}

/* @function minBeginImmediate
Begin new Immediate path definition.

Graphics elements within immediate paths are rendered immediately, i.e. they do not require separate draw-path calls.

Immediate paths are particularly useful for graphics elements like UV-textured triangles and rectangles, which cannot be added to regular paths.

@see minEndImmediate
@group Path
@groupref Immediate
*/
Dmin_fxn_impl_void(void, minBeginImmediate) {
   Dmin_context_local;
   (void)minBeginPathEx(MINNIE_PATH_TYPE_IMMEDIATE);
}

/* @function minEndImmediate
End Immediate path definition

@group Path
@groupref Immediate
*/
Dmin_fxn_impl_void(void, minEndImmediate) {
   Dmin_fxn_ctx;
   ctx->endPath(YAC_FALSE/*bClosed*/);
}

/* @function minEndPath,boolean bClosed
End path definition

@group Path
*/
Dmin_fxn_impl(void, minEndPath, sBool _bClosed) {
   Dmin_fxn_ctx;
   ctx->endPath(_bClosed);
}

/* @function minEndPathOpen
End path definition and keep path open (e.g. polylines)

@group Path
@groupref Element
*/
Dmin_fxn_impl_void(void, minEndPathOpen) {
   Dmin_fxn_ctx;
   ctx->endPath(YAC_FALSE/*bClosed*/);
}

/* @function minEndPathClosed
End path definition and close path (connect last to first, e.g. polygons)

@group Path
@groupref Element
*/
Dmin_fxn_impl_void(void, minEndPathClosed) {
   Dmin_fxn_ctx;
   ctx->endPath(YAC_TRUE/*bClosed*/);
}

/* @function minBeginSubEx,int pathType:int
Begin new sub-path definition.

Sub paths can e.g. be used to cut holes into the parent (even-odd type) path.
@return Sub-path id (or 0 on error)

@group Path
@groupref Element
*/
Dmin_fxn_impl(sUI, minBeginSubEx, sSI _pathType) {
   Dmin_fxn_ctx;
   // (note) return value: >=1 if subpath was created, 0 on error
   if(NULL != ctx->last_parent_path)
   {
      ctx->cur_path = ctx->last_parent_path->sub_paths.addNew();
      if(NULL != ctx->cur_path)
      {
         ctx->cur_path->init(ctx->allocator,
                             999999u/*pathIdx*/,
                             ctx->last_parent_path->type,
                             NULL/*pointsData*/
                             , ctx->def_points_per_path*2u/*pointsMaxElements*/,
                             ctx->tmpfa_extrude.elements.any,
                             ctx->max_extruded_vertices_per_path*2u/*maxExtrudedElements*/
                             );
         ctx->cur_path->parent_path = ctx->last_parent_path;
         ctx->cur_x = 0.0f;
         ctx->cur_y = 0.0f;
         ctx->cur_mirror_x = 0.0f;
         ctx->cur_mirror_y = 0.0f;
         return ctx->cur_path->path_id;
      }
      else
      {
         Dapierror("[---] Minnie::apiPathBeginSub: max sub paths(%u) exceeded\n", ctx->last_parent_path->sub_paths.max_elements);
         return 0u;
      }
   }
   else
   {
      Dapierror("[---] Minnie::apiPathBeginSub: no parent path\n");
      return 0u;
   }
}

/* @function minBeginSub:int
Begin new Even-Odd sub-path definition

@return Sub-path id (or 0 on error)

@group Path
@groupref Element
*/
Dmin_fxn_impl_void(sUI, minBeginSub) {
   Dmin_context_local;
   return minBeginSubEx(MINNIE_PATH_TYPE_COMPLEX);
}

/* @function minBeginSubConvex:int
Begin new Convex sub-path definition

@return Sub-path id (or 0 on error)

@group Path
@groupref Element
*/
Dmin_fxn_impl_void(sUI, minBeginSubConvex) {
   Dmin_context_local;
   return minBeginSubEx(MINNIE_PATH_TYPE_CONVEX);
}

/* @function minBeginSubConcave:int
Begin new Concave sub-path definition

@return Sub-path id (0 on error)

@group Path
@groupref Element
*/
Dmin_fxn_impl_void(sUI, minBeginSubConcave) {
   Dmin_context_local;
   return minBeginSubEx(MINNIE_PATH_TYPE_CONCAVE);
}

/* @function minBeginSubComplex:int
Begin new Even-Odd sub-path definition

@return Sub-path id (or 0 on error)

@group Path
@groupref Element
*/
Dmin_fxn_impl_void(sUI, minBeginSubComplex) {
   Dmin_context_local;
   return minBeginSubEx(MINNIE_PATH_TYPE_COMPLEX);
}

/* @function minEndSub,boolean bClosed
End sub-path definition

@group Path
@groupref Element
*/
Dmin_fxn_impl(void, minEndSub, sBool _bClosed) {
   Dmin_context_local;
   minEndPath(_bClosed);
}

/* @function minEndSubOpen
End sub-path definition and keep sub-path open

@group Path
@groupref Element
*/
Dmin_fxn_impl_void(void, minEndSubOpen) {
   Dmin_context_local;
   minEndSub(YAC_FALSE/*bClosed*/);
}

/* @function minEndSubClosed
End sub-path definition and close sub-path (connect last to first)

@group Path
@groupref Element
*/
Dmin_fxn_impl_void(void, minEndSubClosed) {
   Dmin_context_local;
   minEndSub(YAC_TRUE/*bClosed*/);
}

/* @function minStrokeWidth,float w
Set line stroke width.

The total line width is w and the stroke radius is (0.5 * w).

@group Attrib
@groupref Path
@groupref Element
*/
Dmin_fxn_impl(void, minStrokeWidth, sF32 _w) {
   Dmin_fxn_ctx;
   // (note) <0.001: enable fill mode  (see minFill())
   ctx->cur_stroke_w = 0.5f * _w * ctx->stroke_scale + ctx->stroke_offset;
}

/* @function minFill
Select fill mode for next path draw call

@group Attrib
@groupref Element
@groupref Draw
*/
Dmin_fxn_impl_void(void, minFill) {
   Dmin_fxn_ctx;
   ctx->cur_stroke_w = 0.0f;
}

/* @function minFillRuleEvenOdd
Select even-odd fill rule

@group Attrib
@group Element
@groupref Path
@groupref Draw
*/
Dmin_fxn_impl_void(void, minFillRuleEvenOdd) {
   Dmin_fxn_ctx;
   ctx->cur_fillrule_nonzero = YAC_FALSE;
   (void)ctx->beginDrawListOp(MINNIE_DRAWOP_FILLRULE_EVENODD);
}

/* @function minFillRuleNonZero
Select non-zero fill rule

@group Attrib
@group Element
@groupref Path
@groupref Draw
*/
Dmin_fxn_impl_void(void, minFillRuleNonZero) {
   Dmin_fxn_ctx;
   ctx->cur_fillrule_nonzero = YAC_TRUE;
   (void)ctx->beginDrawListOp(MINNIE_DRAWOP_FILLRULE_NONZERO);
}

/* @function minMiterLimit,float l
Set miter limit.

When the miter line joint distance exceeds the miter limit, a bevel line joint will be rendered instead.

@group Attrib
@groupref Element
@groupref Draw
*/
Dmin_fxn_impl(void, minMiterLimit, sF32 _l) {
   Dmin_fxn_ctx;
   ctx->cur_miter_limit = _l;
}

/* @function minLinePattern,int patternLen,int patternBits,float patternScale,float patternOffset,boolean bDecal
Set line pattern

@arg patternLen Pattern length (num bits) (7,8,14,16,28,32) (0=off)
@arg patternBits Pattern bits
@arg patternScale Line pattern scaling (1: 1:1 pixel mapping, >1: stretch)
@arg patternOffset Line pattern offset (0..1, applied after scaling)
@arg bDecal 1=render cleared linepattern bits with fill color, and set bits with stroke color (the line pattern is crossfaded with the current fill color according to %minDecalAlpha). 0=render cleared bits as transparent

@group LinePattern
@groupref Texture
*/
Dmin_fxn_impl(void, minLinePattern,
              sUI   _patternLen,
              sUI   _patternBits,
              sF32  _patternScale,
              sF32  _patternOffset,
              sBool _bDecal
              ) {
   Dmin_fxn_ctx;
   if(ctx->cur_linepattern_len != _patternLen ||
      ((0u != _patternLen) && ctx->cur_linepattern_bits != _patternBits) ||
      (ctx->cur_linepattern_scale  != _patternScale) ||
      (ctx->cur_linepattern_offset != _patternOffset) ||
      (ctx->cur_linepattern_decal  != _bDecal)
      )
   {
      ctx->cur_linepattern_len    = _patternLen;
      ctx->cur_linepattern_bits   = _patternBits;
      ctx->cur_linepattern_scale  = _patternScale;
      ctx->cur_linepattern_offset = _patternOffset;
      ctx->cur_linepattern_decal  = _bDecal;
   }
}

/* @function minColor
Set ARGB32 fill and stroke color for next path draw call

@group Attrib
@groupref Element
@groupref Draw
*/
Dmin_fxn_impl(void, minColor, sUI _c32) {
   Dmin_fxn_ctx;
   ctx->cur_c32_fill   = _c32;
   ctx->cur_c32_stroke = _c32;
}

/* @function minColorFill
Set ARGB32 fill and stroke color for next path draw call

@group Attrib
@groupref Element
@groupref Draw
*/
Dmin_fxn_impl(void, minColorFill, sUI _c32) {
   Dmin_fxn_ctx;
   ctx->cur_c32_fill = _c32;
}

/* @function minColorStroke
Set ARGB32 stroke color for next path draw call

@group Attrib
@groupref Element
@groupref Draw
*/
Dmin_fxn_impl(void, minColorStroke, sUI _c32) {
   Dmin_fxn_ctx;
   ctx->cur_c32_stroke = _c32;
}

/* @function minDecalAlpha,float decalAlpha
Select alpha for 'decal' textured triangle and line strip draw calls

@groupref Path
@groupref Element
@groupref Draw
@group Texture
*/
Dmin_fxn_impl(void, minDecalAlpha, sF32 _decalAlpha) {
   Dmin_fxn_ctx;
   ctx->cur_decal_alpha = _decalAlpha;
}

/* @function minJoinCap,int joinCap
Set line joint and cap type (short form).

@group Attrib
@group LineJoint
@groupref Element
@groupref Draw
*/
Dmin_fxn_impl(void, minJoinCap, sUI _joinCap) {
   Dmin_fxn_ctx;
   // MINNIE_LINEJOIN_xxx  (NONE|MITER|ROUND|BEVEL)
   // MINNIE_LINECAP_xxx   (NONE|BUTT|ROUND|SQUARE)
   //  (note) def=0x23 (round/bevel)
   ctx->cur_join_cap = sU8(_joinCap);
}

/* @function minJoin,int joinType
Select line joint type (short form)

@group Attrib
@group LineJoint
@groupref Element
@groupref Draw
*/
Dmin_fxn_impl(void, minJoin, sUI _joinType) {
   Dmin_fxn_ctx;
   // MINNIE_LINEJOIN_xxx  (NONE|MITER|ROUND|BEVEL)
   ctx->cur_join_cap = (ctx->cur_join_cap & ~15u) | sU8(_joinType & 15u);
}

/* @function minJoinNone
Disable line joints

@group Attrib
@group LineJoint
@groupref Element
@groupref Draw
*/
Dmin_fxn_impl_void(void, minJoinNone) {
   Dmin_context_local;
   minJoin(MINNIE_LINEJOIN_NONE);
}

/* @function minJoinMiter
Select Miter line joints

@group Attrib
@group LineJoint
@groupref Element
@groupref Draw
*/
Dmin_fxn_impl_void(void, minJoinMiter) {
   Dmin_context_local;
   minJoin(MINNIE_LINEJOIN_MITER);
}

/* @function minJoinRound
Select Round line joints

@group Attrib
@group LineJoint
@groupref Element
@groupref Draw
*/
Dmin_fxn_impl_void(void, minJoinRound) {
   Dmin_context_local;
   minJoin(MINNIE_LINEJOIN_ROUND);
}

/* @function minJoinBevel
Select Bevel line joints

@group Attrib
@group LineJoint
@groupref Element
@groupref Draw
*/
Dmin_fxn_impl_void(void, minJoinBevel) {
   Dmin_context_local;
   minJoin(MINNIE_LINEJOIN_BEVEL);
}

/* @function minCap,int capType
Select line cap type (short form)

@group Attrib
@group LineCap
@groupref Element
@groupref Draw
*/
Dmin_fxn_impl(void, minCap, sUI _capType) {
   Dmin_fxn_ctx;
   // MINNIE_LINECAP_xxx   (NONE|BUTT|ROUND|SQUARE)
   ctx->cur_join_cap = (ctx->cur_join_cap & ~0xF0u) | (sU8(_capType & 15u)<<4);
}

/* @function minCapNone
Disable line caps

@group Attrib
@group LineCap
@groupref Element
@groupref Draw
*/
Dmin_fxn_impl_void(void, minCapNone) {
   Dmin_context_local;
   minCap(MINNIE_LINECAP_NONE);
}

/* @function minCapRound
Select Round line caps

@group Attrib
@group LineCap
@groupref Element
@groupref Draw
*/
Dmin_fxn_impl_void(void, minCapRound) {
   Dmin_context_local;
   minCap(MINNIE_LINECAP_ROUND);
}

/* @function minCapButt
Select Butt line caps

@group Attrib
@group LineCap
@groupref Element
@groupref Draw
*/
Dmin_fxn_impl_void(void, minCapButt) {
   Dmin_context_local;
   minCap(MINNIE_LINECAP_BUTT);
}

/* @function minSetGeoScale2f,float sx,float sy
Set geometry scaling

Applied when path is drawn.

@arg sx Horizontal scaling
@arg sy Vertical scaling

@groupref Path
@group Draw
@groupref Element
*/
Dmin_fxn_impl(void, minSetGeoScale2f, sF32 _sx, sF32 _sy) {
   Dmin_fxn_ctx;
   ctx->geo_scale_x = _sx;
   ctx->geo_scale_y = _sy;
}

/* @function minDrawPath,int pathId
Draw previously defined path

@arg pathId Path id (1..n)

@groupref Path
@group Draw
@groupref Element
*/
Dmin_fxn_impl(void, minDrawPath, sUI _pathId) {
   Dmin_fxn_ctx;
   Dpathprintf("[dbg] minDrawPath: pathId=%u/%u\n", _pathId, ctx->paths.num_elements - 1u);
   if(_pathId > 0u)
   {
      minnie::Path *oPath = ctx->paths.get(_pathId);
      if(NULL != oPath)
      {
         ctx->drawMultiPath(oPath, 0/*mode=notransform*/);
         return;
      }
   }
   Dapierror("[---] minDrawPath: invalid pathId=%u\n", _pathId);
}

/* @function minFreePath,int pathId
Free previously defined path

@arg pathId Path id (1..n)

@groupref Path
@group Draw
@groupref Element
*/
Dmin_fxn_impl(void, minFreePath, sUI _pathId) {
   Dmin_fxn_ctx;
   Dpathprintf("[dbg] minFreePath: pathId=%u/%u\n", _pathId, ctx->paths.num_elements - 1u);
   if(_pathId > 0u)
   {
      minnie::Path *oPath = ctx->paths.get(_pathId);
      if(NULL != oPath)
      {
         Dpathprintf("[dbg] minFreePath: pathId=%u (path->path_id=%u)\n", _pathId, oPath->path_id);
         if(ctx->last_polygon_aa_path_id == _pathId)
         {
            ctx->cancelFixPolygonAAStroke();
         }
         oPath->free();
      }
      return;
   }
   Dapierror("[---] Minnie::apiDrawPath: invalid pathId=%d\n", _pathId);
}

/* @function minAARange,float range
Change anti-aliasing border radius.

@arg range Anti-aliasing border radius (def=1.5)

@group Attrib
@group Element
@groupref Path
@groupref Draw
*/
Dmin_fxn_impl(void, minAARange, sF32 _range) {
   Dmin_fxn_ctx;
   ctx->cur_aa_range = _range;
   (void)ctx->beginDrawListOp(MINNIE_DRAWOP_AA_RANGE);
}

/* @function minBindTexture,int texId,boolean bRepeat,boolean bFilter
Bind 2D texture.

Applies to textured triangle, gradient/pattern paint, and rectangle draw calls.

@arg texId OpenGL texture id
@arg bRepeat true=repeat texture false=clamp to edge
@arg bFilter true=enable bilinear filter false=use nearest neighbour sampling

@groupref Path
@groupref Draw
@groupref Immediate
@group Texture
*/
Dmin_fxn_impl(void, minBindTexture, sSI _texId, sBool _bRepeat, sBool _bFilter) {
   Dmin_fxn_ctx;
   if(NULL != ctx->dl_export_ofs)
   {
      if(ctx->dl_tex_id     != _texId    ||
         ctx->dl_tex_repeat != _bRepeat  ||
         ctx->dl_tex_filter != _bFilter
         )
      {
         void *dl_export_ofs = ctx->dl_export_ofs;
         ctx->finishActiveDrawListOp();
         Dexport_dl_i16(MINNIE_DRAWOP_BIND_TEXTURE);
         Dexport_dl_i32(_texId);
         Dexport_dl_i8(_bRepeat);
         Dexport_dl_i8(_bFilter);
         ctx->dl_tex_id     = _texId;
         ctx->dl_tex_repeat = _bRepeat;
         ctx->dl_tex_filter = _bFilter;
      }
   }
}

/* @function minUnbindTexture
Unbind texture

@see minBindTexture
@groupref Path
@groupref Draw
@groupref Immediate
@group Texture
*/
Dmin_fxn_impl_void(void, minUnbindTexture) {
   Dmin_fxn_ctx;
   if(NULL != ctx->dl_export_ofs)
   {
      if(0 != ctx->dl_tex_id)
      {
         void *dl_export_ofs = ctx->dl_export_ofs;
         ctx->finishActiveDrawListOp();
         Dexport_dl_i16(MINNIE_DRAWOP_UNBIND_TEXTURE);
         ctx->dl_tex_id = 0;
      }
   }
}

/* @function minTriangleTexUVFlat,float x1,float y1,float u1,float v1,float x2,float y2,float u2,float v2,float x3,float y3,float u3,float v3
Draw a texture mapped triangle.

Multiple consecutive draw calls will be merged automatically.

@arg x1 Vertex 1 x
@arg y1 Vertex 1 y
@arg u1 Vertex 1 u texture coordinate (0..1)
@arg v1 Vertex 1 v texture coordinate (0..1)
@arg x2 Vertex 2 x
@arg y2 Vertex 2 y
@arg u2 Vertex 2 u texture coordinate (0..1)
@arg v2 Vertex 2 v texture coordinate (0..1)
@arg x3 Vertex 3 x
@arg y3 Vertex 3 y
@arg u3 Vertex 3 u texture coordinate (0..1)
@arg v3 Vertex 3 v texture coordinate (0..1)

@groupref Path
@groupref Draw
@groupref Texture
@group Immediate
*/
Dmin_fxn_impl(void, minTriangleTexUVFlat,
              sF32 _x1, sF32 _y1, sF32 _u1, sF32 _v1,
              sF32 _x2, sF32 _y2, sF32 _u2, sF32 _v2,
              sF32 _x3, sF32 _y3, sF32 _u3, sF32 _v3
              ) {
   Dmin_fxn_ctx;
   if(ctx->beginDrawListOpTriTex(MINNIE_DRAWOP_TRIANGLES_TEX_UV_FLAT_32))
   {
      void *vb_export_ofs = ctx->vb_export_ofs;

      Dexport_vb_add2f(_u1, _v1);
      Dexport_vb_add2f(_x1, _y1);

      Dexport_vb_add2f(_u2, _v2);
      Dexport_vb_add2f(_x2, _y2);

      Dexport_vb_add2f(_u3, _v3);
      Dexport_vb_add2f(_x3, _y3);

      ctx->active_dl_num_tris++;
   }
}

/* @function minTriangleTexUVFlatDecal,float x1,float y1,float u1,float v1,float x2,float y2,float u2,float v2,float x3,float y3,float u3,float v3
Draw a texture mapped triangle. The texture is crossfaded with the current fill color according to %minDecalAlpha.

Multiple consecutive draw calls will be merged automatically.

@arg x1 Vertex 1 x
@arg y1 Vertex 1 y
@arg u1 Vertex 1 u texture coordinate (0..1)
@arg v1 Vertex 1 v texture coordinate (0..1)
@arg x2 Vertex 2 x
@arg y2 Vertex 2 y
@arg u2 Vertex 2 u texture coordinate (0..1)
@arg v2 Vertex 2 v texture coordinate (0..1)
@arg x3 Vertex 3 x
@arg y3 Vertex 3 y
@arg u3 Vertex 3 u texture coordinate (0..1)
@arg v3 Vertex 3 v texture coordinate (0..1)

@groupref Path
@groupref Draw
@groupref Texture
@group Immediate
*/
Dmin_fxn_impl(void, minTriangleTexUVFlatDecal,
              sF32 _x1, sF32 _y1, sF32 _u1, sF32 _v1,
              sF32 _x2, sF32 _y2, sF32 _u2, sF32 _v2,
              sF32 _x3, sF32 _y3, sF32 _u3, sF32 _v3
              ) {
   Dmin_fxn_ctx;
   if(ctx->beginDrawListOpTriTex(MINNIE_DRAWOP_TRIANGLES_TEX_UV_FLAT_DECAL_32))
   {
      void *vb_export_ofs = ctx->vb_export_ofs;

      Dexport_vb_add2f(_u1, _v1);
      Dexport_vb_add2f(_x1, _y1);

      Dexport_vb_add2f(_u2, _v2);
      Dexport_vb_add2f(_x2, _y2);

      Dexport_vb_add2f(_u3, _v3);
      Dexport_vb_add2f(_x3, _y3);

      ctx->active_dl_num_tris++;
   }
}

/* @function minTriangleTexUVGouraud,float x1,float y1,float u1,float v1,int c32v1,float x2,float y2,float u2,float v2,int c32v2,float x3,float y3,float u3,float v3,int c32v3
Draw a texture mapped, gouraud shaded triangle.

Multiple consecutive draw calls will be merged automatically.

@arg x1 Vertex 1 x
@arg y1 Vertex 1 y
@arg u1 Vertex 1 u texture coordinate (0..1)
@arg v1 Vertex 1 v texture coordinate (0..1)
@arg c32v1 Vertex 1 ARGB32 color
@arg x2 Vertex 2 x
@arg y2 Vertex 2 y
@arg u2 Vertex 2 u texture coordinate (0..1)
@arg v2 Vertex 2 v texture coordinate (0..1)
@arg c32v2 Vertex 2 ARGB32 color
@arg x3 Vertex 3 x
@arg y3 Vertex 3 y
@arg u3 Vertex 3 u texture coordinate (0..1)
@arg v3 Vertex 3 v texture coordinate (0..1)
@arg c32v3 Vertex 3 ARGB32 color

@groupref Path
@groupref Draw
@groupref Texture
@group Immediate
*/
Dmin_fxn_impl(void, minTriangleTexUVGouraud,
              sF32 _x1, sF32 _y1, sF32 _u1, sF32 _v1, sU32 _c32v1,
              sF32 _x2, sF32 _y2, sF32 _u2, sF32 _v2, sU32 _c32v2,
              sF32 _x3, sF32 _y3, sF32 _u3, sF32 _v3, sU32 _c32v3
              ) {
   Dmin_fxn_ctx;
   if(ctx->beginDrawListOpTriGouraud(MINNIE_DRAWOP_TRIANGLES_TEX_UV_GOURAUD_32))
   {
      void *vb_export_ofs = ctx->vb_export_ofs;

      Dexport_vb_add2f(_u1, _v1);
      Dexport_vb_i32  (minnie::i32rgba8_from_argb32(_c32v1));
      Dexport_vb_add2f(_x1, _y1);

      Dexport_vb_add2f(_u2, _v2);
      Dexport_vb_i32  (minnie::i32rgba8_from_argb32(_c32v2));
      Dexport_vb_add2f(_x2, _y2);

      Dexport_vb_add2f(_u3, _v3);
      Dexport_vb_i32  (minnie::i32rgba8_from_argb32(_c32v3));
      Dexport_vb_add2f(_x3, _y3);

      ctx->active_dl_num_tris++;
   }
}

/* @function minTriangleTexUVGouraudDecal,float x1,float y1,float u1,float v1,int c32v1,float x2,float y2,float u2,float v2,int c32v2,float x3,float y3,float u3,float v3,int c32v3
Draw a texture mapped, gouraud shaded triangle. The texture is crossfaded with the current fill color according to %minDecalAlpha.

Multiple consecutive draw calls will be merged automatically.

@arg x1 Vertex 1 x
@arg y1 Vertex 1 y
@arg u1 Vertex 1 u texture coordinate (0..1)
@arg v1 Vertex 1 v texture coordinate (0..1)
@arg c32v1 Vertex 1 ARGB32 color
@arg x2 Vertex 2 x
@arg y2 Vertex 2 y
@arg u2 Vertex 2 u texture coordinate (0..1)
@arg v2 Vertex 2 v texture coordinate (0..1)
@arg c32v2 Vertex 2 ARGB32 color
@arg x3 Vertex 3 x
@arg y3 Vertex 3 y
@arg u3 Vertex 3 u texture coordinate (0..1)
@arg v3 Vertex 3 v texture coordinate (0..1)
@arg c32v3 Vertex 3 ARGB32 color

@groupref Path
@groupref Draw
@groupref Texture
@group Immediate
*/
Dmin_fxn_impl(void, minTriangleTexUVGouraudDecal,
              sF32 _x1, sF32 _y1, sF32 _u1, sF32 _v1, sU32 _c32v1,
              sF32 _x2, sF32 _y2, sF32 _u2, sF32 _v2, sU32 _c32v2,
              sF32 _x3, sF32 _y3, sF32 _u3, sF32 _v3, sU32 _c32v3
              ) {
   Dmin_fxn_ctx;
   if(ctx->beginDrawListOpTriGouraud(MINNIE_DRAWOP_TRIANGLES_TEX_UV_GOURAUD_DECAL_32))
   {
      void *vb_export_ofs = ctx->vb_export_ofs;

      Dexport_vb_add2f(_u1, _v1);
      Dexport_vb_i32  (minnie::i32rgba8_from_argb32(_c32v1));
      Dexport_vb_add2f(_x1, _y1);

      Dexport_vb_add2f(_u2, _v2);
      Dexport_vb_i32  (minnie::i32rgba8_from_argb32(_c32v2));
      Dexport_vb_add2f(_x2, _y2);

      Dexport_vb_add2f(_u3, _v3);
      Dexport_vb_i32  (minnie::i32rgba8_from_argb32(_c32v3));
      Dexport_vb_add2f(_x3, _y3);

      ctx->active_dl_num_tris++;
   }
}

/* @function minRectTexUVFlat,float x,float y,float w,float h,float ul,float vt,float ur,float vb
Draw a texture mapped rectangle

Multiple consecutive draw calls will be merged automatically.

@arg x X position
@arg y Y position
@arg w Width
@arg h Height
@arg ul Left u texture coordinate
@arg vt Top v texture coordinate
@arg ur Right u texture coordinate
@arg vb Bottom v texture coordinate

@groupref Path
@groupref Draw
@groupref Texture
@group Immediate
*/
Dmin_fxn_impl(void, minRectTexUVFlat,
              sF32 _x, sF32 _y, sF32 _w, sF32 _h,
              sF32 _ul, sF32 _vt, sF32 _ur, sF32 _vb
              ) {
   Dmin_fxn_ctx;
   if(ctx->beginDrawListOpTriTex(MINNIE_DRAWOP_TRIANGLES_TEX_UV_FLAT_32))
   {
      void *vb_export_ofs = ctx->vb_export_ofs;

      _x *= ctx->geo_scale_x;
      _y *= ctx->geo_scale_y;
      _w *= ctx->geo_scale_x;
      _h *= ctx->geo_scale_y;

      // tri 1
      Dexport_vb_add2f(_ul,     _vt);
      Dexport_vb_add2f(_x,      _y );

      Dexport_vb_add2f(_ur,     _vt);
      Dexport_vb_add2f(_x + _w, _y );

      Dexport_vb_add2f(_ur,     _vb    );
      Dexport_vb_add2f(_x + _w, _y + _h);

      // tri 2
      Dexport_vb_add2f(_ul,     _vt);
      Dexport_vb_add2f(_x,      _y );

      Dexport_vb_add2f(_ur,     _vb    );
      Dexport_vb_add2f(_x + _w, _y + _h);

      Dexport_vb_add2f(_ul,     _vb    );
      Dexport_vb_add2f(_x,      _y + _h);

      ctx->active_dl_num_tris += 2u;
   }
}

/* @function minRectTexUVFlatDecal,float x,float y,float w,float h,float ul,float vt,float ur,float vb
Draw a texture mapped rectangle. The texture is crossfaded with the current fill color according to %minDecalAlpha.

Multiple consecutive draw calls will be merged automatically.

@arg x X position
@arg y Y position
@arg w Width
@arg h Height
@arg ul Left u texture coordinate
@arg vt Top v texture coordinate
@arg ur Right u texture coordinate
@arg vb Bottom v texture coordinate

@groupref Path
@groupref Draw
@groupref Texture
@group Immediate
*/
Dmin_fxn_impl(void, minRectTexUVFlatDecal,
              sF32 _x, sF32 _y, sF32 _w, sF32 _h,
              sF32 _ul, sF32 _vt, sF32 _ur, sF32 _vb
              ) {
   Dmin_fxn_ctx;
   if(ctx->beginDrawListOpTriTex(MINNIE_DRAWOP_TRIANGLES_TEX_UV_FLAT_DECAL_32))
   {
      void *vb_export_ofs = ctx->vb_export_ofs;

      _x *= ctx->geo_scale_x;
      _y *= ctx->geo_scale_y;
      _w *= ctx->geo_scale_x;
      _h *= ctx->geo_scale_y;

      // tri 1
      Dexport_vb_add2f(_ul,     _vt);
      Dexport_vb_add2f(_x,      _y );

      Dexport_vb_add2f(_ur,     _vt);
      Dexport_vb_add2f(_x + _w, _y );

      Dexport_vb_add2f(_ur,     _vb    );
      Dexport_vb_add2f(_x + _w, _y + _h);

      // tri 2
      Dexport_vb_add2f(_ul,     _vt);
      Dexport_vb_add2f(_x,      _y );

      Dexport_vb_add2f(_ur,     _vb    );
      Dexport_vb_add2f(_x + _w, _y + _h);

      Dexport_vb_add2f(_ul,     _vb    );
      Dexport_vb_add2f(_x,      _y + _h);

      ctx->active_dl_num_tris += 2u;
   }
}

/* @function minRectTexUVGouraud,float x,float y,float w,float h,float ul,float vt,float ur,float vb,int c32lt,int c32rt,int c32rb,int c32lb
Draw a texture mapped, gouraud shaded rectangle.

Multiple consecutive draw calls will be merged automatically.

@arg x X position
@arg y Y position
@arg w Width
@arg h Height
@arg ul Left u texture coordinate
@arg vt Top v texture coordinate
@arg ur Right u texture coordinate
@arg vb Bottom v texture coordinate
@arg c32lt Left/Top ARGB32 color
@arg c32rt Right/Top ARGB32 color
@arg c32rb Right/Bottom ARGB32 color
@arg c32lb Left/Bottom ARGB32 color

@groupref Path
@groupref Draw
@groupref Texture
@group Immediate
*/
Dmin_fxn_impl(void, minRectTexUVGouraud,
              sF32 _x, sF32 _y, sF32 _w, sF32 _h,
              sF32 _ul, sF32 _vt, sF32 _ur, sF32 _vb,
              sU32 _c32lt, sU32 _c32rt, sU32 _c32rb, sU32 _c32lb
              ) {
   Dmin_fxn_ctx;
   if(ctx->beginDrawListOpTriGouraud(MINNIE_DRAWOP_TRIANGLES_TEX_UV_GOURAUD_32))
   {
      void *vb_export_ofs = ctx->vb_export_ofs;

      _x *= ctx->geo_scale_x;
      _y *= ctx->geo_scale_y;
      _w *= ctx->geo_scale_x;
      _h *= ctx->geo_scale_y;

      // tri 1
      Dexport_vb_add2f(_ul,     _vt);
      Dexport_vb_i32  (minnie::i32rgba8_from_argb32(_c32lt));
      Dexport_vb_add2f(_x,      _y );

      Dexport_vb_add2f(_ur,     _vt);
      Dexport_vb_i32  (minnie::i32rgba8_from_argb32(_c32rt));
      Dexport_vb_add2f(_x + _w, _y );

      Dexport_vb_add2f(_ur,     _vb    );
      Dexport_vb_i32  (minnie::i32rgba8_from_argb32(_c32rb));
      Dexport_vb_add2f(_x + _w, _y + _h);

      // tri 2
      Dexport_vb_add2f(_ul,     _vt);
      Dexport_vb_i32  (minnie::i32rgba8_from_argb32(_c32lt));
      Dexport_vb_add2f(_x,      _y );

      Dexport_vb_add2f(_ur,     _vb    );
      Dexport_vb_i32  (minnie::i32rgba8_from_argb32(_c32rb));
      Dexport_vb_add2f(_x + _w, _y + _h);

      Dexport_vb_add2f(_ul,     _vb    );
      Dexport_vb_i32  (minnie::i32rgba8_from_argb32(_c32lb));
      Dexport_vb_add2f(_x,      _y + _h);

      ctx->active_dl_num_tris += 2u;
   }
}

/* @function minRectTexUVGouraudDecal,float x,float y,float w,float h,float ul,float vt,float ur,float vb,int c32lt,int c32rt,int c32rb,int c32lb
Draw a texture mapped, gouraud shaded rectangle. The texture is crossfaded with the current fill color according to %minDecalAlpha.

Multiple consecutive draw calls will be merged automatically.

@arg x X position
@arg y Y position
@arg w Width
@arg h Height
@arg ul Left u texture coordinate
@arg vt Top v texture coordinate
@arg ur Right u texture coordinate
@arg vb Bottom v texture coordinate
@arg c32lt Left/Top ARGB32 color
@arg c32rt Right/Top ARGB32 color
@arg c32rb Right/Bottom ARGB32 color
@arg c32lb Left/Bottom ARGB32 color

@groupref Path
@groupref Draw
@groupref Texture
@group Immediate
*/
Dmin_fxn_impl(void, minRectTexUVGouraudDecal,
              sF32 _x, sF32 _y, sF32 _w, sF32 _h,
              sF32 _ul, sF32 _vt, sF32 _ur, sF32 _vb,
              sU32 _c32lt, sU32 _c32rt, sU32 _c32rb, sU32 _c32lb
              ) {
   Dmin_fxn_ctx;
   if(ctx->beginDrawListOpTriGouraud(MINNIE_DRAWOP_TRIANGLES_TEX_UV_GOURAUD_DECAL_32))
   {
      void *vb_export_ofs = ctx->vb_export_ofs;

      _x *= ctx->geo_scale_x;
      _y *= ctx->geo_scale_y;
      _w *= ctx->geo_scale_x;
      _h *= ctx->geo_scale_y;

      // tri 1
      Dexport_vb_add2f(_ul,     _vt);
      Dexport_vb_i32  (minnie::i32rgba8_from_argb32(_c32lt));
      Dexport_vb_add2f(_x,      _y );

      Dexport_vb_add2f(_ur,     _vt);
      Dexport_vb_i32  (minnie::i32rgba8_from_argb32(_c32rt));
      Dexport_vb_add2f(_x + _w, _y );

      Dexport_vb_add2f(_ur,     _vb    );
      Dexport_vb_i32  (minnie::i32rgba8_from_argb32(_c32rb));
      Dexport_vb_add2f(_x + _w, _y + _h);

      // tri 2
      Dexport_vb_add2f(_ul,     _vt);
      Dexport_vb_i32  (minnie::i32rgba8_from_argb32(_c32lt));
      Dexport_vb_add2f(_x,      _y );

      Dexport_vb_add2f(_ur,     _vb    );
      Dexport_vb_i32  (minnie::i32rgba8_from_argb32(_c32rb));
      Dexport_vb_add2f(_x + _w, _y + _h);

      Dexport_vb_add2f(_ul,     _vb    );
      Dexport_vb_i32  (minnie::i32rgba8_from_argb32(_c32lb));
      Dexport_vb_add2f(_x,      _y + _h);

      ctx->active_dl_num_tris += 2u;
   }
}

/* @function minPaintCreate:int
Create new paint and return paint id

@return new paint id, or 0 if paint could not be created.

@group Paint
*/
Dmin_fxn_impl_void(sUI, minPaintCreate) {
   Dmin_fxn_ctx;
   sUI retPaintId = 0u;
   ctx->cur_paint = ctx->paints.addNew();
   if(NULL != ctx->cur_paint)
   {
      ctx->cur_paint->mode = MINNIE_PAINT_SOLID;
      retPaintId = ctx->paints.num_elements;
   }
   else
   {
      Derrorprintf("[---] minPaintBegin: max paints(%u) exceeded, reverting to default..\n", MINNIE_MAX_PAINTS);
      retPaintId = 0u;
   }
   return retPaintId;
}

/* @function minPaintSolid
Set active paint to solid fill (debug)

Note: %minPaintDefault should be used to select the solid paint mode

@group Paint
*/
Dmin_fxn_impl_void(void, minPaintSolid) {
   Dmin_fxn_ctx;
   if(NULL != ctx->cur_paint)
   {
      ctx->cur_paint->mode = MINNIE_PAINT_SOLID;
   }
}

/* @function minPaintLinear,float startX,float startY,float dirX,float dirY
Set active paint to linear gradient

The currently bound texture (n x 1) is used as a gradient table.

@arg startX Paint origin X
@arg startY Paint origin Y
@arg dirX Paint direction and scaling X
@arg dirY Paint direction and scaling Y

@group Paint
@groupref Texture
*/
Dmin_fxn_impl(void, minPaintLinear, sF32 _startX, sF32 _startY, sF32 _dirX, sF32 _dirY) {
   Dmin_fxn_ctx;
   if(NULL != ctx->cur_paint)
   {
      ctx->cur_paint->mode = MINNIE_PAINT_LINEAR;
      ctx->cur_paint->linear.start_x = _startX * ctx->geo_scale_x;
      ctx->cur_paint->linear.start_y = _startY * ctx->geo_scale_y;
      ctx->cur_paint->linear.dir_x   = _dirX;
      ctx->cur_paint->linear.dir_y   = _dirY;
   }
   else
   {
      Derrorprintf("[---] minPaintLinear: no active Paint\n");
   }
}

/* @function minPaintRadial,float startX,float startY,float radiusX,float radiusY
Set active paint to radial gradient

The currently bound texture (n x 1) is used as a gradient table.

@arg startX Paint origin X
@arg startY Paint origin Y
@arg radiusX Paint radius X
@arg radiusY Paint radius Y

@group Paint
@groupref Texture
*/
Dmin_fxn_impl(void, minPaintRadial, sF32 _startX, sF32 _startY, sF32 _radiusX, sF32 _radiusY) {
   Dmin_fxn_ctx;
   if(NULL != ctx->cur_paint)
   {
      ctx->cur_paint->mode = MINNIE_PAINT_RADIAL;
      ctx->cur_paint->radial.start_x  = _startX * ctx->geo_scale_x;
      ctx->cur_paint->radial.start_y  = _startY * ctx->geo_scale_y;
      ctx->cur_paint->radial.radius_x = _radiusX * ctx->geo_scale_x;
      ctx->cur_paint->radial.radius_y = _radiusY * ctx->geo_scale_y;
   }
   else
   {
      Derrorprintf("[---] minPaintRadial: no active Paint\n");
   }
}

/* @function minPaintConic,float startX,float startY,float radiusX,float radiusY,float angle01
Set active paint to conic gradient

The currently bound texture (n x 1) is used as a gradient table.

@arg startX Paint origin X
@arg startY Paint origin Y
@arg radiusX Paint scaling X
@arg radiusY Paint scaling Y
@arg angle01 Normalized rotation angle (0..1)

@group Paint
@groupref Texture
*/
Dmin_fxn_impl(void, minPaintConic, sF32 _startX, sF32 _startY, sF32 _radiusX, sF32 _radiusY, sF32 _angle01) {
   Dmin_fxn_ctx;
   if(NULL != ctx->cur_paint)
   {
      ctx->cur_paint->mode = MINNIE_PAINT_CONIC;
      ctx->cur_paint->conic.start_x  = _startX * ctx->geo_scale_x;
      ctx->cur_paint->conic.start_y  = _startY * ctx->geo_scale_y;
      ctx->cur_paint->conic.radius_x = _radiusX * ctx->geo_scale_x;
      ctx->cur_paint->conic.radius_y = _radiusY * ctx->geo_scale_y;
      ctx->cur_paint->conic.angle01  = _angle01;
   }
   else
   {
      Derrorprintf("[---] minPaintConic: no active Paint\n");
   }
}

/* @function minPaintPattern,float startX,float startY,float dirX,float dirY,float sizeX,float sizeY
Set active paint to pattern

The currently bound texture (n x 1) is used as pattern.

@arg startX Paint origin X
@arg startY Paint origin Y
@arg dirX Paint direction X
@arg dirY Paint direction Y
@arg sizeX Paint scaling X
@arg sizeY Paint scaling Y

@group Paint
@groupref Texture
*/
Dmin_fxn_impl(void, minPaintPattern,
              sF32 _startX, sF32 _startY,
              sF32 _dirX,   sF32 _dirY,
              sF32 _sizeX,  sF32 _sizeY
              ) {
   Dmin_fxn_ctx;
   if(NULL != ctx->cur_paint)
   {
      ctx->cur_paint->mode = MINNIE_PAINT_PATTERN;
      ctx->cur_paint->pattern.start_x = _startX * ctx->geo_scale_x;
      ctx->cur_paint->pattern.start_y = _startY * ctx->geo_scale_y;
      ctx->cur_paint->pattern.dir_x   = _dirX;
      ctx->cur_paint->pattern.dir_y   = _dirY;
      ctx->cur_paint->pattern.size_x  = _sizeX * ctx->geo_scale_x;
      ctx->cur_paint->pattern.size_y  = _sizeY * ctx->geo_scale_y;
   }
   else
   {
      Derrorprintf("[---] minPaintPattern: no active Paint\n");
   }
}

/* @function minPaintPatternAlpha,float startX,float startY,float dirX,float dirY,float sizeX,float sizeY
Set active paint to pattern (alpha channel only)

The currently bound texture (n x 1) is used as alpha channel pattern.

@arg startX Paint origin X
@arg startY Paint origin Y
@arg dirX Paint direction X
@arg dirY Paint direction Y
@arg sizeX Paint scaling X
@arg sizeY Paint scaling Y

@group Paint
@groupref Texture
*/
Dmin_fxn_impl(void, minPaintPatternAlpha,
              sF32 _startX, sF32 _startY,
              sF32 _dirX,   sF32 _dirY,
              sF32 _sizeX,  sF32 _sizeY
              ) {
   Dmin_fxn_ctx;
   if(NULL != ctx->cur_paint)
   {
      ctx->cur_paint->mode = MINNIE_PAINT_PATTERN_ALPHA;
      ctx->cur_paint->pattern.start_x = _startX * ctx->geo_scale_x;
      ctx->cur_paint->pattern.start_y = _startY * ctx->geo_scale_y;
      ctx->cur_paint->pattern.dir_x   = _dirX;
      ctx->cur_paint->pattern.dir_y   = _dirY;
      ctx->cur_paint->pattern.size_x  = _sizeX * ctx->geo_scale_x;
      ctx->cur_paint->pattern.size_y  = _sizeY * ctx->geo_scale_y;
   }
   else
   {
      Derrorprintf("[---] minPaintPatternAlpha: no active Paint\n");
   }
}

/* @function minPaintPatternDecal,float startX,float startY,float dirX,float dirY,float sizeX,float sizeY
Set active paint to decal pattern

The currently bound texture (n x 1) is used as pattern.

The final color is a mix between the fill color rgb and (stroke color rgb modulated by the pattern rgb).
The mix factor is the product of the stroke color alpha, pattern alpha, and the %minDecalAlpha setting.
I.e. this blends a stroke-color-modulated pattern texture against a constant fill color in a single render pass.

The output alpha channel is set to the fill color alpha.

@arg startX Paint origin X
@arg startY Paint origin Y
@arg dirX Paint direction X
@arg dirY Paint direction Y
@arg sizeX Paint scaling X
@arg sizeY Paint scaling Y

@group Paint
@groupref Texture
*/
Dmin_fxn_impl(void, minPaintPatternDecal,
              sF32 _startX, sF32 _startY,
              sF32 _dirX,   sF32 _dirY,
              sF32 _sizeX,  sF32 _sizeY
              ) {
   Dmin_fxn_ctx;
   if(NULL != ctx->cur_paint)
   {
      ctx->cur_paint->mode = MINNIE_PAINT_PATTERN_DECAL;
      ctx->cur_paint->pattern.start_x = _startX * ctx->geo_scale_x;
      ctx->cur_paint->pattern.start_y = _startY * ctx->geo_scale_y;
      ctx->cur_paint->pattern.dir_x   = _dirX;
      ctx->cur_paint->pattern.dir_y   = _dirY;
      ctx->cur_paint->pattern.size_x  = _sizeX * ctx->geo_scale_x;
      ctx->cur_paint->pattern.size_y  = _sizeY * ctx->geo_scale_y;
   }
   else
   {
      Derrorprintf("[---] minPaintPatternDecal: no active Paint\n");
   }
}

/* @function minPaintPatternDecalAlpha,float startX,float startY,float dirX,float dirY,float sizeX,float sizeY
Set active paint to alpha decal pattern

The currently bound texture (n x 1) is used as pattern.

The final color is a mix between the fill color rgb and stroke color rgb.
The mix factor is the product of the stroke color alpha, pattern alpha, and the %minDecalAlpha setting.
I.e. this blends the stroke color(alpha=1) against the fill color(alpha=0) in a single render pass.

The output alpha channel is set to the fill color alpha.

@arg startX Paint origin X
@arg startY Paint origin Y
@arg dirX Paint direction X
@arg dirY Paint direction Y
@arg sizeX Paint scaling X
@arg sizeY Paint scaling Y

@group Paint
@groupref Texture
*/
Dmin_fxn_impl(void, minPaintPatternDecalAlpha,
              sF32 _startX, sF32 _startY,
              sF32 _dirX,   sF32 _dirY,
              sF32 _sizeX,  sF32 _sizeY
              ) {
   Dmin_fxn_ctx;
   if(NULL != ctx->cur_paint)
   {
      ctx->cur_paint->mode = MINNIE_PAINT_PATTERN_DECAL_ALPHA;
      ctx->cur_paint->pattern.start_x = _startX * ctx->geo_scale_x;
      ctx->cur_paint->pattern.start_y = _startY * ctx->geo_scale_y;
      ctx->cur_paint->pattern.dir_x   = _dirX;
      ctx->cur_paint->pattern.dir_y   = _dirY;
      ctx->cur_paint->pattern.size_x  = _sizeX * ctx->geo_scale_x;
      ctx->cur_paint->pattern.size_y  = _sizeY * ctx->geo_scale_y;
   }
   else
   {
      Derrorprintf("[---] minPaintPatternDecalAlpha: no active Paint\n");
   }
}

/* @function minPaintDefault
Select default solid paint

@group Paint
@groupref Texture
*/
Dmin_fxn_impl_void(void, minPaintDefault) {
   Dmin_fxn_ctx;
   // select solid paint
   if(0u != ctx->cur_paint_id)
   {
      if(NULL != ctx->dl_export_ofs)
      {
         void *dl_export_ofs = ctx->dl_export_ofs;
         ctx->finishActiveDrawListOp();
         Dexport_dl_i16(MINNIE_DRAWOP_PAINT_SOLID);
      }
      ctx->cur_paint_id = 0u;
   }
}

/* @function minPaintUpdate,int paintId
Select custom paint for subsequent paint attribute calls.

After changing the paint attributes, call %minPaint to reselect the updated paint for subsequent draw calls.

@arg paintId Id of previously created paint (see %minPaintCreate)

@group Paint
@groupref Texture
*/
Dmin_fxn_impl(void, minPaintUpdate, sUI _paintId) {
   Dmin_fxn_ctx;
   if(_paintId > 0u && _paintId <= ctx->paints.num_elements)
   {
      ctx->cur_paint = ctx->paints.elements[_paintId - 1u];
   }
   else
   {
      if(_paintId <= ctx->paints.max_elements)
      {
         Derrorprintf("[---] minPaintUpdate: undefined paint id %u (avail=%u), reverting to default..\n", _paintId, ctx->paints.num_elements);
      }
      else
      {
         Derrorprintf("[---] minPaintUpdate: invalid paint id %u (max=%u), reverting to default..\n", _paintId, ctx->paints.max_elements);
      }
   }
}

/* @function minPaint
Select custom paint for subsequent draw calls

@arg paintId Id of previously created paint (see %minPaintCreate)

@group Paint
@groupref Texture
*/
Dmin_fxn_impl(void, minPaint, sUI _paintId) {
   Dmin_fxn_ctx;
   Dmin_context_local;

   if(_paintId > 0u)
   {
      if(_paintId <= ctx->paints.num_elements)
      {
         // Dprintf("[>>>] minPaint(%u) cur_paint_id=%u\n", _paintId, ctx->cur_paint_id);
         minnie::Paint *p = ctx->paints.elements[_paintId - 1u];
         ctx->cur_paint_id = _paintId;

         if(NULL != ctx->dl_export_ofs)
         {
            void *dl_export_ofs = ctx->dl_export_ofs;
            ctx->finishActiveDrawListOp();
            switch(p->mode)
            {
               default:
               case MINNIE_PAINT_SOLID:
                  Dexport_dl_i16(MINNIE_DRAWOP_PAINT_SOLID);
                  break;

               case MINNIE_PAINT_LINEAR:
                  Dexport_dl_i16(MINNIE_DRAWOP_PAINT_LINEAR);
                  Dexport_dl_f32(p->linear.start_x);
                  Dexport_dl_f32(p->linear.start_y);
                  Dexport_dl_f32(p->linear.dir_x);
                  Dexport_dl_f32(p->linear.dir_y);
                  break;

               case MINNIE_PAINT_RADIAL:
                  Dexport_dl_i16(MINNIE_DRAWOP_PAINT_RADIAL);
                  Dexport_dl_f32(p->radial.start_x);
                  Dexport_dl_f32(p->radial.start_y);
                  Dexport_dl_f32(p->radial.radius_x);
                  Dexport_dl_f32(p->radial.radius_y);
                  break;

               case MINNIE_PAINT_CONIC:
                  Dexport_dl_i16(MINNIE_DRAWOP_PAINT_CONIC);
                  Dexport_dl_f32(p->conic.start_x);
                  Dexport_dl_f32(p->conic.start_y);
                  Dexport_dl_f32(p->conic.radius_x);
                  Dexport_dl_f32(p->conic.radius_y);
                  Dexport_dl_f32(p->conic.angle01);
                  break;

               case MINNIE_PAINT_PATTERN:
                  Dexport_dl_i16(MINNIE_DRAWOP_PAINT_PATTERN);
                  Dexport_dl_f32(p->pattern.start_x);
                  Dexport_dl_f32(p->pattern.start_y);
                  Dexport_dl_f32(p->pattern.dir_x);
                  Dexport_dl_f32(p->pattern.dir_y);
                  Dexport_dl_f32(p->pattern.size_x);
                  Dexport_dl_f32(p->pattern.size_y);
                  break;

               case MINNIE_PAINT_PATTERN_ALPHA:
                  Dexport_dl_i16(MINNIE_DRAWOP_PAINT_PATTERN_ALPHA);
                  Dexport_dl_f32(p->pattern.start_x);
                  Dexport_dl_f32(p->pattern.start_y);
                  Dexport_dl_f32(p->pattern.dir_x);
                  Dexport_dl_f32(p->pattern.dir_y);
                  Dexport_dl_f32(p->pattern.size_x);
                  Dexport_dl_f32(p->pattern.size_y);
                  break;

               case MINNIE_PAINT_PATTERN_DECAL:
                  Dexport_dl_i16(MINNIE_DRAWOP_PAINT_PATTERN_DECAL);
                  Dexport_dl_f32(p->pattern.start_x);
                  Dexport_dl_f32(p->pattern.start_y);
                  Dexport_dl_f32(p->pattern.dir_x);
                  Dexport_dl_f32(p->pattern.dir_y);
                  Dexport_dl_f32(p->pattern.size_x);
                  Dexport_dl_f32(p->pattern.size_y);
                  break;

               case MINNIE_PAINT_PATTERN_DECAL_ALPHA:
                  Dexport_dl_i16(MINNIE_DRAWOP_PAINT_PATTERN_DECAL_ALPHA);
                  Dexport_dl_f32(p->pattern.start_x);
                  Dexport_dl_f32(p->pattern.start_y);
                  Dexport_dl_f32(p->pattern.dir_x);
                  Dexport_dl_f32(p->pattern.dir_y);
                  Dexport_dl_f32(p->pattern.size_x);
                  Dexport_dl_f32(p->pattern.size_y);
                  break;
            }
         }
      }
      else
      {
         if(_paintId <= ctx->paints.max_elements)
         {
            Derrorprintf("[---] minPaint: undefined paint id %u (avail=%u), reverting to default..\n", _paintId, ctx->paints.num_elements);
         }
         else
         {
            Derrorprintf("[---] minPaint: invalid paint id %u (max=%u), reverting to default..\n", _paintId, ctx->paints.max_elements);
         }
         minPaintDefault();
      }
   }
   else
   {
      minPaintDefault();
   }
}

#ifdef __cplusplus
} // extern "C"
#endif // __cplusplus
#endif // MINNIE_IMPLEMENTATION ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
#endif // MINNIE_PROCEDURAL_API
