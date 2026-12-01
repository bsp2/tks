// ----
// ---- file   : shadervg.cpp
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
// ---- info   : ShaderVG render utilities
// ----
// ----
// ----

#include <stdio.h>
#include <stdarg.h>
#include <math.h>

#include "../inc_yac.h"

#define MINNIE_SKIP_TYPEDEFS  defined
#include "../minnie.h"

#include "../inc_opengl.h"

// #define SHADERVG_DEBUG_BAGL_MEM  defined

#ifdef SHADERVG_DEBUG_BAGL_MEM
#define BAGL_SKIP_DAVENX   defined
#define BAGL_SKIP_FLT_CMP  defined
#include "../../bagl/inc/inc_bagl.h"
#endif // SHADERVG_DEBUG_BAGL_MEM

#include "shadervg.h"
#include "shadervg_internal.h"
#include "Shader.h"
#include "Shape.h"
#ifdef SHADERVG_TEXT
#include "text.h"
#endif // SHADERVG_TEXT

#ifdef SHADERVG_SCRIPT_API
#include "../tkminnie/ying_shadervg.h"
#endif // SHADERVG_SCRIPT_API

// Default framebuffer size
//  (note) see sdvg_SetFramebufferSize()
#define SHADERVG_DEFAULT_FB_W  640
#define SHADERVG_DEFAULT_FB_H  480

#define SHADERVG_MAX_FBOS             16u
#define SHADERVG_MAX_CUSTOM_SHADERS   32u
#define SHADERVG_VIEWPORT_STACK_SIZE   8
#define SHADERVG_SCISSOR_STACK_SIZE    8

// (note) must match minnie.h settings
#define SHADERVG_AA_RANGE_OFF  0.001f   // forced aa_range when b_aa = false
#define SHADERVG_LINE_AA_STROKE_W_OFFSET        0.75f
#define SHADERVG_RECT_FILL_AA_SIZE_OFFSET       1.0f
#define SHADERVG_RECT_AA_SIZE_OFFSET            0.75f
#define SHADERVG_RECT_AA_STROKE_OFFSET          0.25f
#define SHADERVG_ELLIPSE_FILL_AA_SIZE_OFFSET    1.0f
#define SHADERVG_ELLIPSE_AA_SIZE_OFFSET         0.75f
#define SHADERVG_ELLIPSE_AA_STROKE_OFFSET       0.25f
#define SHADERVG_ROUNDRECT_FILL_AA_SIZE_OFFSET  1.0f
#define SHADERVG_ROUNDRECT_AA_SIZE_OFFSET       0.75f
#define SHADERVG_ROUNDRECT_AA_STROKE_OFFSET     0.25f
#define SHADERVG_POINTS_AA_RADIUS_OFFSET        1.0f  // 1.5f
#define SHADERVG_POLYGON_AA_STROKE_W            1.0f

#define Dsdvg_pixel_scl(a) ((a) * sdvg_pixel_scl)

static sBool b_aa;
static sF32  aa_range;
static sF32  aa_exp;        // (todo) remove
static sF32  alpha_sdf_min;
static sF32  alpha_sdf_max;
static sF32  alpha_sdf_maxmin_scale;
static sF32  alpha_sdf_exp;
static sF32  stroke_w;         // radius in px. total line width = 2*stroke_w
static sF32  stroke_w_aa_off;  // def=SHADERVG_LINE_AA_STROKE_W_OFFSET
static sF32  stroke_w_scale;
static sF32  line_pattern_scale;
static sF32  line_pattern_offset;  // 0..1
static sF32  line_miter_limit;
static sF32  point_radius;  // px
static sF32  point_scale;
static sF32  sdvg_pixel_scl;       // vp/proj (aa_range, stroke_w)
static sBool b_fillrule_nonzero;
static sF32  global_a;
static sF32  decal_alpha;

#include "TrianglesFillFlat32.h"
#include "TrianglesFillFlat14_2.h"
#include "TrianglesFillFlatModulate32.h"
#include "TrianglesFillFlatModulate14_2.h"
#include "TrianglesFillFlatUniform32.h"
#include "TrianglesFillFlatUniform14_2.h"
#include "TrianglesFillFlatUniform32Linear.h"
#include "TrianglesFillFlatUniform14_2Linear.h"
#include "TrianglesFillFlatUniform32Radial.h"
#include "TrianglesFillFlatUniform14_2Radial.h"
#include "TrianglesFillFlatUniform32Conic.h"
#include "TrianglesFillFlatUniform14_2Conic.h"
#include "TrianglesFillFlatUniform32Pattern.h"
#include "TrianglesFillFlatUniform14_2Pattern.h"
#include "TrianglesFillFlatUniform32PatternAlpha.h"
#include "TrianglesFillFlatUniform14_2PatternAlpha.h"
#include "TrianglesFillFlatUniform32PatternDecal.h"
#include "TrianglesFillFlatUniform14_2PatternDecal.h"
#include "TrianglesFillFlatUniform32PatternDecalAlpha.h"
#include "TrianglesFillFlatUniform14_2PatternDecalAlpha.h"
#include "TrianglesFillGouraud32.h"
#include "TrianglesFillGouraud14_2.h"
#include "TrianglesFillGouraudModulate32.h"
#include "TrianglesFillGouraudModulate14_2.h"
#include "TrianglesFillFlatEdgeAA32.h"
#include "TrianglesFillFlatEdgeAA14_2.h"
#include "TrianglesFillGouraudEdgeAA32.h"
#include "TrianglesFillGouraudEdgeAA14_2.h"
#include "TrianglesTexUVFlat32.h"
#include "TrianglesTexUVFlat14_2.h"
#include "TrianglesTexUVGouraud32.h"
#include "TrianglesTexUVGouraud14_2.h"
#include "TrianglesTexUVFlatDecal32.h"
#include "TrianglesTexUVFlatDecal14_2.h"
#include "TrianglesTexUVGouraudDecal32.h"
#include "TrianglesTexUVGouraudDecal14_2.h"
#include "TrianglesTexUVFlat32Alpha.h"
#include "TrianglesTexUVFlat14_2Alpha.h"
#include "TrianglesTexUVGouraud32Alpha.h"
#include "TrianglesTexUVGouraud14_2Alpha.h"
#include "TrianglesTexUVFlatDecal32Alpha.h"
#include "TrianglesTexUVFlatDecal14_2Alpha.h"
#include "TrianglesTexUVGouraudDecal32Alpha.h"
#include "TrianglesTexUVGouraudDecal14_2Alpha.h"
#include "TrianglesTexUVFlat32AlphaSDF.h"
#include "TrianglesTexUVFlat14_2AlphaSDF.h"
#ifdef SHADERVG_USE_POLYGON_SHADERS
#include "PolygonFillFlatUniform32.h"
#include "PolygonFillFlatUniform14_2.h"
#include "PolygonFillFlat32Linear.h"
#include "PolygonFillFlat14_2Linear.h"
#include "PolygonFillFlat32Radial.h"
#include "PolygonFillFlat14_2Radial.h"
#include "PolygonFillFlat32Conic.h"
#include "PolygonFillFlat14_2Conic.h"
#include "PolygonFillFlat32Pattern.h"
#include "PolygonFillFlat14_2Pattern.h"
#include "PolygonFillFlat32PatternAlpha.h"
#include "PolygonFillFlat14_2PatternAlpha.h"
#include "PolygonFillFlat32PatternDecal.h"
#include "PolygonFillFlat14_2PatternDecal.h"
#include "PolygonFillFlat32PatternDecalAlpha.h"
#include "PolygonFillFlat14_2PatternDecalAlpha.h"
#endif // SHADERVG_USE_POLYGON_SHADERS
#include "RectFillAA.h"
#include "RectFillAALinear.h"
#include "RectFillAARadial.h"
#include "RectFillAAConic.h"
#include "RectFillAAPattern.h"
#include "RectFillAAPatternAlpha.h"
#include "RectFillAAPatternDecal.h"
#include "RectFillAAPatternDecalAlpha.h"
#include "RectStrokeAA.h"
#include "RectStrokeAALinear.h"
#include "RectStrokeAARadial.h"
#include "RectStrokeAAConic.h"
#include "RectStrokeAAPattern.h"
#include "RectStrokeAAPatternAlpha.h"
#include "RectStrokeAAPatternDecal.h"
#include "RectStrokeAAPatternDecalAlpha.h"
#include "RectFillStrokeAA.h"
#include "EllipseFillAA.h"
#include "EllipseFillAALinear.h"
#include "EllipseFillAARadial.h"
#include "EllipseFillAAConic.h"
#include "EllipseFillAAPattern.h"
#include "EllipseFillAAPatternAlpha.h"
#include "EllipseFillAAPatternDecal.h"
#include "EllipseFillAAPatternDecalAlpha.h"
#include "EllipseStrokeAA.h"
#include "EllipseStrokeAALinear.h"
#include "EllipseStrokeAARadial.h"
#include "EllipseStrokeAAConic.h"
#include "EllipseStrokeAAPattern.h"
#include "EllipseStrokeAAPatternAlpha.h"
#include "EllipseStrokeAAPatternDecal.h"
#include "EllipseStrokeAAPatternDecalAlpha.h"
#include "EllipseFillStrokeAA.h"
#include "RoundRectFillAA.h"
#include "RoundRectFillAALinear.h"
#include "RoundRectFillAARadial.h"
#include "RoundRectFillAAConic.h"
#include "RoundRectFillAAPattern.h"
#include "RoundRectFillAAPatternAlpha.h"
#include "RoundRectFillAAPatternDecal.h"
#include "RoundRectFillAAPatternDecalAlpha.h"
#include "RoundRectStrokeAA.h"
#include "RoundRectStrokeAALinear.h"
#include "RoundRectStrokeAARadial.h"
#include "RoundRectStrokeAAConic.h"
#include "RoundRectStrokeAAPattern.h"
#include "RoundRectStrokeAAPatternAlpha.h"
#include "RoundRectStrokeAAPatternDecal.h"
#include "RoundRectStrokeAAPatternDecalAlpha.h"
#include "RoundRectFillStrokeAA.h"
// #include "RoundRectFillStrokeSymAA.h"
#include "LineStripFlat32.h"
#include "LineStripFlat14_2.h"
#include "LineStripFlatAA32.h"
#include "LineStripFlatAA14_2.h"
#include "LineStripFlatAA32Linear.h"
#include "LineStripFlatAA14_2Linear.h"
#include "LineStripFlatAA32Radial.h"
#include "LineStripFlatAA14_2Radial.h"
#include "LineStripFlatAA32Conic.h"
#include "LineStripFlatAA14_2Conic.h"
#include "LineStripFlatAA32Pattern.h"
#include "LineStripFlatAA14_2Pattern.h"
#include "LineStripFlatAA32PatternAlpha.h"
#include "LineStripFlatAA14_2PatternAlpha.h"
#include "LineStripFlatAA32PatternDecal.h"
#include "LineStripFlatAA14_2PatternDecal.h"
#include "LineStripFlatAA32PatternDecalAlpha.h"
#include "LineStripFlatAA14_2PatternDecalAlpha.h"
#include "LineStripPatternAA32.h"
#include "LineStripPatternAA14_2.h"
#include "LineStripPatternDecalAA32.h"
#include "LineStripPatternDecalAA14_2.h"
#ifdef SHADERVG_LINE_JOINTS
#include "LineStripFlatBevelAA32.h"
#include "LineStripFlatBevelAA14_2.h"
#include "LineStripPatternBevelAA32.h"
#include "LineStripPatternBevelAA14_2.h"
#include "LineStripPatternDecalBevelAA32.h"
#include "LineStripPatternDecalBevelAA14_2.h"
#include "LineStripFlatBevelAA32Linear.h"
#include "LineStripFlatBevelAA14_2Linear.h"
#include "LineStripFlatBevelAA32Radial.h"
#include "LineStripFlatBevelAA14_2Radial.h"
#include "LineStripFlatBevelAA32Conic.h"
#include "LineStripFlatBevelAA14_2Conic.h"
#include "LineStripFlatBevelAA32Pattern.h"
#include "LineStripFlatBevelAA14_2Pattern.h"
#include "LineStripFlatBevelAA32PatternAlpha.h"
#include "LineStripFlatBevelAA14_2PatternAlpha.h"
#include "LineStripFlatBevelAA32PatternDecal.h"
#include "LineStripFlatBevelAA14_2PatternDecal.h"
#include "LineStripFlatBevelAA32PatternDecalAlpha.h"
#include "LineStripFlatBevelAA14_2PatternDecalAlpha.h"
#include "LineStripFlatMiterAA32.h"
#include "LineStripFlatMiterAA14_2.h"
#include "LineStripPatternMiterAA32.h"
#include "LineStripPatternMiterAA14_2.h"
#include "LineStripFlatMiterAA32Linear.h"
#include "LineStripFlatMiterAA14_2Linear.h"
#include "LineStripFlatMiterAA32Radial.h"
#include "LineStripFlatMiterAA14_2Radial.h"
#include "LineStripFlatMiterAA32Conic.h"
#include "LineStripFlatMiterAA14_2Conic.h"
#include "LineStripFlatMiterAA32Pattern.h"
#include "LineStripFlatMiterAA14_2Pattern.h"
#include "LineStripFlatMiterAA32PatternAlpha.h"
#include "LineStripFlatMiterAA14_2PatternAlpha.h"
#include "LineStripFlatMiterAA32PatternDecal.h"
#include "LineStripFlatMiterAA14_2PatternDecal.h"
#include "LineStripFlatMiterAA32PatternDecalAlpha.h"
#include "LineStripFlatMiterAA14_2PatternDecalAlpha.h"
#include "LineStripPatternDecalMiterAA32.h"
#include "LineStripPatternDecalMiterAA14_2.h"
#endif // SHADERVG_LINE_JOINTS
#include "LinesFlatAA32.h"
#include "LinesFlatAA14_2.h"
#include "LinesGouraudAA32.h"
#include "LinesGouraudAA14_2.h"
#include "LinesPatternAA32.h"
#include "LinesPatternAA14_2.h"
#include "PointsSquareAA32.h"
#include "PointsSquareAA14_2.h"
#include "PointsSquareGouraudAA32.h"
#include "PointsSquareGouraudAA14_2.h"
#include "PointsRoundAA32.h"
#include "PointsRoundAA32Linear.h"
#include "PointsRoundAA32Radial.h"
#include "PointsRoundAA32Conic.h"
#include "PointsRoundAA32Pattern.h"
#include "PointsRoundAA32PatternAlpha.h"
#include "PointsRoundAA32PatternDecal.h"
#include "PointsRoundAA32PatternDecalAlpha.h"
#include "PointsRoundAA14_2.h"
#include "PointsRoundAA14_2Linear.h"
#include "PointsRoundAA14_2Radial.h"
#include "PointsRoundAA14_2Conic.h"
#include "PointsRoundAA14_2Pattern.h"
#include "PointsRoundAA14_2PatternAlpha.h"
#include "PointsRoundAA14_2PatternDecal.h"
#include "PointsRoundAA14_2PatternDecalAlpha.h"
#include "PointsRoundGouraudAA32.h"
#include "PointsRoundGouraudAA14_2.h"
#include "PointsRoundPatternAA32.h"
#include "PointsRoundPatternAA14_2.h"
#include "PointsRoundPatternDecalAA32.h"
#include "PointsRoundPatternDecalAA14_2.h"

// Currently bound VBO (0=none)
static sUI current_vbo_id = 0u;

// GL VBO id or 0
// (todo) unmap VBO before rendering (keeping it mapped works on macOS, though)
// (todo) use glBufferStorage() / GL_MAP_PERSISTENT_BIT (GLES3.1 / GL4.x)
static sUI scratch_vbo_id = 0u;

// (note) see SetScratchBufferSize()
#define DEFAULT_SCRATCH_BUFFER_SZ  65536
// #define DEFAULT_SCRATCH_BUFFER_SZ  (2*3*2*4)  // debug: auto-flush after each quad
static sUI scratch_buffer_sz = 0u;

// mapped VBO (valid during onDraw())
//  (note) this is used as a ring buffer.
//  (note) when a wrap-around occurs, the buffer is temporarily unmapped and the GL pipeline is flushed before the buffer is remapped
//          (see ShaderVG_Shape::allocScratchBuffer())
static Dsdvg_buffer_ref_t scratch_buffer = NULL;

// mapped user-defined VBO. has precedence over scratch_buffer (sdvg_Begin*())
//  size = 0 when not mapped
static Dsdvg_buffer_ref_t user_vbo_buffer = NULL;
static int mapped_user_vbo_id;

static Dsdvg_buffer_ref_t attrib_write_buffer = NULL;

static TrianglesFillFlat32                           triangles_fill_flat_32;
static TrianglesFillFlat14_2                         triangles_fill_flat_14_2;
static TrianglesFillFlatModulate32                   triangles_fill_flat_modulate_32;
static TrianglesFillFlatModulate14_2                 triangles_fill_flat_modulate_14_2;
static TrianglesFillFlatUniform32                    triangles_fill_flat_uniform_32;
static TrianglesFillFlatUniform14_2                  triangles_fill_flat_uniform_14_2;
static TrianglesFillFlatUniform32Linear              triangles_fill_flat_uniform_32_linear;
static TrianglesFillFlatUniform14_2Linear            triangles_fill_flat_uniform_14_2_linear;
static TrianglesFillFlatUniform32Radial              triangles_fill_flat_uniform_32_radial;
static TrianglesFillFlatUniform14_2Radial            triangles_fill_flat_uniform_14_2_radial;
static TrianglesFillFlatUniform32Conic               triangles_fill_flat_uniform_32_conic;
static TrianglesFillFlatUniform14_2Conic             triangles_fill_flat_uniform_14_2_conic;
static TrianglesFillFlatUniform32Pattern             triangles_fill_flat_uniform_32_pattern;
static TrianglesFillFlatUniform14_2Pattern           triangles_fill_flat_uniform_14_2_pattern;
static TrianglesFillFlatUniform32PatternAlpha        triangles_fill_flat_uniform_32_pattern_alpha;
static TrianglesFillFlatUniform14_2PatternAlpha      triangles_fill_flat_uniform_14_2_pattern_alpha;
static TrianglesFillFlatUniform32PatternDecal        triangles_fill_flat_uniform_32_pattern_decal;
static TrianglesFillFlatUniform14_2PatternDecal      triangles_fill_flat_uniform_14_2_pattern_decal;
static TrianglesFillFlatUniform32PatternDecalAlpha   triangles_fill_flat_uniform_32_pattern_decal_alpha;
static TrianglesFillFlatUniform14_2PatternDecalAlpha triangles_fill_flat_uniform_14_2_pattern_decal_alpha;
static TrianglesFillGouraud32                        triangles_fill_gouraud_32;
static TrianglesFillGouraud14_2                      triangles_fill_gouraud_14_2;
static TrianglesFillGouraudModulate32                triangles_fill_gouraud_modulate_32;
static TrianglesFillGouraudModulate14_2              triangles_fill_gouraud_modulate_14_2;
static TrianglesFillFlatEdgeAA32                     triangles_fill_flat_edgeaa_32;
static TrianglesFillFlatEdgeAA14_2                   triangles_fill_flat_edgeaa_14_2;
static TrianglesFillGouraudEdgeAA32                  triangles_fill_gouraud_edgeaa_32;
static TrianglesFillGouraudEdgeAA14_2                triangles_fill_gouraud_edgeaa_14_2;
static TrianglesTexUVFlat32                          triangles_tex_uv_flat_32;
static TrianglesTexUVFlat14_2                        triangles_tex_uv_flat_14_2;
static TrianglesTexUVGouraud32                       triangles_tex_uv_gouraud_32;
static TrianglesTexUVGouraud14_2                     triangles_tex_uv_gouraud_14_2;
static TrianglesTexUVFlatDecal32                     triangles_tex_uv_flat_decal_32;
static TrianglesTexUVFlatDecal14_2                   triangles_tex_uv_flat_decal_14_2;
static TrianglesTexUVGouraudDecal32                  triangles_tex_uv_gouraud_decal_32;
static TrianglesTexUVGouraudDecal14_2                triangles_tex_uv_gouraud_decal_14_2;
static TrianglesTexUVFlat32Alpha                     triangles_tex_uv_flat_32_alpha;
static TrianglesTexUVFlat14_2Alpha                   triangles_tex_uv_flat_14_2_alpha;
static TrianglesTexUVGouraud32Alpha                  triangles_tex_uv_gouraud_32_alpha;
static TrianglesTexUVGouraud14_2Alpha                triangles_tex_uv_gouraud_14_2_alpha;
static TrianglesTexUVFlatDecal32Alpha                triangles_tex_uv_flat_decal_32_alpha;
static TrianglesTexUVFlatDecal14_2Alpha              triangles_tex_uv_flat_decal_14_2_alpha;
static TrianglesTexUVGouraudDecal32Alpha             triangles_tex_uv_gouraud_decal_32_alpha;
static TrianglesTexUVGouraudDecal14_2Alpha           triangles_tex_uv_gouraud_decal_14_2_alpha;
static TrianglesTexUVFlat32AlphaSDF                  triangles_tex_uv_flat_32_alpha_sdf;
static TrianglesTexUVFlat14_2AlphaSDF                triangles_tex_uv_flat_14_2_alpha_sdf;
#ifdef SHADERVG_USE_POLYGON_SHADERS
static PolygonFillFlatUniform32                      polygon_fill_flat_uniform_32;
static PolygonFillFlatUniform14_2                    polygon_fill_flat_uniform_14_2;
static PolygonFillFlat32Linear                       polygon_fill_flat_32_linear;
static PolygonFillFlat14_2Linear                     polygon_fill_flat_14_2_linear;
static PolygonFillFlat32Radial                       polygon_fill_flat_32_radial;
static PolygonFillFlat14_2Radial                     polygon_fill_flat_14_2_radial;
static PolygonFillFlat32Conic                        polygon_fill_flat_32_conic;
static PolygonFillFlat14_2Conic                      polygon_fill_flat_14_2_conic;
static PolygonFillFlat32Pattern                      polygon_fill_flat_32_pattern;
static PolygonFillFlat14_2Pattern                    polygon_fill_flat_14_2_pattern;
static PolygonFillFlat32PatternAlpha                 polygon_fill_flat_32_pattern_alpha;
static PolygonFillFlat14_2PatternAlpha               polygon_fill_flat_14_2_pattern_alpha;
static PolygonFillFlat32PatternDecal                 polygon_fill_flat_32_pattern_decal;
static PolygonFillFlat14_2PatternDecal               polygon_fill_flat_14_2_pattern_decal;
static PolygonFillFlat32PatternDecalAlpha            polygon_fill_flat_32_pattern_decal_alpha;
static PolygonFillFlat14_2PatternDecalAlpha          polygon_fill_flat_14_2_pattern_decal_alpha;
#endif // SHADERVG_USE_POLYGON_SHADERS
static RectFillAA                                    rect_fill_aa;
static RectFillAALinear                              rect_fill_aa_linear;
static RectFillAARadial                              rect_fill_aa_radial;
static RectFillAAConic                               rect_fill_aa_conic;
static RectFillAAPattern                             rect_fill_aa_pattern;
static RectFillAAPatternAlpha                        rect_fill_aa_pattern_alpha;
static RectFillAAPatternDecal                        rect_fill_aa_pattern_decal;
static RectFillAAPatternDecalAlpha                   rect_fill_aa_pattern_decal_alpha;
static RectStrokeAA                                  rect_stroke_aa;
static RectStrokeAALinear                            rect_stroke_aa_linear;
static RectStrokeAARadial                            rect_stroke_aa_radial;
static RectStrokeAAConic                             rect_stroke_aa_conic;
static RectStrokeAAPattern                           rect_stroke_aa_pattern;
static RectStrokeAAPatternAlpha                      rect_stroke_aa_pattern_alpha;
static RectStrokeAAPatternDecal                      rect_stroke_aa_pattern_decal;
static RectStrokeAAPatternDecalAlpha                 rect_stroke_aa_pattern_decal_alpha;
static RectFillStrokeAA                              rect_fill_stroke_aa;
static EllipseFillAA                                 ellipse_fill_aa;
static EllipseFillAALinear                           ellipse_fill_aa_linear;
static EllipseFillAARadial                           ellipse_fill_aa_radial;
static EllipseFillAAConic                            ellipse_fill_aa_conic;
static EllipseFillAAPattern                          ellipse_fill_aa_pattern;
static EllipseFillAAPatternAlpha                     ellipse_fill_aa_pattern_alpha;
static EllipseFillAAPatternDecal                     ellipse_fill_aa_pattern_decal;
static EllipseFillAAPatternDecalAlpha                ellipse_fill_aa_pattern_decal_alpha;
static EllipseStrokeAA                               ellipse_stroke_aa;
static EllipseStrokeAALinear                         ellipse_stroke_aa_linear;
static EllipseStrokeAARadial                         ellipse_stroke_aa_radial;
static EllipseStrokeAAConic                          ellipse_stroke_aa_conic;
static EllipseStrokeAAPattern                        ellipse_stroke_aa_pattern;
static EllipseStrokeAAPatternAlpha                   ellipse_stroke_aa_pattern_alpha;
static EllipseStrokeAAPatternDecal                   ellipse_stroke_aa_pattern_decal;
static EllipseStrokeAAPatternDecalAlpha              ellipse_stroke_aa_pattern_decal_alpha;
static EllipseFillStrokeAA                           ellipse_fill_stroke_aa;
static RoundRectFillAA                               roundrect_fill_aa;
static RoundRectFillAALinear                         roundrect_fill_aa_linear;
static RoundRectFillAARadial                         roundrect_fill_aa_radial;
static RoundRectFillAAConic                          roundrect_fill_aa_conic;
static RoundRectFillAAPattern                        roundrect_fill_aa_pattern;
static RoundRectFillAAPatternAlpha                   roundrect_fill_aa_pattern_alpha;
static RoundRectFillAAPatternDecal                   roundrect_fill_aa_pattern_decal;
static RoundRectFillAAPatternDecalAlpha              roundrect_fill_aa_pattern_decal_alpha;
static RoundRectStrokeAA                             roundrect_stroke_aa;
static RoundRectStrokeAALinear                       roundrect_stroke_aa_linear;
static RoundRectStrokeAARadial                       roundrect_stroke_aa_radial;
static RoundRectStrokeAAConic                        roundrect_stroke_aa_conic;
static RoundRectStrokeAAPattern                      roundrect_stroke_aa_pattern;
static RoundRectStrokeAAPatternAlpha                 roundrect_stroke_aa_pattern_alpha;
static RoundRectStrokeAAPatternDecal                 roundrect_stroke_aa_pattern_decal;
static RoundRectStrokeAAPatternDecalAlpha            roundrect_stroke_aa_pattern_decal_alpha;
static RoundRectFillStrokeAA                         roundrect_fill_stroke_aa;
// static RoundRectFillStrokeSym                        roundrect_fill_stroke_sym;
static LineStripFlat32                               line_strip_flat_32;
static LineStripFlat14_2                             line_strip_flat_14_2;
static LineStripFlatAA32                             line_strip_flat_aa_32;
static LineStripFlatAA14_2                           line_strip_flat_aa_14_2;
static LineStripFlatAA32Linear                       line_strip_flat_aa_32_linear;
static LineStripFlatAA14_2Linear                     line_strip_flat_aa_14_2_linear;
static LineStripFlatAA32Radial                       line_strip_flat_aa_32_radial;
static LineStripFlatAA14_2Radial                     line_strip_flat_aa_14_2_radial;
static LineStripFlatAA32Conic                        line_strip_flat_aa_32_conic;
static LineStripFlatAA14_2Conic                      line_strip_flat_aa_14_2_conic;
static LineStripFlatAA32Pattern                      line_strip_flat_aa_32_pattern;
static LineStripFlatAA14_2Pattern                    line_strip_flat_aa_14_2_pattern;
static LineStripFlatAA32PatternAlpha                 line_strip_flat_aa_32_pattern_alpha;
static LineStripFlatAA14_2PatternAlpha               line_strip_flat_aa_14_2_pattern_alpha;
static LineStripFlatAA32PatternDecal                 line_strip_flat_aa_32_pattern_decal;
static LineStripFlatAA14_2PatternDecal               line_strip_flat_aa_14_2_pattern_decal;
static LineStripFlatAA32PatternDecalAlpha            line_strip_flat_aa_32_pattern_decal_alpha;
static LineStripFlatAA14_2PatternDecalAlpha          line_strip_flat_aa_14_2_pattern_decal_alpha;
static LineStripPatternAA32                          line_strip_pattern_aa_32;
static LineStripPatternAA14_2                        line_strip_pattern_aa_14_2;
static LineStripPatternDecalAA32                     line_strip_pattern_decal_aa_32;
static LineStripPatternDecalAA14_2                   line_strip_pattern_decal_aa_14_2;
#ifdef SHADERVG_LINE_JOINTS
static LineStripFlatBevelAA32                        line_strip_flat_bevel_aa_32;
static LineStripFlatBevelAA14_2                      line_strip_flat_bevel_aa_14_2;
static LineStripPatternBevelAA32                     line_strip_pattern_bevel_aa_32;
static LineStripPatternBevelAA14_2                   line_strip_pattern_bevel_aa_14_2;
static LineStripPatternDecalBevelAA32                line_strip_pattern_decal_bevel_aa_32;
static LineStripPatternDecalBevelAA14_2              line_strip_pattern_decal_bevel_aa_14_2;
static LineStripFlatBevelAA32Linear                  line_strip_flat_bevel_aa_32_linear;
static LineStripFlatBevelAA14_2Linear                line_strip_flat_bevel_aa_14_2_linear;
static LineStripFlatBevelAA32Radial                  line_strip_flat_bevel_aa_32_radial;
static LineStripFlatBevelAA14_2Radial                line_strip_flat_bevel_aa_14_2_radial;
static LineStripFlatBevelAA32Conic                   line_strip_flat_bevel_aa_32_conic;
static LineStripFlatBevelAA14_2Conic                 line_strip_flat_bevel_aa_14_2_conic;
static LineStripFlatBevelAA32Pattern                 line_strip_flat_bevel_aa_32_pattern;
static LineStripFlatBevelAA14_2Pattern               line_strip_flat_bevel_aa_14_2_pattern;
static LineStripFlatBevelAA32PatternAlpha            line_strip_flat_bevel_aa_32_pattern_alpha;
static LineStripFlatBevelAA14_2PatternAlpha          line_strip_flat_bevel_aa_14_2_pattern_alpha;
static LineStripFlatBevelAA32PatternDecal            line_strip_flat_bevel_aa_32_pattern_decal;
static LineStripFlatBevelAA14_2PatternDecal          line_strip_flat_bevel_aa_14_2_pattern_decal;
static LineStripFlatBevelAA32PatternDecalAlpha       line_strip_flat_bevel_aa_32_pattern_decal_alpha;
static LineStripFlatBevelAA14_2PatternDecalAlpha     line_strip_flat_bevel_aa_14_2_pattern_decal_alpha;
static LineStripFlatMiterAA32                        line_strip_flat_miter_aa_32;
static LineStripFlatMiterAA14_2                      line_strip_flat_miter_aa_14_2;
static LineStripFlatMiterAA32Linear                  line_strip_flat_miter_aa_32_linear;
static LineStripFlatMiterAA14_2Linear                line_strip_flat_miter_aa_14_2_linear;
static LineStripFlatMiterAA32Radial                  line_strip_flat_miter_aa_32_radial;
static LineStripFlatMiterAA14_2Radial                line_strip_flat_miter_aa_14_2_radial;
static LineStripFlatMiterAA32Conic                   line_strip_flat_miter_aa_32_conic;
static LineStripFlatMiterAA14_2Conic                 line_strip_flat_miter_aa_14_2_conic;
static LineStripFlatMiterAA32Pattern                 line_strip_flat_miter_aa_32_pattern;
static LineStripFlatMiterAA14_2Pattern               line_strip_flat_miter_aa_14_2_pattern;
static LineStripFlatMiterAA32PatternAlpha            line_strip_flat_miter_aa_32_pattern_alpha;
static LineStripFlatMiterAA14_2PatternAlpha          line_strip_flat_miter_aa_14_2_pattern_alpha;
static LineStripFlatMiterAA32PatternDecal            line_strip_flat_miter_aa_32_pattern_decal;
static LineStripFlatMiterAA14_2PatternDecal          line_strip_flat_miter_aa_14_2_pattern_decal;
static LineStripFlatMiterAA32PatternDecalAlpha       line_strip_flat_miter_aa_32_pattern_decal_alpha;
static LineStripFlatMiterAA14_2PatternDecalAlpha     line_strip_flat_miter_aa_14_2_pattern_decal_alpha;
static LineStripPatternMiterAA32                     line_strip_pattern_miter_aa_32;
static LineStripPatternMiterAA14_2                   line_strip_pattern_miter_aa_14_2;
static LineStripPatternDecalMiterAA32                line_strip_pattern_decal_miter_aa_32;
static LineStripPatternDecalMiterAA14_2              line_strip_pattern_decal_miter_aa_14_2;
#endif // SHADERVG_LINE_JOINTS
static LinesFlatAA32                                 lines_flat_aa_32;
static LinesFlatAA14_2                               lines_flat_aa_14_2;
static LinesGouraudAA32                              lines_gouraud_aa_32;
static LinesGouraudAA14_2                            lines_gouraud_aa_14_2;
static LinesPatternAA32                              lines_pattern_aa_32;
static LinesPatternAA14_2                            lines_pattern_aa_14_2;
static PointsSquareAA32                              points_square_aa_32;
static PointsSquareAA14_2                            points_square_aa_14_2;
static PointsSquareGouraudAA32                       points_square_gouraud_aa_32;
static PointsSquareGouraudAA14_2                     points_square_gouraud_aa_14_2;
static PointsRoundAA32                               points_round_aa_32;
static PointsRoundAA32Linear                         points_round_aa_32_linear;
static PointsRoundAA32Radial                         points_round_aa_32_radial;
static PointsRoundAA32Conic                          points_round_aa_32_conic;
static PointsRoundAA32Pattern                        points_round_aa_32_pattern;
static PointsRoundAA32PatternAlpha                   points_round_aa_32_pattern_alpha;
static PointsRoundAA32PatternDecal                   points_round_aa_32_pattern_decal;
static PointsRoundAA32PatternDecalAlpha              points_round_aa_32_pattern_decal_alpha;
static PointsRoundAA14_2                             points_round_aa_14_2;
static PointsRoundAA14_2Linear                       points_round_aa_14_2_linear;
static PointsRoundAA14_2Radial                       points_round_aa_14_2_radial;
static PointsRoundAA14_2Conic                        points_round_aa_14_2_conic;
static PointsRoundAA14_2Pattern                      points_round_aa_14_2_pattern;
static PointsRoundAA14_2PatternAlpha                 points_round_aa_14_2_pattern_alpha;
static PointsRoundAA14_2PatternDecal                 points_round_aa_14_2_pattern_decal;
static PointsRoundAA14_2PatternDecalAlpha            points_round_aa_14_2_pattern_decal_alpha;
static PointsRoundGouraudAA32                        points_round_gouraud_aa_32;
static PointsRoundGouraudAA14_2                      points_round_gouraud_aa_14_2;
static PointsRoundPatternAA32                        points_round_pattern_aa_32;
static PointsRoundPatternAA14_2                      points_round_pattern_aa_14_2;
static PointsRoundPatternDecalAA32                   points_round_pattern_decal_aa_32;
static PointsRoundPatternDecalAA14_2                 points_round_pattern_decal_aa_14_2;

typedef struct shadervg_shape_s {
   sBool b_enable;
   ShaderVG_Shape *shape;
#ifdef SHADERVG_OBJECT_LABELS
   const char *name;
#endif // SHADERVG_OBJECT_LABELS
#ifdef GL_TES_spirv_program_loader
   struct {
      const sU8 *data;
      const sU32 size;
   } spirv;
#endif // GL_TES_spirv_program_loader
} shadervg_shape_t;

#ifdef SHADERVG_OBJECT_LABELS
#if defined(GL_TES_spirv_program_loader)
#define Dshape_type(en,a) { en, &a, #a, { mem_base_##a, mem_size_##a } }
#else
#define Dshape_type(en,a) { en, &a, #a }
#endif // GL_TES_spirv_program_loader
#else
#define Dshape_type(en,a) { en, &a }
#endif // SHADERVG_OBJECT_LABELS

#ifdef GL_TES_spirv_program_loader
#include "../native/all_spirv_shaders.c"
#endif // GL_TES_spirv_program_loader

#define X 1   // all shapes
// #define X 0   // 64/189 shapes (e.g. for FreeRTOS build)

static shadervg_shape_t all_shapes[] = {
   /*  0*/ Dshape_type(1, triangles_fill_flat_32),
           Dshape_type(1, triangles_fill_flat_14_2),
           Dshape_type(1, triangles_fill_flat_uniform_32),
           Dshape_type(1, triangles_fill_flat_uniform_14_2),
           Dshape_type(1, triangles_fill_flat_uniform_32_linear),
           Dshape_type(1, triangles_fill_flat_uniform_14_2_linear),
           Dshape_type(1, triangles_fill_flat_uniform_32_radial),
           Dshape_type(1, triangles_fill_flat_uniform_14_2_radial),
           Dshape_type(X, triangles_fill_flat_uniform_32_conic),
           Dshape_type(X, triangles_fill_flat_uniform_14_2_conic),
   /* 10*/ Dshape_type(X, triangles_fill_flat_uniform_32_pattern),
           Dshape_type(X, triangles_fill_flat_uniform_14_2_pattern),
           Dshape_type(X, triangles_fill_flat_uniform_32_pattern_alpha),
           Dshape_type(X, triangles_fill_flat_uniform_14_2_pattern_alpha),
           Dshape_type(X, triangles_fill_flat_uniform_32_pattern_decal),
           Dshape_type(X, triangles_fill_flat_uniform_14_2_pattern_decal),
           Dshape_type(X, triangles_fill_flat_uniform_32_pattern_decal_alpha),
           Dshape_type(X, triangles_fill_flat_uniform_14_2_pattern_decal_alpha),
           Dshape_type(1, triangles_fill_gouraud_32),
           Dshape_type(1, triangles_fill_gouraud_14_2),
   /* 20*/ Dshape_type(1, triangles_fill_gouraud_modulate_32),
           Dshape_type(1, triangles_fill_gouraud_modulate_14_2),
           Dshape_type(X, triangles_fill_flat_edgeaa_32),
           Dshape_type(X, triangles_fill_flat_edgeaa_14_2),
           Dshape_type(X, triangles_fill_gouraud_edgeaa_32),
           Dshape_type(X, triangles_fill_gouraud_edgeaa_14_2),
           Dshape_type(1, triangles_tex_uv_flat_32),
           Dshape_type(1, triangles_tex_uv_flat_14_2),
           Dshape_type(1, triangles_tex_uv_gouraud_32),
           Dshape_type(1, triangles_tex_uv_gouraud_14_2),
   /* 30*/ Dshape_type(X, triangles_tex_uv_flat_decal_32),
           Dshape_type(X, triangles_tex_uv_flat_decal_14_2),
           Dshape_type(X, triangles_tex_uv_gouraud_decal_32),
           Dshape_type(X, triangles_tex_uv_gouraud_decal_14_2),
           Dshape_type(1, triangles_tex_uv_flat_32_alpha),
           Dshape_type(1, triangles_tex_uv_flat_14_2_alpha),
           Dshape_type(1, triangles_tex_uv_gouraud_32_alpha),
           Dshape_type(1, triangles_tex_uv_gouraud_14_2_alpha),
           Dshape_type(X, triangles_tex_uv_flat_decal_32_alpha),
           Dshape_type(X, triangles_tex_uv_flat_decal_14_2_alpha),
   /* 40*/ Dshape_type(X, triangles_tex_uv_gouraud_decal_32_alpha),
           Dshape_type(X, triangles_tex_uv_gouraud_decal_14_2_alpha),
           Dshape_type(1, triangles_tex_uv_flat_32_alpha_sdf),
           Dshape_type(1, triangles_tex_uv_flat_14_2_alpha_sdf),
#ifdef SHADERVG_USE_POLYGON_SHADERS
           Dshape_type(1, polygon_fill_flat_uniform_32),
           Dshape_type(1, polygon_fill_flat_uniform_14_2),
           Dshape_type(1, polygon_fill_flat_32_linear),
           Dshape_type(1, polygon_fill_flat_14_2_linear),
           Dshape_type(1, polygon_fill_flat_32_radial),
           Dshape_type(1, polygon_fill_flat_14_2_radial),
           Dshape_type(X, polygon_fill_flat_32_conic),
           Dshape_type(X, polygon_fill_flat_14_2_conic),
           Dshape_type(X, polygon_fill_flat_32_pattern),
           Dshape_type(X, polygon_fill_flat_14_2_pattern),
           Dshape_type(X, polygon_fill_flat_32_pattern_alpha),
           Dshape_type(X, polygon_fill_flat_14_2_pattern_alpha),
           Dshape_type(X, polygon_fill_flat_32_pattern_decal),
           Dshape_type(X, polygon_fill_flat_14_2_pattern_decal),
           Dshape_type(X, polygon_fill_flat_32_pattern_decal_alpha),
           Dshape_type(X, polygon_fill_flat_14_2_pattern_decal_alpha),
#endif // SHADERVG_USE_POLYGON_SHADERS
           Dshape_type(1, rect_fill_aa),
           Dshape_type(X, rect_fill_aa_linear),
           Dshape_type(X, rect_fill_aa_radial),
           Dshape_type(X, rect_fill_aa_conic),
           Dshape_type(X, rect_fill_aa_pattern),
           Dshape_type(X, rect_fill_aa_pattern_alpha),
   /* 50*/ Dshape_type(X, rect_fill_aa_pattern_decal),
           Dshape_type(X, rect_fill_aa_pattern_decal_alpha),
           Dshape_type(1, rect_stroke_aa),
           Dshape_type(X, rect_stroke_aa_linear),
           Dshape_type(X, rect_stroke_aa_radial),
           Dshape_type(X, rect_stroke_aa_conic),
           Dshape_type(X, rect_stroke_aa_pattern),
           Dshape_type(X, rect_stroke_aa_pattern_alpha),
           Dshape_type(X, rect_stroke_aa_pattern_decal),
           Dshape_type(X, rect_stroke_aa_pattern_decal_alpha),
   /* 60*/ Dshape_type(1, rect_fill_stroke_aa),
           Dshape_type(1, ellipse_fill_aa),
           Dshape_type(X, ellipse_fill_aa_linear),
           Dshape_type(X, ellipse_fill_aa_radial),
           Dshape_type(X, ellipse_fill_aa_conic),
           Dshape_type(X, ellipse_fill_aa_pattern),
           Dshape_type(X, ellipse_fill_aa_pattern_alpha),
           Dshape_type(X, ellipse_fill_aa_pattern_decal),
           Dshape_type(X, ellipse_fill_aa_pattern_decal_alpha),
           Dshape_type(1, ellipse_stroke_aa),
   /* 70*/ Dshape_type(X, ellipse_stroke_aa_linear),
           Dshape_type(X, ellipse_stroke_aa_radial),
           Dshape_type(X, ellipse_stroke_aa_conic),
           Dshape_type(X, ellipse_stroke_aa_pattern),
           Dshape_type(X, ellipse_stroke_aa_pattern_alpha),
           Dshape_type(X, ellipse_stroke_aa_pattern_decal),
           Dshape_type(X, ellipse_stroke_aa_pattern_decal_alpha),
           Dshape_type(1, ellipse_fill_stroke_aa),
           Dshape_type(1, roundrect_fill_aa),
           Dshape_type(X, roundrect_fill_aa_linear),
   /* 80*/ Dshape_type(X, roundrect_fill_aa_radial),
           Dshape_type(X, roundrect_fill_aa_conic),
           Dshape_type(X, roundrect_fill_aa_pattern),
           Dshape_type(X, roundrect_fill_aa_pattern_alpha),
           Dshape_type(X, roundrect_fill_aa_pattern_decal),
           Dshape_type(X, roundrect_fill_aa_pattern_decal_alpha),
           Dshape_type(1, roundrect_stroke_aa),
           Dshape_type(X, roundrect_stroke_aa_linear),
           Dshape_type(X, roundrect_stroke_aa_radial),
           Dshape_type(X, roundrect_stroke_aa_conic),
   /* 90*/ Dshape_type(X, roundrect_stroke_aa_pattern),
           Dshape_type(X, roundrect_stroke_aa_pattern_alpha),
           Dshape_type(X, roundrect_stroke_aa_pattern_decal),
           Dshape_type(X, roundrect_stroke_aa_pattern_decal_alpha),
           Dshape_type(1, roundrect_fill_stroke_aa),
           Dshape_type(1, line_strip_flat_32),
           Dshape_type(1, line_strip_flat_14_2),
           Dshape_type(1, line_strip_flat_aa_32),
           Dshape_type(1, line_strip_flat_aa_14_2),
           Dshape_type(X, line_strip_flat_aa_32_linear),
   /*100*/ Dshape_type(X, line_strip_flat_aa_14_2_linear),
           Dshape_type(X, line_strip_flat_aa_32_radial),
           Dshape_type(1, line_strip_flat_aa_14_2_radial),
           Dshape_type(X, line_strip_flat_aa_32_conic),
           Dshape_type(X, line_strip_flat_aa_14_2_conic),
           Dshape_type(1, line_strip_flat_aa_32_pattern),
           Dshape_type(1, line_strip_flat_aa_14_2_pattern),
           Dshape_type(X, line_strip_flat_aa_32_pattern_alpha),
           Dshape_type(X, line_strip_flat_aa_14_2_pattern_alpha),
           Dshape_type(X, line_strip_flat_aa_32_pattern_decal),
   /*110*/ Dshape_type(X, line_strip_flat_aa_14_2_pattern_decal),
           Dshape_type(X, line_strip_flat_aa_32_pattern_decal_alpha),
           Dshape_type(X, line_strip_flat_aa_14_2_pattern_decal_alpha),
           Dshape_type(1, line_strip_pattern_aa_32),
           Dshape_type(1, line_strip_pattern_aa_14_2),
           Dshape_type(X, line_strip_pattern_decal_aa_32),
           Dshape_type(X, line_strip_pattern_decal_aa_14_2),
#ifdef SHADERVG_LINE_JOINTS
           Dshape_type(1, line_strip_flat_bevel_aa_32),
           Dshape_type(1, line_strip_flat_bevel_aa_14_2),
           Dshape_type(1, line_strip_pattern_bevel_aa_32),
   /*120*/ Dshape_type(1, line_strip_pattern_bevel_aa_14_2),
           Dshape_type(X, line_strip_pattern_decal_bevel_aa_32),
           Dshape_type(X, line_strip_pattern_decal_bevel_aa_14_2),
           Dshape_type(X, line_strip_flat_bevel_aa_32_linear),
           Dshape_type(X, line_strip_flat_bevel_aa_14_2_linear),
           Dshape_type(1, line_strip_flat_bevel_aa_32_radial),
           Dshape_type(1, line_strip_flat_bevel_aa_14_2_radial),
           Dshape_type(X, line_strip_flat_bevel_aa_32_conic),
           Dshape_type(X, line_strip_flat_bevel_aa_14_2_conic),
           Dshape_type(X, line_strip_flat_bevel_aa_32_pattern),
   /*130*/ Dshape_type(X, line_strip_flat_bevel_aa_14_2_pattern),
           Dshape_type(X, line_strip_flat_bevel_aa_32_pattern_alpha),
           Dshape_type(X, line_strip_flat_bevel_aa_14_2_pattern_alpha),
           Dshape_type(X, line_strip_flat_bevel_aa_32_pattern_decal),
           Dshape_type(X, line_strip_flat_bevel_aa_14_2_pattern_decal),
           Dshape_type(X, line_strip_flat_bevel_aa_32_pattern_decal_alpha),
           Dshape_type(X, line_strip_flat_bevel_aa_14_2_pattern_decal_alpha),
           Dshape_type(1, line_strip_flat_miter_aa_32),
           Dshape_type(1, line_strip_flat_miter_aa_14_2),
           Dshape_type(1, line_strip_pattern_miter_aa_32),
   /*140*/ Dshape_type(1, line_strip_pattern_miter_aa_14_2),
           Dshape_type(X, line_strip_pattern_decal_miter_aa_32),
           Dshape_type(X, line_strip_pattern_decal_miter_aa_14_2),
           Dshape_type(X, line_strip_flat_miter_aa_32_linear),
           Dshape_type(X, line_strip_flat_miter_aa_14_2_linear),
           Dshape_type(1, line_strip_flat_miter_aa_32_radial),
           Dshape_type(1, line_strip_flat_miter_aa_14_2_radial),
           Dshape_type(X, line_strip_flat_miter_aa_32_conic),
           Dshape_type(X, line_strip_flat_miter_aa_14_2_conic),
           Dshape_type(X, line_strip_flat_miter_aa_32_pattern),
   /*150*/ Dshape_type(X, line_strip_flat_miter_aa_14_2_pattern),
           Dshape_type(X, line_strip_flat_miter_aa_32_pattern_alpha),
           Dshape_type(X, line_strip_flat_miter_aa_14_2_pattern_alpha),
           Dshape_type(X, line_strip_flat_miter_aa_32_pattern_decal),
           Dshape_type(X, line_strip_flat_miter_aa_14_2_pattern_decal),
           Dshape_type(X, line_strip_flat_miter_aa_32_pattern_decal_alpha),
           Dshape_type(X, line_strip_flat_miter_aa_14_2_pattern_decal_alpha),
#endif // SHADERVG_LINE_JOINTS
           Dshape_type(1, lines_flat_aa_32),
           Dshape_type(1, lines_flat_aa_14_2),
           Dshape_type(1, lines_gouraud_aa_32),
   /*160*/ Dshape_type(1, lines_gouraud_aa_14_2),
           Dshape_type(1, lines_pattern_aa_32),
           Dshape_type(1, lines_pattern_aa_14_2),
           Dshape_type(1, points_square_aa_32),
           Dshape_type(1, points_square_aa_14_2),
           Dshape_type(1, points_square_gouraud_aa_32),
           Dshape_type(1, points_square_gouraud_aa_14_2),
           Dshape_type(1, points_round_aa_32),
           Dshape_type(X, points_round_aa_32_linear),
           Dshape_type(X, points_round_aa_32_radial),
   /*170*/ Dshape_type(X, points_round_aa_32_conic),
           Dshape_type(X, points_round_aa_32_pattern),
           Dshape_type(X, points_round_aa_32_pattern_alpha),
           Dshape_type(X, points_round_aa_32_pattern_decal),
           Dshape_type(X, points_round_aa_32_pattern_decal_alpha),
           Dshape_type(1, points_round_aa_14_2),
           Dshape_type(X, points_round_aa_14_2_linear),
           Dshape_type(X, points_round_aa_14_2_radial),
           Dshape_type(X, points_round_aa_14_2_conic),
           Dshape_type(X, points_round_aa_14_2_pattern),
   /*180*/ Dshape_type(X, points_round_aa_14_2_pattern_alpha),
           Dshape_type(X, points_round_aa_14_2_pattern_decal),
           Dshape_type(X, points_round_aa_14_2_pattern_decal_alpha),
           Dshape_type(1, points_round_gouraud_aa_32),
           Dshape_type(1, points_round_gouraud_aa_14_2),
           Dshape_type(X, points_round_pattern_aa_32),
           Dshape_type(X, points_round_pattern_aa_14_2),
           Dshape_type(X, points_round_pattern_decal_aa_32),
           Dshape_type(X, points_round_pattern_decal_aa_14_2),
        };
#define SHADERVG_NUM_SHAPES  (sizeof(all_shapes)/sizeof(shadervg_shape_t))

#undef X

struct ShaderVG_FBO {
   sUI fbo_id;  // 0=unused
   sUI fbo_msaa_id;  // 0=no MSAA
   sUI tex_id;
   sUI sx;
   sUI sy;
};

static ShaderVG_FBO fbos[SHADERVG_MAX_FBOS];

class ShaderVG_CustomShape : public ShaderVG_Shape {
public:
   ShaderVG_CustomShape(void) {
      b_builtin = YAC_FALSE;
   }

   ~ShaderVG_CustomShape() {
   }

   sBool validateShapeShader(void) {
      return
         (-1 != shape_a_vertex)       &&
         (-1 != shape_u_transform)
         ;
   }

   sBool onOpen(void) {
      shape_shader.destroy();
      // (note) app must re-create shader after GL context was lost (e.g. after window resize)
      return YAC_TRUE;
   }
};

static ShaderVG_CustomShape custom_shapes[SHADERVG_MAX_CUSTOM_SHADERS];  // (note) shape shader 0 is 'none'
static ShaderVG_Shape *current_shape = NULL;
static sUI current_draw_num_vertices;   // see sdvg_BeginDraw()
static sUI current_draw_stride;
static sUI current_draw_num_bytes;
static sUI current_draw_start_offset;
static sUI current_draw_attrib_offset;       // incs with each AttribOffset*() call
static sUI current_draw_lines_vertex_index;  // incs with each Vertex2f() call in DRAW_MODE_LINES* (0, 6)
static sUI current_draw_vertex_index;        // incs with each Vertex2f() call
#ifndef SHADERVG_GL_VERTEX_ID
static sBool b_current_draw_mode_gouraud;
static sUI last_attrib_argb;  // LINES_GOURAUD
static sUI current_draw_vertex_write_index;
#endif // SHADERVG_GL_VERTEX_ID
#ifndef SHADERVG_LINE_JOINTS
static sUI loc_line_strip_sub_num_points;
#endif // SHADERVG_LINE_JOINTS
#ifdef SHADERVG_USE_POLYGON_SHADERS
static sBool loc_b_update_matrix_unproject;
#endif // SHADERVG_USE_POLYGON_SHADERS


#define DRAW_MODE_NONE                                      0
#define DRAW_MODE_NONE_32                                   1
#define DRAW_MODE_NONE_14_2                                 2
#define DRAW_MODE_TRIANGLES                                 3
#define DRAW_MODE_TRIANGLES_32                              4
#define DRAW_MODE_TRIANGLES_14_2                            5
#define DRAW_MODE_TRIANGLE_STRIP                            6
#define DRAW_MODE_TRIANGLE_STRIP_32                         7
#define DRAW_MODE_TRIANGLE_STRIP_14_2                       8
#define DRAW_MODE_TRIANGLE_FAN                              9
#define DRAW_MODE_TRIANGLE_FAN_32                           10
#define DRAW_MODE_TRIANGLE_FAN_14_2                         11
#define DRAW_MODE_POLYGON                                   12
#define DRAW_MODE_POLYGON_32                                13
#define DRAW_MODE_POLYGON_14_2                              14
#define DRAW_MODE_POLYGON_AA                                15
#define DRAW_MODE_POLYGON_AA_32                             16
#define DRAW_MODE_POLYGON_AA_14_2                           17
#define DRAW_MODE_LINE_STRIP                                18
#define DRAW_MODE_LINE_STRIP_AA                             19
#define DRAW_MODE_LINE_STRIP_PATTERN                        20
#define DRAW_MODE_LINE_STRIP_PATTERN_AA                     21
#define DRAW_MODE_LINE_STRIP_PATTERN_DECAL                  22
#define DRAW_MODE_LINE_STRIP_PATTERN_DECAL_AA               23
#ifdef SHADERVG_LINE_JOINTS
#define DRAW_MODE_LINE_STRIP_BEVEL                          24
#define DRAW_MODE_LINE_STRIP_BEVEL_CLOSED                   25
#define DRAW_MODE_LINE_STRIP_BEVEL_AA                       26
#define DRAW_MODE_LINE_STRIP_BEVEL_AA_CLOSED                27
#define DRAW_MODE_LINE_STRIP_PATTERN_BEVEL                  28
#define DRAW_MODE_LINE_STRIP_PATTERN_BEVEL_CLOSED           29
#define DRAW_MODE_LINE_STRIP_PATTERN_BEVEL_AA               30
#define DRAW_MODE_LINE_STRIP_PATTERN_BEVEL_AA_CLOSED        31
#define DRAW_MODE_LINE_STRIP_PATTERN_DECAL_BEVEL            32
#define DRAW_MODE_LINE_STRIP_PATTERN_DECAL_BEVEL_CLOSED     33
#define DRAW_MODE_LINE_STRIP_PATTERN_DECAL_BEVEL_AA         34
#define DRAW_MODE_LINE_STRIP_PATTERN_DECAL_BEVEL_AA_CLOSED  35
#define DRAW_MODE_LINE_STRIP_MITER                          36
#define DRAW_MODE_LINE_STRIP_MITER_CLOSED                   37
#define DRAW_MODE_LINE_STRIP_MITER_AA                       38
#define DRAW_MODE_LINE_STRIP_MITER_AA_CLOSED                39
#define DRAW_MODE_LINE_STRIP_PATTERN_MITER                  40
#define DRAW_MODE_LINE_STRIP_PATTERN_MITER_CLOSED           41
#define DRAW_MODE_LINE_STRIP_PATTERN_MITER_AA               42
#define DRAW_MODE_LINE_STRIP_PATTERN_MITER_AA_CLOSED        43
#define DRAW_MODE_LINE_STRIP_PATTERN_DECAL_MITER            44
#define DRAW_MODE_LINE_STRIP_PATTERN_DECAL_MITER_CLOSED     45
#define DRAW_MODE_LINE_STRIP_PATTERN_DECAL_MITER_AA         46
#define DRAW_MODE_LINE_STRIP_PATTERN_DECAL_MITER_AA_CLOSED  47
#endif // SHADERVG_LINE_JOINTS
#define DRAW_MODE_LINES                                     48
#define DRAW_MODE_LINES_AA                                  49
#define DRAW_MODE_LINES_GOURAUD                             50
#define DRAW_MODE_LINES_GOURAUD_AA                          51
#define DRAW_MODE_LINES_PATTERN                             52
#define DRAW_MODE_LINES_PATTERN_AA                          53
#define DRAW_MODE_POINTS_SQUARE                             54
#define DRAW_MODE_POINTS_SQUARE_AA                          55
#define DRAW_MODE_POINTS_SQUARE_GOURAUD                     56
#define DRAW_MODE_POINTS_SQUARE_GOURAUD_AA                  57
#define DRAW_MODE_POINTS_ROUND                              58
#define DRAW_MODE_POINTS_ROUND_AA                           59
#define DRAW_MODE_POINTS_ROUND_GOURAUD                      60
#define DRAW_MODE_POINTS_ROUND_GOURAUD_AA                   61
static GLenum current_draw_mode;

static sF32 draw_first_x;  // for sdvg_BeginFilledPolygonAA()
static sF32 draw_first_y;

static sF32 draw_last_x;  // for sdvg_BeginLineStripPattern*AA()
static sF32 draw_last_y;
static sF32 draw_last_pattern;

#define SHADERVG_MAX_ATTRIB_ENABLES 16
static sSI current_draw_attrib_enables[SHADERVG_MAX_ATTRIB_ENABLES];
static sUI num_draw_attrib_enables;

sBool          sdvg_int_b_glcore = YAC_FALSE;  // true=use GL core profile (GLSL 3.x, VAO)
GLuint         sdvg_int_current_prg;
sdvg_color4f_t sdvg_int_color_fill;
sdvg_color4f_t sdvg_int_color_fill_ga;
sdvg_color4f_t sdvg_int_color_stroke;
sdvg_color4f_t sdvg_int_color_stroke_ga;
sSI            sdvg_int_shape_state_u_transform;
sSI            sdvg_int_shape_state_u_color_fill;
sSI            sdvg_int_shape_state_u_color_stroke;
sdvg_paint_t   sdvg_int_paint;
sSI            sdvg_int_shape_state_u_paint;
sSI            sdvg_int_attrib_enable_mask;
sSI            sdvg_int_active_attrib_enable_mask;
sSI            sdvg_int_attrib_divisor_mask;
sSI            sdvg_int_active_attrib_divisor_mask;

static sUI vao_id = 0u;  // when sdvg_int_b_glcore=1

// framebuffer size
static sUI fb_w = 0u;
static sUI fb_h = 0u;

static sSI viewport_stack[SHADERVG_VIEWPORT_STACK_SIZE * 4];  // x,y,w,h
static sSI viewport_stacki;  // element offset (stack index * 4)
static sSI viewport_x;
static sSI viewport_y;  // 0=bottom (GL)
static sSI viewport_w;
static sSI viewport_h;

static sSI scissor_stack[SHADERVG_SCISSOR_STACK_SIZE * 4];  // x,y,w,h
static sSI scissor_stacki;  // element offset (stack index * 4)
static sSI scissor_x;
static sSI scissor_y;  // 0=bottom (GL)
static sSI scissor_w;
static sSI scissor_h;

// render state

#ifdef SHADERVG_SCRIPT_API
YAC_Object *sdvg_int_mvp_matrix;  // _Matrix4f  (row major)
YAC_Object *sdvg_int_mvp_matrix_unproject;  // (todo)
#define Dmata(m) (sF32*)(m)->yacArrayGetPointer()
#define Dprojmata Dmata(proj_mat)
#define Dmodelmata Dmata(model_mat)
#else
// MINNIE_LIB build
Matrix4f *sdvg_int_mvp_matrix;
Matrix4f *sdvg_int_mvp_matrix_unproject;
#define Dmata(m) (sF32*)(m)->floats
#define Dprojmata Dmata(&proj_mat)
#define Dmodelmata Dmata(&model_mat)
#endif // SHADERVG_SCRIPT_API

#ifdef SHADERVG_MATRIX_STACK
static Matrix4f proj_stack[SHADERVG_MATRIX_STACK_SIZE];
static Matrix4f model_stack[SHADERVG_MATRIX_STACK_SIZE];
#ifdef SHADERVG_SCRIPT_API
static YAC_Object *proj_mat;   // _Matrix4f
static YAC_Object *model_mat;  // _Matrix4f
#else
static Matrix4f proj_mat;
static Matrix4f model_mat;
#endif // MINNIE_LIB
static sSI proj_stacki;
static sF32 proj_w_stack[SHADERVG_MATRIX_STACK_SIZE];
static sF32 proj_w;
static sSI model_stacki;
#endif // SHADERVG_MATRIX_STACK

// see SetGLSLVersion()
#ifdef SHADERVG_SCRIPT_API
static YAC_String *s_glsl_version = NULL;
static YAC_String *s_glsl_attribute;
static YAC_String *s_glsl_varying_flat;
static YAC_String *s_glsl_varying_out;
static YAC_String *s_glsl_varying_in;
static YAC_String *s_glsl_fragcolor_def;
static YAC_String *s_glsl_fragcolor;
static YAC_String *s_glsl_texture2d;
static YAC_String *s_glsl_texture2dproj;
static YAC_String *s_glsl_texture3d;
static YAC_String *s_glsl_texturecube;
static YAC_String *s_glsl_tex_alpha;
#else
// MINNIE_LIB
static YAC_String s_glsl_version;
static YAC_String s_glsl_attribute;
static YAC_String s_glsl_varying_flat;
static YAC_String s_glsl_varying_out;
static YAC_String s_glsl_varying_in;
static YAC_String s_glsl_fragcolor_def;
static YAC_String s_glsl_fragcolor;
static YAC_String s_glsl_texture2d;
static YAC_String s_glsl_texture2dproj;
static YAC_String s_glsl_texture3d;
static YAC_String s_glsl_texturecube;
static YAC_String s_glsl_tex_alpha;
#endif // SHADERVG_SCRIPT_API


#ifdef SHADERVG_SCRIPT_API
static void loc_alloc_glsl_strings(void) {
   s_glsl_version       = YAC_New_String();
   s_glsl_attribute     = YAC_New_String();
   s_glsl_varying_flat  = YAC_New_String();
   s_glsl_varying_out   = YAC_New_String();
   s_glsl_varying_in    = YAC_New_String();
   s_glsl_fragcolor_def = YAC_New_String();
   s_glsl_fragcolor     = YAC_New_String();
   s_glsl_texture2d     = YAC_New_String();
   s_glsl_texture2dproj = YAC_New_String();
   s_glsl_texture3d     = YAC_New_String();
   s_glsl_texturecube   = YAC_New_String();
   s_glsl_tex_alpha     = YAC_New_String();
}
#endif // SHADERVG_SCRIPT_API

// (note) must be called before sdvg_Init() (or this defaults to Desktop GL 2.x)
void YAC_CALL sdvg_SetGLSLVersion(sBool _bV3, sBool _bGLES, YAC_String *_sVersionStringOrNull) {
   Dsdvg_debugprintfv("[trc] sdvg_SetGLSLVersion bV3=%d bGLES=%d\n", _bV3, _bGLES);

#ifdef SHADERVG_SCRIPT_API
   if(NULL == s_glsl_version)
   {
      loc_alloc_glsl_strings();
   }
   YAC_String *sVer = s_glsl_version;
#define Ds_glsl(a) (a)->
#else
   YAC_String *sVer = &s_glsl_version;
#define Ds_glsl(a) (a).
#endif // SHADERVG_SCRIPT_API

   if(NULL == _sVersionStringOrNull)
   {
      sVer->visit(
         _bV3
         ? _bGLES ? "#version 300 es\n" : "#version 410 core\n"
         : _bGLES ? "#version 100\n"    : "#version 120\n"
                           );
   }
   else
   {
#ifdef MINNIE_LIB
      sVer->copy("#version ");
      sVer->append(_sVersionStringOrNull);
      sVer->append("\n");
#else
      YAC_String t; t.copy("#version ");
      t.append(_sVersionStringOrNull);
      t.append("\n");
      sVer->yacCopy(&t);
#endif // MINNIE_LIB
   }

   Ds_glsl(s_glsl_attribute    )visit(_bV3 ? "in"                  : "attribute");
   Ds_glsl(s_glsl_varying_flat )visit(_bV3 ? "flat"                : "");
   Ds_glsl(s_glsl_varying_out  )visit(_bV3 ? "out"                 : "varying");
   Ds_glsl(s_glsl_varying_in   )visit(_bV3 ? "in"                  : "varying");
   Ds_glsl(s_glsl_fragcolor_def)visit(_bV3 ? "out vec4 o_Color;\n" : "");
   Ds_glsl(s_glsl_fragcolor    )visit(_bV3 ? "o_Color"             : "gl_FragColor");
   Ds_glsl(s_glsl_texture2d    )visit(_bV3 ? "texture"             : "texture2D");
   Ds_glsl(s_glsl_texture2dproj)visit(_bV3 ? "textureProj"         : "texture2DProj");
   Ds_glsl(s_glsl_texture3d    )visit(_bV3 ? "texture"             : "texture3D");
   Ds_glsl(s_glsl_texturecube  )visit(_bV3 ? "texture"             : "textureCube");
   Ds_glsl(s_glsl_tex_alpha    )visit((_bV3 && !_bGLES) ? "r"      : "a");
}

void YAC_CALL sdvg_SetScratchBufferSize(sUI _szBytes) {
   scratch_buffer_sz = _szBytes;
}

static void loc_reset_shape_states(void) {
   sdvg_int_shape_state_u_transform    = 1;
   sdvg_int_shape_state_u_color_fill   = 1;
   sdvg_int_shape_state_u_color_stroke = 1;
   sdvg_int_shape_state_u_paint        = 1;
}

#ifdef GL_TES_spirv_program_loader
extern "C" {
void sdvg_int_find_spirv_program_by_name(const char *_name, const void **retAddr, uint32_t *retSize) {
   if(!strncmp(_name, "spirv/", 6))
   {
      const char *name = _name + 6;
      int nameLen = strlen(name) - 4/*.prg*/;
      // // int nameLenOrig = strlen(_name);
      if(nameLen > 0)
      {
         shadervg_shape_t *shapeType = all_shapes;
         for(sUI i = 0u; i < SHADERVG_NUM_SHAPES; i++, shapeType++)
         {
            // Dsdvg_debugprintf("xxx find=\"%s\" compare shapeType->name=\"%s\"\n", name, shapeType->name);
            if(!strncmp(shapeType->name, name, nameLen))
            {
               *retAddr = shapeType->spirv.data;
               *retSize = shapeType->spirv.size;
               // Dsdvg_debugprintf("xxx sdvg_int_find_spirv_program_by_name: found name=\"%s\" => *retAddr=%p *retSize=%u\n", name, *retAddr, *retSize);
               break;
            }
         }
      }
   }
   if(0u == *retSize)
   {
      Dsdvg_debugprintf("[dbg] sdvg_int_find_spirv_program_by_name: failed to find name=\"%s\"\n", _name);
   }
}
}
#endif // GL_TES_spirv_program_loader

sBool YAC_CALL sdvg_Init(sBool _bGLCore) {
   sBool r = YAC_TRUE;

   Dprintf("[...] sdvg_Init(bGLCore=%d)\n", _bGLCore);

#ifndef SHADERVG_GL_VERTEX_ID
   if(_bGLCore)
   {
      Dprintf("[...] sdvg_Init: disabling bGLCore (GL2/GLES2 build)\n");
      _bGLCore = 0;
   }
#endif // SHADERVG_GL_VERTEX_ID

   sdvg_int_b_glcore = _bGLCore;

#ifndef MINNIE_LIB
   // Import shared functions from tkopengl
   tkopengl_shared_resolve();
   if(NULL == tkopengl_shared)
   {
      Dsdvg_errorprintf("[---] sdvg_Init: tkopengl_shared_resolve() failed (plugin not loaded?)\n");
      return YAC_FALSE;
   }
#endif // MINNIE_LIB

#ifdef SHADERVG_SCRIPT_API
   if(NULL == s_glsl_version)
#else
   if(s_glsl_version.length <= 1u)
#endif // SHADERVG_SCRIPT_API
   {
      sdvg_SetGLSLVersion(sdvg_int_b_glcore/*bV3*/,
#ifdef SHADERVG_GLES
                          YAC_TRUE/*bGLES*/,
#else
                          YAC_FALSE/*bGLES*/,
#endif // SHADERVG_GLES

                          NULL/*sVersionStringOrNull*/
                          );
   }

   current_vbo_id = 0u;
   scratch_vbo_id = ~0u;
   scratch_buffer = YAC_New_Buffer();
#ifdef SHADERVG_USE_SCRATCHBUFFERSUBDATA
   scratch_buffer->yacArrayAlloc(scratch_buffer_sz, 0,0,0);
#endif // SHADERVG_USE_SCRATCHBUFFERSUBDATA

   mapped_user_vbo_id = 0u;
   user_vbo_buffer = YAC_New_Buffer();

   attrib_write_buffer = scratch_buffer;

#ifdef SHADERVG_SCRIPT_API
   sdvg_int_mvp_matrix = yac_host->yacNew(NULL/*nsp*/, "Matrix4f");
   sdvg_int_mvp_matrix_unproject = NULL; // yac_host->yacNew(NULL/*nsp*/, "Matrix4f");
#else
   sdvg_int_mvp_matrix = new(std::nothrow) Matrix4f();
   // sdvg_int_mvp_matrix = (Matrix4f*) minnie_alloc(NULL/*allocator*/, sizeof(Matrix4f));
   // new(sdvg_int_mvp_matrix)Matrix4f();

   sdvg_int_mvp_matrix_unproject = new(std::nothrow) Matrix4f();
   // sdvg_int_mvp_matrix_unproject = (Matrix4f*) minnie_alloc(NULL/*allocator*/, sizeof(Matrix4f));
   // new(sdvg_int_mvp_matrix_unproject)Matrix4f();
#endif // SHADERVG_SCRIPT_API

   loc_reset_shape_states();

   b_aa                = YAC_TRUE;
   aa_range            = 1.5f;
   aa_exp              = 1.0f;
   stroke_w            = 2.0f;
   stroke_w_aa_off     = SHADERVG_LINE_AA_STROKE_W_OFFSET;
   stroke_w_scale      = 1.0f;
   point_radius        = 2.0f;
   point_scale         = 1.0f;
   line_pattern_scale  = 1.0f / 256.0f;
   line_pattern_offset = 0.0f;
   line_miter_limit    = 32.0f;
   b_fillrule_nonzero  = YAC_FALSE;
   global_a            = 1.0f;
   decal_alpha         = 1.0f;

   sdvg_int_color_fill.r   = 0.1f;
   sdvg_int_color_fill.g   = 0.2f;
   sdvg_int_color_fill.b   = 0.4f;
   sdvg_int_color_fill.a   = 1.0f;
   sdvg_int_color_stroke.r = 1.0f;
   sdvg_int_color_stroke.g = 1.0f;
   sdvg_int_color_stroke.b = 1.0f;
   sdvg_int_color_stroke.a = 1.0f;
   sdvg_int_color_fill_ga = sdvg_int_color_fill;
   sdvg_int_color_stroke_ga = sdvg_int_color_stroke;

   sdvg_SetAlphaSDFRange(0.0f, 0.0f);  // load default range
   sdvg_SetAlphaSDFExp(0.7f);

   ::memset((void*)fbos, 0, sizeof(fbos));

   for(sUI shaderIdx = 0u; shaderIdx < SHADERVG_MAX_CUSTOM_SHADERS; shaderIdx++)
   {
      // (todo) remove ? nothing to do here
   }
   current_shape = NULL;
   current_draw_mode = DRAW_MODE_NONE;

   fb_w = SHADERVG_DEFAULT_FB_W;
   fb_h = SHADERVG_DEFAULT_FB_H;

   ::memset(viewport_stack, 0, sizeof(viewport_stack));
   viewport_stacki = SHADERVG_VIEWPORT_STACK_SIZE * 4;
   viewport_x = 0;
   viewport_y = 0;
   viewport_w = 0;
   viewport_h = 0;

   ::memset(scissor_stack, 0, sizeof(scissor_stack));
   scissor_stacki = SHADERVG_SCISSOR_STACK_SIZE*4;
   scissor_x = 0;
   scissor_y = 0;
   scissor_w = fb_w;
   scissor_h = fb_h;

#ifdef SHADERVG_MATRIX_STACK
#ifdef SHADERVG_SCRIPT_API
   proj_mat = yac_host->yacNew(NULL/*nsp*/, "Matrix4f");
   model_mat = yac_host->yacNew(NULL/*nsp*/, "Matrix4f");
#endif // SHADERVG_SCRIPT_API
   proj_stacki = SHADERVG_MATRIX_STACK_SIZE;
   model_stacki = SHADERVG_MATRIX_STACK_SIZE;
   proj_w = (sF32)fb_w;
#endif // SHADERVG_MATRIX_STACK

#ifdef SHADERVG_TEXT
   sdvg_int_reset_font();
#endif // SHADERVG_TEXT

   sdvg_int_paint.mode      = PAINT_SOLID;
   sdvg_int_paint.start_x   = 0.0f;
   sdvg_int_paint.start_y   = 0.0f;
   sdvg_int_paint.dir_x     = 1.0f;
   sdvg_int_paint.dir_y     = 0.0f;
   sdvg_int_paint.angle01   = 0.0f;
   sdvg_int_paint.size_x    = 256.0f;
   sdvg_int_paint.size_y    = 256.0f;

   return r;
}

sBool YAC_CALL sdvg_GetEnableGLCore(void) {
   return sdvg_int_b_glcore;
}

sBool YAC_CALL sdvg_HaveGLVertexID(void) {
#ifdef SHADERVG_GL_VERTEX_ID
   return YAC_TRUE;
#else
   return YAC_FALSE;
#endif // SHADERVG_GL_VERTEX_ID
}

void YAC_CALL sdvg_Exit(void) {

   Dsdvg_tracecall("[trc] sdvg_Exit()\n");

   if(Dyac_host_yacGetDebugLevel() >= 2u)
   {
      Dsdvg_debugprintf("[dbg] sdvg_Exit: ENTER\n");
   }

   YAC_DELETE_SAFE(sdvg_int_mvp_matrix);

#ifdef SHADERVG_MATRIX_STACK
#ifdef SHADERVG_SCRIPT_API
   YAC_DELETE_SAFE(model_mat);
   YAC_DELETE_SAFE(proj_mat);
#endif // SHADERVG_SCRIPT_API
#endif // SHADERVG_MATRIX_STACK

   YAC_DELETE_SAFE(scratch_buffer);
   YAC_DELETE_SAFE(user_vbo_buffer);

#ifdef SHADERVG_SCRIPT_API
   YAC_DELETE_SAFE(s_glsl_version);
   YAC_DELETE_SAFE(s_glsl_attribute);
   YAC_DELETE_SAFE(s_glsl_varying_flat);
   YAC_DELETE_SAFE(s_glsl_varying_out);
   YAC_DELETE_SAFE(s_glsl_varying_in);
   YAC_DELETE_SAFE(s_glsl_fragcolor_def);
   YAC_DELETE_SAFE(s_glsl_fragcolor);
   YAC_DELETE_SAFE(s_glsl_texture2d);
   YAC_DELETE_SAFE(s_glsl_texture2dproj);
   YAC_DELETE_SAFE(s_glsl_texture3d);
   YAC_DELETE_SAFE(s_glsl_texturecube);
   YAC_DELETE_SAFE(s_glsl_tex_alpha);
#endif // SHADERVG_SCRIPT_API

   if(Dyac_host_yacGetDebugLevel() >= 2u)
   {
      Dsdvg_debugprintf("[dbg] sdvg_Exit: LEAVE\n");
   }
}

void sdvg_int_handle_queued_attrib_enable(void) {
   sSI m = 1;
   const sSI activeMask = sdvg_int_active_attrib_enable_mask;
   const sSI newMask = sdvg_int_attrib_enable_mask;
   const sSI diffMask = activeMask ^ newMask;
   for(sSI i = 0; i < 8; i++)
   {
      if(diffMask & m)
      {
         if(newMask & m)
         {
            Dsdvg_attrib_enable(i);
         }
         else
         {
            Dsdvg_attrib_disable(i);
         }
      }
      m = m << 1;
   }
   sdvg_int_active_attrib_enable_mask = sdvg_int_attrib_enable_mask;
}

void sdvg_int_handle_queued_attrib_divisor(void) {
   sSI m = 1;
   const sSI activeMask = sdvg_int_active_attrib_divisor_mask;
   const sSI newMask = sdvg_int_attrib_divisor_mask;
   const sSI diffMask = activeMask ^ newMask;
   for(sSI i = 0; i < 16; i++)
   {
      if(diffMask & m)
      {
         if(newMask & m)
         {
            Dsdvg_attrib_divisor(i, 1);
         }
         else
         {
            Dsdvg_attrib_divisor_reset(i);
         }
      }
      m = m << 1;
   }
   sdvg_int_active_attrib_divisor_mask = sdvg_int_attrib_divisor_mask;
}

sBool YAC_CALL sdvg_GetEnableDebug(void) {
   return ellipse_fill_aa.b_debug;
}

void YAC_CALL sdvg_SetEnableDebug(sBool _bEnable) {
   for(sUI i = 0u; i < SHADERVG_NUM_SHAPES; i++)
   {
      shadervg_shape_t *shapeType = &all_shapes[i];
      ShaderVG_Shape *shape = shapeType->shape;
      shape->b_debug = _bEnable;
   }
}

extern "C" {
void sdvg_int_debug_print_mem_info(void) {
#ifdef SHADERVG_DEBUG_BAGL_MEM
   bagl::Memory::PrintDebugInfo();
#endif // SHADERVG_DEBUG_BAGL_MEM
}
}

sBool YAC_CALL sdvg_GetEnableDrawInner(void) {
   // debug
   return ellipse_fill_aa.b_draw_inner;
}

void YAC_CALL sdvg_SetEnableDrawInner(sBool _bEnable) {
   // debug
   ellipse_fill_aa         .b_draw_inner = _bEnable;
   ellipse_fill_stroke_aa  .b_draw_inner = _bEnable;
   roundrect_fill_aa       .b_draw_inner = _bEnable;
   roundrect_fill_stroke_aa.b_draw_inner = _bEnable;
   rect_fill_aa            .b_draw_inner = _bEnable;
   rect_fill_stroke_aa     .b_draw_inner = _bEnable;
}

sBool YAC_CALL sdvg_GetEnableDrawBorder(void) {
   // debug
   return ellipse_fill_aa.b_draw_border;
}

void YAC_CALL sdvg_SetEnableDrawBorder(sBool _bEnable) {
   // debug
   ellipse_fill_aa         .b_draw_border = _bEnable;
   ellipse_fill_stroke_aa  .b_draw_border = _bEnable;
   roundrect_fill_aa       .b_draw_border = _bEnable;
   roundrect_fill_stroke_aa.b_draw_border = _bEnable;
   rect_fill_aa            .b_draw_border = _bEnable;
   rect_fill_stroke_aa     .b_draw_border = _bEnable;
}

sUI sdvg_CreateVBO(sUI _numBytes) {
   sUI id = Dsdvg_glcall(zglGenBuffer());
   if(id >= 0u)
   {
      sdvg_BindVBO(id);
      Dsdvg_glcall(zglBufferData(GL_ARRAY_BUFFER, _numBytes, NULL, GL_DYNAMIC_DRAW)); // GL_STATIC_DRAW
   }
   return id;
}

#ifdef SHADERVG_SCRIPT_API
void YAC_CALL sdvg_UpdateVBO(sUI _vboId, sUI _offset, sUI _numBytes, YAC_Object *_data) {
#else
void YAC_CALL sdvg_UpdateVBO(sUI _vboId, sUI _offset, sUI _numBytes, YAC_Buffer *_data) {
#endif // SHADERVG_SCRIPT_API
   Dsdvg_tracecall("[trc] sdvg_UpdateVBO: vboId=%u offset=%u numBytes=%u data=%p\n", _vboId, _offset, _numBytes, (void*)_data);
   if(current_vbo_id != _vboId)
      sdvg_BindVBO(_vboId);
   Dsdvg_glcall(zglBufferSubData(GL_ARRAY_BUFFER, _offset, _numBytes, _data));
}

void YAC_CALL sdvg_BindVBO(sUI _vboId) {
   Dsdvg_tracecall("[trc] sdvg_BindVBO: current_vbo_id=%u vboId=%u\n", current_vbo_id, _vboId);
   if(current_vbo_id != _vboId)
   {
      if(current_vbo_id == scratch_vbo_id && 0u != scratch_vbo_id && scratch_vbo_id != _vboId)
         sdvg_int_UnbindScratchBuffer();

      Dsdvg_glcall(glBindBuffer(GL_ARRAY_BUFFER, _vboId));
      current_vbo_id = _vboId;
   }
}

sUI YAC_CALL sdvg_GetVBOSize(void) {
   int vboSize = Dsdvg_glcall(zglGetBufferParameter(GL_ARRAY_BUFFER, GL_BUFFER_SIZE));
   return sUI(vboSize);
}

sUI YAC_CALL sdvg_GetMappedVBOOffset(void) {
   if(0u != mapped_user_vbo_id)
   {
      return user_vbo_buffer->io_offset;
   }
   else if(current_vbo_id == scratch_vbo_id)
   {
      return scratch_buffer->io_offset;
   }
   return 0u;
}

sBool YAC_CALL sdvg_GetMappedVBORef(Dsdvg_buffer_ref_t _ret) {
   if(0u != mapped_user_vbo_id)
   {
      _ret->buffer    = user_vbo_buffer->buffer;
      _ret->deleteme  = YAC_FALSE;
      _ret->size      = user_vbo_buffer->size;
      _ret->io_offset = user_vbo_buffer->io_offset;
      return YAC_TRUE;
   }
   return YAC_FALSE;
}

#ifdef SHADERVG_SCRIPT_API
sBool YAC_CALL _sdvg_GetMappedVBORef(YAC_Buffer *_ret) {
   if(0u != mapped_user_vbo_id)
   {
      if(YAC_Is_Buffer(_ret))
      {
         _ret->yacArrayAlloc(0,0,0,0);
         _ret->buffer    = user_vbo_buffer->buffer;
         _ret->deleteme  = YAC_FALSE;
         _ret->size      = user_vbo_buffer->size;
         _ret->io_offset = user_vbo_buffer->io_offset;
         return YAC_TRUE;
      }
   }
   return YAC_FALSE;
}
#endif // SHADERVG_SCRIPT_API

static void loc_map_buffer(Dsdvg_buffer_ref_t _buf, sUI _size) {
   if(sdvg_int_b_glcore)
   {
      Dsdvg_tracecall("[trc] loc_map_buffer: call zglMapBufferRange: mapped_user_vbo_id=%u current_vbo_id=%u(scratch=%u) _size=%u\n", mapped_user_vbo_id, current_vbo_id, scratch_vbo_id, _size);
      Dsdvg_glcall(zglMapBufferRange(GL_ARRAY_BUFFER,
                                     0u/*offset*/, _size,
                                     GL_MAP_WRITE_BIT | GL_MAP_FLUSH_EXPLICIT_BIT | GL_MAP_UNSYNCHRONIZED_BIT,  // GL_MAP_PERSISTENT_BIT | GL_MAP_COHERENT_BIT
                                     _buf
                                     )
                   );
      Dsdvg_tracecall("[trc] loc_map_buffer: post zglMapBufferRange: mapped_user_vbo_id=%u current_vbo_id=%u(scratch=%u) _size=%u => _buf->size=%u\n", mapped_user_vbo_id, current_vbo_id, scratch_vbo_id, _size, _buf->size);
      _buf->io_offset = 0u;
   }
#ifndef SHADERVG_GLES
   else
   {
      // Dsdvg_tracecall("~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~ sdvg_int_b_glcore=%d buf=%p scratch_buffer=%p\n", sdvg_int_b_glcore, _buf, scratch_buffer);
      Dsdvg_glcall(zglMapBuffer(GL_ARRAY_BUFFER, GL_WRITE_ONLY, _buf, _size));
   }
#endif // SHADERVG_GLES
}

#ifdef SHADERVG_UNMAP_SCRATCHVBO_DURING_DRAW
void sdvg_unmap_scratch_before_draw(void) {
   if(current_vbo_id == scratch_vbo_id)
   {
      Dsdvg_glcall(glUnmapBuffer(GL_ARRAY_BUFFER));
   }
}

void sdvg_remap_scratch_after_draw(void) {
   if(current_vbo_id == scratch_vbo_id)
   {
      sUI oldOffset = scratch_buffer->io_offset;
      loc_map_buffer(scratch_buffer, scratch_buffer_sz);
      scratch_buffer->io_offset = oldOffset;
   }
}
#endif // SHADERVG_UNMAP_SCRATCHVBO_DURING_DRAW

void YAC_CALL sdvg_MapVBO(sUI _vboId) {
   if(mapped_user_vbo_id != sSI(_vboId))
   {
      sdvg_BindVBO(_vboId);
      // map GPU buffer to virtual address and reset io_offset
      sUI vboSize = (sUI)Dsdvg_glcall(zglGetBufferParameter(GL_ARRAY_BUFFER, GL_BUFFER_SIZE));
      Dsdvg_debugprintfv("[trc] sdvg_MapVBO: vboId=%u vboSize=%u\n", _vboId, vboSize);
      loc_map_buffer(user_vbo_buffer, vboSize);
      mapped_user_vbo_id = _vboId;
   }
}

void YAC_CALL sdvg_UnmapVBO(void) {
   Dsdvg_tracecall("[trc] sdvg_UnmapVBO: mapped_user_vbo_id=%u\n", mapped_user_vbo_id);
   if(0u != mapped_user_vbo_id)
   {
      Dsdvg_glcall(glUnmapBuffer(GL_ARRAY_BUFFER));
      mapped_user_vbo_id = 0u;
   }
}

void YAC_CALL sdvg_UnbindVBO(void) {
   Dsdvg_tracecall("[trc] sdvg_UnbindVBO  current_vbo_id=%u\n", current_vbo_id);

   // // sdvg_int_attrib_enable_mask = 0;
   // // sdvg_int_attrib_divisor_mask = 0;
   // // Dsdvg_handle_queued_attrib_enable_and_divisor();

   if(current_vbo_id == scratch_vbo_id)
   {
      Dsdvg_glcall(glUnmapBuffer(GL_ARRAY_BUFFER));
   }
   // // else
   // // {
   // //    Dsdvg_glcall(glUnmapBuffer(GL_ARRAY_BUFFER)); // xxxxxxxx
   // // }
   Dsdvg_glcall(glBindBuffer(GL_ARRAY_BUFFER, 0u));
   current_vbo_id = 0u;
}

void YAC_CALL sdvg_DestroyVBO(sUI _vboId) {
   if(_vboId > 0u)
   {
      Dsdvg_glcall(zglDeleteBuffer(_vboId));
   }
}

sUI YAC_CALL sdvg_CreateTexture2D(sUI _texfmt, sUI _w, sUI _h, const void *_data, sUI _dataSz) {
   sUI texId = 0u;

   Dsdvg_tracecall("[trc] sdvg_CreateTexture2D: texfmt=%u w=%u h=%u data=%p dataSz=%u\n", _texfmt, _w, _h, _data, _dataSz);

   GLenum intFormat;
   GLenum pixFormat;
   GLenum type = GL_NONE;
   sUI bytesPerPixel;

   switch(_texfmt)
   {
      default:
         Dsdvg_errorprintf("[---] sdvg_CreateTexture2D: invalid texfmt=%u\n", _texfmt);
         break;

      case SDVG_TEXFMT_ALPHA8:
         bytesPerPixel = 1u;
#ifdef SHADERVG_GLES
         intFormat = GL_ALPHA;
         pixFormat = GL_ALPHA;
         type      = GL_UNSIGNED_BYTE;
#else
         if(sdvg_int_b_glcore)
         {
            intFormat = GL_R8;
            pixFormat = GL_RED;
            type      = GL_UNSIGNED_BYTE;
         }
         else
         {
#ifdef YAC_MACOS
            intFormat = GL_ALPHA;
            pixFormat = GL_ALPHA;
#else
            intFormat = GL_INTENSITY;
            pixFormat = GL_LUMINANCE;
#endif // YAC_MACOS
            type      = GL_UNSIGNED_BYTE;
         }
#endif // SHADERVG_GLES
         break;

      case SDVG_TEXFMT_RGB565:
         bytesPerPixel = 2u;
#ifdef SHADERVG_GLES
         intFormat = GL_RGB;
         pixFormat = GL_RGB;
         type = GL_UNSIGNED_SHORT_5_6_5;
#else
         intFormat = GL_RGB5_A1;
         pixFormat = GL_BGRA;
         type      = GL_UNSIGNED_SHORT; //GL_5_6_5;
#endif // SHADERVG_GLES
         break;

      case SDVG_TEXFMT_resvd_3:
         break;

      case SDVG_TEXFMT_BGRA8888:
         bytesPerPixel = 4u;
#ifdef SHADERVG_GLES
#if 0
         intFormat = GL_BGRA8_EXT;  // (note) internal format only ?
         pixFormat = GL_BGRA8_EXT;
#else
         intFormat = GL_BGRA_EXT;
         pixFormat = GL_BGRA_EXT;   // (note) external format
#endif
         type      = GL_UNSIGNED_BYTE;
#else
         intFormat = GL_RGBA;
         pixFormat = GL_BGRA_EXT;
         type      = GL_UNSIGNED_BYTE;
#endif // SHADERVG_GLES
         break;

      case SDVG_TEXFMT_RGBA8888:
         bytesPerPixel = 4u;
         intFormat = GL_RGBA;
         pixFormat = GL_RGBA;
         type      = GL_UNSIGNED_BYTE;
         break;
   }

   if(GL_NONE != type)
   {
      const sUI reqSz = (bytesPerPixel * _w * _h);
      if(0u == _dataSz || _dataSz >= reqSz)
      {
         texId = Dsdvg_glcall(zglGenTexture());

         Dsdvg_glcall(glBindTexture(GL_TEXTURE_2D, texId));
         Dsdvg_glcall(glPixelStorei(GL_UNPACK_ALIGNMENT, bytesPerPixel));
         Dsdvg_glcall(glPixelStorei(GL_UNPACK_ROW_LENGTH, _w));
         Dsdvg_glcall(glTexImage2D(GL_TEXTURE_2D,
                                   0/*level*/,
                                   intFormat,
                                   _w,
                                   _h,
                                   0, // border
                                   pixFormat,
                                   type,
                                   _data
                                   )
                      );
         Dsdvg_glcall(glBindTexture(GL_TEXTURE_2D, 0u));

         Dsdvg_tracecall("[trc] sdvg_CreateTexture2D:   => intFormat=0x%04x pixFormat=0x%04x type=0x%04x texId=%u\n", intFormat, pixFormat, type, texId);
      }
      else
      {
         Dsdvg_errorprintf("[---] sdvg_CreateTexture2D: insufficient dataSz (expect=%u have=%u) (texfmt=%u w=%u h=%u)\n", reqSz, _dataSz, _texfmt, _w, _h);
      }
   }
   else
   {
      Dsdvg_errorprintf("[---] sdvg_CreateTexture2D: invalid texfmt=%u (w=%u h=%u)\n", _texfmt, _w, _h);
   }
   return texId;
}

#ifdef SHADERVG_SCRIPT_API
sUI YAC_CALL _sdvg_CreateTexture2D(sUI _texfmt, sUI _w, sUI _h, YAC_Object *_data) {
   sUI texId = 0u;
   const void *data = NULL;
   sUI dataSz = 0u;
   if(YAC_VALID(_data))
   {
      data = (const void*)_data->yacArrayGetPointer();
      const sUI dataBytesPerPixel = _data->yacArrayGetElementByteSize();
      const sUI dataW = _data->yacArrayGetWidth();
      const sUI dataH = _data->yacArrayGetHeight();
      dataSz = dataBytesPerPixel * dataW * dataH;
   }
   texId = sdvg_CreateTexture2D(_texfmt, _w, _h, data, dataSz);
   return texId;
}
#endif // SHADERVG_SCRIPT_API

void YAC_CALL sdvg_UpdateTexture2D(sUI _texfmt, sUI _w, sUI _h, const void *_data, sUI _dataSz) {
   Dsdvg_tracecall("[trc] sdvg_UpdateTexture2D: texFmt=%u w=%u h=%u data=%p dataSz=%u\n", _texfmt, _w, _h, (void*)_data, _dataSz);
   // GLenum intFormat;
   GLenum pixFormat;
   GLenum type = GL_NONE;
   sUI bytesPerPixel;
   switch(_texfmt)
   {
      default:
         Dsdvg_errorprintf("[---] sdvg_UpdateTexture2D: invalid texfmt=%u\n", _texfmt);
         break;

      case SDVG_TEXFMT_ALPHA8:
         bytesPerPixel = 1u;
#ifdef SHADERVG_GLES
         // intFormat = GL_ALPHA;
         pixFormat = GL_ALPHA;
         type      = GL_UNSIGNED_BYTE;
#else
         if(sdvg_int_b_glcore)
         {
            // intFormat = GL_R8;
            pixFormat = GL_RED;
            type      = GL_UNSIGNED_BYTE;
         }
#endif // SHADERVG_GLES
         break;

      case SDVG_TEXFMT_RGB565:
         bytesPerPixel = 2u;
#ifdef SHADERVG_GLES
         // intFormat = GL_RGB;
         pixFormat = GL_RGB;
         type = GL_UNSIGNED_SHORT_5_6_5;
#else
         // intFormat = GL_RGB5_A1;
         pixFormat = GL_BGRA;
         type      = GL_UNSIGNED_SHORT; //GL_5_6_5;
#endif // SHADERVG_GLES
         break;

      case SDVG_TEXFMT_resvd_3:
         break;

      case SDVG_TEXFMT_BGRA8888:
         bytesPerPixel = 4u;
#ifdef SHADERVG_GLES
         // intFormat = GL_BGRA8_EXT;
#if 0
         pixFormat = GL_BGRA8_EXT;
#else
         pixFormat = GL_BGRA_EXT;
#endif
         type      = GL_UNSIGNED_BYTE;
#else
         // intFormat = GL_RGBA;
         pixFormat = GL_BGRA_EXT;
         type      = GL_UNSIGNED_BYTE;
#endif // SHADERVG_GLES
         break;

      case SDVG_TEXFMT_RGBA8888:
         bytesPerPixel = 4u;
         // intFormat = GL_RGBA;
         pixFormat = GL_RGBA;
         type      = GL_UNSIGNED_BYTE;
         break;
   }

   if(GL_NONE != type)
   {
      const sUI reqSz = (bytesPerPixel * _w * _h);
      if(_dataSz >= reqSz)
      {
         Dsdvg_glcall(glPixelStorei(GL_UNPACK_ALIGNMENT, bytesPerPixel));
         Dsdvg_glcall(glTexSubImage2D(GL_TEXTURE_2D,
                                      0/*level*/,
                                      0/*xoffset*/,
                                      0/*yoffset*/,
                                      _w,
                                      _h,
                                      pixFormat,
                                      type,
                                      _data
                                      )
                      );
      }
      else
      {
         Dsdvg_errorprintf("[---] sdvg_UpdateTexture2D: insufficient dataSz (expect=%u have=%u) (texfmt=%u w=%u h=%u)\n", reqSz, _dataSz, _texfmt, _w, _h);
      }
   }
   else
   {
      Dsdvg_errorprintf("[---] sdvg_UpdateTexture2D: invalid texfmt=%u (w=%u h=%u)\n", _texfmt, _w, _h);
   }
}

#ifdef SHADERVG_SCRIPT_API
void YAC_CALL _sdvg_UpdateTexture2D(sUI _texfmt, sUI _w, sUI _h, YAC_Object *_data) {
   Dsdvg_tracecall("[trc] sdvg_UpdateTexture2D: texfmt=%u w=%u h=%u data=%p\n", _texfmt, _w, _h, (void*)_data);
   if(YAC_VALID(_data))
   {
      const void *data = (const void*)_data->yacArrayGetPointer();
      const sUI dataBytesPerPixel = _data->yacArrayGetElementByteSize();
      const sUI dataW = _data->yacArrayGetWidth();
      const sUI dataH = _data->yacArrayGetHeight();
      sUI dataSz = dataBytesPerPixel * dataW * dataH;
      sdvg_UpdateTexture2D(_texfmt, _w, _h, data, dataSz);
   }
}
#endif // SHADERVG_SCRIPT_API

void YAC_CALL sdvg_BindMultiTexture2D(sUI _unitIdx, sUI _texId, sBool _bRepeat, sBool _bFilter) {

   Dsdvg_tracecall("[trc] sdvg_BindMultiTexture2D: unitIdx=%u texId=%u bRepeat=%d bFilter=%d\n", _unitIdx, _texId, _bRepeat, _bFilter);

   Dsdvg_glcall(glActiveTexture(GL_TEXTURE0 + GLenum(_unitIdx)));
   Dsdvg_glcall(glBindTexture(GL_TEXTURE_2D, _texId));

   sSI wrap = _bRepeat ? GL_REPEAT : GL_CLAMP_TO_EDGE;
   Dsdvg_glcall(glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrap));
   Dsdvg_glcall(glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrap));

   sSI filter = _bFilter ? GL_LINEAR : GL_NEAREST;
   Dsdvg_glcall(glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filter));
   Dsdvg_glcall(glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter));
}

void YAC_CALL sdvg_BindTexture2D(sUI _texId, sBool _bRepeat, sBool _bFilter) {
   sdvg_BindMultiTexture2D(0u/*unitIdx*/, _texId, _bRepeat, _bFilter);
}

void YAC_CALL sdvg_UnbindMultiTexture2D(sUI _unitIdx) {
   Dsdvg_tracecall("[trc] sdvg_UnbindMultiTexture2D: unitIdx=%u\n", _unitIdx);
   Dsdvg_glcall(glActiveTexture(GL_TEXTURE0 + GLenum(_unitIdx)));
   Dsdvg_glcall(glBindTexture(GL_TEXTURE_2D, 0));
}

void YAC_CALL sdvg_UnbindTexture2D(void) {
   sdvg_UnbindMultiTexture2D(0u/*unitIdx*/);
}

void YAC_CALL sdvg_DestroyTexture2D(sUI _texId) {
   Dsdvg_glcall(zglDeleteTexture(_texId));
}

#ifndef SHADERVG_USE_DEFAULT_LINE_14_2
static void loc_BufferLinePatternVertex2f(YAC_Buffer *_b, sF32 _x, sF32 _y) {
   // (todo) make static ?
   if(-99999999.0f != draw_last_x)
   {
      sF32 dx = _x - draw_last_x;
      sF32 dy = _y - draw_last_y;
      sF32 d = sqrtf(dx*dx + dy*dy);
      draw_last_pattern += d;
      // // Dprintf("xxx draw_last_pattern=%f  dxy=(%f;%f) d=%f\n", draw_last_pattern, dx, dy, d);
   }
   draw_last_x = _x;
   draw_last_y = _y;

#ifdef SHADERVG_GL_VERTEX_ID
   Dstream_write_f32(_b, _x);
   Dstream_write_f32(_b, _y);
   Dstream_write_f32(_b, draw_last_pattern);
#else
   for(sUI i = 0u; i < 6u; i++)
   {
      Dstream_write_i16(_b, (current_draw_vertex_write_index++ % 6u));
      Dstream_write_f32(_b, _x);
      Dstream_write_f32(_b, _y);
      Dstream_write_f32(_b, draw_last_pattern);
   }
#endif // SHADERVG_GL_VERTEX_ID
}
#else
static void loc_BufferLinePatternVertex2x(YAC_Buffer *_b, sS16 _x, sS16 _y) {
   sF32 xf = _x*0.25f;
   sF32 yf = _y*0.25f;
   if(-99999999.0f != draw_last_x)
   {
      sF32 dx = xf - draw_last_x;
      sF32 dy = yf - draw_last_y;
      sF32 d = sqrtf(dx*dx + dy*dy);
      draw_last_pattern += d;
      // // Dprintf("xxx draw_last_pattern=%f  dxy=(%f;%f) d=%f\n", draw_last_pattern, dx, dy, d);
   }
   draw_last_x = xf;
   draw_last_y = yf;

#ifdef SHADERVG_GL_VERTEX_ID
   Dstream_write_2s16(_b, _x, _y);
   Dstream_write_1fx(_b, draw_last_pattern);
#else
   for(sUI i = 0u; i < 6u; i++)
   {
      Dstream_write_i16(_b, (current_draw_vertex_write_index++ % 6u));
      Dstream_write_2s16(_b, _x, _y);
      Dstream_write_1fx(_b, draw_last_pattern);
   }
#endif // SHADERVG_GL_VERTEX_ID
}
#endif // SHADERVG_USE_DEFAULT_LINE_14_2

#ifdef SHADERVG_USE_DEFAULT_LINE_14_2
static void loc_BufferAddLinesPointFlat14_2(YAC_Buffer *_b, sF32 _x, sF32 _y) {
   // called by sdvg_Vertex2f() in DRAW_MODE_LINES*
#ifdef SHADERVG_GL_VERTEX_ID
   Dstream_write_2fx(_b, _x, _y);
#else
   for(sUI i = 0u; i < 6u; i++)
   {
      Dstream_write_i16(_b, (current_draw_vertex_write_index++ % 12u));
      Dstream_write_2fx(_b, _x, _y);
   }
#endif // SHADERVG_GL_VERTEX_ID
   current_draw_lines_vertex_index += 1u;
   if(current_draw_lines_vertex_index >= 2u)
      current_draw_lines_vertex_index = 0u;
}
#else
static void loc_BufferAddLinesPointFlat32(YAC_Buffer *_b, sF32 _x, sF32 _y) {
   // called by sdvg_Vertex2f() in DRAW_MODE_LINES*
#ifdef SHADERVG_GL_VERTEX_ID
   Dstream_write_2f(_b, _x, _y);
#else
   for(sUI i = 0u; i < 6u; i++)
   {
      Dsdvg_debugprintfvv("[>>>] loc_BufferAddLinesPointFlat32: p=(%f;%f) current_draw_vertex_write_index=%u\n", _x, _y, current_draw_vertex_write_index);
      Dstream_write_i16(_b, (current_draw_vertex_write_index++ % 12u));
      Dstream_write_2f(_b, _x, _y);
   }
#endif // SHADERVG_GL_VERTEX_ID
   current_draw_lines_vertex_index += 1u;
   if(current_draw_lines_vertex_index >= 2u)
      current_draw_lines_vertex_index = 0u;
}
#endif // SHADERVG_USE_DEFAULT_LINE_14_2

#ifdef SHADERVG_USE_DEFAULT_LINE_14_2
static void loc_BufferAddLinesPointGouraud14_2(YAC_Buffer *_b, sF32 _x, sF32 _y) {
   // called by sdvg_Vertex2f() in DRAW_MODE_LINES*
#ifdef SHADERVG_GL_VERTEX_ID
   Dstream_write_2fx(_b, _x, _y);
#else
   for(sUI i = 0u; i < 6u; i++)
   {
      Dstream_write_i16(_b, (current_draw_vertex_write_index++ % 12u));
      sdvg_WriteC32AsRGBA8(attrib_write_buffer, last_attrib_argb);
      Dstream_write_2fx(_b, _x, _y);
   }
#endif // SHADERVG_GL_VERTEX_ID
   current_draw_lines_vertex_index += 1u;
   if(current_draw_lines_vertex_index >= 2u)
      current_draw_lines_vertex_index = 0u;
}
#else
static void loc_BufferAddLinesPointGouraud32(YAC_Buffer *_b, sF32 _x, sF32 _y) {
   // called by sdvg_Vertex2f() in DRAW_MODE_LINES*
#ifdef SHADERVG_GL_VERTEX_ID
   Dstream_write_2f(_b, _x, _y);
#else
   for(sUI i = 0u; i < 6u; i++)
   {
      Dsdvg_debugprintfvv("[>>>] loc_BufferAddLinesPointGouraud32: p=(%f;%f) current_draw_vertex_write_index=%u\n", _x, _y, current_draw_vertex_write_index);
      Dstream_write_i16(_b, (current_draw_vertex_write_index++ % 12u));
      sdvg_WriteC32AsRGBA8(attrib_write_buffer, last_attrib_argb);
      Dstream_write_2f(_b, _x, _y);
   }
#endif // SHADERVG_GL_VERTEX_ID
   current_draw_lines_vertex_index += 1u;
   if(current_draw_lines_vertex_index >= 2u)
      current_draw_lines_vertex_index = 0u;
}
#endif // SHADERVG_USE_DEFAULT_LINE_14_2

#ifdef SHADERVG_USE_DEFAULT_LINE_14_2
static void loc_BufferAddLinesPointPattern14_2(YAC_Buffer *_b, sF32 _x, sF32 _y) {
   // called by sdvg_Vertex2f() in DRAW_MODE_LINES_PATTERN*
   if(-99999999.0f != draw_last_x)
   {
      sF32 dx = _x - draw_last_x;
      sF32 dy = _y - draw_last_y;
      sF32 d = sqrtf(dx*dx + dy*dy);
      draw_last_pattern += d;
      // // Dprintf("xxx draw_last_pattern=%f  dxy=(%f;%f) d=%f\n", draw_last_pattern, dx, dy, d);
   }
   draw_last_x = _x;
   draw_last_y = _y;

#ifdef SHADERVG_GL_VERTEX_ID
   Dstream_write_2fx(_b, _x, _y);
   Dstream_write_1fx(_b, draw_last_pattern);
#else
   for(sUI i = 0u; i < 6u; i++)
   {
      Dstream_write_i16(_b, (current_draw_vertex_write_index++ % 12u));
      Dstream_write_2fx(_b, _x, _y);
      Dstream_write_1fx(_b, draw_last_pattern);
   }
#endif // SHADERVG_GL_VERTEX_ID
   current_draw_lines_vertex_index += 1u;
   if(current_draw_lines_vertex_index >= 2u)
   {
      current_draw_lines_vertex_index = 0u;
      draw_last_x = -99999999.0f;
      draw_last_pattern = 0.0f;
   }
}
#else
static void loc_BufferAddLinesPointPattern32(YAC_Buffer *_b, sF32 _x, sF32 _y) {
   // called by sdvg_Vertex2f() in DRAW_MODE_LINES*
   if(-99999999.0f != draw_last_x)
   {
      sF32 dx = _x - draw_last_x;
      sF32 dy = _y - draw_last_y;
      sF32 d = sqrtf(dx*dx + dy*dy);
      draw_last_pattern += d;
      // // Dprintf("xxx draw_last_pattern=%f  dxy=(%f;%f) d=%f\n", draw_last_pattern, dx, dy, d);
   }
   draw_last_x = _x;
   draw_last_y = _y;

#ifdef SHADERVG_GL_VERTEX_ID
   Dstream_write_2f(_b, _x, _y);
   Dstream_write_f32(_b, draw_last_pattern);
#else
   for(sUI i = 0u; i < 6u; i++)
   {
      Dstream_write_i16(_b, (current_draw_vertex_write_index++ % 12u));
      Dstream_write_2f(_b, _x, _y);
      Dstream_write_f32(_b, draw_last_pattern);
   }
#endif // SHADERVG_GL_VERTEX_ID
   current_draw_lines_vertex_index += 1u;
   if(current_draw_lines_vertex_index >= 2u)
   {
      current_draw_lines_vertex_index = 0u;
      draw_last_x = -99999999.0f;
      draw_last_pattern = 0.0f;
   }
}
#endif // SHADERVG_USE_DEFAULT_LINE_14_2

void YAC_CALL sdvg_BufferRectTexUVFlat32(YAC_Buffer *_b, sF32 _x, sF32 _y, sF32 _w, sF32 _h, sF32 _ul, sF32 _vt, sF32 _ur, sF32 _vb) {
   Dstream_write_f32(_b, _ul);      Dstream_write_f32(_b, _vt);
   Dstream_write_f32(_b, _x);       Dstream_write_f32(_b, _y);

   Dstream_write_f32(_b, _ur);      Dstream_write_f32(_b, _vt);
   Dstream_write_f32(_b, _x + _w);  Dstream_write_f32(_b, _y);

   Dstream_write_f32(_b, _ur);      Dstream_write_f32(_b, _vb);
   Dstream_write_f32(_b, _x + _w);  Dstream_write_f32(_b, _y + _h);

   Dstream_write_f32(_b, _ul);      Dstream_write_f32(_b, _vt);
   Dstream_write_f32(_b, _x);       Dstream_write_f32(_b, _y);

   Dstream_write_f32(_b, _ur);      Dstream_write_f32(_b, _vb);
   Dstream_write_f32(_b, _x + _w);  Dstream_write_f32(_b, _y + _h);

   Dstream_write_f32(_b, _ul);      Dstream_write_f32(_b, _vb);
   Dstream_write_f32(_b, _x);       Dstream_write_f32(_b, _y + _h);
}

void YAC_CALL sdvg_WriteC32AsRGBA8(YAC_Buffer *_b, sUI _c32) {
   Dstream_write_i8(_b, (_c32 >> 16) & 255u );  // r
   Dstream_write_i8(_b, (_c32 >>  8) & 255u );  // g
   Dstream_write_i8(_b, (_c32      ) & 255u );  // b
   Dstream_write_i8(_b, (_c32 >> 24) & 255u );  // a
}

void YAC_CALL sdvg_BufferRectTexUVGouraud32(YAC_Buffer *_b,
                                            sF32 _x, sF32 _y,
                                            sF32 _w, sF32 _h,
                                            sF32 _ul, sF32 _vt, sF32 _ur, sF32 _vb,
                                            sUI _c32LT, sUI _c32RT, sUI _c32LB, sUI _c32RB
                                            ) {
   Dstream_write_2f(_b, _ul, _vt);
   sdvg_WriteC32AsRGBA8(_b, _c32LT);
   Dstream_write_2f(_b, _x,  _y);

   Dstream_write_2f(_b, _ur, _vt);
   sdvg_WriteC32AsRGBA8(_b, _c32RT);
   Dstream_write_2f(_b, _x + _w, _y);

   Dstream_write_2f(_b, _ur, _vb);
   sdvg_WriteC32AsRGBA8(_b, _c32RB);
   Dstream_write_2f(_b, _x + _w, _y + _h);

   Dstream_write_2f(_b, _ul, _vt);
   sdvg_WriteC32AsRGBA8(_b, _c32LT);
   Dstream_write_2f(_b, _x, _y);

   Dstream_write_2f(_b, _ur, _vb);
   sdvg_WriteC32AsRGBA8(_b, _c32RB);
   Dstream_write_2f(_b, _x + _w, _y + _h);

   Dstream_write_2f(_b, _ul, _vb);
   sdvg_WriteC32AsRGBA8(_b, _c32LB);
   Dstream_write_2f(_b, _x, _y + _h);
}

static void loc_RebindCurrentShape(void) {
   if(NULL != current_shape)
   {
      (void)current_shape->bindShader();
   }
}

void sdvg_int_BindShape(ShaderVG_Shape *_shape) {
   if(NULL != _shape)
   {
      (void)_shape->bindShader();
   }
   current_shape = _shape;
}

void sdvg_int_UnsetShapeIfBuiltIn(void) {
   // (note) do _not_ actually unbind it in GL
   if(NULL != current_shape && current_shape->b_builtin)
      current_shape = NULL;
}

static ShaderVG_Shape *loc_get_default_triangles_fill_flat_uniform_shape_32(void) {
   ShaderVG_Shape *shape;
   switch(sdvg_int_paint.mode)
   {
      default:
      case PAINT_SOLID:               shape = &triangles_fill_flat_uniform_32;                     break;
      case PAINT_LINEAR:              shape = &triangles_fill_flat_uniform_32_linear;              break;
      case PAINT_RADIAL:              shape = &triangles_fill_flat_uniform_32_radial;              break;
      case PAINT_CONIC:               shape = &triangles_fill_flat_uniform_32_conic;               break;
      case PAINT_PATTERN:             shape = &triangles_fill_flat_uniform_32_pattern;             break;
      case PAINT_PATTERN_ALPHA:       shape = &triangles_fill_flat_uniform_32_pattern_alpha;       break;
      case PAINT_PATTERN_DECAL:       shape = &triangles_fill_flat_uniform_32_pattern_decal;       break;
      case PAINT_PATTERN_DECAL_ALPHA: shape = &triangles_fill_flat_uniform_32_pattern_decal_alpha; break;
   }
   return shape;
}

static void loc_bind_default_triangles_fill_flat_uniform_shape_32(void) {
   ShaderVG_Shape *shape = loc_get_default_triangles_fill_flat_uniform_shape_32();
   sdvg_int_BindShape(shape);
}

static ShaderVG_Shape *loc_get_default_triangles_fill_flat_uniform_shape_14_2(void) {
   ShaderVG_Shape *shape;
   switch(sdvg_int_paint.mode)
   {
      default:
      case PAINT_SOLID:               shape = &triangles_fill_flat_uniform_14_2;                     break;
      case PAINT_LINEAR:              shape = &triangles_fill_flat_uniform_14_2_linear;              break;
      case PAINT_RADIAL:              shape = &triangles_fill_flat_uniform_14_2_radial;              break;
      case PAINT_CONIC:               shape = &triangles_fill_flat_uniform_14_2_conic;               break;
      case PAINT_PATTERN:             shape = &triangles_fill_flat_uniform_14_2_pattern;             break;
      case PAINT_PATTERN_ALPHA:       shape = &triangles_fill_flat_uniform_14_2_pattern_alpha;       break;
      case PAINT_PATTERN_DECAL:       shape = &triangles_fill_flat_uniform_14_2_pattern_decal;       break;
      case PAINT_PATTERN_DECAL_ALPHA: shape = &triangles_fill_flat_uniform_14_2_pattern_decal_alpha; break;
   }
   return shape;
}

static void loc_bind_default_triangles_fill_flat_uniform_shape_14_2(void) {
   ShaderVG_Shape *shape = loc_get_default_triangles_fill_flat_uniform_shape_14_2();
   sdvg_int_BindShape(shape);
}

static ShaderVG_Shape *loc_get_default_rect_fill_aa_shape_32(void) {
   ShaderVG_Shape *shape;
   switch(sdvg_int_paint.mode)
   {
      default:
      case PAINT_SOLID:               shape = &rect_fill_aa;                     break;
      case PAINT_LINEAR:              shape = &rect_fill_aa_linear;              break;
      case PAINT_RADIAL:              shape = &rect_fill_aa_radial;              break;
      case PAINT_CONIC:               shape = &rect_fill_aa_conic;               break;
      case PAINT_PATTERN:             shape = &rect_fill_aa_pattern;             break;
      case PAINT_PATTERN_ALPHA:       shape = &rect_fill_aa_pattern_alpha;       break;
      case PAINT_PATTERN_DECAL:       shape = &rect_fill_aa_pattern_decal;       break;
      case PAINT_PATTERN_DECAL_ALPHA: shape = &rect_fill_aa_pattern_decal_alpha; break;
   }
   return shape;
}

static ShaderVG_Shape *loc_get_default_rect_stroke_aa_shape_32(sBool *_bFillGA, sBool *_bStrokeGA) {
   ShaderVG_Shape *shape;
   switch(sdvg_int_paint.mode)
   {
      default:
      case PAINT_SOLID:               shape = &rect_stroke_aa;                     break;
      case PAINT_LINEAR:              shape = &rect_stroke_aa_linear;              break;
      case PAINT_RADIAL:              shape = &rect_stroke_aa_radial;              break;
      case PAINT_CONIC:               shape = &rect_stroke_aa_conic;               break;
      case PAINT_PATTERN:             shape = &rect_stroke_aa_pattern;             break;
      case PAINT_PATTERN_ALPHA:       shape = &rect_stroke_aa_pattern_alpha;       break;
      case PAINT_PATTERN_DECAL:       shape = &rect_stroke_aa_pattern_decal;       *_bFillGA = YAC_TRUE; *_bStrokeGA = YAC_FALSE; break;
      case PAINT_PATTERN_DECAL_ALPHA: shape = &rect_stroke_aa_pattern_decal_alpha; *_bFillGA = YAC_TRUE; *_bStrokeGA = YAC_FALSE; break;
   }
   return shape;
}

static ShaderVG_Shape *loc_get_default_roundrect_fill_aa_shape_32(void) {
   ShaderVG_Shape *shape;
   switch(sdvg_int_paint.mode)
   {
      default:
      case PAINT_SOLID:               shape = &roundrect_fill_aa;                     break;
      case PAINT_LINEAR:              shape = &roundrect_fill_aa_linear;              break;
      case PAINT_RADIAL:              shape = &roundrect_fill_aa_radial;              break;
      case PAINT_CONIC:               shape = &roundrect_fill_aa_conic;               break;
      case PAINT_PATTERN:             shape = &roundrect_fill_aa_pattern;             break;
      case PAINT_PATTERN_ALPHA:       shape = &roundrect_fill_aa_pattern_alpha;       break;
      case PAINT_PATTERN_DECAL:       shape = &roundrect_fill_aa_pattern_decal;       break;
      case PAINT_PATTERN_DECAL_ALPHA: shape = &roundrect_fill_aa_pattern_decal_alpha; break;
   }
   return shape;
}

static ShaderVG_Shape *loc_get_default_roundrect_stroke_aa_shape_32(sBool *_bFillGA, sBool *_bStrokeGA) {
   ShaderVG_Shape *shape;
   switch(sdvg_int_paint.mode)
   {
      default:
      case PAINT_SOLID:               shape = &roundrect_stroke_aa;                     break;
      case PAINT_LINEAR:              shape = &roundrect_stroke_aa_linear;              break;
      case PAINT_RADIAL:              shape = &roundrect_stroke_aa_radial;              break;
      case PAINT_CONIC:               shape = &roundrect_stroke_aa_conic;               break;
      case PAINT_PATTERN:             shape = &roundrect_stroke_aa_pattern;             break;
      case PAINT_PATTERN_ALPHA:       shape = &roundrect_stroke_aa_pattern_alpha;       break;
      case PAINT_PATTERN_DECAL:       shape = &roundrect_stroke_aa_pattern_decal;       *_bFillGA = YAC_TRUE; *_bStrokeGA = YAC_FALSE; break;
      case PAINT_PATTERN_DECAL_ALPHA: shape = &roundrect_stroke_aa_pattern_decal_alpha; *_bFillGA = YAC_TRUE; *_bStrokeGA = YAC_FALSE; break;
   }
   return shape;
}

static ShaderVG_Shape *loc_get_default_ellipse_fill_aa_shape_32(void) {
   ShaderVG_Shape *shape;
   switch(sdvg_int_paint.mode)
   {
      default:
      case PAINT_SOLID:               shape = &ellipse_fill_aa;                     break;
      case PAINT_LINEAR:              shape = &ellipse_fill_aa_linear;              break;
      case PAINT_RADIAL:              shape = &ellipse_fill_aa_radial;              break;
      case PAINT_CONIC:               shape = &ellipse_fill_aa_conic;               break;
      case PAINT_PATTERN:             shape = &ellipse_fill_aa_pattern;             break;
      case PAINT_PATTERN_ALPHA:       shape = &ellipse_fill_aa_pattern_alpha;       break;
      case PAINT_PATTERN_DECAL:       shape = &ellipse_fill_aa_pattern_decal;       break;
      case PAINT_PATTERN_DECAL_ALPHA: shape = &ellipse_fill_aa_pattern_decal_alpha; break;
   }
   return shape;
}

static ShaderVG_Shape *loc_get_default_ellipse_stroke_aa_shape_32(sBool *bFillGA, sBool *bStrokeGA) {
   ShaderVG_Shape *shape;
   switch(sdvg_int_paint.mode)
   {
      default:
      case PAINT_SOLID:               shape = &ellipse_stroke_aa;                     break;
      case PAINT_LINEAR:              shape = &ellipse_stroke_aa_linear;              break;
      case PAINT_RADIAL:              shape = &ellipse_stroke_aa_radial;              break;
      case PAINT_CONIC:               shape = &ellipse_stroke_aa_conic;               break;
      case PAINT_PATTERN:             shape = &ellipse_stroke_aa_pattern;             break;
      case PAINT_PATTERN_ALPHA:       shape = &ellipse_stroke_aa_pattern_alpha;       break;
      case PAINT_PATTERN_DECAL:       shape = &ellipse_stroke_aa_pattern_decal;       *bFillGA = YAC_TRUE; *bStrokeGA = YAC_FALSE; break;
      case PAINT_PATTERN_DECAL_ALPHA: shape = &ellipse_stroke_aa_pattern_decal_alpha; *bFillGA = YAC_TRUE; *bStrokeGA = YAC_FALSE; break;
   }
   return shape;
}

static ShaderVG_Shape *loc_get_default_line_strip_flat_aa_shape_32(void) {
   ShaderVG_Shape *shape;
   Dsdvg_debugprintfv("[trc] loc_get_default_line_strip_flat_aa_shape_32: paint.mode=%d\n", sdvg_int_paint.mode);
   switch(sdvg_int_paint.mode)
   {
      default:
      case PAINT_SOLID:               shape = &line_strip_flat_aa_32;                     break;
      case PAINT_LINEAR:              shape = &line_strip_flat_aa_32_linear;              break;
      case PAINT_RADIAL:              shape = &line_strip_flat_aa_32_radial;              break;
      case PAINT_CONIC:               shape = &line_strip_flat_aa_32_conic;               break;
      case PAINT_PATTERN:             shape = &line_strip_flat_aa_32_pattern;             break;
      case PAINT_PATTERN_ALPHA:       shape = &line_strip_flat_aa_32_pattern_alpha;       break;
      case PAINT_PATTERN_DECAL:       shape = &line_strip_flat_aa_32_pattern_decal;       break;
      case PAINT_PATTERN_DECAL_ALPHA: shape = &line_strip_flat_aa_32_pattern_decal_alpha; break;
   }
   return shape;
}

static ShaderVG_Shape *loc_get_default_line_strip_flat_aa_shape_14_2(void) {
   ShaderVG_Shape *shape;
   Dsdvg_debugprintfv("[trc] loc_get_default_line_strip_flat_aa_shape_14_2: paint.mode=%d\n", sdvg_int_paint.mode);
   switch(sdvg_int_paint.mode)
   {
      default:
      case PAINT_SOLID:               shape = &line_strip_flat_aa_14_2;                     break;
      case PAINT_LINEAR:              shape = &line_strip_flat_aa_14_2_linear;              break;
      case PAINT_RADIAL:              shape = &line_strip_flat_aa_14_2_radial;              break;
      case PAINT_CONIC:               shape = &line_strip_flat_aa_14_2_conic;               break;
      case PAINT_PATTERN:             shape = &line_strip_flat_aa_14_2_pattern;             break;
      case PAINT_PATTERN_ALPHA:       shape = &line_strip_flat_aa_14_2_pattern_alpha;       break;
      case PAINT_PATTERN_DECAL:       shape = &line_strip_flat_aa_14_2_pattern_decal;       break;
      case PAINT_PATTERN_DECAL_ALPHA: shape = &line_strip_flat_aa_14_2_pattern_decal_alpha; break;
   }
   return shape;
}

#ifdef SHADERVG_LINE_JOINTS
static ShaderVG_Shape *loc_get_default_line_strip_flat_bevel_aa_uniform_shape_32(void) {
   ShaderVG_Shape *shape;
   Dsdvg_debugprintfv("[trc] loc_get_default_line_strip_flat_bevel_aa_uniform_shape_32: paint.mode=%d\n", sdvg_int_paint.mode);
   switch(sdvg_int_paint.mode)
   {
      default:
      case PAINT_SOLID:               shape = &line_strip_flat_bevel_aa_32;                     break;
      case PAINT_LINEAR:              shape = &line_strip_flat_bevel_aa_32_linear;              break;
      case PAINT_RADIAL:              shape = &line_strip_flat_bevel_aa_32_radial;              break;
      case PAINT_CONIC:               shape = &line_strip_flat_bevel_aa_32_conic;               break;
      case PAINT_PATTERN:             shape = &line_strip_flat_bevel_aa_32_pattern;             break;
      case PAINT_PATTERN_ALPHA:       shape = &line_strip_flat_bevel_aa_32_pattern_alpha;       break;
      case PAINT_PATTERN_DECAL:       shape = &line_strip_flat_bevel_aa_32_pattern_decal;       break;
      case PAINT_PATTERN_DECAL_ALPHA: shape = &line_strip_flat_bevel_aa_32_pattern_decal_alpha; break;
   }
   return shape;
}
#else
static ShaderVG_Shape *loc_get_default_line_strip_flat_bevel_aa_uniform_shape_32(void) {
   return loc_get_default_line_strip_flat_aa_shape_32();
}
#endif // SHADERVG_LINE_JOINTS

#ifdef SHADERVG_LINE_JOINTS
static ShaderVG_Shape *loc_get_default_line_strip_flat_bevel_aa_uniform_shape_14_2(void) {
   ShaderVG_Shape *shape;
   Dsdvg_debugprintfv("[trc] loc_get_default_line_strip_flat_bevel_aa_uniform_shape_14_2: paint.mode=%d\n", sdvg_int_paint.mode);
   switch(sdvg_int_paint.mode)
   {
      default:
      case PAINT_SOLID:               shape = &line_strip_flat_bevel_aa_14_2;                     break;
      case PAINT_LINEAR:              shape = &line_strip_flat_bevel_aa_14_2_linear;              break;
      case PAINT_RADIAL:              shape = &line_strip_flat_bevel_aa_14_2_radial;              break;
      case PAINT_CONIC:               shape = &line_strip_flat_bevel_aa_14_2_conic;               break;
      case PAINT_PATTERN:             shape = &line_strip_flat_bevel_aa_14_2_pattern;             break;
      case PAINT_PATTERN_ALPHA:       shape = &line_strip_flat_bevel_aa_14_2_pattern_alpha;       break;
      case PAINT_PATTERN_DECAL:       shape = &line_strip_flat_bevel_aa_14_2_pattern_decal;       break;
      case PAINT_PATTERN_DECAL_ALPHA: shape = &line_strip_flat_bevel_aa_14_2_pattern_decal_alpha; break;
   }
   return shape;
}
#else
static ShaderVG_Shape *loc_get_default_line_strip_flat_bevel_aa_uniform_shape_14_2(void) {
   return loc_get_default_line_strip_flat_aa_shape_14_2();
}
#endif // SHADERVG_LINE_JOINTS

#ifdef SHADERVG_LINE_JOINTS
static ShaderVG_Shape *loc_get_default_line_strip_flat_miter_aa_uniform_shape_32(void) {
   ShaderVG_Shape *shape;
   Dsdvg_debugprintfv("[trc] loc_get_default_line_strip_flat_miter_aa_uniform_shape_32: paint.mode=%d\n", sdvg_int_paint.mode);
   switch(sdvg_int_paint.mode)
   {
      default:
      case PAINT_SOLID:               shape = &line_strip_flat_miter_aa_32;                     break;
      case PAINT_LINEAR:              shape = &line_strip_flat_miter_aa_32_linear;              break;
      case PAINT_RADIAL:              shape = &line_strip_flat_miter_aa_32_radial;              break;
      case PAINT_CONIC:               shape = &line_strip_flat_miter_aa_32_conic;               break;
      case PAINT_PATTERN:             shape = &line_strip_flat_miter_aa_32_pattern;             break;
      case PAINT_PATTERN_ALPHA:       shape = &line_strip_flat_miter_aa_32_pattern_alpha;       break;
      case PAINT_PATTERN_DECAL:       shape = &line_strip_flat_miter_aa_32_pattern_decal;       break;
      case PAINT_PATTERN_DECAL_ALPHA: shape = &line_strip_flat_miter_aa_32_pattern_decal_alpha; break;
   }
   return shape;
}
#else
#if 0
static ShaderVG_Shape *loc_get_default_line_strip_flat_miter_aa_uniform_shape_32(void) {
   return loc_get_default_line_strip_flat_aa_shape_32();
}
#endif
#endif // SHADERVG_LINE_JOINTS

#ifdef SHADERVG_LINE_JOINTS
static ShaderVG_Shape *loc_get_default_line_strip_flat_miter_aa_uniform_shape_14_2(void) {
   ShaderVG_Shape *shape;
   Dsdvg_debugprintfv("[trc] loc_get_default_line_strip_flat_miter_aa_uniform_shape_14_2: paint.mode=%d\n", sdvg_int_paint.mode);
   switch(sdvg_int_paint.mode)
   {
      default:
      case PAINT_SOLID:               shape = &line_strip_flat_miter_aa_14_2;                     break;
      case PAINT_LINEAR:              shape = &line_strip_flat_miter_aa_14_2_linear;              break;
      case PAINT_RADIAL:              shape = &line_strip_flat_miter_aa_14_2_radial;              break;
      case PAINT_CONIC:               shape = &line_strip_flat_miter_aa_14_2_conic;               break;
      case PAINT_PATTERN:             shape = &line_strip_flat_miter_aa_14_2_pattern;             break;
      case PAINT_PATTERN_ALPHA:       shape = &line_strip_flat_miter_aa_14_2_pattern_alpha;       break;
      case PAINT_PATTERN_DECAL:       shape = &line_strip_flat_miter_aa_14_2_pattern_decal;       break;
      case PAINT_PATTERN_DECAL_ALPHA: shape = &line_strip_flat_miter_aa_14_2_pattern_decal_alpha; break;
   }
   return shape;
}
#else
#if 0
static ShaderVG_Shape *loc_get_default_line_strip_flat_miter_aa_uniform_shape_14_2(void) {
   return loc_get_default_line_strip_flat_aa_shape_14_2();
}
#endif
#endif // SHADERVG_LINE_JOINTS

static ShaderVG_Shape *loc_get_default_points_round_aa_shape_32(sBool *_bFillGA, sBool *_bStrokeGA) {
   ShaderVG_Shape *shape;
   switch(sdvg_int_paint.mode)
   {
      default:
      case PAINT_SOLID:               shape = &points_round_aa_32;                     break;
      case PAINT_LINEAR:              shape = &points_round_aa_32_linear;              break;
      case PAINT_RADIAL:              shape = &points_round_aa_32_radial;              break;
      case PAINT_CONIC:               shape = &points_round_aa_32_conic;               break;
      case PAINT_PATTERN:             shape = &points_round_aa_32_pattern;             break;
      case PAINT_PATTERN_ALPHA:       shape = &points_round_aa_32_pattern_alpha;       break;
      case PAINT_PATTERN_DECAL:       shape = &points_round_aa_32_pattern_decal;       *_bFillGA = YAC_TRUE; *_bStrokeGA = YAC_FALSE; break;
      case PAINT_PATTERN_DECAL_ALPHA: shape = &points_round_aa_32_pattern_decal_alpha; *_bFillGA = YAC_TRUE; *_bStrokeGA = YAC_FALSE; break;
   }
   return shape;
}

static ShaderVG_Shape *loc_get_default_points_round_aa_shape_14_2(sBool *_bFillGA, sBool *_bStrokeGA) {
   ShaderVG_Shape *shape;
   switch(sdvg_int_paint.mode)
   {
      default:
      case PAINT_SOLID:               shape = &points_round_aa_14_2;                     break;
      case PAINT_LINEAR:              shape = &points_round_aa_14_2_linear;              break;
      case PAINT_RADIAL:              shape = &points_round_aa_14_2_radial;              break;
      case PAINT_CONIC:               shape = &points_round_aa_14_2_conic;               break;
      case PAINT_PATTERN:             shape = &points_round_aa_14_2_pattern;             break;
      case PAINT_PATTERN_ALPHA:       shape = &points_round_aa_14_2_pattern_alpha;       break;
      case PAINT_PATTERN_DECAL:       shape = &points_round_aa_14_2_pattern_decal;       *_bFillGA = YAC_TRUE; *_bStrokeGA = YAC_FALSE; break;
      case PAINT_PATTERN_DECAL_ALPHA: shape = &points_round_aa_14_2_pattern_decal_alpha; *_bFillGA = YAC_TRUE; *_bStrokeGA = YAC_FALSE; break;
   }
   return shape;
}

#if defined(SHADERVG_USE_POLYGON_SHADERS)
static ShaderVG_Shape *loc_get_default_polygon_fill_flat_shape_32(void) {
   ShaderVG_Shape *shape;
   switch(sdvg_int_paint.mode)
   {
      // (todo) implement all paints
      default:
      case PAINT_SOLID:               shape = &polygon_fill_flat_uniform_32;             break;
      case PAINT_LINEAR:              shape = &polygon_fill_flat_32_linear;              break;
      case PAINT_RADIAL:              shape = &polygon_fill_flat_32_radial;              break;
      case PAINT_CONIC:               shape = &polygon_fill_flat_32_conic;               break;
      case PAINT_PATTERN:             shape = &polygon_fill_flat_32_pattern;             break;
      case PAINT_PATTERN_ALPHA:       shape = &polygon_fill_flat_32_pattern_alpha;       break;
      case PAINT_PATTERN_DECAL:       shape = &polygon_fill_flat_32_pattern_decal;       break;
      case PAINT_PATTERN_DECAL_ALPHA: shape = &polygon_fill_flat_32_pattern_decal_alpha; break;
   }
   return shape;
}
#endif // defined(SHADERVG_USE_POLYGON_SHADERS)

#if defined(SHADERVG_USE_POLYGON_SHADERS) && !defined(SHADERVG_USE_DEFAULT_POLYGON_14_2)
static void loc_bind_default_polygon_fill_flat_shape_32(void) {
   ShaderVG_Shape *shape = loc_get_default_polygon_fill_flat_shape_32();
   sdvg_int_BindShape(shape);
}
#endif // defined(SHADERVG_USE_POLYGON_SHADERS) && !defined(SHADERVG_USE_DEFAULT_POLYGON_14_2)

#if defined(SHADERVG_USE_POLYGON_SHADERS)
static ShaderVG_Shape *loc_get_default_polygon_fill_flat_shape_14_2(void) {
   ShaderVG_Shape *shape;
   switch(sdvg_int_paint.mode)
   {
      // (todo) implement all paints
      default:
      case PAINT_SOLID:               shape = &polygon_fill_flat_uniform_14_2;             break;
      case PAINT_LINEAR:              shape = &polygon_fill_flat_14_2_linear;              break;
      case PAINT_RADIAL:              shape = &polygon_fill_flat_14_2_radial;              break;
      case PAINT_CONIC:               shape = &polygon_fill_flat_14_2_conic;               break;
      case PAINT_PATTERN:             shape = &polygon_fill_flat_14_2_pattern;             break;
      case PAINT_PATTERN_ALPHA:       shape = &polygon_fill_flat_14_2_pattern_alpha;       break;
      case PAINT_PATTERN_DECAL:       shape = &polygon_fill_flat_14_2_pattern_decal;       break;
      case PAINT_PATTERN_DECAL_ALPHA: shape = &polygon_fill_flat_14_2_pattern_decal_alpha; break;
   }
   return shape;
}
#endif // defined(SHADERVG_USE_POLYGON_SHADERS)

#if defined(SHADERVG_USE_POLYGON_SHADERS) && defined(SHADERVG_USE_DEFAULT_POLYGON_14_2)
static void loc_bind_default_polygon_fill_flat_shape_14_2(void) {
   ShaderVG_Shape *shape = loc_get_default_polygon_fill_flat_shape_14_2();
   sdvg_int_BindShape(shape);
}
#endif // defined(SHADERVG_USE_POLYGON_SHADERS) && defined(SHADERVG_USE_DEFAULT_POLYGON_14_2)


static sBool loc_UpdateShaderUniforms(sBool _bPolygon) {
   Dsdvg_tracecallv("[trc] sdvg:UpdateShaderUniforms: current_shape=%p bPolygon=%d\n", current_shape, _bPolygon);
#ifndef SHADERVG_USE_POLYGON_SHADERS
   (void)_bPolygon;
#endif // SHADERVG_USE_POLYGON_SHADERS
   if(NULL != current_shape)
   {
      sSI loc;

      Dsdvg_debugprintfvv("[trc] sdvg:UpdateShaderUniforms: fill=(%f; %f; %f; %f) global_a=%f\n", sdvg_int_color_fill.r, sdvg_int_color_fill.g, sdvg_int_color_fill.b, sdvg_int_color_fill.a, global_a);
      current_shape->lazyUpdateColorFill(&sdvg_int_color_fill_ga);

      Dsdvg_debugprintfvv("[trc] sdvg:UpdateShaderUniforms: stroke=(%f; %f; %f; %f) global_a=%f\n", sdvg_int_color_stroke.r, sdvg_int_color_stroke.g, sdvg_int_color_stroke.b, sdvg_int_color_stroke.a, global_a);
      current_shape->lazyUpdateColorStroke(&sdvg_int_color_stroke_ga);

      loc = current_shape->shape_u_global_alpha;
      if(loc >= 0)
      {
         Dsdvg_uniform_1f(loc, global_a);
      }

      loc = current_shape->shape_u_decal_alpha;
      if(loc >= 0)
      {
         Dsdvg_uniform_1f(loc, decal_alpha);
      }

#ifdef SHADERVG_DEBUG_FRAG
      loc = current_shape->shape_u_debug;
      if(loc >= 0)
      {
         Dsdvg_uniform_1f(loc, ellipse_fill_aa.b_debug ? 1.0f : 0.0f);
      }
#endif // SHADERVG_DEBUG_FRAG

      loc = current_shape->shape_u_sampler;
      if(loc >= 0)
      {
         Dsdvg_uniform_1i(loc, 0);
      }

      loc = current_shape->shape_u_tex_0;
      if(loc >= 0)
      {
         Dsdvg_uniform_1i(loc, 0);
      }

      loc = current_shape->shape_u_tex_1;
      if(loc >= 0)
      {
         Dsdvg_uniform_1i(loc, 1);
      }

      // (note) TrianglesTexUVFlat32AlphaSDF
      loc = current_shape->shape_u_a_min;
      if(loc >= 0)
      {
         Dsdvg_uniform_1f(loc, alpha_sdf_min);
      }

      loc = current_shape->shape_u_a_max;
      if(loc >= 0)
      {
         Dsdvg_uniform_1f(loc, alpha_sdf_max);
      }

      loc = current_shape->shape_u_a_maxmin_scale;
      if(loc >= 0)
      {
         Dsdvg_uniform_1f(loc, alpha_sdf_maxmin_scale);
      }

      loc = current_shape->shape_u_a_exp;
      if(loc >= 0)
      {
         Dsdvg_uniform_1f(loc, alpha_sdf_exp);
      }

      if(PAINT_SOLID != sdvg_int_paint.mode)
      {
#ifdef SHADERVG_USE_POLYGON_SHADERS
         const sBool bUnproject = _bPolygon && (PAINT_LINEAR != sdvg_int_paint.mode);
         if(loc_b_update_matrix_unproject) {
            loc_b_update_matrix_unproject = YAC_FALSE;
#ifdef SHADERVG_SCRIPT_API
            // (todo) implement me
#else
            minnie_matrix4f_invert(sdvg_int_mvp_matrix, sdvg_int_mvp_matrix_unproject);
#endif // SHADERVG_SCRIPT_API
         }
#else
         const sBool bUnproject = YAC_FALSE;
#endif // SHADERVG_USE_POLYGON_SHADERS
         current_shape->updatePaintUniforms(
#ifdef SHADERVG_USE_POLYGON_SHADERS
                                            _bPolygon,
#else
                                            YAC_FALSE/*bPolygon*/,
#endif // SHADERVG_USE_POLYGON_SHADERS
                                            _bPolygon ? sdvg_int_mvp_matrix : NULL,
                                            viewport_x, viewport_y, viewport_w, viewport_h,
                                            bUnproject ? sdvg_int_mvp_matrix_unproject : NULL
                                            );
      }

      current_shape->lazyUpdateTransform();

      // (todo) unmap / remap scratch ?
      return YAC_TRUE;
   }
   return YAC_FALSE;
}

#if !defined(SHADERVG_HW_NPOLYGONS) || !defined(GL_TES_npolygons)
static void loc_drawStencilPolygonEvenOdd(sUI _numVerts) {
   // (note) for use with sdvg_BeginFilledPolygon()
   // (note) shader is selected in loc_bind_default_triangles_fill_flat_uniform_shape_*() (or use custom shader)
   // (note) uniforms are set in loc_UpdateShaderUniforms()

   Dsdvg_handle_queued_attrib_enable_and_divisor();

   Dsdvg_stencil_poly_even_odd_pass1();
   Dsdvg_draw_triangle_fan_vbo(0, _numVerts);

   Dsdvg_stencil_poly_even_odd_pass2();
   Dsdvg_draw_triangle_fan_vbo(0, _numVerts);

   Dsdvg_stencil_poly_end();
}

static void loc_drawStencilPolygonNonZero(sUI _numVerts) {
   // (note) for use with sdvg_BeginFilledPolygon()
   // (note) shader is selected in loc_bind_default_triangles_fill_flat_uniform_shape_*() (or use custom shader)
   // (note) uniforms are set in loc_UpdateShaderUniforms()

   Dsdvg_handle_queued_attrib_enable_and_divisor();

   Dsdvg_stencil_poly_non_zero_pass1();
   Dsdvg_draw_triangle_fan_vbo(0, _numVerts);

   Dsdvg_stencil_poly_non_zero_pass2();
   Dsdvg_draw_triangle_fan_vbo(0, _numVerts);

   Dsdvg_stencil_poly_end();
}
#endif // !GL_TES_npolygons

#if defined(SHADERVG_HW_NPOLYGONS) && defined(GL_TES_npolygons)
static void loc_drawTESDaveNXPolygon(sUI _numVerts) {
   // (note) TES D/AVE NX GPU-specific n-polygon GL extension
   // (note) supports arbitrary n-polygons with self-intersections and even-odd / non-zero fill rules

   glPolygonFillTES(b_fillrule_nonzero ? GL_NON_ZERO_TES : GL_EVEN_ODD_TES);

#ifdef SHADERVG_HW_NPOLYGONS_AA
   if(b_aa)
      glEnable(GL_POLYGON_AA_TES);
   else
      glDisable(GL_POLYGON_AA_TES);
#endif // SHADERVG_HW_NPOLYGONS_AA

   Dsdvg_handle_queued_attrib_enable_and_divisor();
   glPolygonBeginTES();
   Dsdvg_draw_arrays_vbo(GL_POLYGON_TES, 0, _numVerts);
   glPolygonEndTES();

#ifdef SHADERVG_HW_NPOLYGONS_AA
   if(b_aa)
      glDisable(GL_POLYGON_AA_TES);
#endif // SHADERVG_HW_NPOLYGONS_AA
}
#endif // SHADERVG_HW_NPOLYGONS && GL_TES_npolygons

static void loc_DrawLineStripFlatAAVBOPaint(sUI _vboId,
                                            ShaderVG_Shape *_shape,
                                            sUI _byteOffset, sUI _numPoints,
                                            sBool _b14_2,
                                            sBool _bBevel,
                                            sBool _bMiter,
                                            sBool _bAA,
                                            sBool _bSkipLastLineJoint
                                            ) {
   const sF32 aaOff = _bAA ? Dsdvg_pixel_scl(stroke_w_aa_off) : 0.0f;

#ifndef SHADERVG_LINE_JOINTS
   _bBevel = YAC_FALSE;
   _bMiter = YAC_FALSE;
#endif // SHADERVG_LINE_JOINTS

   if(0u != _vboId)
      sdvg_BindVBO(_vboId);

    _shape->bindShader();

    _shape->lazyUpdateTransform();
    _shape->lazyUpdateColorFill(&sdvg_int_color_fill_ga);
    _shape->lazyUpdateColorStroke(&sdvg_int_color_stroke_ga);

   if(-1 != _shape->shape_u_decal_alpha)
   {
      Dsdvg_uniform_1f(_shape->shape_u_decal_alpha, decal_alpha);
   }

   Dsdvg_uniform_1f(_shape->shape_u_stroke_w, Dsdvg_pixel_scl(stroke_w * stroke_w_scale) + aaOff);

   Dsdvg_debugprintfv("[trc] sdvg:loc_DrawLineStripFlatAAVBOPaint: uni_stroke_w=%f stroke_w=%f stroke_w_scale=%f Dsdvg_pixel_scl=%f aaOff=%f\n", (Dsdvg_pixel_scl(stroke_w * stroke_w_scale) + aaOff), stroke_w, stroke_w_scale, Dsdvg_pixel_scl(1.0f), aaOff);
   Dsdvg_uniform_1f(_shape->shape_u_aa_range, _bAA ? Dsdvg_pixel_scl(aa_range) : SHADERVG_AA_RANGE_OFF);

#ifdef SHADERVG_DEBUG_FRAG
   if(-1 != _shape->shape_u_debug)
   {
      Dsdvg_uniform_1f(_shape->shape_u_debug, _shape->b_debug ? 1.0f : 0.0f);
   }
#endif // SHADERVG_DEBUG_FRAG

   _shape->updatePaintUniforms(YAC_FALSE/*bPolygon*/,
                               NULL/*mvpMatrix*/,
                               0u/*vpX*/, 0u/*vpY*/, 0u/*vpW*/, 0u/*vpH*/,
                               NULL/*mvpMatrixUnproject*/
                               );

   if(_b14_2)
   {
#ifdef SHADERVG_GL_VERTEX_ID
      Dsdvg_attrib_offset(_shape->shape_a_vertex,   2/*size*/, GL_SHORT, GL_FALSE/*normalize*/, 4/*stride*/, _byteOffset + 0);
      Dsdvg_attrib_offset(_shape->shape_a_vertex_n, 2/*size*/, GL_SHORT, GL_FALSE/*normalize*/, 4/*stride*/, _byteOffset + 4);
#ifdef SHADERVG_LINE_JOINTS
      if(_bBevel || _bMiter)
      {
         Dsdvg_attrib_offset(_shape->shape_a_vertex_nn, 2/*size*/, GL_SHORT, GL_FALSE/*normalize*/, 4/*stride*/, _byteOffset + 2*4);
      }
#endif // SHADERVG_LINE_JOINTS
#else
      Dsdvg_attrib_offset(_shape->shape_a_vertex_id, 1/*size*/, GL_UNSIGNED_SHORT, GL_FALSE/*normalize*/, 6/*stride*/, _byteOffset +  0);
      Dsdvg_attrib_offset(_shape->shape_a_vertex,    2/*size*/, GL_SHORT,          GL_FALSE/*normalize*/, 6/*stride*/, _byteOffset +  2);
      Dsdvg_attrib_offset(_shape->shape_a_vertex_n,  2/*size*/, GL_SHORT,          GL_FALSE/*normalize*/, 6/*stride*/, _byteOffset + 38);
#ifdef SHADERVG_LINE_JOINTS
      if(_bBevel || _bMiter)
      {
         Dsdvg_attrib_offset(_shape->shape_a_vertex_nn, 2/*size*/, GL_SHORT, GL_FALSE/*normalize*/, 4/*stride*/, _byteOffset + 2*36+2);
      }
#endif // SHADERVG_LINE_JOINTS
#endif // SHADERVG_GL_VERTEX_ID
   }
   else
   {
#ifdef SHADERVG_GL_VERTEX_ID
      Dsdvg_attrib_offset(_shape->shape_a_vertex,   2/*size*/, GL_FLOAT, GL_FALSE/*normalize*/, 8/*stride*/, _byteOffset + 0);
      Dsdvg_attrib_offset(_shape->shape_a_vertex_n, 2/*size*/, GL_FLOAT, GL_FALSE/*normalize*/, 8/*stride*/, _byteOffset + 8);
#ifdef SHADERVG_LINE_JOINTS
      if(_bBevel || _bMiter)
      {
         Dsdvg_attrib_offset(_shape->shape_a_vertex_nn, 2/*size*/, GL_FLOAT, GL_FALSE/*normalize*/, 8/*stride*/, _byteOffset + 2*8);
      }
#endif // SHADERVG_LINE_JOINTS
#else
      Dsdvg_attrib_offset(_shape->shape_a_vertex_id, 1/*size*/, GL_UNSIGNED_SHORT, GL_FALSE/*normalize*/, 10/*stride*/, _byteOffset +  0);
      Dsdvg_attrib_offset(_shape->shape_a_vertex,    2/*size*/, GL_FLOAT,          GL_FALSE/*normalize*/, 10/*stride*/, _byteOffset +  2);
      Dsdvg_attrib_offset(_shape->shape_a_vertex_n,  2/*size*/, GL_FLOAT,          GL_FALSE/*normalize*/, 10/*stride*/, _byteOffset + 62);
#ifdef SHADERVG_LINE_JOINTS
      if(_bBevel || _bMiter)
      {
         Dsdvg_attrib_offset(_shape->shape_a_vertex_nn, 2/*size*/, GL_FLOAT, GL_FALSE/*normalize*/, 10/*stride*/, _byteOffset + 2*60+2);
      }
#endif // SHADERVG_LINE_JOINTS
#endif // SHADERVG_GL_VERTEX_ID
   }

#ifdef SHADERVG_GL_VERTEX_ID
   Dsdvg_queue_attrib_enable(_shape->shape_a_vertex);
   Dsdvg_queue_attrib_enable(_shape->shape_a_vertex_n);

   Dsdvg_queue_attrib_enable(_shape->shape_a_vertex);
   Dsdvg_queue_attrib_enable(_shape->shape_a_vertex_n);

   Dsdvg_queue_attrib_divisor(_shape->shape_a_vertex, 1);
   Dsdvg_queue_attrib_divisor(_shape->shape_a_vertex_n, 1);

#ifdef SHADERVG_LINE_JOINTS
   if(_bBevel || _bMiter)
   {
      Dsdvg_queue_attrib_enable(_shape->shape_a_vertex_nn);
      Dsdvg_queue_attrib_divisor(_shape->shape_a_vertex_nn, 1);

      const sSI numInstances = (_numPoints - 2u);
      Dsdvg_uniform_1i(_shape->shape_u_last_instance, sSI(numInstances - sSI(_bSkipLastLineJoint)));

      Dsdvg_handle_queued_attrib_enable_and_divisor();

      if(_bBevel)
      {
#ifdef SHADERVG_BEVEL_UNIFORM_ARRAY
         if(-1 != _shape->shape_u_a_bevel && !_shape->b_shape_u_a_bevel_done)
         {
            _shape->b_shape_u_a_bevel_done = YAC_TRUE;
            _shape->updateBevelUniformArray();
         }
#endif // SHADERVG_BEVEL_UNIFORM_ARRAY

         Dsdvg_draw_triangles_instanced_vbo(9, numInstances);
      }
      else
      {
         Dsdvg_uniform_1f(_shape->shape_u_line_miter_limit, line_miter_limit);

         Dsdvg_draw_triangles_instanced_vbo(15, numInstances);
      }
   }
   else
#endif // SHADERVG_LINE_JOINTS
   {
      Dsdvg_handle_queued_attrib_enable_and_divisor();

      const sUI numInstances = (_numPoints - 1u);
      Dsdvg_draw_triangles_instanced_vbo(6, numInstances);
   }

   Dsdvg_queue_attrib_disable(_shape->shape_a_vertex_n);
   Dsdvg_queue_attrib_disable(_shape->shape_a_vertex);

   Dsdvg_queue_attrib_divisor_reset(_shape->shape_a_vertex);
   Dsdvg_queue_attrib_divisor_reset(_shape->shape_a_vertex_n);

#ifdef SHADERVG_LINE_JOINTS
   if(_bBevel || _bMiter)
   {
      Dsdvg_queue_attrib_disable(_shape->shape_a_vertex_nn);
      Dsdvg_queue_attrib_divisor_reset(_shape->shape_a_vertex_nn);
   }
#endif // SHADERVG_LINE_JOINTS
#else
   // GLES2 (possibly with GL_ARB_draw_instanced)
   Dsdvg_queue_attrib_enable(_shape->shape_a_vertex_id);
   Dsdvg_queue_attrib_enable(_shape->shape_a_vertex);
   Dsdvg_queue_attrib_enable(_shape->shape_a_vertex_n);

#ifdef SHADERVG_LINE_JOINTS
   if(_bBevel || _bMiter)
   {
      Dsdvg_queue_attrib_enable(_shape->shape_a_vertex_nn);

      const sSI numInstances = (_numPoints - 2u);
      Dsdvg_uniform_1i(_shape->shape_u_last_instance, sSI(numInstances - sSI(_bSkipLastLineJoint)));

      Dsdvg_handle_queued_attrib_enable_and_divisor();

      if(_bBevel)
      {
         Dsdvg_draw_triangles_instanced_vbo(9, numInstances);
      }
      else
      {
         Dsdvg_uniform_1f(_shape->shape_u_line_miter_limit, line_miter_limit);

         Dsdvg_draw_triangles_instanced_vbo(15, numInstances);
      }
   }
   else
#endif // SHADERVG_LINE_JOINTS
   {
      Dsdvg_handle_queued_attrib_enable_and_divisor();

#ifdef SHADERVG_LINE_JOINTS
      const sUI numInstances = (_numPoints - 1u);
#else
      const sUI numInstances = (_numPoints - (_bSkipLastLineJoint ? 2u : 1u));
#endif // SHADERVG_LINE_JOINTS
      Dsdvg_draw_triangles_vbo(0u, 6u * numInstances);
   }

   Dsdvg_queue_attrib_disable(_shape->shape_a_vertex_n);
   Dsdvg_queue_attrib_disable(_shape->shape_a_vertex);

#ifdef SHADERVG_LINE_JOINTS
   Dsdvg_queue_attrib_divisor_reset(_shape->shape_a_vertex);
   Dsdvg_queue_attrib_divisor_reset(_shape->shape_a_vertex_n);

   if(_bBevel || _bMiter)
   {
      Dsdvg_queue_attrib_disable(_shape->shape_a_vertex_nn);
      Dsdvg_queue_attrib_divisor_reset(_shape->shape_a_vertex_nn);
   }
#endif // SHADERVG_LINE_JOINTS
#endif // SHADERVG_GL_VERTEX_ID
}

void YAC_CALL sdvg_DrawTrianglesFillFlatUniformVBO32(sUI _vboId, sUI _byteOffset, sUI _numVerts) {
   //
   // VBO vertex format (8 bytes per vertex):
   //   +0 f32 x
   //   +4 f32 y
   //
   Dsdvg_tracecall("[trc] sdvg_DrawTrianglesFillFlatUniformVBO32: vboId=%u byteOffset=%u numVerts=%u\n", _vboId, _byteOffset, _numVerts);
   ShaderVG_Shape *shape =
      (NULL != current_shape)
      ? current_shape
      : loc_get_default_triangles_fill_flat_uniform_shape_32()
      ;
   shape->drawTrianglesFillFlatUniformVBO32Paint(_vboId,
                                                 _byteOffset,
                                                 _numVerts
                                                 );
}

void YAC_CALL sdvg_DrawTrianglesFillFlatUniformVBO14_2(sUI _vboId, sUI _byteOffset, sUI _numVerts) {
   //
   // VBO vertex format (4 bytes per vertex):
   //   +0 s14.2 x
   //   +2 s14.2 y
   //
   Dsdvg_tracecall("[trc] sdvg_DrawTrianglesFillFlatUniformVBO14_2: vboId=%u byteOffset=%u numVerts=%u\n", _vboId, _byteOffset, _numVerts);
   ShaderVG_Shape *shape =
      (NULL != current_shape)
      ? current_shape
      : loc_get_default_triangles_fill_flat_uniform_shape_14_2()
      ;
   shape->drawTrianglesFillFlatUniformVBO14_2Paint(_vboId,
                                                   _byteOffset,
                                                   _numVerts
                                                   );
}

void YAC_CALL sdvg_DrawTrianglesFillFlatVBO32(sUI _vboId, sUI _byteOffset, sUI _numVerts) {
   //
   // VBO vertex format (12 bytes per vertex):
   //   +0 u8  r
   //   +1 u8  g
   //   +2 u8  b
   //   +3 u8  a
   //   +4 f32 x
   //   +8 f32 y
   //
   Dsdvg_tracecall("[trc] sdvg_DrawTrianglesFillFlatVBO32: vboId=%u byteOffset=%u numVerts=%u\n", _vboId, _byteOffset, _numVerts);
   triangles_fill_flat_32.drawTrianglesFillFlatVBO32(_vboId,
                                                     _byteOffset,
                                                     _numVerts
                                                     );
}

void YAC_CALL sdvg_DrawTrianglesFillFlatVBO14_2(sUI _vboId, sUI _byteOffset, sUI _numVerts) {
   //
   // VBO vertex format (8 bytes per vertex):
   //   +0 u8    r
   //   +1 u8    g
   //   +2 u8    b
   //   +3 u8    a
   //   +4 s14.2 x
   //   +6 s14.2 y
   //
   Dsdvg_tracecall("[trc] sdvg_DrawTrianglesFillFlatVBO14_2: vboId=%u byteOffset=%u numVerts=%u\n", _vboId, _byteOffset, _numVerts);
   triangles_fill_flat_14_2.drawTrianglesFillFlatVBO14_2(_vboId,
                                                         _byteOffset,
                                                         _numVerts
                                                         );
}

void YAC_CALL sdvg_DrawTrianglesFillFlatModulateVBO32(sUI _vboId, sUI _byteOffset, sUI _numVerts) {
   //
   // VBO vertex format (12 bytes per vertex):
   //   +0 u8  r
   //   +1 u8  g
   //   +2 u8  b
   //   +3 u8  a
   //   +4 f32 x
   //   +8 f32 y
   //
   Dsdvg_tracecall("[trc] sdvg_DrawTrianglesFillFlatModulateVBO32: vboId=%u byteOffset=%u numVerts=%u\n", _vboId, _byteOffset, _numVerts);
   triangles_fill_flat_modulate_32.drawTrianglesFillFlatModulateVBO32(_vboId,
                                                                      _byteOffset,
                                                                      _numVerts
                                                                      );
}

void YAC_CALL sdvg_DrawTrianglesFillFlatModulateVBO14_2(sUI _vboId, sUI _byteOffset, sUI _numVerts) {
   //
   // VBO vertex format (8 bytes per vertex):
   //   +0 u8    r
   //   +1 u8    g
   //   +2 u8    b
   //   +3 u8    a
   //   +4 s14.2 x
   //   +6 s14.2 y
   //
   Dsdvg_tracecall("[trc] sdvg_DrawTrianglesFillFlatModulateVBO14_2: vboId=%u byteOffset=%u numVerts=%u\n", _vboId, _byteOffset, _numVerts);
   triangles_fill_flat_modulate_14_2.drawTrianglesFillFlatModulateVBO14_2(_vboId,
                                                                          _byteOffset,
                                                                          _numVerts
                                                                          );
}

void YAC_CALL sdvg_DrawTrianglesFillGouraudVBO32(sUI _vboId, sUI _byteOffset, sUI _numVerts) {
   // VBO vertex format (12 bytes per vertex):
   //   +0 u8  r
   //   +1 u8  g
   //   +2 u8  b
   //   +3 u8  a
   //   +4 f32 x
   //   +8 f32 y
   Dsdvg_tracecall("[trc] sdvg_DrawTrianglesFillGouraudVBO32: vboId=%u byteOffset=%u numVerts=%u\n", _vboId, _byteOffset, _numVerts);
   triangles_fill_gouraud_32.drawTrianglesFillGouraudVBO32(_vboId,
                                                           _byteOffset,
                                                           _numVerts
                                                           );
}

void YAC_CALL sdvg_DrawTrianglesFillGouraudVBO14_2(sUI _vboId, sUI _byteOffset, sUI _numVerts) {
   //
   // VBO vertex format (8 bytes per vertex):
   //   +0 u8    r
   //   +1 u8    g
   //   +2 u8    b
   //   +3 u8    a
   //   +4 s14.2 x
   //   +6 s14.2 y
   //
   Dsdvg_tracecall("[trc] sdvg_DrawTrianglesFillGouraudVBO14_2: vboId=%u byteOffset=%u numVerts=%u\n", _vboId, _byteOffset, _numVerts);
   triangles_fill_gouraud_14_2.drawTrianglesFillGouraudVBO14_2(_vboId,
                                                               _byteOffset,
                                                               _numVerts
                                                               );
}

void YAC_CALL sdvg_DrawTrianglesFillGouraudModulateVBO32(sUI _vboId, sUI _byteOffset, sUI _numVerts) {
   // VBO vertex format (12 bytes per vertex):
   //   +0 u8  r
   //   +1 u8  g
   //   +2 u8  b
   //   +3 u8  a
   //   +4 f32 x
   //   +8 f32 y
   Dsdvg_tracecall("[trc] sdvg_DrawTrianglesFillGouraudModulateVBO32: vboId=%u byteOffset=%u numVerts=%u\n", _vboId, _byteOffset, _numVerts);
   triangles_fill_gouraud_modulate_32.drawTrianglesFillGouraudModulateVBO32(_vboId,
                                                                            _byteOffset,
                                                                            _numVerts
                                                                            );
}

void YAC_CALL sdvg_DrawTrianglesFillGouraudModulateVBO14_2(sUI _vboId, sUI _byteOffset, sUI _numVerts) {
   // VBO vertex format (8 bytes per vertex):
   //   +0 u8    r
   //   +1 u8    g
   //   +2 u8    b
   //   +3 u8    a
   //   +4 s14.2 x
   //   +6 s14.2 y
   Dsdvg_tracecall("[trc] sdvg_DrawTrianglesFillGouraudModulateVBO14_2: vboId=%u byteOffset=%u numVerts=%u\n", _vboId, _byteOffset, _numVerts);
   triangles_fill_gouraud_modulate_14_2.drawTrianglesFillGouraudModulateVBO14_2(_vboId,
                                                                                _byteOffset,
                                                                                _numVerts
                                                                                );
}

void YAC_CALL sdvg_DrawTrianglesTexUVFlatVBO32(sUI _vboId, sUI _byteOffset, sUI _numVerts) {
   //
   // VBO vertex format (16 bytes per vertex):
   //     +0  f32 u
   //     +4  f32 v
   //     +8  f32 x
   //     +12 f32 y
   //
   Dsdvg_tracecall("[trc] sdvg_DrawTrianglesTexUVFlatVBO32: vboId=%u byteOffset=%u numVerts=%u\n", _vboId, _byteOffset, _numVerts);
   triangles_tex_uv_flat_32.drawTrianglesTexUVFlatVBO32(_vboId,
                                                        _byteOffset,
                                                        _numVerts
                                                        );
}

void YAC_CALL sdvg_DrawTrianglesTexUVFlatVBO14_2(sUI _vboId, sUI _byteOffset, sUI _numVerts) {
   //
   // VBO vertex format (12 bytes per vertex):
   //     +0  f32   u
   //     +4  f32   v
   //     +8  s14.2 x
   //     +10 s14.2 y
   //
   Dsdvg_tracecall("[trc] sdvg_DrawTrianglesTexUVFlatVBO14_2: vboId=%u byteOffset=%u numVerts=%u\n", _vboId, _byteOffset, _numVerts);
   triangles_tex_uv_flat_14_2.drawTrianglesTexUVFlatVBO14_2(_vboId,
                                                            _byteOffset,
                                                            _numVerts
                                                            );
}

void YAC_CALL sdvg_DrawTrianglesTexUVGouraudVBO32(sUI _vboId, sUI _byteOffset, sUI _numVerts) {
   //
   // VBO vertex format (20 bytes per vertex):
   //     +0  f32 u
   //     +4  f32 v
   //     +8  u8  r
   //     +9  u8  g
   //     +10 u8  b
   //     +11 u8  a
   //     +12 f32 x
   //     +16 f32 y
   //
   Dsdvg_tracecall("[trc] sdvg_DrawTrianglesTexUVGouraudVBO32: vboId=%u byteOffset=%u numVerts=%u\n", _vboId, _byteOffset, _numVerts);
   triangles_tex_uv_gouraud_32.drawTrianglesTexUVGouraudVBO32(_vboId,
                                                              _byteOffset,
                                                              _numVerts
                                                              );
}

void YAC_CALL sdvg_DrawTrianglesTexUVGouraudVBO14_2(sUI _vboId, sUI _byteOffset, sUI _numVerts) {
   //
   // VBO vertex format (16 bytes per vertex):
   //     +0  f32   u
   //     +4  f32   v
   //     +8  u8    r
   //     +9  u8    g
   //     +10 u8    b
   //     +11 u8    a
   //     +12 s14.2 x
   //     +14 s14.2 y
   //
   Dsdvg_tracecall("[trc] sdvg_DrawTrianglesTexUVGouraudVBO14_2: vboId=%u byteOffset=%u numVerts=%u\n", _vboId, _byteOffset, _numVerts);
   triangles_tex_uv_gouraud_14_2.drawTrianglesTexUVGouraudVBO14_2(_vboId,
                                                                  _byteOffset,
                                                                  _numVerts
                                                                  );
}

void YAC_CALL sdvg_DrawTrianglesTexUVFlatDecalVBO32(sUI _vboId, sUI _byteOffset, sUI _numVerts) {
   //
   // VBO vertex format (16 bytes per vertex):
   //     +0  f32 u
   //     +4  f32 v
   //     +8  f32 x
   //     +12 f32 y
   //
   Dsdvg_tracecall("[trc] sdvg_DrawTrianglesTexUVFlatDecalVBO32: vboId=%u byteOffset=%u numVerts=%u\n", _vboId, _byteOffset, _numVerts);
   triangles_tex_uv_flat_decal_32.drawTrianglesTexUVFlatDecalVBO32(_vboId,
                                                                   _byteOffset,
                                                                   _numVerts,
                                                                   decal_alpha
                                                                   );
}

void YAC_CALL sdvg_DrawTrianglesTexUVFlatDecalVBO14_2(sUI _vboId, sUI _byteOffset, sUI _numVerts) {
   //
   // VBO vertex format (12 bytes per vertex):
   //     +0  f32   u
   //     +4  f32   v
   //     +8  s14.2 x
   //     +10 s14.2 y
   //
   Dsdvg_tracecall("[trc] sdvg_DrawTrianglesTexUVFlatDecalVBO14_2: vboId=%u byteOffset=%u numVerts=%u\n", _vboId, _byteOffset, _numVerts);
   triangles_tex_uv_flat_decal_14_2.drawTrianglesTexUVFlatDecalVBO14_2(_vboId,
                                                                       _byteOffset,
                                                                       _numVerts,
                                                                       decal_alpha
                                                                       );
}

void YAC_CALL sdvg_DrawTrianglesTexUVGouraudDecalVBO32(sUI _vboId, sUI _byteOffset, sUI _numVerts) {
   //
   // VBO vertex format (20 bytes per vertex):
   //     +0  f32 u
   //     +4  f32 v
   //     +8  u8  r
   //     +9  u8  g
   //     +10 u8  b
   //     +11 u8  a
   //     +12 f32 x
   //     +16 f32 y
   //
   Dsdvg_tracecall("[trc] sdvg_DrawTrianglesTexUVGouraudDecalVBO32: vboId=%u byteOffset=%u numVerts=%u\n", _vboId, _byteOffset, _numVerts);
   triangles_tex_uv_gouraud_decal_32.drawTrianglesTexUVGouraudDecalVBO32(_vboId,
                                                                         _byteOffset,
                                                                         _numVerts,
                                                                         decal_alpha
                                                                         );
}

void YAC_CALL sdvg_DrawTrianglesTexUVGouraudDecalVBO14_2(sUI _vboId, sUI _byteOffset, sUI _numVerts) {
   //
   // VBO vertex format (16 bytes per vertex):
   //     +0  f32   u
   //     +4  f32   v
   //     +8  u8    r
   //     +9  u8    g
   //     +10 u8    b
   //     +11 u8    a
   //     +12 s14.2 x
   //     +14 s14.2 y
   //
   Dsdvg_tracecall("[trc] sdvg_DrawTrianglesTexUVGouraudDecalVBO14_2: vboId=%u byteOffset=%u numVerts=%u\n", _vboId, _byteOffset, _numVerts);
   triangles_tex_uv_gouraud_decal_14_2.drawTrianglesTexUVGouraudDecalVBO14_2(_vboId,
                                                                             _byteOffset,
                                                                             _numVerts,
                                                                             decal_alpha
                                                                             );
}

void YAC_CALL sdvg_DrawTrianglesTexUVFlatVBO32Alpha(sUI _vboId, sUI _byteOffset, sUI _numVerts) {
   //
   // VBO vertex format (16 bytes per vertex):
   //     +0  f32 u
   //     +4  f32 v
   //     +8  f32 x
   //     +12 f32 y
   //
   Dsdvg_tracecall("[trc] sdvg_DrawTrianglesTexUVFlatVBO32Alpha: vboId=%u byteOffset=%u numVerts=%u\n", _vboId, _byteOffset, _numVerts);
   triangles_tex_uv_flat_32_alpha.drawTrianglesTexUVFlatVBO32Alpha(_vboId,
                                                                   _byteOffset,
                                                                   _numVerts
                                                                   );
}

void YAC_CALL sdvg_DrawTrianglesTexUVFlatVBO14_2Alpha(sUI _vboId, sUI _byteOffset, sUI _numVerts) {
   //
   // VBO vertex format (12 bytes per vertex):
   //     +0  f32   u
   //     +4  f32   v
   //     +8  s14.2 x
   //     +10 s14.2 y
   //
   Dsdvg_tracecall("[trc] sdvg_DrawTrianglesTexUVFlatVBO14_2Alpha: vboId=%u byteOffset=%u numVerts=%u\n", _vboId, _byteOffset, _numVerts);
   triangles_tex_uv_flat_14_2_alpha.drawTrianglesTexUVFlatVBO14_2Alpha(_vboId,
                                                                       _byteOffset,
                                                                       _numVerts
                                                                       );
}

void YAC_CALL sdvg_DrawTrianglesTexUVGouraudVBO32Alpha(sUI _vboId, sUI _byteOffset, sUI _numVerts) {
   //
   // VBO vertex format (20 bytes per vertex):
   //     +0  f32 u
   //     +4  f32 v
   //     +8  u8  r
   //     +9  u8  g
   //     +10 u8  b
   //     +11 u8  a
   //     +12 f32 x
   //     +16 f32 y
   //
   Dsdvg_tracecall("[trc] sdvg_DrawTrianglesTexUVGouraudVBO32Alpha: vboId=%u byteOffset=%u numVerts=%u\n", _vboId, _byteOffset, _numVerts);
   triangles_tex_uv_gouraud_32_alpha.drawTrianglesTexUVGouraudVBO32Alpha(_vboId,
                                                                         _byteOffset,
                                                                         _numVerts
                                                                         );
}

void YAC_CALL sdvg_DrawTrianglesTexUVGouraudVBO14_2Alpha(sUI _vboId, sUI _byteOffset, sUI _numVerts) {
   //
   // VBO vertex format (16 bytes per vertex):
   //     +0  f32   u
   //     +4  f32   v
   //     +8  u8    r
   //     +9  u8    g
   //     +10 u8    b
   //     +11 u8    a
   //     +12 s14.2 x
   //     +14 s14.2 y
   //
   Dsdvg_tracecall("[trc] sdvg_DrawTrianglesTexUVGouraudVBO14_2Alpha: vboId=%u byteOffset=%u numVerts=%u\n", _vboId, _byteOffset, _numVerts);
   triangles_tex_uv_gouraud_14_2_alpha.drawTrianglesTexUVGouraudVBO14_2Alpha(_vboId,
                                                                             _byteOffset,
                                                                             _numVerts
                                                                             );
}

void YAC_CALL sdvg_DrawTrianglesTexUVFlatDecalVBO32Alpha(sUI _vboId, sUI _byteOffset, sUI _numVerts) {
   //
   // VBO vertex format (16 bytes per vertex):
   //     +0  f32 u
   //     +4  f32 v
   //     +8  f32 x
   //     +12 f32 y
   //
   Dsdvg_tracecall("[trc] sdvg_DrawTrianglesTexUVFlatDecalVBO32Alpha: vboId=%u byteOffset=%u numVerts=%u\n", _vboId, _byteOffset, _numVerts);
   triangles_tex_uv_flat_decal_32_alpha.drawTrianglesTexUVFlatDecalVBO32Alpha(_vboId,
                                                                              _byteOffset,
                                                                              _numVerts,
                                                                              decal_alpha
                                                                              );
}

void YAC_CALL sdvg_DrawTrianglesTexUVFlatDecalVBO14_2Alpha(sUI _vboId, sUI _byteOffset, sUI _numVerts) {
   //
   // VBO vertex format (12 bytes per vertex):
   //     +0  f32   u
   //     +4  f32   v
   //     +8  s14.2 x
   //     +12 s14.2 y
   //
   Dsdvg_tracecall("[trc] sdvg_DrawTrianglesTexUVFlatDecalVBO14_2Alpha: vboId=%u byteOffset=%u numVerts=%u\n", _vboId, _byteOffset, _numVerts);
   triangles_tex_uv_flat_decal_14_2_alpha.drawTrianglesTexUVFlatDecalVBO14_2Alpha(_vboId,
                                                                                  _byteOffset,
                                                                                  _numVerts,
                                                                                  decal_alpha
                                                                                  );
}

void YAC_CALL sdvg_DrawTrianglesTexUVGouraudDecalVBO32Alpha(sUI _vboId, sUI _byteOffset, sUI _numVerts) {
   //
   // VBO vertex format (20 bytes per vertex):
   //     +0  f32 u
   //     +4  f32 v
   //     +8  u8  r
   //     +9  u8  g
   //     +10 u8  b
   //     +11 u8  a
   //     +12 f32 x
   //     +16 f32 y
   //
   Dsdvg_tracecall("[trc] sdvg_DrawTrianglesTexUVGouraudDecalVBO32Alpha: vboId=%u byteOffset=%u numVerts=%u\n", _vboId, _byteOffset, _numVerts);
   triangles_tex_uv_gouraud_decal_32_alpha.drawTrianglesTexUVGouraudDecalVBO32Alpha(_vboId,
                                                                                    _byteOffset,
                                                                                    _numVerts,
                                                                                    decal_alpha
                                                                                    );
}

void YAC_CALL sdvg_DrawTrianglesTexUVGouraudDecalVBO14_2Alpha(sUI _vboId, sUI _byteOffset, sUI _numVerts) {
   //
   // VBO vertex format (16 bytes per vertex):
   //     +0  f32   u
   //     +4  f32   v
   //     +8  u8    r
   //     +9  u8    g
   //     +10 u8    b
   //     +11 u8    a
   //     +12 s14.2 x
   //     +14 s14.2 y
   //
   Dsdvg_tracecall("[trc] sdvg_DrawTrianglesTexUVGouraudDecalVBO14_2Alpha: vboId=%u byteOffset=%u numVerts=%u\n", _vboId, _byteOffset, _numVerts);
   triangles_tex_uv_gouraud_decal_14_2_alpha.drawTrianglesTexUVGouraudDecalVBO14_2Alpha(_vboId,
                                                                                        _byteOffset,
                                                                                        _numVerts,
                                                                                        decal_alpha
                                                                                        );
}

void YAC_CALL sdvg_DrawTrianglesTexUVFlatVBO32AlphaSDF(sUI _vboId, sUI _byteOffset, sUI _numVerts) {
   //
   // VBO vertex format (16 bytes per vertex):
   //     +0  f32 u
   //     +4  f32 v
   //     +8  f32 x
   //     +12 f32 y
   //
   Dsdvg_tracecall("[trc] sdvg_DrawTrianglesTexUVFlatVBO32AlphaSDF: vboId=%u byteOffset=%u numVerts=%u\n", _vboId, _byteOffset, _numVerts);
   triangles_tex_uv_flat_32_alpha_sdf.drawTrianglesTexUVFlatVBO32AlphaSDF(_vboId,
                                                                          _byteOffset,
                                                                          _numVerts,
                                                                          alpha_sdf_min,
                                                                          alpha_sdf_max,
                                                                          alpha_sdf_maxmin_scale,
                                                                          alpha_sdf_exp
                                                                          );
}

void YAC_CALL sdvg_DrawTrianglesTexUVFlatVBO14_2AlphaSDF(sUI _vboId, sUI _byteOffset, sUI _numVerts) {
   //
   // VBO vertex format (12 bytes per vertex):
   //     +0  f32   u
   //     +4  f32   v
   //     +8  s14.2 x
   //     +10 s14.2 y
   //
   Dsdvg_tracecall("[trc] sdvg_DrawTrianglesTexUVFlatVBO14_2AlphaSDF: vboId=%u byteOffset=%u numVerts=%u\n", _vboId, _byteOffset, _numVerts);
   triangles_tex_uv_flat_14_2_alpha_sdf.drawTrianglesTexUVFlatVBO14_2AlphaSDF(_vboId,
                                                                              _byteOffset,
                                                                              _numVerts,
                                                                              alpha_sdf_min,
                                                                              alpha_sdf_max,
                                                                              alpha_sdf_maxmin_scale,
                                                                              alpha_sdf_exp
                                                                              );
}

void YAC_CALL sdvg_DrawTrianglesFillFlatEdgeAAVBO32(sUI _vboId, sUI _byteOffset, sUI _numVerts) {
   //
   // VBO vertex format (26 bytes per vertex):
   //     0 f32 x
   //     4 f32 y
   //     8 u8  edge_bc
   //     9 u8  edge_ca
   //    10 u8  edge_ab
   //    11 u8  __pad1
   //    12 f32 scale_s
   //    16 f32 scale_t
   //    20 f32 scale_u
   //    24 u8  barycentric_s
   //    25 u8  barycentric_t
   //
   Dsdvg_tracecall("[trc] sdvg_DrawTrianglesFillFlatEdgeAAVBO32: vboId=%u byteOffset=%u numVerts=%u\n", _vboId, _byteOffset, _numVerts);
   triangles_fill_flat_edgeaa_32.drawTrianglesFillFlatEdgeAAVBO32(_vboId,
                                                                  _byteOffset,
                                                                  _numVerts,
                                                                  b_aa
                                                                  );
}

void YAC_CALL sdvg_DrawTrianglesFillFlatEdgeAAVBO14_2(sUI _vboId, sUI _byteOffset, sUI _numVerts) {
   //
   // VBO vertex format (22 bytes per vertex):
   //     0 s14.2 x
   //     2 s14.2 y
   //     4 u8    edge_bc
   //     5 u8    edge_ca
   //     6 u8    edge_ab
   //     7 u8    __pad1
   //     8 f32   scale_s
   //    12 f32   scale_t
   //    16 f32   scale_u
   //    20 u8    barycentric_s
   //    21 u8    barycentric_t
   //
   Dsdvg_tracecall("[trc] sdvg_DrawTrianglesFillFlatEdgeAAVBO14_2: vboId=%u byteOffset=%u numVerts=%u\n", _vboId, _byteOffset, _numVerts);
   triangles_fill_flat_edgeaa_14_2.drawTrianglesFillFlatEdgeAAVBO14_2(_vboId,
                                                                      _byteOffset,
                                                                      _numVerts,
                                                                      b_aa
                                                                      );
}

void YAC_CALL sdvg_DrawTrianglesFillGouraudEdgeAAVBO32(sUI _vboId, sUI _byteOffset, sUI _numVerts) {
   //
   // VBO vertex format (30 bytes per vertex):
   //     0 f32 x
   //     4 f32 y
   //     8 u8  r
   //     9 u8  g
   //    10 u8  b
   //    11 u8  a
   //    12 u8  edge_bc
   //    13 u8  edge_ca
   //    14 u8  edge_ab
   //    15 u8  __pad1
   //    16 f32 scale_s
   //    20 f32 scale_t
   //    24 f32 scale_u
   //    28 u8  barycentric_s
   //    29 u8  barycentric_t
   //
   Dsdvg_tracecall("[trc] sdvg_DrawTrianglesFillGouraudEdgeAAVBO32: vboId=%u byteOffset=%u numVerts=%u\n", _vboId, _byteOffset, _numVerts);
   triangles_fill_gouraud_edgeaa_32.drawTrianglesFillGouraudEdgeAAVBO32(_vboId,
                                                                        _byteOffset,
                                                                        _numVerts,
                                                                        b_aa,
                                                                        global_a
                                                                        );
}

void YAC_CALL sdvg_DrawTrianglesFillGouraudEdgeAAVBO14_2(sUI _vboId, sUI _byteOffset, sUI _numVerts) {
   //
   // VBO vertex format (26 bytes per vertex):
   //     0 f32 x
   //     2 f32 y
   //     4 u8  r
   //     5 u8  g
   //     6 u8  b
   //     7 u8  a
   //     8 u8  edge_bc
   //     9 u8  edge_ca
   //    10 u8  edge_ab
   //    11 u8  __pad1
   //    12 f32 scale_s
   //    16 f32 scale_t
   //    20 f32 scale_u
   //    24 u8  barycentric_s
   //    25 u8  barycentric_t
   //
   Dsdvg_tracecall("[trc] sdvg_DrawTrianglesFillGouraudEdgeAAVBO14_2: vboId=%u byteOffset=%u numVerts=%u\n", _vboId, _byteOffset, _numVerts);
   triangles_fill_gouraud_edgeaa_14_2.drawTrianglesFillGouraudEdgeAAVBO14_2(_vboId,
                                                                            _byteOffset,
                                                                            _numVerts,
                                                                            b_aa,
                                                                            global_a
                                                                            );
}

void YAC_CALL sdvg_DrawPolygonFillFlatUniformVBO32(sUI _vboId, sUI _byteOffset, sUI _numVerts) {
   //
   // VBO vertex format (8 bytes per vertex):
   //   +0 f32 x
   //   +4 f32 y
   //
   // (note) SHADERVG_STENCIL_POLYGONS: stencil buffer must initially be cleared to 0
   //
   Dsdvg_tracecall("[trc] sdvg_DrawPolygonFillFlatUniformVBO32: vboId=%u byteOffset=%u numVerts=%u\n", _vboId, _byteOffset, _numVerts);
#if defined(SHADERVG_HW_NPOLYGONS) && defined(GL_TES_npolygons)
   polygon_fill_flat_uniform_32.drawPolygonFillFlatUniformVBO32(_vboId,
                                                                _byteOffset,
                                                                _numVerts,
                                                                b_fillrule_nonzero/*bNonZero*/
                                                                );
#else
   triangles_fill_flat_uniform_32.drawPolygonFillFlatUniformVBO32(_vboId,
                                                                  _byteOffset,
                                                                  _numVerts,
                                                                  b_fillrule_nonzero/*bNonZero*/
                                                                  );
#endif
}

void YAC_CALL sdvg_DrawPolygonFillFlatUniformVBO14_2(sUI _vboId, sUI _byteOffset, sUI _numVerts) {
   //
   // VBO vertex format (4 bytes per vertex):
   //   +0 s14.2 x
   //   +2 s14.2 y
   //
   // (note) SHADERVG_STENCIL_POLYGONS: stencil buffer must initially be cleared to 0
   //
   Dsdvg_tracecall("[trc] sdvg_DrawPolygonFillFlatUniformVBO14_2: vboId=%u byteOffset=%u numVerts=%u\n", _vboId, _byteOffset, _numVerts);
#if defined(SHADERVG_HW_NPOLYGONS) && defined(GL_TES_npolygons)
   polygon_fill_flat_uniform_14_2.drawPolygonFillFlatUniformVBO14_2(_vboId,
                                                                    _byteOffset,
                                                                    _numVerts,
                                                                    b_fillrule_nonzero/*bNonZero*/
                                                                    );
#else
   triangles_fill_flat_uniform_14_2.drawPolygonFillFlatUniformVBO14_2(_vboId,
                                                                      _byteOffset,
                                                                      _numVerts,
                                                                      b_fillrule_nonzero/*bNonZero*/
                                                                      );
#endif
}

void YAC_CALL sdvg_DrawPolygonFillFlatUniformAAVBO32(sUI _vboId, sUI _byteOffset, sUI _numVerts) {
   //
   // VBO vertex format (8 bytes per vertex):
   //   +0 f32 x
   //   +4 f32 y
   //
   // (note) AA outlines won't work with non-solid paints
   // (note) SHADERVG_STENCIL_POLYGONS: stencil buffer must initially be cleared to 0
   //
   Dsdvg_tracecall("[trc] sdvg_DrawPolygonFillFlatUniformAAVBO32: vboId=%u byteOffset=%u numVerts=%u\n", _vboId, _byteOffset, _numVerts);
   if(_numVerts >= (3u + 2u))
   {
      // Draw interior
      sdvg_BindVBO(_vboId);

      ShaderVG_Shape *oldShape = current_shape;
#if defined(SHADERVG_USE_POLYGON_SHADERS)
      current_shape = loc_get_default_polygon_fill_flat_shape_32();
#else
      current_shape = loc_get_default_triangles_fill_flat_uniform_shape_32();
#endif
      sSI a = current_shape->bindShaderAndReturnVertexAttrib();
      if(loc_UpdateShaderUniforms(YAC_TRUE/*bPolygon*/))
      {
         Dsdvg_attrib_offset(a, 2/*size*/, GL_FLOAT, GL_FALSE/*normalize*/, 8, _byteOffset);
         Dsdvg_queue_attrib_enable(a);

#if defined(SHADERVG_HW_NPOLYGONS) && defined(GL_TES_npolygons)
         loc_drawTESDaveNXPolygon(_numVerts - 1u);
#elif defined(SHADERVG_STENCIL_POLYGONS)
         if(b_fillrule_nonzero)
            loc_drawStencilPolygonNonZero(_numVerts - 1u);
         else
            loc_drawStencilPolygonEvenOdd(_numVerts - 1u);
#else
#error SHADERVG_STENCIL_POLYGONS is not enabled and GL_TES_npolygons is not available
#endif // SHADERVG_HW_NPOLYGONS && GL_TES_npolygons

         Dsdvg_queue_attrib_disable(a);
      }
      current_shape = oldShape;

#if defined(SHADERVG_POLYGON_AA_OUTLINES) && defined(SHADERVG_GL_VERTEX_ID)
      // Draw AA outline
      const sF32 oldStrokeW = stroke_w;
      const sF32 oldStrokeWScale = stroke_w_scale;
      stroke_w_scale = 1.0f;
      ShaderVG_Shape *shape = loc_get_default_line_strip_flat_aa_shape_32();
      stroke_w = SHADERVG_POLYGON_AA_STROKE_W;
      loc_DrawLineStripFlatAAVBOPaint(0u/*vboId*/,
                                      shape,
                                      _byteOffset,
                                      _numVerts,
                                      YAC_FALSE/*b14_2*/,
                                      YAC_TRUE/*bBevel*/,
                                      YAC_FALSE/*bMiter*/,
                                      b_aa/*bAA*/,
                                      YAC_FALSE/*bSkipLastLineJoint*/
                                      );
      stroke_w = oldStrokeW;
      stroke_w_scale = oldStrokeWScale;
#endif // SHADERVG_POLYGON_AA_OUTLINES && SHADERVG_GL_VERTEX_ID

      loc_RebindCurrentShape();
   }
}

void YAC_CALL sdvg_DrawPolygonFillFlatUniformAAVBO14_2(sUI _vboId, sUI _byteOffset, sUI _numVerts) {
   //
   // VBO vertex format (4 bytes per vertex):
   //   +0 s14.2 x
   //   +4 s14.2 y
   //
   // (note) AA outlines won't work with non-solid paints
   // (note) SHADERVG_STENCIL_POLYGONS: stencil buffer must initially be cleared to 0
   //
   Dsdvg_tracecall("[trc] sdvg_DrawPolygonFillFlatUniformAAVBO14_2: stroke_w_scale=%f Dsdvg_pixel_scl=%f\n", stroke_w_scale, Dsdvg_pixel_scl(1.0f));
   // Draw interior
   if(_numVerts >= (3u + 2u))
   {
      sdvg_BindVBO(_vboId);
      ShaderVG_Shape *oldShape = current_shape;
#if defined(SHADERVG_USE_POLYGON_SHADERS)
      current_shape = loc_get_default_polygon_fill_flat_shape_14_2();
#else
      current_shape = loc_get_default_triangles_fill_flat_uniform_shape_14_2();
#endif
      sSI a = current_shape->bindShaderAndReturnVertexAttrib();
      if(loc_UpdateShaderUniforms(YAC_TRUE/*bPolygon*/))
      {
         Dsdvg_attrib_offset(a, 2/*size*/, GL_SHORT, GL_FALSE/*normalize*/, 4, _byteOffset);
         Dsdvg_queue_attrib_enable(a);

#if defined(SHADERVG_HW_NPOLYGONS) && defined(GL_TES_npolygons)
         loc_drawTESDaveNXPolygon(_numVerts - 1u);
#elif defined(SHADERVG_STENCIL_POLYGONS)
         // // Dprintf("xxx call loc_drawStencilPolygon*(numVerts=%u)\n", (_numVerts - 1u));
         if(b_fillrule_nonzero)
            loc_drawStencilPolygonNonZero(_numVerts - 1u);
         else
            loc_drawStencilPolygonEvenOdd(_numVerts - 1u);
#else
#error SHADERVG_STENCIL_POLYGONS is not enabled and GL_TES_npolygons is not available
#endif // SHADERVG_HW_NPOLYGONS && GL_TES_npolygons

         Dsdvg_queue_attrib_disable(a);
      }
      current_shape = oldShape;

#if defined(SHADERVG_POLYGON_AA_OUTLINES) && defined(SHADERVG_GL_VERTEX_ID)
      // Draw AA outline
      const sF32 oldStrokeW = stroke_w;
      const sF32 oldStrokeWScale = stroke_w_scale;
      stroke_w_scale = 1.0f;
      // // ShaderVG_Shape *shape = loc_get_default_line_strip_flat_aa_shape_14_2();
      ShaderVG_Shape *shape = loc_get_default_line_strip_flat_bevel_aa_uniform_shape_14_2();
      stroke_w = SHADERVG_POLYGON_AA_STROKE_W;
      loc_DrawLineStripFlatAAVBOPaint(0u/*vboId*/,
                                      shape,
                                      _byteOffset,
                                      _numVerts,
                                      YAC_TRUE/*b14_2*/,
                                      YAC_TRUE/*bBevel*/,
                                      YAC_FALSE/*bMiter*/,
                                      b_aa/*bAA*/,
                                      YAC_FALSE/*bSkipLastLineJoint*/
                                      );
      stroke_w = oldStrokeW;
      stroke_w_scale = oldStrokeWScale;
#endif // SHADERVG_POLYGON_AA_OUTLINES && SHADERVG_GL_VERTEX_ID

      loc_RebindCurrentShape();
   } // if numVerts >= 3
}

void YAC_CALL sdvg_PolygonFillFlatUniformVBO32_BeginPass1(sUI _vboId) {
   // Bind VBO, bind shader, update uniforms, enable vertex attribute, setup pass1 stencil test
   Dsdvg_tracecall("[trc] sdvg_PolygonFillFlatUniformVBO32_BeginPass1: vboId=%u\n", _vboId);
   sdvg_BindVBO(_vboId);
   ShaderVG_Shape *oldShape = current_shape;
   current_shape = loc_get_default_triangles_fill_flat_uniform_shape_32();
   sSI a = current_shape->bindShaderAndReturnVertexAttrib();
   if(loc_UpdateShaderUniforms(YAC_TRUE/*bPolygon*/))
   {
      Dsdvg_queue_attrib_enable(a);

#if defined(SHADERVG_HW_NPOLYGONS) && defined(GL_TES_npolygons)
#ifdef SHADERVG_HW_NPOLYGONS_AA
      if(b_aa)
         glEnable(GL_POLYGON_AA_TES);
      else
         glDisable(GL_POLYGON_AA_TES);
#endif // SHADERVG_HW_NPOLYGONS_AA
      glPolygonFillTES(b_fillrule_nonzero ? GL_NON_ZERO_TES : GL_EVEN_ODD_TES);
      glPolygonBeginTES();
#elif defined(SHADERVG_STENCIL_POLYGONS)
      if(b_fillrule_nonzero)
      {
         Dsdvg_stencil_poly_non_zero_pass1();
      }
      else
      {
         Dsdvg_stencil_poly_even_odd_pass1();
      }
#else
#error SHADERVG_STENCIL_POLYGONS is not enabled and GL_TES_npolygons is not available
#endif // SHADERVG_HW_NPOLYGONS && GL_TES_npolygons
   }
   current_shape = oldShape;
}

void YAC_CALL sdvg_PolygonFillFlatUniformVBO14_2_BeginPass1(sUI _vboId) {
   // Bind VBO, bind shader, update uniforms, enable vertex attribute, setup pass1 stencil test
   Dsdvg_tracecall("[trc] sdvg_PolygonFillFlatUniformVBO14_2_BeginPass1: vboId=%u\n", _vboId);
   sdvg_BindVBO(_vboId);
   ShaderVG_Shape *oldShape = current_shape;
   current_shape = loc_get_default_triangles_fill_flat_uniform_shape_14_2();
   sSI a = current_shape->bindShaderAndReturnVertexAttrib();
   if(loc_UpdateShaderUniforms(YAC_TRUE/*bPolygon*/))
   {
      Dsdvg_queue_attrib_enable(a);

#if defined(SHADERVG_HW_NPOLYGONS) && defined(GL_TES_npolygons)
      glPolygonFillTES(b_fillrule_nonzero ? GL_NON_ZERO_TES : GL_EVEN_ODD_TES);
#ifdef SHADERVG_HW_NPOLYGONS_AA
      if(b_aa)
         glEnable(GL_POLYGON_AA_TES);
      else
         glDisable(GL_POLYGON_AA_TES);
#endif // SHADERVG_HW_NPOLYGONS_AA
      glPolygonBeginTES();
#elif defined(SHADERVG_STENCIL_POLYGONS)
      if(b_fillrule_nonzero)
      {
         Dsdvg_stencil_poly_non_zero_pass1();
      }
      else
      {
         Dsdvg_stencil_poly_even_odd_pass1();
      }
#else
#error SHADERVG_STENCIL_POLYGONS is not enabled and GL_TES_npolygons is not available
#endif // SHADERVG_HW_NPOLYGONS && GL_TES_npolygons
   }
   current_shape = oldShape;
}

void YAC_CALL sdvg_PolygonFillFlatUniformVBO32_DrawPass1(sUI _byteOffset, sUI _numVerts) {
   //
   // VBO vertex format (8 bytes per vertex):
   //   +0 f32 x
   //   +4 f32 y
   //
   // (note) SHADERVG_STENCIL_POLYGONS: stencil buffer must initially be cleared to 0
   //
   Dsdvg_tracecall("[trc] sdvg_PolygonFillFlatUniformVBO32_DrawPass1: byteOffset=%u numVerts=%u\n", _byteOffset, _numVerts);
   if(_numVerts >= (3u + 0u))
   {
      ShaderVG_Shape *shape = loc_get_default_triangles_fill_flat_uniform_shape_32();
      Dsdvg_attrib_offset(shape->shape_a_vertex, 2/*size*/, GL_SHORT, GL_FALSE/*normalize*/, 4, _byteOffset);
      Dsdvg_handle_queued_attrib_enable_and_divisor();
#if defined(SHADERVG_HW_NPOLYGONS) && defined(GL_TES_npolygons)
      Dsdvg_draw_arrays_vbo(GL_POLYGON_TES, 0, _numVerts);
#elif defined(SHADERVG_STENCIL_POLYGONS)
      Dsdvg_draw_triangle_fan_vbo(0, _numVerts);
#else
#error SHADERVG_STENCIL_POLYGONS is not enabled and GL_TES_npolygons is not available
#endif // SHADERVG_HW_NPOLYGONS && GL_TES_npolygons
   }
}

void YAC_CALL sdvg_PolygonFillFlatUniformVBO14_2_DrawPass1(sUI _byteOffset, sUI _numVerts) {
   //
   // VBO vertex format (4 bytes per vertex):
   //   +0 s14.2 x
   //   +2 s14.2 y
   //
   // (note) SHADERVG_STENCIL_POLYGONS: stencil buffer must initially be cleared to 0
   //
   Dsdvg_tracecall("[trc] sdvg_PolygonFillFlatUniformVBO14_2_DrawPass1: byteOffset=%u numVerts=%u\n", _byteOffset, _numVerts);
   if(_numVerts >= (3u + 0u))
   {
      ShaderVG_Shape *shape = loc_get_default_triangles_fill_flat_uniform_shape_14_2();
      Dsdvg_attrib_offset(shape->shape_a_vertex, 2/*size*/, GL_SHORT, GL_FALSE/*normalize*/, 4, _byteOffset);
      Dsdvg_handle_queued_attrib_enable_and_divisor();
#if defined(SHADERVG_HW_NPOLYGONS) && defined(GL_TES_npolygons)
      Dsdvg_draw_arrays_vbo(GL_POLYGON_TES, 0, _numVerts);
#elif defined(SHADERVG_STENCIL_POLYGONS)
      Dsdvg_draw_triangle_fan_vbo(0, _numVerts);
#else
#error SHADERVG_STENCIL_POLYGONS is not enabled and GL_TES_npolygons is not available
#endif // SHADERVG_HW_NPOLYGONS && GL_TES_npolygons
   }
}

void YAC_CALL sdvg_PolygonFillFlatUniformVBO32_BeginPass2(void) {
   Dsdvg_tracecall("[trc] sdvg_PolygonFillFlatUniformVBO32_BeginPass2\n");
#if defined(SHADERVG_HW_NPOLYGONS) && defined(GL_TES_npolygons)
   // (note) nothing to do here
#elif defined(SHADERVG_STENCIL_POLYGONS)
   // setup pass2 stencil test
   if(b_fillrule_nonzero)
   {
      Dsdvg_stencil_poly_non_zero_pass2();
   }
   else
   {
      Dsdvg_stencil_poly_even_odd_pass2();
   }
#else
#error SHADERVG_STENCIL_POLYGONS is not enabled and GL_TES_npolygons is not available
#endif // SHADERVG_HW_NPOLYGONS && GL_TES_npolygons
}

void YAC_CALL sdvg_PolygonFillFlatUniformVBO14_2_BeginPass2(void) {
   Dsdvg_tracecall("[trc] sdvg_PolygonFillFlatUniformVBO14_2_BeginPass2\n");
#if defined(SHADERVG_HW_NPOLYGONS) && defined(GL_TES_npolygons)
   // (note) nothing to do here
#elif defined(SHADERVG_STENCIL_POLYGONS)
   // setup pass2 stencil test
   if(b_fillrule_nonzero)
   {
      Dsdvg_stencil_poly_non_zero_pass2();
   }
   else
   {
      Dsdvg_stencil_poly_even_odd_pass2();
   }
#else
#error SHADERVG_STENCIL_POLYGONS is not enabled and GL_TES_npolygons is not available
#endif // SHADERVG_HW_NPOLYGONS && GL_TES_npolygons
}

void YAC_CALL sdvg_PolygonFillFlatUniformVBO32_DrawPass2(sUI _byteOffset, sUI _numVerts) {
   //
   // VBO vertex format (8 bytes per vertex):
   //   +0 f32 x
   //   +4 f32 y
   //
   Dsdvg_tracecall("[trc] sdvg_PolygonFillFlatUniformVBO32_DrawPass2: byteOffset=%u numVerts=%u\n", _byteOffset, _numVerts);
#if defined(SHADERVG_HW_NPOLYGONS) && defined(GL_TES_npolygons)
   // (note) nothing to do here
#elif defined(SHADERVG_STENCIL_POLYGONS)
   if(_numVerts >= 3u)
   {
      ShaderVG_Shape *shape = loc_get_default_triangles_fill_flat_uniform_shape_32();
      Dsdvg_attrib_offset(shape->shape_a_vertex, 2/*size*/, GL_SHORT, GL_FALSE/*normalize*/, 4, _byteOffset);
      Dsdvg_handle_queued_attrib_enable_and_divisor();  // can skip?
      Dsdvg_draw_triangle_fan_vbo(0, _numVerts);
   }
#else
#error SHADERVG_STENCIL_POLYGONS is not enabled and GL_TES_npolygons is not available
#endif // SHADERVG_HW_NPOLYGONS && GL_TES_npolygons
}

void YAC_CALL sdvg_PolygonFillFlatUniformVBO14_2_DrawPass2(sUI _byteOffset, sUI _numVerts) {
   //
   // VBO vertex format (4 bytes per vertex):
   //   +0 s14.2 x
   //   +2 s14.2 y
   //
   Dsdvg_tracecall("[trc] sdvg_PolygonFillFlatUniformVBO14_2_DrawPass2: byteOffset=%u numVerts=%u\n", _byteOffset, _numVerts);
#if defined(SHADERVG_HW_NPOLYGONS) && defined(GL_TES_npolygons)
   // nothing to do here
#elif defined(SHADERVG_STENCIL_POLYGONS)
   if(_numVerts >= 3u)
   {
      ShaderVG_Shape *shape = loc_get_default_triangles_fill_flat_uniform_shape_14_2();
      Dsdvg_attrib_offset(shape->shape_a_vertex, 2/*size*/, GL_SHORT, GL_FALSE/*normalize*/, 4, _byteOffset);
      Dsdvg_handle_queued_attrib_enable_and_divisor();  // can skip?
      Dsdvg_draw_triangle_fan_vbo(0, _numVerts);
   }
#endif // SHADERVG_HW_NPOLYGONS && GL_TES_npolygons
}

void YAC_CALL sdvg_PolygonFillFlatUniformVBO32_DrawPass3_AA(sUI _byteOffset, sUI _numVerts) {
   Dsdvg_tracecall("[trc] sdvg_PolygonFillFlatUniformVBO32_DrawPass3_AA: byteOffset=%u numVerts=%u\n", _byteOffset, _numVerts);
#ifdef SHADERVG_GL_VERTEX_ID
   //
   // VBO vertex format (8 bytes per vertex):
   //   +0 f32 x
   //   +4 f32 y
   //
   // (note) numVerts must include two extra vertices for bevel line strip
   //
   const sF32 oldStrokeW = stroke_w;
   const sF32 oldStrokeWScale = stroke_w_scale;
   stroke_w_scale = 1.0f;
   stroke_w = SHADERVG_POLYGON_AA_STROKE_W;
   sdvg_DrawLineStripFlatBevelAAVBO32(0u/*vboId=keep*/,
                                      _byteOffset,
                                      _numVerts,
                                      YAC_FALSE/*bSkipLastLineJoint*/
                                      );
   stroke_w = oldStrokeW;
   stroke_w_scale = oldStrokeWScale;
#endif // SHADERVG_GL_VERTEX_ID
}

void YAC_CALL sdvg_PolygonFillFlatUniformVBO14_2_DrawPass3_AA(sUI _byteOffset, sUI _numVerts) {
   Dsdvg_tracecall("[trc] sdvg_PolygonFillFlatUniformVBO14_2_DrawPass3_AA: byteOffset=%u numVerts=%u\n", _byteOffset, _numVerts);
#ifdef SHADERVG_GL_VERTEX_ID
   //
   // VBO vertex format (4 bytes per vertex):
   //   +0 s14.2 x
   //   +2 s14.2 y
   //
   // (note) numVerts must include two extra vertices for bevel line strip
   //
   const sF32 oldStrokeW = stroke_w;
   const sF32 oldStrokeWScale = stroke_w_scale;
   stroke_w_scale = 1.0f;
   stroke_w = SHADERVG_POLYGON_AA_STROKE_W;
   sdvg_DrawLineStripFlatBevelAAVBO14_2(0u/*vboId=keep*/,
                                        _byteOffset,
                                        _numVerts,
                                        YAC_FALSE/*bSkipLastLineJoint*/
                                        );
   stroke_w = oldStrokeW;
   stroke_w_scale = oldStrokeWScale;
#endif // SHADERVG_GL_VERTEX_ID
}

void YAC_CALL sdvg_PolygonFillFlatUniformVBO32_End(void) {
   // Disable vertex attribute and stencil test
   Dsdvg_tracecall("[trc] sdvg_PolygonFillFlatUniformVBO32_End\n");
   ShaderVG_Shape *shape = loc_get_default_triangles_fill_flat_uniform_shape_32();
   Dsdvg_queue_attrib_disable(shape->shape_a_vertex);
#if defined(SHADERVG_HW_NPOLYGONS) && defined(GL_TES_npolygons)
   glPolygonEndTES();
#ifdef SHADERVG_HW_NPOLYGONS_AA
   if(b_aa)
      glDisable(GL_POLYGON_AA_TES);
#endif // SHADERVG_HW_NPOLYGONS_AA
#elif defined(SHADERVG_STENCIL_POLYGONS)
   Dsdvg_stencil_poly_end();
#else
#error SHADERVG_STENCIL_POLYGONS is not enabled and GL_TES_npolygons is not available
#endif // SHADERVG_HW_NPOLYGONS && GL_TES_npolygons
}

void YAC_CALL sdvg_PolygonFillFlatUniformVBO14_2_End(void) {
   Dsdvg_tracecall("[trc] sdvg_PolygonFillFlatUniformVBO14_2_End\n");
   // Disable vertex attribute and stencil test
   ShaderVG_Shape *shape = loc_get_default_triangles_fill_flat_uniform_shape_14_2();
   Dsdvg_queue_attrib_disable(shape->shape_a_vertex);
#if defined(SHADERVG_HW_NPOLYGONS) && defined(GL_TES_npolygons)
   glPolygonEndTES();
#ifdef SHADERVG_HW_NPOLYGONS_AA
   if(b_aa)
      glDisable(GL_POLYGON_AA_TES);
#endif // SHADERVG_HW_NPOLYGONS_AA
#elif defined(SHADERVG_STENCIL_POLYGONS)
   Dsdvg_stencil_poly_end();
#else
#error SHADERVG_STENCIL_POLYGONS is not enabled and GL_TES_npolygons is not available
#endif // SHADERVG_HW_NPOLYGONS && GL_TES_npolygons
}

void YAC_CALL sdvg_SetupRectFillAAVBO32(YAC_Buffer *_vb, YAC_Buffer *_dl,
                                        sF32 _centerX, sF32 _centerY,
                                        sF32 _sizeX,   sF32 _sizeY
                                        ) {
   Dsdvg_tracecall("[trc] sdvg_SetupRectFillAAVBO32: center=(%f;%f) size=(%f;%f)\n", _centerX, _centerY, _sizeX, _sizeY);
   // (note) 'size' is actually the radius (area is center-size..center+size)
   const sF32 aaOff = b_aa ? Dsdvg_pixel_scl(SHADERVG_RECT_FILL_AA_SIZE_OFFSET) : 0.0f;
   rect_fill_aa.setupRectFillAAVBO32(_vb, _dl,
                                     _centerX, _centerY,
                                     _sizeX + aaOff, _sizeY + aaOff,
                                     Dsdvg_pixel_scl(aa_range)
                                     );
}

void YAC_CALL sdvg_DrawRectFillAAVBO32(sUI _vboId,
                                       sUI _byteOffsetInner,
                                       sUI _numVertsInner,
                                       sUI _byteOffsetBorder,
                                       sUI _numVertsBorder,
                                       sUI _glPrimTypeBorder,
                                       sF32 _centerX, sF32 _centerY,
                                       sF32 _sizeX,   sF32 _sizeY
                                       ) {
   Dsdvg_tracecall("[trc] sdvg_DrawRectFillAAVBO32: vboId=%u byteOffsetInner=%u numVertsInner=%u byteOffsetBorder=%u numVertsBorder=%u glPrimTypeBorder=%u center=(%f;%f) size=(%f;%f)\n", _vboId, _byteOffsetInner, _numVertsInner, _byteOffsetBorder, _numVertsBorder, _glPrimTypeBorder, _centerX, _centerY, _sizeX, _sizeY);
   const sF32 aaOff = b_aa ? Dsdvg_pixel_scl(SHADERVG_RECT_FILL_AA_SIZE_OFFSET) : 0.0f;
   ShaderVG_Shape *shape =
      (NULL != current_shape)
      ? current_shape
      : loc_get_default_rect_fill_aa_shape_32()
      ;
   shape->drawRectFillAAVBO32Paint(_vboId,
                                   _byteOffsetInner,
                                   _numVertsInner,
                                   _byteOffsetBorder,
                                   _numVertsBorder,
                                   _glPrimTypeBorder,
                                   _centerX, _centerY,
                                   _sizeX + aaOff, _sizeY + aaOff,
                                   b_aa ? Dsdvg_pixel_scl(aa_range) : SHADERVG_AA_RANGE_OFF,
                                   aa_exp
                                   );
}

void YAC_CALL sdvg_DrawRectFillAA(sF32 _centerX, sF32 _centerY,
                                  sF32 _sizeX,   sF32 _sizeY
                                  ) {
   Dsdvg_tracecall("[trc] sdvg_DrawRectFillAA: center=(%f;%f) size=(%f;%f)\n", _centerX, _centerY, _sizeX, _sizeY);
   const sF32 aaOff = b_aa ? Dsdvg_pixel_scl(SHADERVG_RECT_FILL_AA_SIZE_OFFSET) : 0.0f;
   ShaderVG_Shape *shape =
      (NULL != current_shape)
      ? current_shape
      : loc_get_default_rect_fill_aa_shape_32()
      ;
   shape->drawRectFillAAPaint(scratch_buffer,
                              _centerX, _centerY,
                              _sizeX + aaOff, _sizeY + aaOff,
                              decal_alpha,
                              b_aa ? Dsdvg_pixel_scl(aa_range) : SHADERVG_AA_RANGE_OFF,
                              aa_exp
                              );
}

void YAC_CALL sdvg_SetupRectFillStrokeAAVBO32(YAC_Buffer *_vb, YAC_Buffer *_dl,
                                              sF32 _centerX, sF32 _centerY,
                                              sF32 _sizeX,   sF32 _sizeY,
                                              sF32 _strokeW
                                              ) {
   Dsdvg_tracecall("[trc] sdvg_SetupRectFillStrokeAAVBO32: center=(%f;%f) size=(%f;%f) strokeW=%f\n", _centerX, _centerY, _sizeX, _sizeY, _strokeW);
   // (note) 'size' is actually the radius (area is center-size..center+size)
   const sF32 aaOffSize   = b_aa ? Dsdvg_pixel_scl(SHADERVG_RECT_AA_SIZE_OFFSET)   : 0.0f;
   const sF32 aaOffStroke = b_aa ? Dsdvg_pixel_scl(SHADERVG_RECT_AA_STROKE_OFFSET) : 0.0f;
   rect_fill_stroke_aa.setupRectFillStrokeAAVBO32(_vb, _dl,
                                                  _centerX, _centerY,
                                                  _sizeX + aaOffSize, _sizeY + aaOffSize,
                                                  Dsdvg_pixel_scl(_strokeW) + aaOffStroke,
                                                  Dsdvg_pixel_scl(aa_range)
                                                  );
}

void YAC_CALL sdvg_DrawRectFillStrokeAAVBO32(sUI _vboId,
                                             sUI _byteOffsetInner,
                                             sUI _numVertsInner,
                                             sUI _byteOffsetBorder,
                                             sUI _numVertsBorder,
                                             sUI _glPrimTypeBorder,
                                             sF32 _centerX, sF32 _centerY,
                                             sF32 _sizeX,   sF32 _sizeY
                                             ) {
   Dsdvg_tracecall("[trc] sdvg_DrawRectFillStrokeAAVBO32: byteOffsetInner=%u numVertsInner=%u byteOffsetBorder=%u numVertsBorder=%u glPrimTypeBorder=%u center=(%f;%f) size=(%f;%f)\n", _byteOffsetInner, _numVertsInner, _byteOffsetBorder, _numVertsBorder, _glPrimTypeBorder, _centerX, _centerY, _sizeX, _sizeY);
   const sF32 aaOffSize   = b_aa ? Dsdvg_pixel_scl(SHADERVG_RECT_AA_SIZE_OFFSET)   : 0.0f;
   const sF32 aaOffStroke = b_aa ? Dsdvg_pixel_scl(SHADERVG_RECT_AA_STROKE_OFFSET) : 0.0f;
   rect_fill_stroke_aa.drawRectFillStrokeAAVBO32(_vboId,
                                                 _byteOffsetInner,
                                                 _numVertsInner,
                                                 _byteOffsetBorder,
                                                 _numVertsBorder,
                                                 _glPrimTypeBorder,
                                                 _centerX, _centerY,
                                                 _sizeX + aaOffSize, _sizeY + aaOffSize,
                                                 Dsdvg_pixel_scl(stroke_w * stroke_w_scale) + aaOffStroke,
                                                 b_aa ? Dsdvg_pixel_scl(aa_range) : SHADERVG_AA_RANGE_OFF,
                                                 aa_exp
                                                 );
}

void YAC_CALL sdvg_DrawRectFillStrokeAA(sF32 _centerX, sF32 _centerY,
                                        sF32 _sizeX,   sF32 _sizeY
                                        ) {
   Dsdvg_tracecall("[trc] sdvg_DrawRectFillStrokeAA: center=(%f;%f) size=(%f;%f)\n", _centerX, _centerY, _sizeX, _sizeY);
   const sF32 aaOffSize   = b_aa ? Dsdvg_pixel_scl(SHADERVG_RECT_AA_SIZE_OFFSET)   : 0.0f;
   const sF32 aaOffStroke = b_aa ? Dsdvg_pixel_scl(SHADERVG_RECT_AA_STROKE_OFFSET) : 0.0f;
   rect_fill_stroke_aa.drawRectFillStrokeAA(scratch_buffer,
                                            _centerX, _centerY,
                                            _sizeX + aaOffSize, _sizeY + aaOffSize,
                                            Dsdvg_pixel_scl(stroke_w * stroke_w_scale) + aaOffStroke,
                                            b_aa ? Dsdvg_pixel_scl(aa_range) : SHADERVG_AA_RANGE_OFF,
                                            aa_exp
                                            );
}

void YAC_CALL sdvg_SetupRectStrokeAAVBO32(YAC_Buffer *_vb, YAC_Buffer *_dl,
                                          sF32 _centerX, sF32 _centerY,
                                          sF32 _sizeX,   sF32 _sizeY,
                                          sF32 _strokeW
                                          ) {
   Dsdvg_tracecall("[trc] sdvg_SetupRectStrokeAAVBO32: center=(%f;%f) size=(%f;%f) strokeW=%f\n", _centerX, _centerY, _sizeX, _sizeY, _strokeW);
   // (note) 'size' is actually the radius (area is center-size..center+size)
   const sF32 aaOffSize   = b_aa ? Dsdvg_pixel_scl(SHADERVG_RECT_AA_SIZE_OFFSET)   : 0.0f;
   const sF32 aaOffStroke = b_aa ? Dsdvg_pixel_scl(SHADERVG_RECT_AA_STROKE_OFFSET) : 0.0f;
   rect_stroke_aa.setupRectStrokeAAVBO32(_vb, _dl,
                                         _centerX, _centerY,
                                         _sizeX + aaOffSize, _sizeY + aaOffSize,
                                         Dsdvg_pixel_scl(_strokeW) + aaOffStroke,
                                         Dsdvg_pixel_scl(aa_range)
                                         );
}

void YAC_CALL sdvg_DrawRectStrokeAAVBO32(sUI _vboId,
                                         sUI _byteOffsetBorder,
                                         sUI _numVertsBorder,
                                         sUI _glPrimTypeBorder,
                                         sF32 _centerX, sF32 _centerY,
                                         sF32 _sizeX,   sF32 _sizeY
                                         ) {
   Dsdvg_tracecall("[trc] sdvg_DrawRectStrokeAAVBO32: byteOffsetBorder=%u numVertsBorder=%u glPrimTypeBorder=%u center=(%f;%f) size=(%f;%f)\n", _byteOffsetBorder, _numVertsBorder, _glPrimTypeBorder, _centerX, _centerY, _sizeX, _sizeY);
   const sF32 aaOffSize   = b_aa ? Dsdvg_pixel_scl(SHADERVG_RECT_AA_SIZE_OFFSET)   : 0.0f;
   const sF32 aaOffStroke = b_aa ? Dsdvg_pixel_scl(SHADERVG_RECT_AA_STROKE_OFFSET) : 0.0f;
   sBool bFillGA = YAC_FALSE;
   sBool bStrokeGA = YAC_TRUE;
   ShaderVG_Shape *shape =
      (NULL != current_shape)
      ? current_shape
      : loc_get_default_rect_stroke_aa_shape_32(&bFillGA, &bStrokeGA);
      ;
   shape->drawRectStrokeAAVBO32Paint(_vboId,
                                     _byteOffsetBorder,
                                     _numVertsBorder,
                                     _glPrimTypeBorder,
                                     _centerX, _centerY,
                                     _sizeX + aaOffSize, _sizeY + aaOffSize,
                                     bFillGA,
                                     bStrokeGA,
                                     Dsdvg_pixel_scl(stroke_w * stroke_w_scale) + aaOffStroke,
                                     b_aa ? Dsdvg_pixel_scl(aa_range) : SHADERVG_AA_RANGE_OFF,
                                     aa_exp
                                     );
}

void YAC_CALL sdvg_DrawRectStrokeAA(sF32 _centerX, sF32 _centerY,
                                    sF32 _sizeX,   sF32 _sizeY
                                    ) {
   Dsdvg_tracecall("[trc] sdvg_DrawRectStrokeAA: center=(%f;%f) size=(%f;%f)\n", _centerX, _centerY, _sizeX, _sizeY);
   const sF32 aaOffSize   = b_aa ? Dsdvg_pixel_scl(SHADERVG_RECT_AA_SIZE_OFFSET)   : 0.0f;
   const sF32 aaOffStroke = b_aa ? Dsdvg_pixel_scl(SHADERVG_RECT_AA_STROKE_OFFSET) : 0.0f;
   sBool bFillGA = YAC_FALSE;
   sBool bStrokeGA = YAC_TRUE;
   ShaderVG_Shape *shape =
      (NULL != current_shape)
      ? current_shape
      : loc_get_default_rect_stroke_aa_shape_32(&bFillGA, &bStrokeGA)
      ;
   shape->drawRectStrokeAAPaint(scratch_buffer,
                                _centerX, _centerY,
                                _sizeX + aaOffSize, _sizeY + aaOffSize,
                                bFillGA,
                                bStrokeGA,
                                Dsdvg_pixel_scl(stroke_w * stroke_w_scale) + aaOffStroke,
                                decal_alpha,
                                b_aa ? Dsdvg_pixel_scl(aa_range) : SHADERVG_AA_RANGE_OFF,
                                aa_exp
                                );
}

void YAC_CALL sdvg_SetupEllipseFillAAVBO32(YAC_Buffer *_vb, YAC_Buffer *_dl,
                                           sF32 _centerX, sF32 _centerY,
                                           sF32 _radiusX, sF32 _radiusY
                                           ) {
   Dsdvg_tracecall("[trc] sdvg_SetupEllipseFillAAVBO32: center=(%f;%f) radius=(%f;%f)\n", _centerX, _centerY, _radiusX, _radiusY);
   const sF32 aaOff = b_aa ? Dsdvg_pixel_scl(SHADERVG_ELLIPSE_FILL_AA_SIZE_OFFSET) : 0.0f;
   ellipse_fill_aa.setupEllipseFillAAVBO32(_vb, _dl,
                                           _centerX, _centerY,
                                           _radiusX + aaOff, _radiusY + aaOff
                                           );
}

void YAC_CALL sdvg_DrawEllipseFillAAVBO32(sUI _vboId,
                                          sUI _byteOffsetInner,
                                          sUI _numVertsInner,
                                          sUI _byteOffsetBorder,
                                          sUI _numVertsBorder,
                                          sUI _glPrimTypeBorder,
                                          sF32 _centerX, sF32 _centerY,
                                          sF32 _radiusX, sF32 _radiusY
                                          ) {
   Dsdvg_tracecall("[trc] sdvg_DrawEllipseFillAAVBO32: byteOffsetInner=%u numVertsInner=%u byteOffsetBorder=%u numVertsBorder=%u glPrimTypeBorder=%u center=(%f;%f) radius=(%f;%f)\n", _byteOffsetInner, _numVertsInner, _byteOffsetBorder, _numVertsBorder, _glPrimTypeBorder, _centerX, _centerY, _radiusX, _radiusY);
   const sF32 aaOff = b_aa ? Dsdvg_pixel_scl(SHADERVG_ELLIPSE_FILL_AA_SIZE_OFFSET) : 0.0f;
   ShaderVG_Shape *shape =
      (NULL != current_shape)
      ? current_shape
      : loc_get_default_ellipse_fill_aa_shape_32()
      ;
   shape->drawEllipseFillAAVBO32Paint(_vboId,
                                      _byteOffsetInner,
                                      _numVertsInner,
                                      _byteOffsetBorder,
                                      _numVertsBorder,
                                      _glPrimTypeBorder,
                                      _centerX, _centerY,
                                      _radiusX + aaOff, _radiusY + aaOff,
                                      b_aa ? Dsdvg_pixel_scl(aa_range) : SHADERVG_AA_RANGE_OFF,
                                      aa_exp
                                      );
}

void YAC_CALL sdvg_DrawEllipseFillAA(sF32 _centerX, sF32 _centerY,
                                     sF32 _radiusX, sF32 _radiusY
                                     ) {
   Dsdvg_tracecall("[trc] sdvg_DrawEllipseFillAA: center=(%f;%f) radius=(%f;%f)\n", _centerX, _centerY, _radiusX, _radiusY);
   const sF32 aaOff = b_aa ? Dsdvg_pixel_scl(SHADERVG_ELLIPSE_FILL_AA_SIZE_OFFSET) : 0.0f;
   ShaderVG_Shape *shape =
      (NULL != current_shape)
      ? current_shape
      : loc_get_default_ellipse_fill_aa_shape_32()
      ;
   shape->drawEllipseFillAAPaint(scratch_buffer,
                                 _centerX, _centerY,
                                 _radiusX + aaOff, _radiusY + aaOff,
                                 decal_alpha,
                                 b_aa ? Dsdvg_pixel_scl(aa_range) : SHADERVG_AA_RANGE_OFF,
                                 aa_exp
                                 );
}

void YAC_CALL sdvg_SetupEllipseFillStrokeAAVBO32(YAC_Buffer *_vb, YAC_Buffer *_dl,
                                                 sF32 _centerX, sF32 _centerY,
                                                 sF32 _radiusX, sF32 _radiusY,
                                                 sF32 _strokeW
                                                 ) {
   Dsdvg_tracecall("[trc] sdvg_SetupEllipseFillStrokeAAVBO32: center=(%f;%f) radius=(%f;%f)\n", _centerX, _centerY, _radiusX, _radiusY);
   const sF32 aaOffSize   = b_aa ? Dsdvg_pixel_scl(SHADERVG_ELLIPSE_AA_SIZE_OFFSET)   : 0.0f;
   const sF32 aaOffStroke = b_aa ? Dsdvg_pixel_scl(SHADERVG_ELLIPSE_AA_STROKE_OFFSET) : 0.0f;
   ellipse_fill_stroke_aa.setupEllipseFillStrokeAAVBO32(_vb, _dl,
                                                        _centerX, _centerY,
                                                        _radiusX + aaOffSize, _radiusY + aaOffSize,
                                                        Dsdvg_pixel_scl(_strokeW) + aaOffStroke
                                                        );
}

void YAC_CALL sdvg_DrawEllipseFillStrokeAAVBO32(sUI _vboId,
                                                sUI _byteOffsetInner,
                                                sUI _numVertsInner,
                                                sUI _byteOffsetBorder,
                                                sUI _numVertsBorder,
                                                sUI _glPrimTypeBorder,
                                                sF32 _centerX, sF32 _centerY,
                                                sF32 _radiusX, sF32 _radiusY
                                                ) {
   Dsdvg_tracecall("[trc] sdvg_DrawEllipseFillStrokeAAVBO32: byteOffsetInner=%u numVertsInner=%u byteOffsetBorder=%u numVertsBorder=%u glPrimTypeBorder=%u center=(%f;%f) radius=(%f;%f)\n", _byteOffsetInner, _numVertsInner, _byteOffsetBorder, _numVertsBorder, _glPrimTypeBorder, _centerX, _centerY, _radiusX, _radiusY);
   const sF32 aaOffSize   = b_aa ? Dsdvg_pixel_scl(SHADERVG_ELLIPSE_AA_SIZE_OFFSET)   : 0.0f;
   const sF32 aaOffStroke = b_aa ? Dsdvg_pixel_scl(SHADERVG_ELLIPSE_AA_STROKE_OFFSET) : 0.0f;
   ellipse_fill_stroke_aa.drawEllipseFillStrokeAAVBO32(_vboId,
                                                       _byteOffsetInner,
                                                       _numVertsInner,
                                                       _byteOffsetBorder,
                                                       _numVertsBorder,
                                                       _glPrimTypeBorder,
                                                       _centerX, _centerY,
                                                       _radiusX + aaOffSize, _radiusY + aaOffSize,
                                                       Dsdvg_pixel_scl(stroke_w * stroke_w_scale) + aaOffStroke,
                                                       b_aa ? Dsdvg_pixel_scl(aa_range) : SHADERVG_AA_RANGE_OFF,
                                                       aa_exp
                                                       );
}

void YAC_CALL sdvg_DrawEllipseFillStrokeAA(sF32 _centerX, sF32 _centerY,
                                           sF32 _radiusX, sF32 _radiusY
                                           ) {
   Dsdvg_tracecall("[trc] sdvg_DrawEllipseFillStrokeAA: center=(%f;%f) radius=(%f;%f)\n", _centerX, _centerY, _radiusX, _radiusY);
   const sF32 aaOffSize   = b_aa ? Dsdvg_pixel_scl(SHADERVG_ELLIPSE_AA_SIZE_OFFSET)   : 0.0f;
   const sF32 aaOffStroke = b_aa ? Dsdvg_pixel_scl(SHADERVG_ELLIPSE_AA_STROKE_OFFSET) : 0.0f;
   ellipse_fill_stroke_aa.drawEllipseFillStrokeAA(scratch_buffer,
                                                  _centerX, _centerY,
                                                  _radiusX + aaOffSize, _radiusY + aaOffSize,
                                                  Dsdvg_pixel_scl(stroke_w * stroke_w_scale) + aaOffStroke,
                                                  b_aa ? Dsdvg_pixel_scl(aa_range) : SHADERVG_AA_RANGE_OFF,
                                                  aa_exp
                                                  );
}

void YAC_CALL sdvg_SetupEllipseStrokeAAVBO32(YAC_Buffer *_vb, YAC_Buffer *_dl,
                                             sF32 _centerX, sF32 _centerY,
                                             sF32 _radiusX, sF32 _radiusY,
                                             sF32 _strokeW
                                             ) {
   Dsdvg_tracecall("[trc] sdvg_SetupEllipseStrokeAAVBO32: center=(%f;%f) radius=(%f;%f) strokeW=%f\n", _centerX, _centerY, _radiusX, _radiusY, _strokeW);
   const sF32 aaOffSize   = b_aa ? Dsdvg_pixel_scl(SHADERVG_ELLIPSE_AA_SIZE_OFFSET)   : 0.0f;
   const sF32 aaOffStroke = b_aa ? Dsdvg_pixel_scl(SHADERVG_ELLIPSE_AA_STROKE_OFFSET) : 0.0f;
   ellipse_stroke_aa.setupEllipseStrokeAAVBO32(_vb, _dl,
                                               _centerX, _centerY,
                                               _radiusX + aaOffSize, _radiusY + aaOffSize,
                                               Dsdvg_pixel_scl(_strokeW) + aaOffStroke
                                               );
}

void YAC_CALL sdvg_DrawEllipseStrokeAAVBO32(sUI _vboId,
                                            sUI _byteOffsetBorder,
                                            sUI _numVertsBorder,
                                            sUI _glPrimTypeBorder,
                                            sF32 _centerX, sF32 _centerY,
                                            sF32 _radiusX, sF32 _radiusY
                                            ) {
   Dsdvg_tracecall("[trc] sdvg_DrawEllipseStrokeAAVBO32: byteOffsetBorder=%u numVertsBorder=%u glPrimTypeBorder=%u center=(%f;%f) radius=(%f;%f)\n", _byteOffsetBorder, _numVertsBorder, _glPrimTypeBorder, _centerX, _centerY, _radiusX, _radiusY);
   const sF32 aaOffSize   = b_aa ? Dsdvg_pixel_scl(SHADERVG_ELLIPSE_AA_SIZE_OFFSET)   : 0.0f;
   const sF32 aaOffStroke = b_aa ? Dsdvg_pixel_scl(SHADERVG_ELLIPSE_AA_STROKE_OFFSET) : 0.0f;
   sBool bFillGA = YAC_FALSE;
   sBool bStrokeGA = YAC_TRUE;
   ShaderVG_Shape *shape =
      (NULL != current_shape)
      ? current_shape
      : loc_get_default_ellipse_stroke_aa_shape_32(&bFillGA, &bStrokeGA)
      ;
   shape->drawEllipseStrokeAAVBO32Paint(_vboId,
                                        _byteOffsetBorder,
                                        _numVertsBorder,
                                        _glPrimTypeBorder,
                                        _centerX, _centerY,
                                        _radiusX + aaOffSize, _radiusY + aaOffSize,
                                        bFillGA,
                                        bStrokeGA,
                                        Dsdvg_pixel_scl(stroke_w * stroke_w_scale) + aaOffStroke,
                                        b_aa ? Dsdvg_pixel_scl(aa_range) : SHADERVG_AA_RANGE_OFF,
                                        aa_exp
                                        );
}

void YAC_CALL sdvg_DrawEllipseStrokeAA(sF32 _centerX, sF32 _centerY,
                                       sF32 _radiusX, sF32 _radiusY
                                       ) {
   Dsdvg_tracecall("[trc] sdvg_DrawEllipseStrokeAA: center=(%f;%f) radius=(%f;%f)\n", _centerX, _centerY, _radiusX, _radiusY);
   const sF32 aaOffSize   = b_aa ? Dsdvg_pixel_scl(SHADERVG_ELLIPSE_AA_SIZE_OFFSET)   : 0.0f;
   const sF32 aaOffStroke = b_aa ? Dsdvg_pixel_scl(SHADERVG_ELLIPSE_AA_STROKE_OFFSET) : 0.0f;
   sBool bFillGA = YAC_FALSE;
   sBool bStrokeGA = YAC_TRUE;
   ShaderVG_Shape *shape =
      (NULL != current_shape)
      ? current_shape
      : loc_get_default_ellipse_stroke_aa_shape_32(&bFillGA, &bStrokeGA)
      ;
   shape->drawEllipseStrokeAAPaint(scratch_buffer,
                                   _centerX, _centerY,
                                   _radiusX + aaOffSize, _radiusY + aaOffSize,
                                   bFillGA,
                                   bStrokeGA,
                                   Dsdvg_pixel_scl(stroke_w * stroke_w_scale) + aaOffStroke,
                                   decal_alpha,
                                   b_aa ? Dsdvg_pixel_scl(aa_range) : SHADERVG_AA_RANGE_OFF,
                                   aa_exp
                                   );
}

void YAC_CALL sdvg_SetupRoundRectFillAAVBO32(YAC_Buffer *_vb, YAC_Buffer *_dl,
                                             sF32 _centerX, sF32 _centerY,
                                             sF32 _sizeX, sF32 _sizeY,
                                             sF32 _radiusX, sF32 _radiusY
                                             ) {
   Dsdvg_tracecall("[trc] sdvg_SetupRoundRectFillAAVBO32: center=(%f;%f) size=(%f;%f) radius=(%f;%f)\n", _centerX, _centerY, _sizeX, _sizeY, _radiusX, _radiusY);
   const sF32 aaOff = b_aa ? Dsdvg_pixel_scl(SHADERVG_ROUNDRECT_FILL_AA_SIZE_OFFSET) : 0.0f;
   roundrect_fill_aa.setupRoundRectFillAAVBO32(_vb, _dl,
                                               _centerX, _centerY,
                                               _sizeX + aaOff, _sizeY + aaOff,
                                               _radiusX, _radiusY,
                                               Dsdvg_pixel_scl(aa_range)
                                               );
}

void YAC_CALL sdvg_DrawRoundRectFillAAVBO32(sUI _vboId,
                                            sUI _byteOffsetInner,
                                            sUI _numVertsInner,
                                            sUI _byteOffsetBorder,
                                            sUI _numVertsBorder,
                                            sUI _glPrimTypeBorder,
                                            sF32 _centerX, sF32 _centerY,
                                            sF32 _sizeX,   sF32 _sizeY,
                                            sF32 _radiusX, sF32 _radiusY
                                            ) {
   Dsdvg_tracecall("[trc] sdvg_DrawRoundRectFillAAVBO32: byteOffsetInner=%u numVertsInner=%u byteOffsetBorder=%u numVertsBorder=%u glPrimTypeBorder=%u center=(%f;%f) size=(%f;%f) radius=(%f;%f)\n", _byteOffsetInner, _numVertsInner, _byteOffsetBorder, _numVertsBorder, _glPrimTypeBorder, _centerX, _centerY, _sizeX, _sizeY, _radiusX, _radiusY);
   const sF32 aaOff = b_aa ? Dsdvg_pixel_scl(SHADERVG_ROUNDRECT_FILL_AA_SIZE_OFFSET) : 0.0f;
   ShaderVG_Shape *shape =
      (NULL != current_shape)
      ? current_shape
      : loc_get_default_roundrect_fill_aa_shape_32()
      ;
   Dsdvg_tracecallv("[trc] sdvg_DrawRoundRectFillAAVBO32: aa_range=%f Dsdvg_pixel_scl=%f\n", aa_range, Dsdvg_pixel_scl(1.0f));
   shape->drawRoundRectFillAAVBO32Paint(_vboId,
                                        _byteOffsetInner,
                                        _numVertsInner,
                                        _byteOffsetBorder,
                                        _numVertsBorder,
                                        _glPrimTypeBorder,
                                        _centerX, _centerY,
                                        _sizeX + aaOff, _sizeY + aaOff,
                                        _radiusX, _radiusY,
                                        b_aa ? Dsdvg_pixel_scl(aa_range) : SHADERVG_AA_RANGE_OFF,
                                        aa_exp
                                        );
}

void YAC_CALL sdvg_DrawRoundRectFillAA(sF32 _centerX, sF32 _centerY,
                                       sF32 _sizeX,   sF32 _sizeY,
                                       sF32 _radiusX, sF32 _radiusY
                                       ) {
   Dsdvg_tracecall("[trc] sdvg_DrawRoundRectFillAA: center=(%f;%f) size=(%f;%f) radius=(%f;%f)\n", _centerX, _centerY, _sizeX, _sizeY, _radiusX, _radiusY);
   const sF32 aaOff = b_aa ? Dsdvg_pixel_scl(SHADERVG_ROUNDRECT_FILL_AA_SIZE_OFFSET) : 0.0f;
   ShaderVG_Shape *shape =
      (NULL != current_shape)
      ? current_shape
      : loc_get_default_roundrect_fill_aa_shape_32()
      ;
   Dsdvg_tracecall("[trc] sdvg_DrawRoundRectFillAA: aa_range=%f Dsdvg_pixel_scl=%f\n", aa_range, Dsdvg_pixel_scl(1.0f));
   shape->drawRoundRectFillAAPaint(scratch_buffer,
                                   _centerX, _centerY,
                                   _sizeX + aaOff, _sizeY + aaOff,
                                   _radiusX, _radiusY,
                                   decal_alpha,
                                   b_aa ? Dsdvg_pixel_scl(aa_range) : SHADERVG_AA_RANGE_OFF,
                                   aa_exp
                                   );
}

void YAC_CALL sdvg_SetupRoundRectFillStrokeAAVBO32(YAC_Buffer *_vb, YAC_Buffer *_dl,
                                                   sF32 _centerX, sF32 _centerY,
                                                   sF32 _sizeX,   sF32 _sizeY,
                                                   sF32 _radiusX, sF32 _radiusY,
                                                   sF32 _strokeW
                                                   ) {
   Dsdvg_tracecall("[trc] sdvg_SetupRoundRectFillStrokeAAVBO32: center=(%f;%f) size=(%f;%f) radius=(%f;%f) strokeW=%f\n", _centerX, _centerY, _sizeX, _sizeY, _radiusX, _radiusY, _strokeW);
   const sF32 aaOffSize   = b_aa ? Dsdvg_pixel_scl(SHADERVG_ROUNDRECT_AA_SIZE_OFFSET)   : 0.0f;
   const sF32 aaOffStroke = b_aa ? Dsdvg_pixel_scl(SHADERVG_ROUNDRECT_AA_STROKE_OFFSET) : 0.0f;
   roundrect_fill_stroke_aa.setupRoundRectFillStrokeAAVBO32(_vb, _dl,
                                                            _centerX, _centerY,
                                                            _sizeX + aaOffSize, _sizeY + aaOffSize,
                                                            _radiusX, _radiusY,
                                                            Dsdvg_pixel_scl(_strokeW) + aaOffStroke,
                                                            Dsdvg_pixel_scl(aa_range)
                                                            );
}

void YAC_CALL sdvg_DrawRoundRectFillStrokeAAVBO32(sUI _vboId,
                                                  sUI _byteOffsetInner,
                                                  sUI _numVertsInner,
                                                  sUI _byteOffsetBorder,
                                                  sUI _numVertsBorder,
                                                  sUI _glPrimTypeBorder,
                                                  sF32 _centerX, sF32 _centerY,
                                                  sF32 _sizeX,   sF32 _sizeY,
                                                  sF32 _radiusX, sF32 _radiusY
                                                  ) {
   Dsdvg_tracecall("[trc] sdvg_DrawRoundRectFillStrokeAAVBO32: byteOffsetInner=%u numVertsInner=%u byteOffsetBorder=%u numVertsBorder=%u glPrimTypeBorder=%u center=(%f;%f) size=(%f;%f) radius=(%f;%f)\n", _byteOffsetInner, _numVertsInner, _byteOffsetBorder, _numVertsBorder, _glPrimTypeBorder, _centerX, _centerY, _sizeX, _sizeY, _radiusX, _radiusY);
   const sF32 aaOffSize   = b_aa ? Dsdvg_pixel_scl(SHADERVG_ROUNDRECT_AA_SIZE_OFFSET)   : 0.0f;
   const sF32 aaOffStroke = b_aa ? Dsdvg_pixel_scl(SHADERVG_ROUNDRECT_AA_STROKE_OFFSET) : 0.0f;
   roundrect_fill_stroke_aa.drawRoundRectFillStrokeAAVBO32(_vboId,
                                                           _byteOffsetInner,
                                                           _numVertsInner,
                                                           _byteOffsetBorder,
                                                           _numVertsBorder,
                                                           _glPrimTypeBorder,
                                                           _centerX, _centerY,
                                                           _sizeX + aaOffSize, _sizeY + aaOffSize,
                                                           _radiusX, _radiusY,
                                                           Dsdvg_pixel_scl(stroke_w * stroke_w_scale) + aaOffStroke,
                                                           b_aa ? Dsdvg_pixel_scl(aa_range) : SHADERVG_AA_RANGE_OFF,
                                                           aa_exp
                                                           );
}

void YAC_CALL sdvg_DrawRoundRectFillStrokeAA(sF32 _centerX, sF32 _centerY,
                                             sF32 _sizeX,   sF32 _sizeY,
                                             sF32 _radiusX, sF32 _radiusY
                                             ) {
   Dsdvg_tracecall("[trc] sdvg_DrawRoundRectFillStrokeAA: center=(%f;%f) size=(%f;%f) radius=(%f;%f)\n", _centerX, _centerY, _sizeX, _sizeY, _radiusX, _radiusY);
   const sF32 aaOffSize   = b_aa ? Dsdvg_pixel_scl(SHADERVG_ROUNDRECT_AA_SIZE_OFFSET)   : 0.0f;
   const sF32 aaOffStroke = b_aa ? Dsdvg_pixel_scl(SHADERVG_ROUNDRECT_AA_STROKE_OFFSET) : 0.0f;
   roundrect_fill_stroke_aa.drawRoundRectFillStrokeAA(scratch_buffer,
                                                      _centerX, _centerY,
                                                      _sizeX + aaOffSize, _sizeY + aaOffSize,
                                                      _radiusX, _radiusY,
                                                      Dsdvg_pixel_scl(stroke_w * stroke_w_scale) + aaOffStroke,
                                                      b_aa ? Dsdvg_pixel_scl(aa_range) : SHADERVG_AA_RANGE_OFF,
                                                      aa_exp
                                                      );
}

void YAC_CALL sdvg_SetupRoundRectStrokeAAVBO32(YAC_Buffer *_vb, YAC_Buffer *_dl,
                                               sF32 _centerX, sF32 _centerY,
                                               sF32 _sizeX,   sF32 _sizeY,
                                               sF32 _radiusX, sF32 _radiusY,
                                               sF32 _strokeW
                                               ) {
   Dsdvg_tracecall("[trc] sdvg_SetupRoundRectStrokeAAVBO32: center=(%f;%f) size=(%f;%f) radius=(%f;%f) strokeW=%f\n", _centerX, _centerY, _sizeX, _sizeY, _radiusX, _radiusY, _strokeW);
   const sF32 aaOffSize   = b_aa ? Dsdvg_pixel_scl(SHADERVG_ROUNDRECT_AA_SIZE_OFFSET)   : 0.0f;
   const sF32 aaOffStroke = b_aa ? Dsdvg_pixel_scl(SHADERVG_ROUNDRECT_AA_STROKE_OFFSET) : 0.0f;
   roundrect_stroke_aa.setupRoundRectStrokeAAVBO32(_vb, _dl,
                                                   _centerX, _centerY,
                                                   _sizeX + aaOffSize, _sizeY + aaOffSize,
                                                   _radiusX, _radiusY,
                                                   Dsdvg_pixel_scl(_strokeW) + aaOffStroke,
                                                   Dsdvg_pixel_scl(aa_range)
                                                   );
}

void YAC_CALL sdvg_DrawRoundRectStrokeAAVBO32(sUI _vboId,
                                              sUI _byteOffsetBorder,
                                              sUI _numVertsBorder,
                                              sUI _glPrimTypeBorder,
                                              sF32 _centerX, sF32 _centerY,
                                              sF32 _sizeX,   sF32 _sizeY,
                                              sF32 _radiusX, sF32 _radiusY
                                              ) {
   Dsdvg_tracecall("[trc] sdvg_DrawRoundRectStrokeAAVBO32: byteOffsetBorder=%u numVertsBorder=%u glPrimTypeBorder=%u center=(%f;%f) size=(%f;%f) radius=(%f;%f)\n", _byteOffsetBorder, _numVertsBorder, _glPrimTypeBorder, _centerX, _centerY, _sizeX, _sizeY, _radiusX, _radiusY);
   const sF32 aaOffSize   = b_aa ? Dsdvg_pixel_scl(SHADERVG_ROUNDRECT_AA_SIZE_OFFSET)   : 0.0f;
   const sF32 aaOffStroke = b_aa ? Dsdvg_pixel_scl(SHADERVG_ROUNDRECT_AA_STROKE_OFFSET) : 0.0f;
   sBool bFillGA = YAC_FALSE;
   sBool bStrokeGA = YAC_TRUE;
   ShaderVG_Shape *shape =
      (NULL != current_shape)
      ? current_shape
      : loc_get_default_roundrect_stroke_aa_shape_32(&bFillGA, &bStrokeGA)
      ;
   shape->drawRoundRectStrokeAAVBO32Paint(_vboId,
                                          _byteOffsetBorder,
                                          _numVertsBorder,
                                          _glPrimTypeBorder,
                                          _centerX, _centerY,
                                          _sizeX + aaOffSize, _sizeY + aaOffSize,
                                          _radiusX, _radiusY,
                                          bFillGA,
                                          bStrokeGA,
                                          Dsdvg_pixel_scl(stroke_w * stroke_w_scale) + aaOffStroke,
                                          b_aa ? Dsdvg_pixel_scl(aa_range) : SHADERVG_AA_RANGE_OFF,
                                          aa_exp
                                          );
}

void YAC_CALL sdvg_DrawRoundRectStrokeAA(sF32 _centerX, sF32 _centerY,
                                         sF32 _sizeX,   sF32 _sizeY,
                                         sF32 _radiusX, sF32 _radiusY
                                         ) {
   Dsdvg_tracecall("[trc] sdvg_DrawRoundRectStrokeAA: center=(%f;%f) size=(%f;%f) radius=(%f;%f)\n", _centerX, _centerY, _sizeX, _sizeY, _radiusX, _radiusY);
   const sF32 aaOffSize   = b_aa ? Dsdvg_pixel_scl(SHADERVG_ROUNDRECT_AA_SIZE_OFFSET)   : 0.0f;
   const sF32 aaOffStroke = b_aa ? Dsdvg_pixel_scl(SHADERVG_ROUNDRECT_AA_STROKE_OFFSET) : 0.0f;
   sBool bFillGA = YAC_FALSE;
   sBool bStrokeGA = YAC_TRUE;
   ShaderVG_Shape *shape =
      (NULL != current_shape)
      ? current_shape
      : loc_get_default_roundrect_stroke_aa_shape_32(&bFillGA, &bStrokeGA)
      ;
   shape->drawRoundRectStrokeAAPaint(scratch_buffer,
                                     _centerX, _centerY,
                                     _sizeX + aaOffSize, _sizeY + aaOffSize,
                                     _radiusX, _radiusY,
                                     bFillGA,
                                     bStrokeGA,
                                     Dsdvg_pixel_scl(stroke_w * stroke_w_scale) + aaOffStroke,
                                     decal_alpha,
                                     b_aa ? Dsdvg_pixel_scl(aa_range) : SHADERVG_AA_RANGE_OFF,
                                     aa_exp
                                     );
}

void YAC_CALL sdvg_DrawLineStripFlatVBO14_2(sUI _vboId, sUI _byteOffset, sUI _numPoints) {
   //
   // VBO vertex format (4 bytes per vertex):
   //   +0 s14.2 x
   //   +2 s14.2 y
   //
   // (note) numSeg = (numPoints - 1)
   //
   Dsdvg_tracecall("[trc] sdvg_DrawLineStripFlatVBO14_2: vboId=%u byteOffset=%u numPoints=%u\n", _vboId, _byteOffset, _numPoints);
   line_strip_flat_14_2.drawLineStripFlatVBO14_2(_vboId,
                                                 _byteOffset,
                                                 _numPoints,
                                                 Dsdvg_pixel_scl(stroke_w * stroke_w_scale)
                                                 );
}

void YAC_CALL sdvg_DrawLineStripFlatVBO32(sUI _vboId, sUI _byteOffset, sUI _numPoints) {
   //
   // VBO vertex format (8 bytes per vertex):
   //   +0 f32 x
   //   +4 f32 y
   //
   // (note) numVerts         = (numPoints * 6)
   // (note) numSeg           = (numPoints - 1)
   // (note) numTri           = (numPoints - 1) * 6
   // (note) numBytesPerPoint = 6*10 = 60
   //
   Dsdvg_tracecall("[trc] sdvg_DrawLineStripFlatVBO32: vboId=%u byteOffset=%u numPoints=%u\n", _vboId, _byteOffset, _numPoints);
   line_strip_flat_32.drawLineStripFlatVBO32(_vboId,
                                             _byteOffset,
                                             _numPoints,
                                             Dsdvg_pixel_scl(stroke_w * stroke_w_scale)
                                             );
}

void YAC_CALL sdvg_DrawLineStripFlatAAVBO32(sUI _vboId, sUI _byteOffset, sUI _numPoints) {
   //
   // VBO vertex format (8 bytes per vertex):
   //   +0 f32 x
   //   +4 f32 y
   //
   // (note) numSeg = (numPoints - 2)
   //
   Dsdvg_tracecall("[trc] sdvg_DrawLineStripFlatAAVBO32: vboId=%u byteOffset=%u numPoints=%u\n", _vboId, _byteOffset, _numPoints);
   ShaderVG_Shape *shape =
      (NULL != current_shape)
      ? current_shape
      : loc_get_default_line_strip_flat_aa_shape_32()
      ;
   loc_DrawLineStripFlatAAVBOPaint(_vboId,
                                   shape,
                                   _byteOffset, _numPoints,
                                   YAC_FALSE/*b14_2*/,
                                   YAC_FALSE/*bBevel*/,
                                   YAC_FALSE/*bMiter*/,
                                   b_aa/*bAA*/,
                                   YAC_FALSE/*bSkipLastLineJoint*/
                                   );
}

void YAC_CALL sdvg_DrawLineStripFlatAAVBO14_2(sUI _vboId, sUI _byteOffset, sUI _numPoints) {
   //
   // VBO vertex format (4 bytes per vertex):
   //   +0 s14.2 x
   //   +2 s14.2 y
   //
   // (note) numSeg = (numPoints - 2)
   //
   Dsdvg_tracecall("[trc] sdvg_DrawLineStripFlatAAVBO14_2: vboId=%u byteOffset=%u numPoints=%u\n", _vboId, _byteOffset, _numPoints);
   ShaderVG_Shape *shape =
      (NULL != current_shape)
      ? current_shape
      : loc_get_default_line_strip_flat_aa_shape_14_2()
      ;
   loc_DrawLineStripFlatAAVBOPaint(_vboId,
                                   shape,
                                   _byteOffset, _numPoints,
                                   YAC_TRUE/*b14_2*/,
                                   YAC_FALSE/*bBevel*/,
                                   YAC_FALSE/*bMiter*/,
                                   b_aa/*bAA*/,
                                   YAC_FALSE/*bSkipLastLineJoint*/
                                   );
}

void YAC_CALL sdvg_DrawLineStripPatternVBO32(sUI _vboId, sUI _byteOffset, sUI _numPoints) {
   //
   // VBO vertex format (12 bytes per vertex):
   //   +0  f32 x
   //   +4  f32 y
   //   +8  f32 patternOff
   //
   // (note) numSeg = (numPoints - 1)
   //
   Dsdvg_tracecall("[trc] sdvg_DrawLineStripPatternVBO32: vboId=%u byteOffset=%u numPoints=%u\n", _vboId, _byteOffset, _numPoints);
   line_strip_pattern_aa_32.drawLineStripPatternAAVBO32(_vboId,
                                                        _byteOffset,
                                                        _numPoints,
                                                        Dsdvg_pixel_scl(stroke_w * stroke_w_scale),
                                                        SHADERVG_AA_RANGE_OFF,
                                                        line_pattern_scale,
                                                        line_pattern_offset
                                                        );
}

void YAC_CALL sdvg_DrawLineStripPatternVBO14_2(sUI _vboId, sUI _byteOffset, sUI _numPoints) {
   //
   // VBO vertex format (6 bytes per vertex):
   //   +0  s14.2 x
   //   +2  s14.2 y
   //   +4  s14.2 patternOff
   //
   // (note) numSeg = (numPoints - 1)
   // (note) numTri = (numPoints - 1) * 6
   // (note) numBytesPerPoint = 6*8 = 48
   //
   Dsdvg_tracecall("[trc] sdvg_DrawLineStripPatternVBO14_2: vboId=%u byteOffset=%u numPoints=%u\n", _vboId, _byteOffset, _numPoints);
   line_strip_pattern_aa_14_2.drawLineStripPatternAAVBO14_2(_vboId,
                                                            _byteOffset,
                                                            _numPoints,
                                                            Dsdvg_pixel_scl(stroke_w * stroke_w_scale),
                                                            SHADERVG_AA_RANGE_OFF,
                                                            line_pattern_scale,
                                                            line_pattern_offset
                                                            );
}

void YAC_CALL sdvg_DrawLineStripPatternDecalVBO32(sUI _vboId, sUI _byteOffset, sUI _numPoints) {
   //
   // VBO vertex format (12 bytes per vertex):
   //   +0  f32 x
   //   +4  f32 y
   //   +8  f32 patternOff
   //
   // (note) numSeg = (numPoints - 1)
   //
   Dsdvg_tracecall("[trc] sdvg_DrawLineStripPatternDecalVBO32: vboId=%u byteOffset=%u numPoints=%u\n", _vboId, _byteOffset, _numPoints);
   line_strip_pattern_decal_aa_32.drawLineStripPatternDecalAAVBO32(_vboId,
                                                                   _byteOffset,
                                                                   _numPoints,
                                                                   decal_alpha,
                                                                   Dsdvg_pixel_scl(stroke_w * stroke_w_scale),
                                                                   SHADERVG_AA_RANGE_OFF,
                                                                   line_pattern_scale,
                                                                   line_pattern_offset
                                                                   );
}

void YAC_CALL sdvg_DrawLineStripPatternDecalVBO14_2(sUI _vboId, sUI _byteOffset, sUI _numPoints) {
   //
   // VBO vertex format (6 bytes per vertex):
   //   +0  s14.2 x
   //   +2  s14.2 y
   //   +4  s14.2 patternOff
   //
   // (note) numSeg = (numPoints - 1)
   //
   Dsdvg_tracecall("[trc] sdvg_DrawLineStripPatternDecalVBO14_2: vboId=%u byteOffset=%u numPoints=%u\n", _vboId, _byteOffset, _numPoints);
   line_strip_pattern_decal_aa_14_2.drawLineStripPatternDecalAAVBO14_2(_vboId,
                                                                       _byteOffset,
                                                                       _numPoints,
                                                                       decal_alpha,
                                                                       Dsdvg_pixel_scl(stroke_w * stroke_w_scale),
                                                                       SHADERVG_AA_RANGE_OFF,
                                                                       line_pattern_scale,
                                                                       line_pattern_offset
                                                                       );
}

void YAC_CALL sdvg_DrawLineStripPatternAAVBO32(sUI _vboId, sUI _byteOffset, sUI _numPoints) {
   //
   // VBO vertex format (12 bytes per vertex):
   //   +0  f32 x
   //   +4  f32 y
   //   +8  f32 patternOff
   //
   // (note) numSeg = (numPoints - 1)
   //
   Dsdvg_tracecall("[trc] sdvg_DrawLineStripPatternAAVBO32: vboId=%u byteOffset=%u numPoints=%u\n", _vboId, _byteOffset, _numPoints);
   const sF32 aaOff = b_aa ? Dsdvg_pixel_scl(stroke_w_aa_off) : 0.0f;
   line_strip_pattern_aa_32.drawLineStripPatternAAVBO32(_vboId,
                                                        _byteOffset,
                                                        _numPoints,
                                                        Dsdvg_pixel_scl(stroke_w * stroke_w_scale) + aaOff,
                                                        b_aa ? Dsdvg_pixel_scl(aa_range) : SHADERVG_AA_RANGE_OFF,
                                                        line_pattern_scale,
                                                        line_pattern_offset
                                                        );
}

void YAC_CALL sdvg_DrawLineStripPatternAAVBO14_2(sUI _vboId, sUI _byteOffset, sUI _numPoints) {
   //
   // VBO vertex format (6 bytes per vertex):
   //   +0  s14.2 x
   //   +2  s14.2 y
   //   +4  s14.2 patternOff
   //
   // (note) numSeg = (numPoints - 1)
   //
   const sF32 aaOff = b_aa ? Dsdvg_pixel_scl(stroke_w_aa_off) : 0.0f;
   Dsdvg_tracecall("[trc] sdvg_DrawLineStripPatternAAVBO14_2: vboId=%u byteOffset=%u numPoints=%u stroke_w=%f stroke_w_scale=%f Dsdvg_pixel_scl=%f aaOff=%f\n", _vboId, _byteOffset, _numPoints, stroke_w, stroke_w_scale, Dsdvg_pixel_scl(1.0f), aaOff);
   line_strip_pattern_aa_14_2.drawLineStripPatternAAVBO14_2(_vboId,
                                                            _byteOffset,
                                                            _numPoints,
                                                            Dsdvg_pixel_scl(stroke_w * stroke_w_scale) + aaOff,
                                                            b_aa ? Dsdvg_pixel_scl(aa_range) : SHADERVG_AA_RANGE_OFF,
                                                            line_pattern_scale,
                                                            line_pattern_offset
                                                            );
}

void YAC_CALL sdvg_DrawLineStripPatternDecalAAVBO32(sUI _vboId, sUI _byteOffset, sUI _numPoints) {
   //
   // VBO vertex format (12 bytes per vertex):
   //   +0  f32 x
   //   +4  f32 y
   //   +8  f32 patternOff
   //
   // (note) numSeg = (numPoints - 1)
   //
   Dsdvg_tracecall("[trc] sdvg_DrawLineStripPatternDecalAAVBO32: vboId=%u byteOffset=%u numPoints=%u\n", _vboId, _byteOffset, _numPoints);
   const sF32 aaOff = b_aa ? Dsdvg_pixel_scl(stroke_w_aa_off) : 0.0f;
   line_strip_pattern_decal_aa_32.drawLineStripPatternDecalAAVBO32(_vboId,
                                                                   _byteOffset,
                                                                   _numPoints,
                                                                   decal_alpha,
                                                                   Dsdvg_pixel_scl(stroke_w * stroke_w_scale) + aaOff,
                                                                   b_aa ? Dsdvg_pixel_scl(aa_range) : SHADERVG_AA_RANGE_OFF,
                                                                   line_pattern_scale,
                                                                   line_pattern_offset
                                                                   );
}

void YAC_CALL sdvg_DrawLineStripPatternDecalAAVBO14_2(sUI _vboId, sUI _byteOffset, sUI _numPoints) {
   //
   // VBO vertex format (6 bytes per vertex):
   //   +0  s14.2 x
   //   +2  s14.2 y
   //   +4  s14.2 patternOff
   //
   // (note) numSeg = (numPoints - 1)
   //
   Dsdvg_tracecall("[trc] sdvg_DrawLineStripPatternDecalAAVBO14_2: vboId=%u byteOffset=%u numPoints=%u\n", _vboId, _byteOffset, _numPoints);
   const sF32 aaOff = b_aa ? Dsdvg_pixel_scl(stroke_w_aa_off) : 0.0f;
   line_strip_pattern_decal_aa_14_2.drawLineStripPatternDecalAAVBO14_2(_vboId,
                                                                       _byteOffset,
                                                                       _numPoints,
                                                                       decal_alpha,
                                                                       Dsdvg_pixel_scl(stroke_w * stroke_w_scale) + aaOff,
                                                                       b_aa ? Dsdvg_pixel_scl(aa_range) : SHADERVG_AA_RANGE_OFF,
                                                                       line_pattern_scale,
                                                                       line_pattern_offset
                                                                       );
}

void YAC_CALL sdvg_DrawLineStripFlatBevelVBO32(sUI _vboId, sUI _byteOffset, sUI _numPoints,
                                               sBool _bSkipLastLineJoint
                                               ) {
   //
   // VBO vertex format (8 bytes per vertex):
   //   +0 f32 x
   //   +4 f32 y
   //
   // (note) numSeg = (numPoints - 1)
   //
   Dsdvg_tracecall("[trc] sdvg_DrawLineStripFlatBevelVBO32: vboId=%u byteOffset=%u numPoints=%u bSkipLastLineJoint=%d\n", _vboId, _byteOffset, _numPoints, _bSkipLastLineJoint);
   ShaderVG_Shape *shape =
      (NULL != current_shape)
      ? current_shape
      : loc_get_default_line_strip_flat_bevel_aa_uniform_shape_32()
      ;
   loc_DrawLineStripFlatAAVBOPaint(_vboId,
                                   shape,
                                   _byteOffset, _numPoints,
                                   YAC_FALSE/*b14_2*/,
                                   YAC_TRUE/*bBevel*/,
                                   YAC_FALSE/*bMiter*/,
                                   YAC_FALSE/*bAA*/,
                                   _bSkipLastLineJoint
                                   );
}

void YAC_CALL sdvg_DrawLineStripFlatBevelVBO14_2(sUI _vboId, sUI _byteOffset, sUI _numPoints,
                                                 sBool _bSkipLastLineJoint
                                                 ) {
   //
   // VBO vertex format (4 bytes per vertex):
   //   +0 s14.2 x
   //   +2 s14.2 y
   //
   // (note) numSeg = (numPoints - 1)
   //
   Dsdvg_tracecall("[trc] sdvg_DrawLineStripFlatBevelVBO14_2: vboId=%u byteOffset=%u numPoints=%u bSkipLastLineJoint=%d\n", _vboId, _byteOffset, _numPoints, _bSkipLastLineJoint);
   ShaderVG_Shape *shape =
      (NULL != current_shape)
      ? current_shape
      : loc_get_default_line_strip_flat_bevel_aa_uniform_shape_14_2()
      ;
   loc_DrawLineStripFlatAAVBOPaint(_vboId,
                                   shape,
                                   _byteOffset, _numPoints,
                                   YAC_TRUE/*b14_2*/,
                                   YAC_TRUE/*bBevel*/,
                                   YAC_FALSE/*bMiter*/,
                                   YAC_FALSE/*bAA*/,
                                   _bSkipLastLineJoint
                                   );
}

void YAC_CALL sdvg_DrawLineStripFlatBevelAAVBO32(sUI _vboId, sUI _byteOffset, sUI _numPoints,
                                                 sBool _bSkipLastLineJoint
                                                 ) {
   //
   // VBO vertex format (8 bytes per vertex):
   //   +0 f32 x
   //   +4 f32 y
   //
   // (note) numSeg = (numPoints - 2)
   //
   Dsdvg_tracecall("[trc] sdvg_DrawLineStripFlatBevelAAVBO32: vboId=%u byteOffset=%u numPoints=%u bSkipLastLineJoint=%d\n", _vboId, _byteOffset, _numPoints, _bSkipLastLineJoint);
   ShaderVG_Shape *shape =
      (NULL != current_shape)
      ? current_shape
      : loc_get_default_line_strip_flat_bevel_aa_uniform_shape_32()
      ;
   loc_DrawLineStripFlatAAVBOPaint(_vboId,
                                   shape,
                                   _byteOffset, _numPoints,
                                   YAC_FALSE/*b14_2*/,
                                   YAC_TRUE/*bBevel*/,
                                   YAC_FALSE/*bMiter*/,
                                   b_aa/*bAA*/,
                                   _bSkipLastLineJoint
                                   );
}

void YAC_CALL sdvg_DrawLineStripFlatBevelAAVBO14_2(sUI _vboId, sUI _byteOffset, sUI _numPoints,
                                                   sBool _bSkipLastLineJoint
                                                   ) {
   //
   // VBO vertex format (4 bytes per vertex):
   //   +0 s14.2 x
   //   +2 s14.2 y
   //
   // (note) numSeg = (numPoints - 2)
   //
   Dsdvg_tracecall("[trc] sdvg_DrawLineStripFlatBevelAAVBO14_2: vboId=%u byteOffset=%u numPoints=%u bSkipLastLineJoint=%d\n", _vboId, _byteOffset, _numPoints, _bSkipLastLineJoint);
   ShaderVG_Shape *shape =
      (NULL != current_shape)
      ? current_shape
      : loc_get_default_line_strip_flat_bevel_aa_uniform_shape_14_2()
      ;
   loc_DrawLineStripFlatAAVBOPaint(_vboId,
                                   shape,
                                   _byteOffset, _numPoints,
                                   YAC_TRUE/*b14_2*/,
                                   YAC_TRUE/*bBevel*/,
                                   YAC_FALSE/*bMiter*/,
                                   b_aa/*bAA*/,
                                   _bSkipLastLineJoint
                                   );
}

void YAC_CALL sdvg_DrawLineStripPatternBevelVBO32(sUI _vboId, sUI _byteOffset, sUI _numPoints,
                                                  sBool _bSkipLastLineJoint
                                                  ) {
   Dsdvg_tracecall("[trc] sdvg_DrawLineStripPatternBevelVBO32: vboId=%u byteOffset=%u numPoints=%u bSkipLastLineJoint=%d\n", _vboId, _byteOffset, _numPoints, _bSkipLastLineJoint);
#ifdef SHADERVG_LINE_JOINTS
   //
   // VBO vertex format (12 bytes per vertex):
   //   +0  f32 x
   //   +4  f32 y
   //   +8  f32 patternOff
   //
   // (note) numSeg = (numPoints - 2)
   // (note) numTri = numSeg * 3 - 1
   //
   line_strip_pattern_bevel_aa_32.drawLineStripPatternBevelAAVBO32(_vboId,
                                                                   _byteOffset,
                                                                   _numPoints,
                                                                   _bSkipLastLineJoint,
                                                                   Dsdvg_pixel_scl(stroke_w * stroke_w_scale),
                                                                   SHADERVG_AA_RANGE_OFF,
                                                                   line_pattern_scale,
                                                                   line_pattern_offset
                                                                   );
#else
   (void)_bSkipLastLineJoint;
   sdvg_DrawLineStripPatternVBO32(_vboId, _byteOffset, _numPoints - 1u);
#endif // SHADERVG_LINE_JOINTS
}

void YAC_CALL sdvg_DrawLineStripPatternBevelVBO14_2(sUI _vboId, sUI _byteOffset, sUI _numPoints,
                                                    sBool _bSkipLastLineJoint
                                                    ) {
   Dsdvg_tracecall("[trc] sdvg_DrawLineStripPatternBevelVBO14_2: vboId=%u byteOffset=%u numPoints=%u bSkipLastLineJoint=%d\n", _vboId, _byteOffset, _numPoints, _bSkipLastLineJoint);
#ifdef SHADERVG_LINE_JOINTS
   //
   // VBO vertex format (6 bytes per vertex):
   //   +0  s14.2 x
   //   +2  s14.2 y
   //   +4  s14.2 patternOff
   //
   // (note) numSeg = (numPoints - 2)
   // (note) numTri = numSeg * 3 - 1
   //
   line_strip_pattern_bevel_aa_14_2.drawLineStripPatternBevelAAVBO14_2(_vboId,
                                                                       _byteOffset,
                                                                       _numPoints,
                                                                       _bSkipLastLineJoint,
                                                                       Dsdvg_pixel_scl(stroke_w * stroke_w_scale),
                                                                       SHADERVG_AA_RANGE_OFF,
                                                                       line_pattern_scale,
                                                                       line_pattern_offset
                                                                       );
#else
   (void)_bSkipLastLineJoint;
   sdvg_DrawLineStripPatternVBO32(_vboId, _byteOffset, _numPoints - 1u);
#endif // SHADERVG_LINE_JOINTS
}

void YAC_CALL sdvg_DrawLineStripPatternBevelAAVBO32(sUI _vboId, sUI _byteOffset, sUI _numPoints,
                                                    sBool _bSkipLastLineJoint
                                                    ) {
   Dsdvg_tracecall("[trc] sdvg_DrawLineStripPatternBevelAAVBO32: vboId=%u byteOffset=%u numPoints=%u bSkipLastLineJoint=%d\n", _vboId, _byteOffset, _numPoints, _bSkipLastLineJoint);
#ifdef SHADERVG_LINE_JOINTS
   //
   // VBO vertex format (12 bytes per vertex):
   //   +0  f32 x
   //   +4  f32 y
   //   +8  f32 patternOff
   //
   // (note) numSeg = (numPoints - 2)
   // (note) numTri = numSeg * 3 - 1
   //
   const sF32 aaOff = b_aa ? Dsdvg_pixel_scl(stroke_w_aa_off) : 0.0f;
   line_strip_pattern_bevel_aa_32.drawLineStripPatternBevelAAVBO32(_vboId,
                                                                   _byteOffset,
                                                                   _numPoints,
                                                                   _bSkipLastLineJoint,
                                                                   Dsdvg_pixel_scl(stroke_w * stroke_w_scale) + aaOff,
                                                                   b_aa ? Dsdvg_pixel_scl(aa_range) : SHADERVG_AA_RANGE_OFF,
                                                                   line_pattern_scale,
                                                                   line_pattern_offset
                                                                   );
#else
   (void)_bSkipLastLineJoint;
   sdvg_DrawLineStripPatternAAVBO32(_vboId, _byteOffset, _numPoints - 1u);
#endif // SHADERVG_LINE_JOINTS
}

void YAC_CALL sdvg_DrawLineStripPatternBevelAAVBO14_2(sUI _vboId, sUI _byteOffset, sUI _numPoints,
                                                      sBool _bSkipLastLineJoint
                                                      ) {
   Dsdvg_tracecall("[trc] sdvg_DrawLineStripPatternBevelAAVBO14_2: vboId=%u byteOffset=%u numPoints=%u bSkipLastLineJoint=%d\n", _vboId, _byteOffset, _numPoints, _bSkipLastLineJoint);
#ifdef SHADERVG_LINE_JOINTS
   //
   // VBO vertex format (6 bytes per vertex):
   //   +0  s14.2 x
   //   +2  s14.2 y
   //   +4  s14.2 patternOff
   //
   // (note) numSeg = (numPoints - 2)
   // (note) numTri = numSeg * 3 - 1
   //
   const sF32 aaOff = b_aa ? Dsdvg_pixel_scl(stroke_w_aa_off) : 0.0f;
   line_strip_pattern_bevel_aa_14_2.drawLineStripPatternBevelAAVBO14_2(_vboId,
                                                                       _byteOffset,
                                                                       _numPoints,
                                                                       _bSkipLastLineJoint,
                                                                       Dsdvg_pixel_scl(stroke_w * stroke_w_scale) + aaOff,
                                                                       b_aa ? Dsdvg_pixel_scl(aa_range) : SHADERVG_AA_RANGE_OFF,
                                                                       line_pattern_scale,
                                                                       line_pattern_offset
                                                                       );
#else
   (void)_bSkipLastLineJoint;
   sdvg_DrawLineStripPatternAAVBO14_2(_vboId, _byteOffset, _numPoints - 1u);
#endif // SHADERVG_LINE_JOINTS
}

void YAC_CALL sdvg_DrawLineStripPatternDecalBevelVBO32(sUI _vboId, sUI _byteOffset, sUI _numPoints,
                                                       sBool _bSkipLastLineJoint
                                                       ) {
   Dsdvg_tracecall("[trc] sdvg_DrawLineStripPatternDecalBevelVBO32: vboId=%u byteOffset=%u numPoints=%u bSkipLastLineJoint=%d\n", _vboId, _byteOffset, _numPoints, _bSkipLastLineJoint);
#ifdef SHADERVG_LINE_JOINTS
   //
   // VBO vertex format (12 bytes per vertex):
   //   +0  f32 x
   //   +4  f32 y
   //   +8  f32 patternOff
   //
   // (note) numSeg = (numPoints - 2)
   // (note) numTri = numSeg * 3 - 1
   //
   line_strip_pattern_decal_bevel_aa_32.drawLineStripPatternDecalBevelAAVBO32(_vboId,
                                                                              _byteOffset,
                                                                              _numPoints,
                                                                              _bSkipLastLineJoint,
                                                                              decal_alpha,
                                                                              Dsdvg_pixel_scl(stroke_w * stroke_w_scale),
                                                                              SHADERVG_AA_RANGE_OFF,
                                                                              line_pattern_scale,
                                                                              line_pattern_offset
                                                                              );
#else
   (void)_bSkipLastLineJoint;
   sdvg_DrawLineStripPatternDecalAAVBO32(_vboId, _byteOffset, _numPoints - 1u);
#endif // SHADERVG_LINE_JOINTS
}

void YAC_CALL sdvg_DrawLineStripPatternDecalBevelVBO14_2(sUI _vboId, sUI _byteOffset, sUI _numPoints,
                                                         sBool _bSkipLastLineJoint
                                                         ) {
   Dsdvg_tracecall("[trc] sdvg_DrawLineStripPatternDecalBevelVBO14_2: vboId=%u byteOffset=%u numPoints=%u bSkipLastLineJoint=%d\n", _vboId, _byteOffset, _numPoints, _bSkipLastLineJoint);
#ifdef SHADERVG_LINE_JOINTS
   //
   // VBO vertex format (6 bytes per vertex):
   //   +0  s14.2 x
   //   +2  s14.2 y
   //   +4  s14.2 patternOff
   //
   // (note) numSeg = (numPoints - 2)
   // (note) numTri = numSeg * 3 - 1
   //
   line_strip_pattern_decal_bevel_aa_14_2.drawLineStripPatternDecalBevelAAVBO14_2(_vboId,
                                                                                  _byteOffset,
                                                                                  _numPoints,
                                                                                  _bSkipLastLineJoint,
                                                                                  decal_alpha,
                                                                                  Dsdvg_pixel_scl(stroke_w * stroke_w_scale),
                                                                                  SHADERVG_AA_RANGE_OFF,
                                                                                  line_pattern_scale,
                                                                                  line_pattern_offset
                                                                                  );
#else
   (void)_bSkipLastLineJoint;
   sdvg_DrawLineStripPatternDecalVBO14_2(_vboId, _byteOffset, _numPoints - 1u);
#endif // SHADERVG_LINE_JOINTS
}

void YAC_CALL sdvg_DrawLineStripPatternDecalBevelAAVBO32(sUI _vboId, sUI _byteOffset, sUI _numPoints,
                                                         sBool _bSkipLastLineJoint
                                                         ) {
   Dsdvg_tracecall("[trc] sdvg_DrawLineStripPatternDecalBevelAAVBO32: vboId=%u byteOffset=%u numPoints=%u bSkipLastLineJoint=%d\n", _vboId, _byteOffset, _numPoints, _bSkipLastLineJoint);
#ifdef SHADERVG_LINE_JOINTS
   //
   // VBO vertex format (12 bytes per vertex):
   //   +0  f32 x
   //   +4  f32 y
   //   +8  f32 patternOff
   //
   // (note) numSeg = (numPoints - 2)
   // (note) numTri = numSeg * 3 - 1
   //
   const sF32 aaOff = b_aa ? Dsdvg_pixel_scl(stroke_w_aa_off) : 0.0f;
   line_strip_pattern_decal_bevel_aa_32.drawLineStripPatternDecalBevelAAVBO32(_vboId,
                                                                              _byteOffset,
                                                                              _numPoints,
                                                                              _bSkipLastLineJoint,
                                                                              decal_alpha,
                                                                              Dsdvg_pixel_scl(stroke_w * stroke_w_scale) + aaOff,
                                                                              b_aa ? Dsdvg_pixel_scl(aa_range) : SHADERVG_AA_RANGE_OFF,
                                                                              line_pattern_scale,
                                                                              line_pattern_offset
                                                                              );
#else
   (void)_bSkipLastLineJoint;
   sdvg_DrawLineStripPatternDecalAAVBO32(_vboId, _byteOffset, _numPoints - 1u);
#endif // SHADERVG_LINE_JOINTS
}

void YAC_CALL sdvg_DrawLineStripPatternDecalBevelAAVBO14_2(sUI _vboId, sUI _byteOffset, sUI _numPoints,
                                                           sBool _bSkipLastLineJoint
                                                           ) {
   Dsdvg_tracecall("[trc] sdvg_DrawLineStripPatternDecalBevelAAVBO14_2: vboId=%u byteOffset=%u numPoints=%u bSkipLastLineJoint=%d\n", _vboId, _byteOffset, _numPoints, _bSkipLastLineJoint);
#ifdef SHADERVG_LINE_JOINTS
   //
   // VBO vertex format (6 bytes per vertex):
   //   +0 s14.2 x
   //   +2 s14.2 y
   //   +4 s14.2 patternOff
   //
   // (note) numSeg = (numPoints - 2)
   // (note) numTri = numSeg * 3 - 1
   //
   const sF32 aaOff = b_aa ? Dsdvg_pixel_scl(stroke_w_aa_off) : 0.0f;
   line_strip_pattern_decal_bevel_aa_14_2.drawLineStripPatternDecalBevelAAVBO14_2(_vboId,
                                                                                  _byteOffset,
                                                                                  _numPoints,
                                                                                  _bSkipLastLineJoint,
                                                                                  decal_alpha,
                                                                                  Dsdvg_pixel_scl(stroke_w * stroke_w_scale) + aaOff,
                                                                                  b_aa ? Dsdvg_pixel_scl(aa_range) : SHADERVG_AA_RANGE_OFF,
                                                                                  line_pattern_scale,
                                                                                  line_pattern_offset
                                                                                  );
#else
   (void)_bSkipLastLineJoint;
   sdvg_DrawLineStripPatternAAVBO14_2(_vboId, _byteOffset, _numPoints - 1u);
#endif // SHADERVG_LINE_JOINTS
}

void YAC_CALL sdvg_DrawLineStripFlatMiterVBO32(sUI _vboId, sUI _byteOffset, sUI _numPoints,
                                               sBool _bSkipLastLineJoint
                                               ) {
   Dsdvg_tracecall("[trc] sdvg_DrawLineStripFlatMiterVBO32: vboId=%u byteOffset=%u numPoints=%u bSkipLastLineJoint=%d\n", _vboId, _byteOffset, _numPoints, _bSkipLastLineJoint);
#ifdef SHADERVG_LINE_JOINTS
   //
   // VBO vertex format (8 bytes per vertex):
   //   +0 f32 x
   //   +4 f32 y
   //
   // (note) numSeg = (numPoints - 2)
   // (note) numTri = numSeg * 3 - 1
   //
   ShaderVG_Shape *shape =
      (NULL != current_shape)
      ? current_shape
      : loc_get_default_line_strip_flat_miter_aa_uniform_shape_32()
      ;
   loc_DrawLineStripFlatAAVBOPaint(_vboId,
                                   shape,
                                   _byteOffset, _numPoints,
                                   YAC_FALSE/*b14_2*/,
                                   YAC_FALSE/*bBevel*/,
                                   YAC_TRUE/*bMiter*/,
                                   YAC_FALSE/*bAA*/,
                                   _bSkipLastLineJoint
                                   );
#else
   (void)_bSkipLastLineJoint;
   sdvg_DrawLineStripFlatVBO32(_vboId, _byteOffset, _numPoints - 1u);
#endif // SHADERVG_LINE_JOINTS
}

void YAC_CALL sdvg_DrawLineStripFlatMiterVBO14_2(sUI _vboId, sUI _byteOffset, sUI _numPoints,
                                                 sBool _bSkipLastLineJoint
                                                 ) {
   Dsdvg_tracecall("[trc] sdvg_DrawLineStripFlatMiterVBO14_2: vboId=%u byteOffset=%u numPoints=%u bSkipLastLineJoint=%d\n", _vboId, _byteOffset, _numPoints, _bSkipLastLineJoint);
#ifdef SHADERVG_LINE_JOINTS
   //
   // VBO vertex format (4 bytes per vertex):
   //   +0 s14.2 x
   //   +2 s14.2 y
   //
   // (note) numSeg = (numPoints - 2)
   // (note) numTri = numSeg * 3 - 1
   //
   ShaderVG_Shape *shape =
      (NULL != current_shape)
      ? current_shape
      : loc_get_default_line_strip_flat_miter_aa_uniform_shape_14_2()
      ;
   loc_DrawLineStripFlatAAVBOPaint(_vboId,
                                   shape,
                                   _byteOffset, _numPoints,
                                   YAC_TRUE/*b14_2*/,
                                   YAC_FALSE/*bBevel*/,
                                   YAC_TRUE/*bMiter*/,
                                   YAC_FALSE/*bAA*/,
                                   _bSkipLastLineJoint
                                   );
#else
   (void)_bSkipLastLineJoint;
   sdvg_DrawLineStripFlatVBO14_2(_vboId, _byteOffset, _numPoints - 1u);
#endif // SHADERVG_LINE_JOINTS
}

void YAC_CALL sdvg_DrawLineStripFlatMiterAAVBO32(sUI _vboId, sUI _byteOffset, sUI _numPoints,
                                                 sBool _bSkipLastLineJoint
                                                 ) {
   Dsdvg_tracecall("[trc] sdvg_DrawLineStripFlatMiterAAVBO32: vboId=%u byteOffset=%u numPoints=%u bSkipLastLineJoint=%d\n", _vboId, _byteOffset, _numPoints, _bSkipLastLineJoint);
#ifdef SHADERVG_LINE_JOINTS
   //
   // VBO vertex format (8 bytes per vertex):
   //   +0 f32 x
   //   +4 f32 y
   //
   // (note) numSeg = (numPoints - 2)
   // (note) numTri = numSeg * 3 - 1
   //
   ShaderVG_Shape *shape =
      (NULL != current_shape)
      ? current_shape
      : loc_get_default_line_strip_flat_miter_aa_uniform_shape_32()
      ;
   loc_DrawLineStripFlatAAVBOPaint(_vboId,
                                   shape,
                                   _byteOffset, _numPoints,
                                   YAC_FALSE/*b14_2*/,
                                   YAC_FALSE/*bBevel*/,
                                   YAC_TRUE/*bMiter*/,
                                   b_aa/*bAA*/,
                                   _bSkipLastLineJoint
                                   );
#else
   (void)_bSkipLastLineJoint;
   sdvg_DrawLineStripFlatAAVBO32(_vboId, _byteOffset, _numPoints - 1u);
#endif // SHADERVG_LINE_JOINTS
}

void YAC_CALL sdvg_DrawLineStripFlatMiterAAVBO14_2(sUI _vboId, sUI _byteOffset, sUI _numPoints,
                                                   sBool _bSkipLastLineJoint
                                                   ) {
   Dsdvg_tracecall("[trc] sdvg_DrawLineStripFlatMiterAAVBO14_2: vboId=%u byteOffset=%u numPoints=%u bSkipLastLineJoint=%d\n", _vboId, _byteOffset, _numPoints, _bSkipLastLineJoint);
#ifdef SHADERVG_LINE_JOINTS
   //
   // VBO vertex format (4 bytes per vertex):
   //   +0 s14.2 x
   //   +2 s14.2 y
   //
   // (note) numSeg = (numPoints - 2)
   // (note) numTri = numSeg * 3 - 1
   //
   ShaderVG_Shape *shape =
      (NULL != current_shape)
      ? current_shape
      : loc_get_default_line_strip_flat_miter_aa_uniform_shape_14_2()
      ;
   loc_DrawLineStripFlatAAVBOPaint(_vboId,
                                   shape,
                                   _byteOffset, _numPoints,
                                   YAC_TRUE/*b14_2*/,
                                   YAC_FALSE/*bBevel*/,
                                   YAC_TRUE/*bMiter*/,
                                   b_aa/*bAA*/,
                                   _bSkipLastLineJoint
                                   );
#else
   (void)_bSkipLastLineJoint;
   sdvg_DrawLineStripFlatAAVBO14_2(_vboId, _byteOffset, _numPoints - 1u);
#endif // SHADERVG_LINE_JOINTS
}

void YAC_CALL sdvg_DrawLineStripPatternMiterVBO32(sUI _vboId, sUI _byteOffset, sUI _numPoints,
                                                  sBool _bSkipLastLineJoint
                                                  ) {
   Dsdvg_tracecall("[trc] sdvg_DrawLineStripPatternMiterVBO32: vboId=%u byteOffset=%u numPoints=%u bSkipLastLineJoint=%d\n", _vboId, _byteOffset, _numPoints, _bSkipLastLineJoint);
#ifdef SHADERVG_LINE_JOINTS
   //
   // VBO vertex format (12 bytes per vertex):
   //   +0  f32 x
   //   +4  f32 y
   //   +8  f32 patternOff
   //
   // (note) numSeg = (numPoints - 2)
   // (note) numTri = numSeg * 3 - 1
   //
   line_strip_pattern_miter_aa_32.drawLineStripPatternMiterAAVBO32(_vboId,
                                                                   _byteOffset,
                                                                   _numPoints,
                                                                   _bSkipLastLineJoint,
                                                                   Dsdvg_pixel_scl(stroke_w * stroke_w_scale),
                                                                   SHADERVG_AA_RANGE_OFF,
                                                                   line_miter_limit,
                                                                   line_pattern_scale,
                                                                   line_pattern_offset
                                                                   );
#else
   (void)_bSkipLastLineJoint;
   sdvg_DrawLineStripPatternVBO32(_vboId, _byteOffset, _numPoints - 1u);
#endif // SHADERVG_LINE_JOINTS
}

void YAC_CALL sdvg_DrawLineStripPatternMiterVBO14_2(sUI _vboId, sUI _byteOffset, sUI _numPoints,
                                                    sBool _bSkipLastLineJoint
                                                    ) {
   Dsdvg_tracecall("[trc] sdvg_DrawLineStripPatternMiterVBO14_2: vboId=%u byteOffset=%u numPoints=%u bSkipLastLineJoint=%d\n", _vboId, _byteOffset, _numPoints, _bSkipLastLineJoint);
#ifdef SHADERVG_LINE_JOINTS
   //
   // VBO vertex format (6 bytes per vertex):
   //   +0  s14.2 x
   //   +2  s14.2 y
   //   +4  s14.2 patternOff
   //
   // (note) numSeg = (numPoints - 2)
   // (note) numTri = numSeg * 3 - 1
   //
   line_strip_pattern_miter_aa_14_2.drawLineStripPatternMiterAAVBO14_2(_vboId,
                                                                       _byteOffset,
                                                                       _numPoints,
                                                                       _bSkipLastLineJoint,
                                                                       Dsdvg_pixel_scl(stroke_w * stroke_w_scale),
                                                                       SHADERVG_AA_RANGE_OFF,
                                                                       line_miter_limit,
                                                                       line_pattern_scale,
                                                                       line_pattern_offset
                                                                       );
#else
   (void)_bSkipLastLineJoint;
   sdvg_DrawLineStripPatternVBO14_2(_vboId, _byteOffset, _numPoints - 1u);
#endif // SHADERVG_LINE_JOINTS
}

void YAC_CALL sdvg_DrawLineStripPatternMiterAAVBO32(sUI _vboId, sUI _byteOffset, sUI _numPoints,
                                                    sBool _bSkipLastLineJoint
                                                    ) {
   Dsdvg_tracecall("[trc] sdvg_DrawLineStripPatternMiterAAVBO32: vboId=%u byteOffset=%u numPoints=%u bSkipLastLineJoint=%d\n", _vboId, _byteOffset, _numPoints, _bSkipLastLineJoint);
#ifdef SHADERVG_LINE_JOINTS
   //
   // VBO vertex format (12 bytes per vertex):
   //   +0  f32 x
   //   +4  f32 y
   //   +8  f32 patternOff
   //
   // (note) numSeg = (numPoints - 2)
   // (note) numTri = numSeg * 3 - 1
   //
   const sF32 aaOff = b_aa ? Dsdvg_pixel_scl(stroke_w_aa_off) : 0.0f;
   line_strip_pattern_miter_aa_32.drawLineStripPatternMiterAAVBO32(_vboId,
                                                                   _byteOffset,
                                                                   _numPoints,
                                                                   _bSkipLastLineJoint,
                                                                   Dsdvg_pixel_scl(stroke_w * stroke_w_scale) + aaOff,
                                                                   b_aa ? Dsdvg_pixel_scl(aa_range) : SHADERVG_AA_RANGE_OFF,
                                                                   line_miter_limit,
                                                                   line_pattern_scale,
                                                                   line_pattern_offset
                                                                   );
#else
   (void)_bSkipLastLineJoint;
   sdvg_DrawLineStripPatternAAVBO32(_vboId, _byteOffset, _numPoints - 1u);
#endif // SHADERVG_LINE_JOINTS
}

void YAC_CALL sdvg_DrawLineStripPatternMiterAAVBO14_2(sUI _vboId, sUI _byteOffset, sUI _numPoints,
                                                      sBool _bSkipLastLineJoint
                                                      ) {
   Dsdvg_tracecall("[trc] sdvg_DrawLineStripPatternMiterAAVBO14_2: vboId=%u byteOffset=%u numPoints=%u bSkipLastLineJoint=%d\n", _vboId, _byteOffset, _numPoints, _bSkipLastLineJoint);
#ifdef SHADERVG_LINE_JOINTS
   //
   // VBO vertex format (6 bytes per vertex):
   //   +0  s14.2 x
   //   +2  s14.2 y
   //   +4  s14.2 patternOff
   //
   // (note) numSeg = (numPoints - 2)
   // (note) numTri = numSeg * 3 - 1
   //
   const sF32 aaOff = b_aa ? Dsdvg_pixel_scl(stroke_w_aa_off) : 0.0f;
   line_strip_pattern_miter_aa_14_2.drawLineStripPatternMiterAAVBO14_2(_vboId,
                                                                       _byteOffset,
                                                                       _numPoints,
                                                                       _bSkipLastLineJoint,
                                                                       Dsdvg_pixel_scl(stroke_w * stroke_w_scale) + aaOff,
                                                                       b_aa ? Dsdvg_pixel_scl(aa_range) : SHADERVG_AA_RANGE_OFF,
                                                                       line_miter_limit,
                                                                       line_pattern_scale,
                                                                       line_pattern_offset
                                                                       );
#else
   (void)_bSkipLastLineJoint;
   sdvg_DrawLineStripPatternAAVBO14_2(_vboId, _byteOffset, _numPoints - 1u);
#endif // SHADERVG_LINE_JOINTS
}

void YAC_CALL sdvg_DrawLineStripPatternDecalMiterVBO32(sUI _vboId, sUI _byteOffset, sUI _numPoints,
                                                       sBool _bSkipLastLineJoint
                                                       ) {
   Dsdvg_tracecall("[trc] sdvg_DrawLineStripPatternDecalMiterVBO32: vboId=%u byteOffset=%u numPoints=%u bSkipLastLineJoint=%d\n", _vboId, _byteOffset, _numPoints, _bSkipLastLineJoint);
#ifdef SHADERVG_LINE_JOINTS
   //
   // VBO vertex format (12 bytes per vertex):
   //   +0  f32 x
   //   +4  f32 y
   //   +8  f32 patternOff
   //
   // (note) numSeg = (numPoints - 2)
   // (note) numTri = numSeg * 3 - 1
   //
   line_strip_pattern_decal_miter_aa_32.drawLineStripPatternDecalMiterAAVBO32(_vboId,
                                                                              _byteOffset,
                                                                              _numPoints,
                                                                              _bSkipLastLineJoint,
                                                                              decal_alpha,
                                                                              Dsdvg_pixel_scl(stroke_w * stroke_w_scale),
                                                                              SHADERVG_AA_RANGE_OFF,
                                                                              line_miter_limit,
                                                                              line_pattern_scale,
                                                                              line_pattern_offset
                                                                              );
#else
   (void)_bSkipLastLineJoint;
   sdvg_DrawLineStripPatternDecalVBO32(_vboId, _byteOffset, _numPoints - 1u);
#endif // SHADERVG_LINE_JOINTS
}

void YAC_CALL sdvg_DrawLineStripPatternDecalMiterVBO14_2(sUI _vboId, sUI _byteOffset, sUI _numPoints,
                                                         sBool _bSkipLastLineJoint
                                                         ) {
   Dsdvg_tracecall("[trc] sdvg_DrawLineStripPatternDecalMiterVBO14_2: vboId=%u byteOffset=%u numPoints=%u bSkipLastLineJoint=%d\n", _vboId, _byteOffset, _numPoints, _bSkipLastLineJoint);
#ifdef SHADERVG_LINE_JOINTS
   //
   // VBO vertex format (6 bytes per vertex):
   //   +0  s14.2 x
   //   +2  s14.2 y
   //   +4  s14.2 patternOff
   //
   // (note) numSeg = (numPoints - 2)
   // (note) numTri = numSeg * 3 - 1
   //
   line_strip_pattern_decal_miter_aa_14_2.drawLineStripPatternDecalMiterAAVBO14_2(_vboId,
                                                                                  _byteOffset,
                                                                                  _numPoints,
                                                                                  _bSkipLastLineJoint,
                                                                                  decal_alpha,
                                                                                  Dsdvg_pixel_scl(stroke_w * stroke_w_scale),
                                                                                  SHADERVG_AA_RANGE_OFF,
                                                                                  line_miter_limit,
                                                                                  line_pattern_scale,
                                                                                  line_pattern_offset
                                                                                  );
#else
   (void)_bSkipLastLineJoint;
   sdvg_DrawLineStripPatternDecalVBO14_2(_vboId, _byteOffset, _numPoints - 1u);
#endif // SHADERVG_LINE_JOINTS
}

void YAC_CALL sdvg_DrawLineStripPatternDecalMiterAAVBO32(sUI _vboId, sUI _byteOffset, sUI _numPoints,
                                                         sBool _bSkipLastLineJoint
                                                         ) {
   Dsdvg_tracecall("[trc] sdvg_DrawLineStripPatternDecalMiterAAVBO32: vboId=%u byteOffset=%u numPoints=%u bSkipLastLineJoint=%d\n", _vboId, _byteOffset, _numPoints, _bSkipLastLineJoint);
#ifdef SHADERVG_LINE_JOINTS
   //
   // VBO vertex format (12 bytes per vertex):
   //   +0  f32 x
   //   +4  f32 y
   //   +8  f32 patternOff
   //
   // (note) numSeg = (numPoints - 2)
   // (note) numTri = numSeg * 3 - 1
   //
   const sF32 aaOff = b_aa ? Dsdvg_pixel_scl(stroke_w_aa_off) : 0.0f;
   line_strip_pattern_decal_miter_aa_32.drawLineStripPatternDecalMiterAAVBO32(_vboId,
                                                                              _byteOffset,
                                                                              _numPoints,
                                                                              _bSkipLastLineJoint,
                                                                              decal_alpha,
                                                                              Dsdvg_pixel_scl(stroke_w * stroke_w_scale) + aaOff,
                                                                              b_aa ? Dsdvg_pixel_scl(aa_range) : SHADERVG_AA_RANGE_OFF,
                                                                              line_miter_limit,
                                                                              line_pattern_scale,
                                                                              line_pattern_offset
                                                                              );
#else
   (void)_bSkipLastLineJoint;
   sdvg_DrawLineStripPatternDecalAAVBO32(_vboId, _byteOffset, _numPoints - 1u);
#endif // SHADERVG_LINE_JOINTS
}

void YAC_CALL sdvg_DrawLineStripPatternDecalMiterAAVBO14_2(sUI _vboId, sUI _byteOffset, sUI _numPoints,
                                                           sBool _bSkipLastLineJoint
                                                           ) {
   Dsdvg_tracecall("[trc] sdvg_DrawLineStripPatternDecalMiterAAVBO14_2: vboId=%u byteOffset=%u numPoints=%u bSkipLastLineJoint=%d\n", _vboId, _byteOffset, _numPoints, _bSkipLastLineJoint);
#ifdef SHADERVG_LINE_JOINTS
   //
   // VBO vertex format (6 bytes per vertex):
   //   +0 s14.2 x
   //   +2 s14.2 y
   //   +4 s14.2 patternOff
   //
   // (note) numSeg = (numPoints - 2)
   // (note) numTri = numSeg * 3 - 1
   //
   const sF32 aaOff = b_aa ? Dsdvg_pixel_scl(stroke_w_aa_off) : 0.0f;
   line_strip_pattern_decal_miter_aa_14_2.drawLineStripPatternDecalMiterAAVBO14_2(_vboId,
                                                                                  _byteOffset,
                                                                                  _numPoints,
                                                                                  _bSkipLastLineJoint,
                                                                                  decal_alpha,
                                                                                  Dsdvg_pixel_scl(stroke_w * stroke_w_scale) + aaOff,
                                                                                  b_aa ? Dsdvg_pixel_scl(aa_range) : SHADERVG_AA_RANGE_OFF,
                                                                                  line_miter_limit,
                                                                                  line_pattern_scale,
                                                                                  line_pattern_offset
                                                                                  );
#else
   (void)_bSkipLastLineJoint;
   sdvg_DrawLineStripPatternDecalAAVBO14_2(_vboId, _byteOffset, _numPoints - 1u);
#endif // SHADERVG_LINE_JOINTS
}

void YAC_CALL sdvg_DrawLinesFlatVBO32(sUI _vboId, sUI _byteOffset, sUI _numPoints) {
   //
   // VBO vertex format (8 bytes per vertex):
   //   +0 f32 x
   //   +4 f32 y
   //
   // (note) numSeg = (numPoints / 2)
   //
   Dsdvg_tracecall("[trc] sdvg_DrawLinesFlatVBO32: vboId=%u byteOffset=%u numPoints=%u stroke_w=%f (scaled=%f)\n", _vboId, _byteOffset, _numPoints, stroke_w, Dsdvg_pixel_scl(stroke_w));
   lines_flat_aa_32.drawLinesFlatAAVBO32(_vboId,
                                         _byteOffset,
                                         _numPoints,
                                         Dsdvg_pixel_scl(stroke_w * stroke_w_scale),
                                         SHADERVG_AA_RANGE_OFF
                                         );
}

void YAC_CALL sdvg_DrawLinesFlatVBO14_2(sUI _vboId, sUI _byteOffset, sUI _numPoints) {
   //
   // VBO vertex format (4 bytes per vertex):
   //   +0 s14.2 x
   //   +2 s14.2 y
   //
   // (note) numSeg = (numPoints / 2)
   //
   Dsdvg_tracecall("[trc] sdvg_DrawLinesFlatVBO14_2: vboId=%u byteOffset=%u numPoints=%u stroke_w=%f (scaled=%f)\n", _vboId, _byteOffset, _numPoints, stroke_w, Dsdvg_pixel_scl(stroke_w * stroke_w_scale));
   lines_flat_aa_14_2.drawLinesFlatAAVBO14_2(_vboId,
                                             _byteOffset,
                                             _numPoints,
                                             Dsdvg_pixel_scl(stroke_w * stroke_w_scale),
                                             SHADERVG_AA_RANGE_OFF
                                             );
}

void YAC_CALL sdvg_DrawLinesFlatAAVBO32(sUI _vboId, sUI _byteOffset, sUI _numPoints) {
   //
   // VBO vertex format (8 bytes per vertex):
   //   +0 f32 x
   //   +4 f32 y
   //
   // (note) numSeg = (numPoints / 2)
   //
   const sF32 aaOff = b_aa ? Dsdvg_pixel_scl(stroke_w_aa_off) : 0.0f;
   Dsdvg_tracecall("[trc] sdvg_DrawLinesFlatAAVBO32: vboId=%u byteOffset=%u numPoints=%u stroke_w=%f (scaled=%f)\n", _vboId, _byteOffset, _numPoints, stroke_w, Dsdvg_pixel_scl(stroke_w * stroke_w_scale));
   lines_flat_aa_32.drawLinesFlatAAVBO32(_vboId,
                                         _byteOffset,
                                         _numPoints,
                                         Dsdvg_pixel_scl(stroke_w * stroke_w_scale) + aaOff,
                                         b_aa ? Dsdvg_pixel_scl(aa_range) : SHADERVG_AA_RANGE_OFF
                                         );
}

void YAC_CALL sdvg_DrawLinesFlatAAVBO14_2(sUI _vboId, sUI _byteOffset, sUI _numPoints) {
   //
   // VBO vertex format (4 bytes per vertex):
   //   +0 s14.2 x
   //   +2 s14.2 y
   //
   // (note) numSeg = (numPoints / 2)
   //
   const sF32 aaOff = b_aa ? Dsdvg_pixel_scl(stroke_w_aa_off) : 0.0f;
   Dsdvg_tracecall("[trc] sdvg_DrawLinesFlatAAVBO14_2: vboId=%u byteOffset=%u numPoints=%u stroke_w=%f (scaled=%f)\n", _vboId, _byteOffset, _numPoints, stroke_w, Dsdvg_pixel_scl(stroke_w * stroke_w_scale));
   lines_flat_aa_14_2.drawLinesFlatAAVBO14_2(_vboId,
                                             _byteOffset,
                                             _numPoints,
                                             Dsdvg_pixel_scl(stroke_w * stroke_w_scale) + aaOff,
                                             b_aa ? Dsdvg_pixel_scl(aa_range) : SHADERVG_AA_RANGE_OFF
                                             );
}

void YAC_CALL sdvg_DrawLinesGouraudVBO32(sUI _vboId, sUI _byteOffset, sUI _numPoints) {
   //
   // VBO vertex format (12 bytes per vertex):
   //    +0 u8  r
   //    +1 u8  g
   //    +2 u8  b
   //    +3 u8  a
   //    +4 f32 x
   //    +8 f32 y
   //
   Dsdvg_tracecall("[trc] sdvg_DrawLinesGouraudVBO32: vboId=%u byteOffset=%u numPoints=%u stroke_w=%f (scaled=%f)\n", _vboId, _byteOffset, _numPoints, stroke_w, Dsdvg_pixel_scl(stroke_w * stroke_w_scale));
   lines_gouraud_aa_32.drawLinesGouraudAAVBO32(_vboId,
                                               _byteOffset,
                                               _numPoints,
                                               Dsdvg_pixel_scl(stroke_w * stroke_w_scale),
                                               SHADERVG_AA_RANGE_OFF
                                               );
}

void YAC_CALL sdvg_DrawLinesGouraudVBO14_2(sUI _vboId, sUI _byteOffset, sUI _numPoints) {
   //
   // VBO vertex format (8 bytes per vertex):
   //    +0 u8    r
   //    +1 u8    g
   //    +2 u8    b
   //    +3 u8    a
   //    +4 s14.2 x
   //    +6 s14.2 y
   //
   Dsdvg_tracecall("[trc] sdvg_DrawLinesGouraudVBO14_2: vboId=%u byteOffset=%u numPoints=%u stroke_w=%f (scaled=%f)\n", _vboId, _byteOffset, _numPoints, stroke_w, Dsdvg_pixel_scl(stroke_w * stroke_w_scale));
   lines_gouraud_aa_14_2.drawLinesGouraudAAVBO14_2(_vboId,
                                                   _byteOffset,
                                                   _numPoints,
                                                   Dsdvg_pixel_scl(stroke_w * stroke_w_scale),
                                                   SHADERVG_AA_RANGE_OFF
                                                   );
}

void YAC_CALL sdvg_DrawLinesGouraudAAVBO32(sUI _vboId, sUI _byteOffset, sUI _numPoints) {
   //
   // VBO vertex format (12 bytes per vertex):
   //    +0 u8  r
   //    +1 u8  g
   //    +2 u8  b
   //    +3 u8  a
   //    +4 f32 x
   //    +8 f32 y
   //
   const sF32 aaOff = b_aa ? Dsdvg_pixel_scl(stroke_w_aa_off) : 0.0f;
   Dsdvg_tracecall("[trc] sdvg_DrawLinesGouraudAAVBO32: vboId=%u byteOffset=%u numPoints=%u stroke_w=%f (scaled=%f)\n", _vboId, _byteOffset, _numPoints, stroke_w, Dsdvg_pixel_scl(stroke_w * stroke_w_scale));
   lines_gouraud_aa_32.drawLinesGouraudAAVBO32(_vboId,
                                               _byteOffset,
                                               _numPoints,
                                               Dsdvg_pixel_scl(stroke_w * stroke_w_scale) + aaOff,
                                               b_aa ? Dsdvg_pixel_scl(aa_range) : SHADERVG_AA_RANGE_OFF
                                               );
}

void YAC_CALL sdvg_DrawLinesGouraudAAVBO14_2(sUI _vboId, sUI _byteOffset, sUI _numPoints) {
   //
   // VBO vertex format (8 bytes per vertex):
   //    +0 u8    r
   //    +1 u8    g
   //    +2 u8    b
   //    +3 u8    a
   //    +4 s14.2 x
   //    +6 s14.2 y
   //
   const sF32 aaOff = b_aa ? Dsdvg_pixel_scl(stroke_w_aa_off) : 0.0f;
   Dsdvg_tracecall("[trc] sdvg_DrawLinesGouraudAAVBO32: vboId=%u byteOffset=%u numPoints=%u stroke_w=%f (scaled=%f)\n", _vboId, _byteOffset, _numPoints, stroke_w, Dsdvg_pixel_scl(stroke_w * stroke_w_scale));
   lines_gouraud_aa_14_2.drawLinesGouraudAAVBO14_2(_vboId,
                                                   _byteOffset,
                                                   _numPoints,
                                                   Dsdvg_pixel_scl(stroke_w * stroke_w_scale) + aaOff,
                                                   b_aa ? Dsdvg_pixel_scl(aa_range) : SHADERVG_AA_RANGE_OFF
                                                   );
}

void YAC_CALL sdvg_DrawLinesPatternVBO32(sUI _vboId, sUI _byteOffset, sUI _numPoints) {
   //
   // VBO vertex format (12 bytes per vertex):
   //   +0 f32 x
   //   +4 f32 y
   //   +8 f32 patternOff
   //
   // (note) numVerts         = (numPoints-1) * 6
   // (note) numSeg           = (numPoints / 2)
   // (note) numTri           = (numPoints-1) * 2
   //
   Dsdvg_tracecall("[trc] sdvg_DrawLinesPatternVBO32: vboId=%u byteOffset=%u numPoints=%u stroke_w=%f (scaled=%f)\n", _vboId, _byteOffset, _numPoints, stroke_w, Dsdvg_pixel_scl(stroke_w * stroke_w_scale));
   lines_pattern_aa_32.drawLinesPatternAAVBO32(_vboId,
                                               _byteOffset,
                                               _numPoints,
                                               Dsdvg_pixel_scl(stroke_w * stroke_w_scale),
                                               SHADERVG_AA_RANGE_OFF,
                                               line_pattern_scale,
                                               line_pattern_offset
                                               );
}

void YAC_CALL sdvg_DrawLinesPatternVBO14_2(sUI _vboId, sUI _byteOffset, sUI _numPoints) {
   //
   // VBO vertex format (6 bytes per vertex):
   //   +0 s14.2 x
   //   +2 s14.2 y
   //   +4 s14.2 patternOff
   //
   // (note) numVerts         = (numPoints-1) * 6
   // (note) numSeg           = (numPoints / 2)
   // (note) numTri           = (numPoints-1) * 2
   //
   Dsdvg_tracecall("[trc] sdvg_DrawLinesPatternVBO14_2: vboId=%u byteOffset=%u numPoints=%u stroke_w=%f (scaled=%f)\n", _vboId, _byteOffset, _numPoints, stroke_w, Dsdvg_pixel_scl(stroke_w * stroke_w_scale));
   lines_pattern_aa_14_2.drawLinesPatternAAVBO14_2(_vboId,
                                                   _byteOffset,
                                                   _numPoints,
                                                   Dsdvg_pixel_scl(stroke_w * stroke_w_scale),
                                                   SHADERVG_AA_RANGE_OFF,
                                                   line_pattern_scale,
                                                   line_pattern_offset
                                                   );
}

void YAC_CALL sdvg_DrawLinesPatternAAVBO32(sUI _vboId, sUI _byteOffset, sUI _numPoints) {
   //
   // VBO vertex format (12 bytes per vertex):
   //   +0 f32 x
   //   +4 f32 y
   //   +8 f32 patternOff
   //
   // (note) numVerts         = (numPoints-1) * 6
   // (note) numSeg           = (numPoints / 2)
   // (note) numTri           = (numPoints-1) * 2
   //
   const sF32 aaOff = b_aa ? Dsdvg_pixel_scl(stroke_w_aa_off) : 0.0f;
   Dsdvg_tracecall("[trc] sdvg_DrawLinesPatternAAVBO32: vboId=%u byteOffset=%u numPoints=%u stroke_w=%f (scaled=%f)\n", _vboId, _byteOffset, _numPoints, stroke_w, Dsdvg_pixel_scl(stroke_w * stroke_w_scale));
   lines_pattern_aa_32.drawLinesPatternAAVBO32(_vboId,
                                               _byteOffset,
                                               _numPoints,
                                               Dsdvg_pixel_scl(stroke_w * stroke_w_scale) + aaOff,
                                               b_aa ? Dsdvg_pixel_scl(aa_range) : SHADERVG_AA_RANGE_OFF,
                                               line_pattern_scale,
                                               line_pattern_offset
                                               );
}

void YAC_CALL sdvg_DrawLinesPatternAAVBO14_2(sUI _vboId, sUI _byteOffset, sUI _numPoints) {
   //
   // VBO vertex format (6 bytes per vertex):
   //   +0 s14.2 x
   //   +2 s14.2 y
   //   +4 s14.2 patternOff
   //
   // (note) numVerts         = (numPoints-1) * 6
   // (note) numSeg           = (numPoints / 2)
   // (note) numTri           = (numPoints-1) * 2
   //
   const sF32 aaOff = b_aa ? Dsdvg_pixel_scl(stroke_w_aa_off) : 0.0f;
   Dsdvg_tracecall("[trc] sdvg_DrawLinesFlatAAVBO14_2: vboId=%u byteOffset=%u numPoints=%u stroke_w=%f (scaled=%f)\n", _vboId, _byteOffset, _numPoints, stroke_w, Dsdvg_pixel_scl(stroke_w * stroke_w_scale));
   lines_pattern_aa_14_2.drawLinesPatternAAVBO14_2(_vboId,
                                                   _byteOffset,
                                                   _numPoints,
                                                   Dsdvg_pixel_scl(stroke_w * stroke_w_scale) + aaOff,
                                                   b_aa ? Dsdvg_pixel_scl(aa_range) : SHADERVG_AA_RANGE_OFF,
                                                   line_pattern_scale,
                                                   line_pattern_offset
                                                   );
}

void YAC_CALL sdvg_DrawPointsSquareVBO32(sUI _vboId, sUI _byteOffset, sUI _numPoints) {
   //
   // VBO vertex format (8 bytes per vertex):
   //   +0 f32 x
   //   +4 f32 y
   //
   Dsdvg_tracecall("[trc] sdvg_DrawPointsSquareVBO32: vboId=%u byteOffset=%u numPoints=%u point_radius=%f (scaled=%f)\n", _vboId, _byteOffset, _numPoints, point_radius, Dsdvg_pixel_scl(point_radius));
   points_square_aa_32.drawPointsSquareAAVBO32(_vboId,
                                               _byteOffset,
                                               _numPoints,
                                               Dsdvg_pixel_scl(point_radius * point_scale),
                                               SHADERVG_AA_RANGE_OFF
                                               );
}

void YAC_CALL sdvg_DrawPointsSquareVBO14_2(sUI _vboId, sUI _byteOffset, sUI _numPoints) {
   //
   // VBO vertex format (4 bytes per vertex):
   //   +0 s14.2 x
   //   +2 s14.2 y
   //
   Dsdvg_tracecall("[trc] sdvg_DrawPointsSquareVBO14_2: vboId=%u byteOffset=%u numPoints=%u point_radius=%f (scaled=%f)\n", _vboId, _byteOffset, _numPoints, point_radius, Dsdvg_pixel_scl(point_radius));
   points_square_aa_14_2.drawPointsSquareAAVBO14_2(_vboId,
                                                   _byteOffset,
                                                   _numPoints,
                                                   Dsdvg_pixel_scl(point_radius * point_scale),
                                                   SHADERVG_AA_RANGE_OFF
                                                   );
}

void YAC_CALL sdvg_DrawPointsSquareAAVBO32(sUI _vboId, sUI _byteOffset, sUI _numPoints) {
   //
   // VBO vertex format (8 bytes per vertex):
   //   +0 f32 x
   //   +4 f32 y
   //
   const sF32 aaOff = b_aa ? Dsdvg_pixel_scl(SHADERVG_POINTS_AA_RADIUS_OFFSET) : 0.0f;
   Dsdvg_tracecall("[trc] sdvg_DrawPointsSquareAAVBO32: vboId=%u byteOffset=%u numPoints=%u point_radius=%f (scaled=%f)\n", _vboId, _byteOffset, _numPoints, point_radius, Dsdvg_pixel_scl(point_radius));
   points_square_aa_32.drawPointsSquareAAVBO32(_vboId,
                                               _byteOffset,
                                               _numPoints,
                                               Dsdvg_pixel_scl(point_radius * point_scale) + aaOff,
                                               b_aa ? Dsdvg_pixel_scl(aa_range) : SHADERVG_AA_RANGE_OFF
                                               );
}

void YAC_CALL sdvg_DrawPointsSquareAAVBO14_2(sUI _vboId, sUI _byteOffset, sUI _numPoints) {
   //
   // VBO vertex format (4 bytes per vertex):
   //   +0 s14.2 x
   //   +2 s14.2 y
   //
   const sF32 aaOff = b_aa ? Dsdvg_pixel_scl(SHADERVG_POINTS_AA_RADIUS_OFFSET) : 0.0f;
   Dsdvg_tracecall("[trc] sdvg_DrawPointsSquareAAVBO14_2: vboId=%u byteOffset=%u numPoints=%u point_radius=%f (scaled=%f)\n", _vboId, _byteOffset, _numPoints, point_radius, Dsdvg_pixel_scl(point_radius));
   points_square_aa_14_2.drawPointsSquareAAVBO14_2(_vboId,
                                                   _byteOffset,
                                                   _numPoints,
                                                   Dsdvg_pixel_scl(point_radius * point_scale) + aaOff,
                                                   b_aa ? Dsdvg_pixel_scl(aa_range) : SHADERVG_AA_RANGE_OFF
                                                   );
}

void YAC_CALL sdvg_DrawPointsSquareGouraudVBO32(sUI _vboId, sUI _byteOffset, sUI _numPoints) {
   //
   // VBO vertex format (12 bytes per vertex):
   //   +0 u8  r
   //   +1 u8  g
   //   +2 u8  b
   //   +3 u8  a
   //   +4 f32 x
   //   +8 f32 y
   //
   Dsdvg_tracecall("[trc] sdvg_DrawPointsSquareGouraudVBO32: vboId=%u byteOffset=%u numPoints=%u point_radius=%f (scaled=%f)\n", _vboId, _byteOffset, _numPoints, point_radius, Dsdvg_pixel_scl(point_radius));
   points_square_gouraud_aa_32.drawPointsSquareGouraudAAVBO32(_vboId,
                                                              _byteOffset,
                                                              _numPoints,
                                                              Dsdvg_pixel_scl(point_radius * point_scale),
                                                              SHADERVG_AA_RANGE_OFF
                                                              );
}

void YAC_CALL sdvg_DrawPointsSquareGouraudVBO14_2(sUI _vboId, sUI _byteOffset, sUI _numPoints) {
   //
   // VBO vertex format (8 bytes per vertex):
   //   +0 u8    r
   //   +1 u8    g
   //   +2 u8    b
   //   +3 u8    a
   //   +4 s14.2 x
   //   +6 s14.2 y
   //
   Dsdvg_tracecall("[trc] sdvg_DrawPointsSquareGouraudVBO14_2: vboId=%u byteOffset=%u numPoints=%u point_radius=%f (scaled=%f)\n", _vboId, _byteOffset, _numPoints, point_radius, Dsdvg_pixel_scl(point_radius));
   points_square_gouraud_aa_14_2.drawPointsSquareGouraudAAVBO14_2(_vboId,
                                                                  _byteOffset,
                                                                  _numPoints,
                                                                  Dsdvg_pixel_scl(point_radius * point_scale),
                                                                  SHADERVG_AA_RANGE_OFF
                                                                  );
}

void YAC_CALL sdvg_DrawPointsSquareGouraudAAVBO32(sUI _vboId, sUI _byteOffset, sUI _numPoints) {
   //
   // VBO vertex format (12 bytes per vertex):
   //   +0 u8  r
   //   +1 u8  g
   //   +2 u8  b
   //   +3 u8  a
   //   +4 f32 x
   //   +8 f32 y
   //
   const sF32 aaOff = b_aa ? Dsdvg_pixel_scl(SHADERVG_POINTS_AA_RADIUS_OFFSET) : 0.0f;
   Dsdvg_tracecall("[trc] sdvg_DrawPointsSquareGouraudAAVBO32: vboId=%u byteOffset=%u numPoints=%u point_radius=%f (scaled=%f)\n", _vboId, _byteOffset, _numPoints, point_radius, Dsdvg_pixel_scl(point_radius));
   points_square_gouraud_aa_32.drawPointsSquareGouraudAAVBO32(_vboId,
                                                              _byteOffset,
                                                              _numPoints,
                                                              Dsdvg_pixel_scl(point_radius * point_scale) + aaOff,
                                                              b_aa ? Dsdvg_pixel_scl(aa_range) : SHADERVG_AA_RANGE_OFF
                                                              );
}

void YAC_CALL sdvg_DrawPointsSquareGouraudAAVBO14_2(sUI _vboId, sUI _byteOffset, sUI _numPoints) {
   //
   // VBO vertex format (8 bytes per vertex):
   //   +0 u8    r
   //   +1 u8    g
   //   +2 u8    b
   //   +3 u8    a
   //   +4 s14.2 x
   //   +6 s14.2 y
   //
   const sF32 aaOff = b_aa ? Dsdvg_pixel_scl(SHADERVG_POINTS_AA_RADIUS_OFFSET) : 0.0f;
   Dsdvg_tracecall("[trc] sdvg_DrawPointsSquareGouraudAAVBO14_2: vboId=%u byteOffset=%u numPoints=%u point_radius=%f (scaled=%f)\n", _vboId, _byteOffset, _numPoints, point_radius, Dsdvg_pixel_scl(point_radius));
   points_square_gouraud_aa_14_2.drawPointsSquareGouraudAAVBO14_2(_vboId,
                                                                  _byteOffset,
                                                                  _numPoints,
                                                                  Dsdvg_pixel_scl(point_radius * point_scale) + aaOff,
                                                                  b_aa ? Dsdvg_pixel_scl(aa_range) : SHADERVG_AA_RANGE_OFF
                                                                  );
}

void YAC_CALL sdvg_DrawPointsRoundVBO32(sUI _vboId, sUI _byteOffset, sUI _numPoints) {
   //
   // VBO vertex format (8 bytes per vertex):
   //   +0 f32 x
   //   +4 f32 y
   //
   Dsdvg_tracecall("[trc] sdvg_DrawPointsRoundVBO32: vboId=%u byteOffset=%u numPoints=%u point_radius=%f (scaled=%f)\n", _vboId, _byteOffset, _numPoints, point_radius, Dsdvg_pixel_scl(point_radius));
   sBool bFillGA = YAC_FALSE;
   sBool bStrokeGA = YAC_TRUE;
   ShaderVG_Shape *shape = loc_get_default_points_round_aa_shape_32(&bFillGA, &bStrokeGA);
   shape->drawPointsRoundAAVBO32Paint(_vboId,
                                      _byteOffset,
                                      _numPoints,
                                      bFillGA,
                                      bStrokeGA,
                                      decal_alpha,
                                      Dsdvg_pixel_scl(point_radius * point_scale),
                                      SHADERVG_AA_RANGE_OFF
                                      );
}

void YAC_CALL sdvg_DrawPointsRoundAAVBO32(sUI _vboId, sUI _byteOffset, sUI _numPoints) {
   //
   // VBO vertex format (8 bytes per vertex):
   //   +0 f32 x
   //   +4 f32 y
   //
   const sF32 aaOff = b_aa ? Dsdvg_pixel_scl(SHADERVG_POINTS_AA_RADIUS_OFFSET) : 0.0f;
   Dsdvg_tracecall("[trc] sdvg_DrawPointsRoundAAVBO32: vboId=%u byteOffset=%u numPoints=%u point_radius=%f (scaled=%f)\n", _vboId, _byteOffset, _numPoints, point_radius, Dsdvg_pixel_scl(point_radius));
   sBool bFillGA = YAC_FALSE;
   sBool bStrokeGA = YAC_TRUE;
   ShaderVG_Shape *shape = loc_get_default_points_round_aa_shape_32(&bFillGA, &bStrokeGA);
   shape->drawPointsRoundAAVBO32Paint(_vboId,
                                      _byteOffset,
                                      _numPoints,
                                      bFillGA,
                                      bStrokeGA,
                                      decal_alpha,
                                      Dsdvg_pixel_scl(point_radius * point_scale) + aaOff,
                                      b_aa ? Dsdvg_pixel_scl(aa_range) : SHADERVG_AA_RANGE_OFF
                                      );
}

void YAC_CALL sdvg_DrawPointsRoundVBO14_2(sUI _vboId, sUI _byteOffset, sUI _numPoints) {
   //
   // VBO vertex format (4 bytes per vertex):
   //   +0 s14.2 x
   //   +2 s14.2 y
   //
   Dsdvg_tracecall("[trc] sdvg_DrawPointsRoundVBO14_2: vboId=%u byteOffset=%u numPoints=%u point_radius=%f (scaled=%f)\n", _vboId, _byteOffset, _numPoints, point_radius, Dsdvg_pixel_scl(point_radius));
   sBool bFillGA = YAC_FALSE;
   sBool bStrokeGA = YAC_TRUE;
   ShaderVG_Shape *shape = loc_get_default_points_round_aa_shape_14_2(&bFillGA, &bStrokeGA);
   shape->drawPointsRoundAAVBO14_2Paint(_vboId,
                                        _byteOffset,
                                        _numPoints,
                                        bFillGA,
                                        bStrokeGA,
                                        decal_alpha,
                                        Dsdvg_pixel_scl(point_radius * point_scale),
                                        SHADERVG_AA_RANGE_OFF
                                        );
}

void YAC_CALL sdvg_DrawPointsRoundAAVBO14_2(sUI _vboId, sUI _byteOffset, sUI _numPoints) {
   //
   // VBO vertex format (4 bytes per vertex):
   //   +0 s14.2 x
   //   +2 s14.2 y
   //
   const sF32 aaOff = b_aa ? Dsdvg_pixel_scl(SHADERVG_POINTS_AA_RADIUS_OFFSET) : 0.0f;
   Dsdvg_tracecall("[trc] sdvg_DrawPointsRoundAAVBO14_2: vboId=%u byteOffset=%u numPoints=%u point_radius=%f (scaled=%f)\n", _vboId, _byteOffset, _numPoints, point_radius, Dsdvg_pixel_scl(point_radius));
   sBool bFillGA = YAC_FALSE;
   sBool bStrokeGA = YAC_TRUE;
   ShaderVG_Shape *shape = loc_get_default_points_round_aa_shape_14_2(&bFillGA, &bStrokeGA);
   shape->drawPointsRoundAAVBO14_2Paint(_vboId,
                                        _byteOffset,
                                        _numPoints,
                                        bFillGA,
                                        bStrokeGA,
                                        decal_alpha,
                                        Dsdvg_pixel_scl(point_radius * point_scale) + aaOff,
                                        b_aa ? Dsdvg_pixel_scl(aa_range) : SHADERVG_AA_RANGE_OFF
                                        );
}

void YAC_CALL sdvg_DrawPointsRoundPatternAAVBO32(sUI _vboId, sUI _byteOffset, sUI _numVertices) {
   //
   // VBO vertex format (12 bytes per vertex):
   //   +0  f32 x
   //   +4  f32 y
   //   +8  f32 patternOff
   //
   const sF32 aaOff = b_aa ? Dsdvg_pixel_scl(SHADERVG_POINTS_AA_RADIUS_OFFSET) : 0.0f;
   Dsdvg_tracecall("[trc] sdvg_DrawPointsRoundPatternAAVBO32: vboId=%u byteOffset=%u numVertices=%u point_radius=%f (scaled=%f)\n", _vboId, _byteOffset, _numVertices, point_radius, Dsdvg_pixel_scl(point_radius));
   points_round_pattern_aa_32.drawPointsRoundPatternAAVBO32(_vboId,
                                                            _byteOffset,
                                                            _numVertices,
                                                            Dsdvg_pixel_scl(point_radius * point_scale) + aaOff,
                                                            b_aa ? Dsdvg_pixel_scl(aa_range) : SHADERVG_AA_RANGE_OFF,
                                                            line_pattern_scale,
                                                            line_pattern_offset
                                                            );
}

void YAC_CALL sdvg_DrawPointsRoundPatternAAVBO14_2(sUI _vboId, sUI _byteOffset, sUI _numVertices) {
   //
   // VBO vertex format (6 bytes per vertex):
   //   +0  s14.2 x
   //   +2  s14.2 y
   //   +4  s14.2 patternOff
   //
   const sF32 aaOff = b_aa ? Dsdvg_pixel_scl(SHADERVG_POINTS_AA_RADIUS_OFFSET) : 0.0f;
   Dsdvg_tracecall("[trc] sdvg_DrawPointsRoundPatternAAVBO14_2: vboId=%u byteOffset=%u numVertices=%u point_radius=%f (scaled=%f)\n", _vboId, _byteOffset, _numVertices, point_radius, Dsdvg_pixel_scl(point_radius));
   points_round_pattern_aa_14_2.drawPointsRoundPatternAAVBO14_2(_vboId,
                                                                _byteOffset,
                                                                _numVertices,
                                                                Dsdvg_pixel_scl(point_radius * point_scale) + aaOff,
                                                                b_aa ? Dsdvg_pixel_scl(aa_range) : SHADERVG_AA_RANGE_OFF,
                                                                line_pattern_scale,
                                                                line_pattern_offset
                                                                );
}

void YAC_CALL sdvg_DrawPointsRoundPatternDecalAAVBO32(sUI _vboId, sUI _byteOffset, sUI _numVertices) {
   //
   // VBO vertex format (12 bytes per vertex):
   //   +0  f32 x
   //   +4  f32 y
   //   +8  f32 patternOff
   //
   const sF32 aaOff = b_aa ? Dsdvg_pixel_scl(SHADERVG_POINTS_AA_RADIUS_OFFSET) : 0.0f;
   Dsdvg_tracecall("[trc] sdvg_DrawPointsRoundPatternDecalAAVBO32: vboId=%u byteOffset=%u numVertices=%u point_radius=%f (scaled=%f)\n", _vboId, _byteOffset, _numVertices, point_radius, Dsdvg_pixel_scl(point_radius));
   points_round_pattern_decal_aa_32.drawPointsRoundPatternDecalAAVBO32(_vboId,
                                                                       _byteOffset,
                                                                       _numVertices,
                                                                       decal_alpha,
                                                                       Dsdvg_pixel_scl(point_radius * point_scale) + aaOff,
                                                                       b_aa ? Dsdvg_pixel_scl(aa_range) : SHADERVG_AA_RANGE_OFF,
                                                                       line_pattern_scale,
                                                                       line_pattern_offset
                                                                       );
}

void YAC_CALL sdvg_DrawPointsRoundPatternDecalAAVBO14_2(sUI _vboId, sUI _byteOffset, sUI _numVertices) {
   //
   // VBO vertex format (6 bytes per vertex):
   //   +0  s14.2 x
   //   +2  s14.2 y
   //   +4  s14.2 patternOff
   //
   const sF32 aaOff = b_aa ? Dsdvg_pixel_scl(SHADERVG_POINTS_AA_RADIUS_OFFSET) : 0.0f;
   Dsdvg_tracecall("[trc] sdvg_DrawPointsRoundPatternDecalAAVBO14_2: vboId=%u byteOffset=%u numVertices=%u point_radius=%f (scaled=%f)\n", _vboId, _byteOffset, _numVertices, point_radius, Dsdvg_pixel_scl(point_radius));
   points_round_pattern_decal_aa_14_2.drawPointsRoundPatternDecalAAVBO14_2(_vboId,
                                                                           _byteOffset,
                                                                           _numVertices,
                                                                           decal_alpha,
                                                                           Dsdvg_pixel_scl(point_radius * point_scale) + aaOff,
                                                                           b_aa ? Dsdvg_pixel_scl(aa_range) : SHADERVG_AA_RANGE_OFF,
                                                                           line_pattern_scale,
                                                                           line_pattern_offset
                                                                           );
}

void YAC_CALL sdvg_DrawPointsRoundGouraudVBO32(sUI _vboId, sUI _byteOffset, sUI _numPoints) {
   //
   // VBO vertex format (12 bytes per vertex):
   //   +0  u8  r
   //   +1  u8  g
   //   +2  u8  b
   //   +3  u8  a
   //   +4  f32 x
   //   +8  f32 y
   //
   Dsdvg_tracecall("[trc] sdvg_DrawPointsRoundGouraudVBO32: vboId=%u byteOffset=%u numPoints=%u point_radius=%f (scaled=%f)\n", _vboId, _byteOffset, _numPoints, point_radius, Dsdvg_pixel_scl(point_radius));
   points_round_gouraud_aa_32.drawPointsRoundGouraudAAVBO32(_vboId,
                                                            _byteOffset,
                                                            _numPoints,
                                                            Dsdvg_pixel_scl(point_radius * point_scale),
                                                            SHADERVG_AA_RANGE_OFF
                                                            );
}

void YAC_CALL sdvg_DrawPointsRoundGouraudVBO14_2(sUI _vboId, sUI _byteOffset, sUI _numPoints) {
   //
   // VBO vertex format (8 bytes per vertex):
   //   +0  u8    r
   //   +1  u8    g
   //   +2  u8    b
   //   +3  u8    a
   //   +4  s14.2 x
   //   +6  s14.2 y
   //
   Dsdvg_tracecall("[trc] sdvg_DrawPointsRoundGouraudVBO14_2: vboId=%u byteOffset=%u numPoints=%u point_radius=%f (scaled=%f)\n", _vboId, _byteOffset, _numPoints, point_radius, Dsdvg_pixel_scl(point_radius));
   points_round_gouraud_aa_14_2.drawPointsRoundGouraudAAVBO14_2(_vboId,
                                                                _byteOffset,
                                                                _numPoints,
                                                                Dsdvg_pixel_scl(point_radius * point_scale),
                                                                SHADERVG_AA_RANGE_OFF
                                                                );
}

void YAC_CALL sdvg_DrawPointsRoundGouraudAAVBO32(sUI _vboId, sUI _byteOffset, sUI _numPoints) {
   //
   // VBO vertex format (12 bytes per vertex):
   //   +0  u8  r
   //   +1  u8  g
   //   +2  u8  b
   //   +3  u8  a
   //   +4  f32 x
   //   +8  f32 y
   //
   const sF32 aaOff = b_aa ? Dsdvg_pixel_scl(SHADERVG_POINTS_AA_RADIUS_OFFSET) : 0.0f;
   Dsdvg_tracecall("[trc] sdvg_DrawPointsRoundGouraudAAVBO32: vboId=%u byteOffset=%u numPoints=%u point_radius=%f (scaled=%f)\n", _vboId, _byteOffset, _numPoints, point_radius, Dsdvg_pixel_scl(point_radius));
   points_round_gouraud_aa_32.drawPointsRoundGouraudAAVBO32(_vboId,
                                                            _byteOffset,
                                                            _numPoints,
                                                            Dsdvg_pixel_scl(point_radius * point_scale) + aaOff,
                                                            b_aa ? Dsdvg_pixel_scl(aa_range) : SHADERVG_AA_RANGE_OFF
                                                            );
}

void YAC_CALL sdvg_DrawPointsRoundGouraudAAVBO14_2(sUI _vboId, sUI _byteOffset, sUI _numPoints) {
   //
   // VBO vertex format (8 bytes per vertex):
   //   +0  u8    r
   //   +1  u8    g
   //   +2  u8    b
   //   +3  u8    a
   //   +4  s14.2 x
   //   +6  s14.2 y
   //
   const sF32 aaOff = b_aa ? Dsdvg_pixel_scl(SHADERVG_POINTS_AA_RADIUS_OFFSET) : 0.0f;
   Dsdvg_tracecall("[trc] sdvg_DrawPointsRoundGouraudAAVBO14_2: vboId=%u byteOffset=%u numPoints=%u point_radius=%f (scaled=%f)\n", _vboId, _byteOffset, _numPoints, point_radius, Dsdvg_pixel_scl(point_radius));
   points_round_gouraud_aa_14_2.drawPointsRoundGouraudAAVBO14_2(_vboId,
                                                                _byteOffset,
                                                                _numPoints,
                                                                Dsdvg_pixel_scl(point_radius * point_scale) + aaOff,
                                                                b_aa ? Dsdvg_pixel_scl(aa_range) : SHADERVG_AA_RANGE_OFF
                                                                );
}

static void loc_CreateScratchBuffer(void) {
   if(Dyac_host_yacGetDebugLevel() >= 1u)
   {
      Dsdvg_debugprintf("[dbg] shadervg:loc_CreateScratchBuffer: scratch_buffer_sz=%u\n", scratch_buffer_sz);
   }
   scratch_vbo_id = sdvg_CreateVBO(scratch_buffer_sz);
}

void sdvg_int_BindScratchBuffer(void) {
   Dsdvg_tracecall("[trc] sdvg_int_BindScratchBuffer current_vbo_id=%u scratch_vbo_id=%u\n", current_vbo_id, scratch_vbo_id);
   if(current_vbo_id != scratch_vbo_id)
   {
      // // Dsdvg_glcall(glUnmapBuffer(GL_ARRAY_BUFFER)); // xxxxxxxx
      Dsdvg_debugprintfv("[trc] sdvg_int_BindScratchBuffer: bind scratch_vbo_id=%u\n", scratch_vbo_id);
      Dsdvg_glcall(glBindBuffer(GL_ARRAY_BUFFER, scratch_vbo_id));
      current_vbo_id = scratch_vbo_id;
      if(1)
      {
         sUI bufSz = Dsdvg_glcall(zglGetBufferParameter(GL_ARRAY_BUFFER, GL_BUFFER_SIZE));
         Dsdvg_debugprintfv("[trc] sdvg_int_BindScratchBuffer: zglGetBufferParameter(GL_BUFFER_SIZE) returned bufSz=%u\n", bufSz);
      }
      // map GPU buffer to virtual address and reset io_offset
      sUI oldOffset = scratch_buffer->io_offset;
#ifndef SHADERVG_USE_SCRATCHBUFFERSUBDATA
      Dsdvg_debugprintfv("[trc] sdvg_int_BindScratchBuffer: begin map scratch_buffer_sz=%u\n", scratch_buffer_sz);
      loc_map_buffer(scratch_buffer, scratch_buffer_sz);
      Dsdvg_debugprintfv("[trc] sdvg_int_BindScratchBuffer: map => scratch_buffer.size=%u\n", scratch_buffer->size);
#endif // SHADERVG_USE_SCRATCHBUFFERSUBDATA
      scratch_buffer->io_offset = oldOffset;
   }
}

void sdvg_int_UnbindScratchBuffer(void) {
   // called by EndFrame() via glBindVBO(0)
   if(scratch_vbo_id == current_vbo_id)
   {
#ifndef SHADERVG_USE_SCRATCHBUFFERSUBDATA
      Dsdvg_tracecall("[trc] sdvg: call glUnmapBuffer()\n");
      Dsdvg_glcall(glUnmapBuffer(GL_ARRAY_BUFFER));
#endif // SHADERVG_USE_SCRATCHBUFFERSUBDATA
      Dsdvg_tracecall("[trc] sdvg_int_UnbindScratchBuffer scratch_vbo_id=%u\n", scratch_vbo_id);
      Dsdvg_glcall(glBindBuffer(GL_ARRAY_BUFFER, 0));
      current_vbo_id = 0u;
   }
}

void sdvg_int_AllocScratchBuffer(sSI _aVertex, Dsdvg_buffer_ref_t _scratchBuf, sUI _numBytes) {
   Dsdvg_debugprintfv("[trc] sdvg_int_AllocScratchBuffer: io_offset=%u size=%u numBytes=%u\n", _scratchBuf->io_offset, _scratchBuf->size, _numBytes);
   if(_scratchBuf->io_offset + _numBytes > _scratchBuf->size)
   {
#ifndef SHADERVG_USE_SCRATCHBUFFERSUBDATA
      Dsdvg_glcall(glUnmapBuffer(GL_ARRAY_BUFFER));
#endif
      Dsdvg_glcall(glFinish());
      // map GPU buffer to virtual address and reset io_offset
#ifndef SHADERVG_USE_SCRATCHBUFFERSUBDATA
      loc_map_buffer(_scratchBuf, _scratchBuf->size);
#endif // SHADERVG_USE_SCRATCHBUFFERSUBDATA
      _scratchBuf->io_offset = 0u;  // (todo) already done by zglMapBuffer()
   }
   Dsdvg_glcall(zglVertexAttribOffset(_aVertex, 2/*size*/, GL_FLOAT, GL_FALSE/*normalize*/, 0u/*stride*/, _scratchBuf->io_offset));
#ifdef SHADERVG_USE_SCRATCHBUFFERSUBDATA
   current_draw_start_offset = _scratchBuf->io_offset;
#endif // SHADERVG_USE_SCRATCHBUFFERSUBDATA
}

sUI YAC_CALL sdvg_CreateFBOEx(sUI _w, sUI _h, sBool _bMSAA, sBool _bDepth, sBool _bStencil) {
   sUI fboIdx = 1u;
   for(; fboIdx < SHADERVG_MAX_FBOS - 1u; )
   {
      ShaderVG_FBO *fbo = &fbos[fboIdx];
      if(0u == fbo->fbo_id)
      {
         fbo->sx = _w;
         fbo->sy = _h;

         fbo->tex_id = Dsdvg_glcall(zglGenTexture());
         Dsdvg_glcall(glActiveTexture(GL_TEXTURE0));
         Dsdvg_glcall(glBindTexture(GL_TEXTURE_2D, fbo->tex_id));

         Dsdvg_glcall(glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8,
                                   _w, _h,
                                   0, GL_BGRA, GL_UNSIGNED_BYTE, NULL
                                   )
                      );

         // Create framebuffer and attach texture (renderbuffer) to it
         fbo->fbo_id = Dsdvg_glcall(zglGenFramebuffer());
         Dsdvg_glcall(glBindFramebuffer(GL_FRAMEBUFFER, fbo->fbo_id));
         Dsdvg_glcall(glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, fbo->tex_id, 0));

         if(_bMSAA)
         {
            fbo->fbo_msaa_id = Dsdvg_glcall(zglGenFramebuffer());
            Dsdvg_glcall(glBindFramebuffer(GL_FRAMEBUFFER, fbo->fbo_msaa_id));

            sUI msaaRb = Dsdvg_glcall(zglGenRenderbuffer());
            Dsdvg_glcall(glBindRenderbuffer(GL_RENDERBUFFER, msaaRb));
            Dsdvg_glcall(glRenderbufferStorageMultisample(GL_RENDERBUFFER, 4, GL_RGBA8, _w, _h));
            Dsdvg_glcall(glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, msaaRb));
            Dsdvg_glcall(glBindRenderbuffer(GL_RENDERBUFFER, 0));

            if(_bDepth)
            {
               sUI msaaDepthRb = Dsdvg_glcall(zglGenRenderbuffer());
               Dsdvg_glcall(glBindRenderbuffer(GL_RENDERBUFFER, msaaDepthRb));

               if(_bStencil)
               {
                  // not available in OpenGL 4.1 core (e.g. macOS)
                  Dsdvg_glcall(glRenderbufferStorageMultisample(GL_RENDERBUFFER, 4, GL_DEPTH24_STENCIL8, _w, _h));
                  Dsdvg_glcall(glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, msaaDepthRb));
               }
               else
               {
                  Dsdvg_glcall(glRenderbufferStorageMultisample(GL_RENDERBUFFER, 4, GL_DEPTH_COMPONENT24, _w, _h));
                  Dsdvg_glcall(glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT,  GL_RENDERBUFFER, msaaDepthRb));
               }

               Dsdvg_glcall(glBindRenderbuffer(GL_RENDERBUFFER, 0));
            }
            else if(_bStencil)
            {
               // not available in OpenGL 4.1 core (macOS)
               sUI msaaStencilRb = Dsdvg_glcall(zglGenRenderbuffer());
               Dsdvg_glcall(glBindRenderbuffer(GL_RENDERBUFFER, msaaStencilRb));

               Dsdvg_glcall(glRenderbufferStorageMultisample(GL_RENDERBUFFER, 4, GL_STENCIL_INDEX8, _w, _h));
               Dsdvg_glcall(glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_STENCIL_ATTACHMENT, GL_RENDERBUFFER, msaaStencilRb));

               Dsdvg_glcall(glBindRenderbuffer(GL_RENDERBUFFER, 0));
            }
         }
         else
         {
            if(_bDepth/* || _bStencil*/)
            {
               sUI depthRb = Dsdvg_glcall(zglGenRenderbuffer());
               Dsdvg_glcall(glBindRenderbuffer(GL_RENDERBUFFER, depthRb));

               if(_bStencil)
               {
                  // not available in OpenGL 4.1 core (macOS)
                  Dsdvg_glcall(glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, _w, _h));
                  Dsdvg_glcall(glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, depthRb));
               }
               else
               {
                  Dsdvg_glcall(glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, _w, _h));
                  Dsdvg_glcall(glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, depthRb));
               }

               Dsdvg_glcall(glBindRenderbuffer(GL_RENDERBUFFER, 0));
            }
            else if(_bStencil)
            {
               // not available in OpenGL 4.1 core (macOS)
               sUI stencilRb = Dsdvg_glcall(zglGenRenderbuffer());
               Dsdvg_glcall(glBindRenderbuffer(GL_RENDERBUFFER, stencilRb));

               Dsdvg_glcall(glRenderbufferStorage(GL_RENDERBUFFER, GL_STENCIL_INDEX8, _w, _h));
               Dsdvg_glcall(glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_STENCIL_ATTACHMENT, GL_RENDERBUFFER, stencilRb));

               Dsdvg_glcall(glBindRenderbuffer(GL_RENDERBUFFER, 0));
            }
         }

         Dsdvg_glcall(glBindFramebuffer(GL_FRAMEBUFFER, 0));

         return fboIdx;
      }

      // Next FBO
      fboIdx++;
   }
   // Failed
   return 0u;
}

sUI YAC_CALL sdvg_CreateFBO(sUI _w, sUI _h) {
   return sdvg_CreateFBOEx(_w, _h, YAC_FALSE/*bMSAA*/, YAC_FALSE/*bDepth*/, YAC_TRUE/*bStencil*/);
}

void YAC_CALL sdvg_BindFBO(sUI _fboIdx) {
   if(_fboIdx < SHADERVG_MAX_FBOS)
   {
      ShaderVG_FBO *fbo = &fbos[_fboIdx];
      Dsdvg_glcall(glBindFramebuffer(GL_FRAMEBUFFER, (0 != fbo->fbo_msaa_id) ? fbo->fbo_msaa_id : fbo->fbo_id));
   }
   else
   {
      Dsdvg_glcall(glBindFramebuffer(GL_FRAMEBUFFER, 0));
   }
}

void YAC_CALL sdvg_ResolveFBO(sUI _fboIdx) {
   if(_fboIdx < SHADERVG_MAX_FBOS)
   {
      ShaderVG_FBO *fbo = &fbos[_fboIdx];
      if(0u != fbo->fbo_msaa_id)
      {
         Dsdvg_glcall(glBindFramebuffer(GL_READ_FRAMEBUFFER, fbo->fbo_msaa_id));
         Dsdvg_glcall(glBindFramebuffer(GL_DRAW_FRAMEBUFFER, fbo->fbo_id));
         Dsdvg_glcall(glBlitFramebuffer(0, 0, fbo->sx, fbo->sy,
                                        0, 0, fbo->sx, fbo->sy,
                                        GL_COLOR_BUFFER_BIT, GL_NEAREST
                                        )
                      );
         // Re-bind backbuffer
         Dsdvg_glcall(glBindFramebuffer(GL_READ_FRAMEBUFFER, 0));
         Dsdvg_glcall(glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0));
      }
   }
   else
   {
      Dsdvg_glcall(glBindFramebuffer(GL_FRAMEBUFFER, 0));
   }
}

void YAC_CALL sdvg_UnbindFBO(void) {
   Dsdvg_glcall(glBindFramebuffer(GL_FRAMEBUFFER, 0));
}

sUI YAC_CALL sdvg_GetFBOTextureId(sUI _fboIdx) {
   if(_fboIdx < SHADERVG_MAX_FBOS)
   {
      ShaderVG_FBO *fbo = &fbos[_fboIdx];
      return fbo->tex_id;
   }
   return 0u;
}

void YAC_CALL sdvg_BindFBOTexture(sUI _fboIdx, sBool _bRepeat, sBool _bFilter) {
   sUI texId = sdvg_GetFBOTextureId(_fboIdx);
   sdvg_BindTexture2D(texId, _bRepeat, _bFilter);
}

void YAC_CALL sdvg_DestroyFBO(sUI _fboIdx) {
   if(_fboIdx < SHADERVG_MAX_FBOS)
   {
      ShaderVG_FBO *fbo = &fbos[_fboIdx];
      if(0u != fbo->fbo_msaa_id)
      {
         Dsdvg_glcall(zglDeleteFramebuffer(fbo->fbo_msaa_id));
         fbo->fbo_msaa_id = 0u;
      }
      if(0u != fbo->fbo_id)
      {
         Dsdvg_glcall(zglDeleteFramebuffer(fbo->fbo_id));
         fbo->fbo_id = 0u;
      }
      if(0u != fbo->tex_id)
      {
         Dsdvg_glcall(zglDeleteTexture(fbo->tex_id));
         fbo->tex_id = 0u;
      }
   }
}

   // OpenGL Version 	GLSL Version
   //            2.0    110
   //            2.1    120           #version 120
   //            3.0    130           #version 130
   //            3.1    140
   //            3.2    150           #version 150 compatibility
   //            3.3    330
   //            4.0    400
   //            4.1    410
   //            4.2    420
   //            4.3    430
void sdvg_int_FixShaderSourceVert(YAC_String *_s, YAC_String *_r) {
#ifdef SHADERVG_SCRIPT_API
   YAC_String t;
   t.copy(s_glsl_version);
   if(sdvg_int_b_glcore)
      t.append("precision mediump float; \n");
   t.append(" \n\n");
   t.append(_s);
   _r->yacCopy(&t);

   // (todo) use simplified overwrite-replace
   YAC_String k;
   k.visit("ATTRIBUTE");     yac_host->yacStringReplace(_r, &k, s_glsl_attribute);
   k.visit("VARYING_FLAT");  yac_host->yacStringReplace(_r, &k, s_glsl_varying_flat);
   k.visit("VARYING_OUT");   yac_host->yacStringReplace(_r, &k, s_glsl_varying_out);
   k.visit("TEXTURE2D");     yac_host->yacStringReplace(_r, &k, s_glsl_texture2d);
   k.visit("TEXTURE2DPROJ"); yac_host->yacStringReplace(_r, &k, s_glsl_texture2dproj);
   k.visit("TEXTURE3D");     yac_host->yacStringReplace(_r, &k, s_glsl_texture3d);
   k.visit("TEXTURECUBE");   yac_host->yacStringReplace(_r, &k, s_glsl_texturecube);
   k.visit("TEX_ALPHA");     yac_host->yacStringReplace(_r, &k, s_glsl_tex_alpha);
#else
   // MINNIE_LIB
   _r->alloc(_s->length + 512u);
   _r->length = 0u;
   _r->append(&s_glsl_version);
   // Dprintf("xxx sdvg_int_FixShaderSourceVert: s_glsl_version=\"%s\" _r=\"%s\"\n", s_glsl_version.chars, _r->chars);
   if(sdvg_int_b_glcore)
      _r->append("precision mediump float; \n");
   _r->append(" \n\n");
   _r->append(_s);
   YAC_String k;
   k.visit("ATTRIBUTE");     _r->overwriteReplace(&k, &s_glsl_attribute);
   k.visit("VARYING_FLAT");  _r->overwriteReplace(&k, &s_glsl_varying_flat);
   k.visit("VARYING_OUT");   _r->overwriteReplace(&k, &s_glsl_varying_out);
   k.visit("TEXTURE2D");     _r->overwriteReplace(&k, &s_glsl_texture2d);
   k.visit("TEXTURE2DPROJ"); _r->overwriteReplace(&k, &s_glsl_texture2dproj);
   k.visit("TEXTURE3D");     _r->overwriteReplace(&k, &s_glsl_texture3d);
   k.visit("TEXTURECUBE");   _r->overwriteReplace(&k, &s_glsl_texturecube);
   k.visit("TEX_ALPHA");     _r->overwriteReplace(&k, &s_glsl_tex_alpha);
   // Dprintf("xxx sdvg_int_FixShaderSourceVert: return s.length=%u s=\"%s\" r=\"%s\"\n", _s->length, _s->chars, _r->chars);
#endif // SHADERVG_SCRIPT_API
}

void sdvg_int_FixShaderSourceFrag(YAC_String *_s, YAC_String *_r) {
#ifdef SHADERVG_SCRIPT_API
   YAC_String t;
   t.copy(s_glsl_version);
   if(sdvg_int_b_glcore)
      t.append("precision mediump float; \n");
   t.append(" \n\n");
   t.append(s_glsl_fragcolor_def);
   t.append(" \n");
   t.append(_s);
   _r->yacCopy(&t);

   // (todo) use simplified overwrite-replace
   YAC_String k;
   k.visit("VARYING_FLAT");  yac_host->yacStringReplace(_r, &k, s_glsl_varying_flat);
   k.visit("VARYING_IN");    yac_host->yacStringReplace(_r, &k, s_glsl_varying_in);
   k.visit("OUT_FRAGCOLOR"); yac_host->yacStringReplace(_r, &k, s_glsl_fragcolor);
   k.visit("TEXTURE2D");     yac_host->yacStringReplace(_r, &k, s_glsl_texture2d);
   k.visit("TEXTURE3D");     yac_host->yacStringReplace(_r, &k, s_glsl_texture3d);
   k.visit("TEX_ALPHA");     yac_host->yacStringReplace(_r, &k, s_glsl_tex_alpha);
#else
   // MINNIE_LIB
   _r->alloc(_s->length + 512u);
   _r->length = 0u;
   _r->append(&s_glsl_version);
   if(sdvg_int_b_glcore)
      _r->append("precision mediump float; \n");
   _r->append(" \n\n");
   _r->append(&s_glsl_fragcolor_def);
   _r->append(" \n");
   _r->append(_s);
   YAC_String k;
   k.visit("VARYING_FLAT");  _r->overwriteReplace(&k, &s_glsl_varying_flat);
   k.visit("VARYING_IN");    _r->overwriteReplace(&k, &s_glsl_varying_in);
   k.visit("OUT_FRAGCOLOR"); _r->overwriteReplace(&k, &s_glsl_fragcolor);
   k.visit("TEXTURE2D");     _r->overwriteReplace(&k, &s_glsl_texture2d);
   k.visit("TEXTURE3D");     _r->overwriteReplace(&k, &s_glsl_texture3d);
   k.visit("TEX_ALPHA");     _r->overwriteReplace(&k, &s_glsl_tex_alpha);
   // Dprintf("xxx sdvg_int_FixShaderSourceFrag: return s.length=%u s=\"%s\" r=\"%s\"\n", _s->length, _s->chars, _r->chars);
#endif // SHADERVG_SCRIPT_API
}

#ifdef SHADERVG_SCRIPT_API
void sdvg_int_UniformMatrix4(sSI _location, Dsdvg_mat4_ref_t _o) {
   // 'o' is row-major matrix object (e.g. Matrix4f or FloatArray)
   if(NULL != _o)
   {
      if( (YAC_TYPE_FLOAT == _o->yacArrayGetElementType()) &&
          (_o->yacArrayGetNumElements() >= 16)
          )
      {
         const GLfloat *fa = (const GLfloat *)_o->yacArrayGetPointer();
         if(NULL != fa)
         {
#if 0
            Dsdvg_debugprintfvv("[trc] sdvg_int_UniformMatrix4: fa={%f;%f;%f;%f  %f;%f;%f;%f  %f;%f;%f;%f  %f;%f;%f;%f}\n", fa[0], fa[1], fa[2], fa[3], fa[4], fa[5], fa[6], fa[7], fa[8], fa[9], fa[10], fa[11], fa[12], fa[13], fa[14], fa[15]);
#endif
            Dsdvg_glcall(glUniformMatrix4fv(_location, 1/*count*/, GL_TRUE/*transpose*/, fa));
         }
         else
         {
            Dsdvg_errorprintf("[---] sdvg_int_UniformMatrix4: yacArrayGetPointer() returned NULL !!\n");
         }
      }
      else
      {
         Dsdvg_errorprintf("[---] sdvg_int_UniformMatrix4: wrong matrix element type or num_elements !!\n");
      }
   }
   else
   {
      Dsdvg_errorprintf("[---] sdvg_int_UniformMatrix4: matrix is NULL !!\n");
   }
}
#else
// MINNIE_LIB
void sdvg_int_UniformMatrix4(sSI _location, Dsdvg_mat4_ref_t _o) {
   // 'o' is row-major matrix object (e.g. Matrix4f or FloatArray)
   if(NULL != _o)
   {
      const GLfloat *fa = (const GLfloat *)_o->floats;
      if(NULL != fa)
      {
#if 0
         Dsdvg_debugprintfvv("[trc] sdvg:UniformMatrix4: fa={%f;%f;%f;%f  %f;%f;%f;%f  %f;%f;%f;%f  %f;%f;%f;%f}\n", fa[0], fa[1], fa[2], fa[3], fa[4], fa[5], fa[6], fa[7], fa[8], fa[9], fa[10], fa[11], fa[12], fa[13], fa[14], fa[15]);
#endif
         Dsdvg_glcall(glUniformMatrix4fv(_location, 1/*count*/, GL_TRUE/*transpose*/, fa));
      }
      else
      {
         Dsdvg_errorprintf("[---] sdvg_int_UniformMatrix4: yacArrayGetPointer() returned NULL !!\n");
      }
   }
}
#endif // SHADERVG_SCRIPT_API

static sSI loc_BindFillShader(ShaderVG_Shape *_shape) {

   sSI aVertexFill = _shape->bindShaderAndReturnVertexAttrib();

   if(NULL != sdvg_int_mvp_matrix)
   {
      _shape->lazyUpdateTransform();
      _shape->lazyUpdateColorFill(&sdvg_int_color_fill_ga);
      _shape->lazyUpdateColorStroke(&sdvg_int_color_stroke);  // no global_a

      Dsdvg_queue_attrib_enable(aVertexFill);

      if(-1 != _shape->shape_u_decal_alpha)
      {
         Dsdvg_uniform_1f(_shape->shape_u_decal_alpha, decal_alpha);
      }

      _shape->updatePaintUniforms(YAC_FALSE/*bPolygon*/,
                                  NULL/*mvpMatrix*/,
                                  0u/*vpX*/, 0u/*vpY*/, 0u/*vpW*/, 0u/*vpH*/,
                                  NULL/*mvpMatrixUnproject*/
                                  );
   }
   else
   {
      Dsdvg_errorprintf("[---] loc_BindFillShader: sdvg_int_mvp_matrix is NULL !!\n");
   }

   return aVertexFill;
}

sSI sdvg_int_BindFillShader(void) {
   // returns vertex attribute id (for allocScratchBuffer() calls)
   ShaderVG_Shape *shape = loc_get_default_triangles_fill_flat_uniform_shape_32();
   return loc_BindFillShader(shape);
}

void sdvg_int_EndFillShader(void) {
   ShaderVG_Shape *shape = loc_get_default_triangles_fill_flat_uniform_shape_32();
   Dsdvg_queue_attrib_disable(shape->shape_a_vertex);
}

void sdvg_int_UnbindFillShader(void) {
   // (todo) unused, remove ?
   sdvg_int_EndFillShader();
   ShaderVG_Shape *shape = loc_get_default_triangles_fill_flat_uniform_shape_32();
   shape->unbindShader();
}

sBool YAC_CALL sdvg_OnOpen(void) {
   Dsdvg_tracecall("[trc] sdvg_OnOpen\n");

   if(Dyac_host_yacGetDebugLevel() >= 1u)
   {
      Dsdvg_debugprintf("[dbg] sdvg_OnOpen: ENTER\n");
   }

#ifndef MINNIE_LIB
   Dsdvg_glcall(zglLoadExtensions());
#endif // MINNIE_LIB

   if(sdvg_int_b_glcore)
      vao_id = Dsdvg_glcall(zglGenVertexArray());

   loc_CreateScratchBuffer();

   // (re-)load built-in shaders
   sUI numOpened = 0u;
   for(sUI i = 0u; i < SHADERVG_NUM_SHAPES; i++)
   {
      shadervg_shape_t *shapeType = &all_shapes[i];
      ShaderVG_Shape *shape = shapeType->shape;
#ifdef SHADERVG_OBJECT_LABELS
      // shape->name = shapeType->name;  // FreeRTOS GCC literal lifetime issue
      shape->copyName(shapeType->name);
#endif // SHADERVG_OBJECT_LABELS
      if(shapeType->b_enable)
      {
         Dsdvg_debugprintfv("[trc] sdvg_OnOpen: call shape[%u].onOpen()\n", i);
         shape->resetShapeStates();
         if(!shape->onOpen())
         {
            Dsdvg_errorprintf("[---] sdvg_OnOpen: shape[%u].onOpen() failed"
#ifdef SHADERVG_OBJECT_LABELS
                              " (name=\"%s\")\n", i, shape->name
#else
                              "\n", i
#endif // SHADERVG_OBJECT_LABELS
                              );
            return YAC_FALSE;
         }
         numOpened++;
      }
   }
   Dsdvg_debugprintf("[dbg] sdvg_OnOpen: (re-)loaded %u built-in shaders\n", numOpened);

   // destroy custom shaders
   //  (todo) GL context already gone => this raises GL errors
   {
      for(sUI shaderIdx = 0u; shaderIdx < SHADERVG_MAX_CUSTOM_SHADERS; shaderIdx++)
      {
         ShaderVG_CustomShape *cs = &custom_shapes[shaderIdx];
         cs->resetShapeStates();
         cs->onOpen();
      }
   }
   current_shape = NULL;
   sdvg_int_current_prg = 0u;
   loc_reset_shape_states();

   current_vbo_id = 0u;

   ::memset((void*)fbos, 0, sizeof(fbos));

   if(Dyac_host_yacGetDebugLevel() >= 1u)
   {
      Dsdvg_debugprintf("[dbg] sdvg_OnOpen: LEAVE\n");
   }

#ifdef SHADERVG_DEBUG_BAGL_MEM
   sdvg_int_debug_print_mem_info();
#endif // SHADERVG_DEBUG_BAGL_MEM

   return YAC_TRUE;
}

void YAC_CALL sdvg_SetFramebufferSize(sUI _w, sUI _h) {
   fb_w = _w;
   fb_h = _h;
}

#ifdef SHADERVG_MATRIX_STACK
void YAC_CALL sdvg_UpdatePixelScaling(void) {
   // calc viewport/projection dependent stroke width scaling factor
   sF32 pixelScl = (proj_w / ((0 != viewport_w) ? viewport_w : 1));
   // Dprintf("xxx UpdatePixelScaling: proj_w=%f vpw=%d => pixelScl=%f\n", proj_w, sdvg_GetViewportWidth(), pixelScl);
   sdvg_SetPixelScaling(pixelScl);
}
#endif // SHADERVG_MATRIX_STACK

void YAC_CALL sdvg_SetViewport(sUI _x, sUI _y, sUI _w, sUI _h) {

   // (note) (0;0) = left/top  =>  (0;0) = left/bottom (GL)
   viewport_x = sSI(_x);
   viewport_y = sSI(fb_h) - sSI(_y + _h);
   viewport_w = sSI(_w);
   viewport_h = sSI(_h);

   Dsdvg_tracecall("[trc] sdvg_SetViewport: viewport_x=%d y=%d w=%d h=%d\n", viewport_x, viewport_y, viewport_w, viewport_h);

   Dsdvg_glcall(glViewport(viewport_x, viewport_y,
                           viewport_w, viewport_h
                           )
                );

#ifdef SHADERVG_MATRIX_STACK
   sdvg_UpdatePixelScaling();
#endif // SHADERVG_MATRIX_STACK
}

void YAC_CALL sdvg_PushViewport(sUI _x, sUI _y, sUI _w, sUI _h) {
   if(viewport_stacki >= 4)
   {
      viewport_stack[--viewport_stacki] = viewport_h;
      viewport_stack[--viewport_stacki] = viewport_w;
      viewport_stack[--viewport_stacki] = viewport_y;
      viewport_stack[--viewport_stacki] = viewport_x;

      // (note) (0;0) = left/top  =>  (0;0) = left/bottom (GL)
      viewport_x = sSI(_x);
      viewport_y = sSI(fb_h) - sSI(_y + _h);
      viewport_w = sSI(_w);
      viewport_h = sSI(_h);

      Dsdvg_tracecall("[trc] sdvg_PushViewport: viewport_x=%d y=%d w=%d h=%d\n", viewport_x, viewport_y, viewport_w, viewport_h);

      Dsdvg_glcall(glViewport(viewport_x, viewport_y,
                              viewport_w, viewport_h
                              )
                   );

#ifdef SHADERVG_MATRIX_STACK
      sdvg_UpdatePixelScaling();
#endif // SHADERVG_MATRIX_STACK
   }
   else
   {
      Dsdvg_errorprintf("[---] sdvg_PushViewport: stack overflow");
   }
}

void YAC_CALL sdvg_PopViewport(void) {
   if(viewport_stacki <= ((SHADERVG_VIEWPORT_STACK_SIZE-1)*4))
   {
      viewport_x = viewport_stack[viewport_stacki++];
      viewport_y = viewport_stack[viewport_stacki++];
      viewport_w = viewport_stack[viewport_stacki++];
      viewport_h = viewport_stack[viewport_stacki++];

      Dsdvg_tracecall("[trc] sdvg_PopViewport: viewport_x=%d y=%d w=%d h=%d\n", viewport_x, viewport_y, viewport_w, viewport_h);

      Dsdvg_glcall(glViewport(viewport_x, viewport_y,
                              viewport_w, viewport_h
                              )
                   );

#ifdef SHADERVG_MATRIX_STACK
      sdvg_UpdatePixelScaling();
#endif // SHADERVG_MATRIX_STACK
   }
   else
   {
      Dsdvg_errorprintf("[---] sdvg_PopViewport: stack underflow");
   }
}

sUI YAC_CALL sdvg_GetViewportWidth(void) {
   return sUI(viewport_w);
}

sUI YAC_CALL sdvg_GetViewportHeight(void) {
   return sUI(viewport_h);
}

void YAC_CALL sdvg_SetPixelScaling(sF32 _s) {
   sdvg_pixel_scl = _s;
}

void YAC_CALL sdvg_SetScissor(sUI _x, sUI _y, sUI _w, sUI _h) {

   // (note) (0;0) = left/top  =>  (0;0) = left/bottom (GL)
   scissor_x = sSI(_x);
   scissor_y = sSI(fb_h) - sSI(_y + _h);
   scissor_w = sSI(_w);
   scissor_h = sSI(_h);

   Dsdvg_tracecall("[trc] sdvg_SetScissor: scissor_x=%d y=%d w=%d h=%d\n", scissor_x, scissor_y, scissor_w, scissor_h);

   Dsdvg_glcall(glScissor(scissor_x, scissor_y,
                          scissor_w, scissor_h
                          )
                );
}

void YAC_CALL sdvg_PushScissor(sUI _x, sUI _y, sUI _w, sUI _h) {
   if(scissor_stacki >= 4)
   {
      scissor_stack[--scissor_stacki] = scissor_h;
      scissor_stack[--scissor_stacki] = scissor_w;
      scissor_stack[--scissor_stacki] = scissor_y;
      scissor_stack[--scissor_stacki] = scissor_x;

      // (note) (0;0) = left/top  =>  (0;0) = left/bottom (GL)
      sSI x = sSI(_x);
      sSI y = sSI(fb_h) - sSI(_y + _h);
      sSI w = sSI(_w);
      sSI h = sSI(_h);

      if(x < 0)
      {
         w += x;
         x = 0;
      }

      if(y < 0)
      {
         h += y;
         y = 0;
      }

      if(scissor_w > 0)
      {
         if(x < scissor_x)
            w -= (scissor_x - x);

         if(y < scissor_y)
            h -= (scissor_y - y);

         // intersect with last scissor region
         if(x > scissor_x)
         {
            scissor_w -= (x - scissor_x);
            scissor_x = x;
         }

         if(y > scissor_y)
         {
            scissor_h -= (y - scissor_y);
            scissor_y = y;
         }

         if(w < scissor_w)
            scissor_w = w;

         else if(scissor_w < 0)
            scissor_w = 0;

         if(h < scissor_h)
            scissor_h = h;
         else if(scissor_h < 0)
            scissor_h = 0;
      }
      else
      {
         scissor_x = x;
         scissor_y = y;
         scissor_w = w;
         scissor_h = h;
      }

      if(scissor_w < 0)
         scissor_w = 0;

      if(scissor_h < 0)
         scissor_h = 0;

      Dsdvg_tracecall("[trc] sdvg_PushScissor: scissor_x=%d y=%d w=%d h=%d\n", scissor_x, scissor_y, scissor_w, scissor_h);
      Dsdvg_glcall(glScissor(scissor_x, scissor_y,
                             scissor_w, scissor_h
                             )
                   );
   }
   else
   {
      Dsdvg_errorprintf("[---] sdvg_PushScissor: stack overflow");
   }
}

void YAC_CALL sdvg_PopScissor(void) {
   if(scissor_stacki <= ((SHADERVG_SCISSOR_STACK_SIZE-1)*4))
   {
      scissor_x = scissor_stack[scissor_stacki++];
      scissor_y = scissor_stack[scissor_stacki++];
      scissor_w = scissor_stack[scissor_stacki++];
      scissor_h = scissor_stack[scissor_stacki++];

      Dsdvg_tracecall("[trc] sdvg_PopScissor: scissor_x=%d y=%d w=%d h=%d\n", scissor_x, scissor_y, scissor_w, scissor_h);
      Dsdvg_glcall(glScissor(scissor_x, scissor_y,
                             scissor_w, scissor_h
                             )
                   );
   }
   else
   {
      Dsdvg_errorprintf("[---] sdvg_PopScissor: stack underflow");
   }
}

void YAC_CALL sdvg_EnableScissor(void) {
   Dsdvg_glcall(glEnable(GL_SCISSOR_TEST));
}

void YAC_CALL sdvg_DisableScissor(void) {
   Dsdvg_glcall(glDisable(GL_SCISSOR_TEST));
}

#ifdef SHADERVG_MATRIX_STACK
void YAC_CALL sdvg_TransformChanged(void) {
#ifdef SHADERVG_SCRIPT_API
   // (todo) implement me
#else
#if 0
   // debug-print modelview-projection matrix
   for(sUI i = 0u; i < 16u; i++)
   {
      if(0u == (i & 3u))
      {
         Dsdvg_transformprintf("[trc] sdvg_TransformChanged:");
      }
      Dsdvg_transformprintf(" mat[%2u] = %f", i, sdvg_int_mvp_matrix->floats[i]);
      if(3u == (i & 3u))
      {
         Dsdvg_transformprintf("\n");
      }
   }
#endif

#ifdef SHADERVG_USE_POLYGON_SHADERS
   // Unproject matrix (n-polygon radial/conic/pattern paints)
   {
      // (note) postpone until next n-polygon draw that does not use solid or linear gradient
      // // minnie_matrix4f_invert(sdvg_int_mvp_matrix, sdvg_int_mvp_matrix_unproject);
      loc_b_update_matrix_unproject = YAC_TRUE;

#if 0
      // debug-print unproject matrix
      for(sUI i = 0u; i < 16u; i++)
      {
         if(0u == (i & 3u))
         {
            Dsdvg_transformprintf("[trc] sdvg_TransformChanged: unproject:");
         }
         Dsdvg_transformprintf(" mat[%2u] = %f", i, sdvg_int_mvp_matrix_unproject->floats[i]);
         if(3u == (i & 3u))
         {
            Dsdvg_transformprintf("\n");
         }
      }
#endif // 1
   }
#endif // SHADERVG_USE_POLYGON_SHADERS
#endif // SHADERVG_SCRIPT_API

   Dsdvg_inc_shape_state(u_transform);
#ifdef SHADERVG_USE_POLYGON_SHADERS
   if(PAINT_SOLID != sdvg_int_paint.mode)
   {
      Dsdvg_inc_shape_state(u_paint);
   }
#endif // SHADERVG_USE_POLYGON_SHADERS
}

void YAC_CALL sdvg_UpdateTransform(void) {
   // (todo) postpone until next draw call (or matrix query)
#ifdef SHADERVG_SCRIPT_API
   Matrix4f::MulrA(Dprojmata, Dmodelmata, Dmata(sdvg_int_mvp_matrix));
#else
   minnie_matrix4f_mulr(&proj_mat, &model_mat, sdvg_int_mvp_matrix);
#endif // SHADERVG_SCRIPT_API
   sdvg_TransformChanged();
}
#endif // SHADERVG_MATRIX_STACK

void YAC_CALL sdvg_BeginFrame(void) {

   Dsdvg_tracecall("[trc] sdvg_BeginFrame ~~~~~~~~~~~~~~~~~~~~~~~~~~\n");

   viewport_stacki = SHADERVG_VIEWPORT_STACK_SIZE * 4;
   viewport_x = 0;
   viewport_y = 0;
   viewport_w = fb_w;
   viewport_h = fb_h;
   Dsdvg_glcall(glViewport(viewport_x, viewport_y,
                           viewport_w, viewport_h
                           )
                );

   scissor_stacki = SHADERVG_SCISSOR_STACK_SIZE*4;
   scissor_x = 0;
   scissor_y = 0;
   scissor_w = fb_w;
   scissor_h = fb_h;
   Dsdvg_glcall(glScissor(scissor_x, scissor_y,
                          scissor_w, scissor_h
                          )
                );
   Dsdvg_glcall(glEnable(GL_SCISSOR_TEST));

   Dsdvg_glcall(glDisable(GL_DEPTH_TEST));
   Dsdvg_glcall(glDisable(GL_STENCIL_TEST));
   Dsdvg_glcall(glCullFace(GL_BACK));
   Dsdvg_glcall(glFrontFace(GL_CW));
   Dsdvg_glcall(glDisable(GL_CULL_FACE));

   sdvg_EnableBlending();

   sdvg_UnbindVBO();

   current_shape = NULL;
   sdvg_int_current_prg = 0u;

   current_draw_mode = DRAW_MODE_NONE;
   num_draw_attrib_enables = 0u;

   sdvg_pixel_scl = 1.0f;

#ifdef SHADERVG_MATRIX_STACK
   proj_stacki = SHADERVG_MATRIX_STACK_SIZE;
   model_stacki = SHADERVG_MATRIX_STACK_SIZE;
   Matrix4f::InitIdentityA(Dprojmata);
   Matrix4f::InitIdentityA(Dmodelmata);
   sdvg_UpdateTransform();
#endif // SHADERVG_MATRIX_STACK

#ifdef SHADERVG_TEXT
   sdvg_int_reset_font();
#endif // SHADERVG_TEXT

   sdvg_int_paint.mode = PAINT_SOLID;
   b_fillrule_nonzero  = YAC_FALSE;

   if(sdvg_int_b_glcore)
   {
      Dsdvg_glcall(glBindVertexArray(vao_id));
   }

   Dsdvg_inc_shape_state(u_transform);

#ifdef SHADERVG_USE_POLYGON_SHADERS
   loc_b_update_matrix_unproject = YAC_TRUE;
   if(PAINT_SOLID != sdvg_int_paint.mode)
   {
      Dsdvg_inc_shape_state(u_paint);
   }
#endif // SHADERVG_USE_POLYGON_SHADERS

   sdvg_int_attrib_enable_mask = 0;
   sdvg_int_active_attrib_enable_mask = 0;
   sdvg_int_attrib_divisor_mask = 0;
   sdvg_int_active_attrib_divisor_mask = 0;
   for(sSI i = 0; i < 8; i++)
   {
      Dsdvg_attrib_disable(i);
      Dsdvg_attrib_divisor_reset(i);
   }
}

void YAC_CALL sdvg_Flush(void) {
   Dsdvg_tracecall("[trc] sdvg_Flush\n");
   if(scratch_buffer->io_offset > 0u)
   {
      sdvg_int_UnbindScratchBuffer();
      Dsdvg_glcall(glFinish());
   }
}

void YAC_CALL sdvg_ReturnToGL(void) {
   Dsdvg_tracecall("[trc] sdvg_ReturnToGL\n");
   if(0 != mapped_user_vbo_id)
      sdvg_UnmapVBO();
   sdvg_UnbindVBO();
   sdvg_UnbindShader();
   sdvg_int_attrib_enable_mask = 0;
   sdvg_int_attrib_divisor_mask = 0;
   Dsdvg_handle_queued_attrib_enable_and_divisor();
   if(sdvg_int_b_glcore)
      Dsdvg_glcall(glBindVertexArray(vao_id));
}

void YAC_CALL sdvg_EndFrame(void) {
   Dsdvg_tracecall("[trc] sdvg_EndFrame\n");
   if(0 != mapped_user_vbo_id)
      sdvg_UnmapVBO();
   sdvg_BindVBO(0);
   Dsdvg_glcall(glUseProgram(0));
   sdvg_int_current_prg = 0u;
   Dsdvg_glcall(glDisable(GL_SCISSOR_TEST));
   sdvg_int_attrib_enable_mask = 0;
   sdvg_int_attrib_divisor_mask = 0;
   Dsdvg_handle_queued_attrib_enable_and_divisor();
}

#ifdef SHADERVG_SCRIPT_API
void YAC_CALL _sdvg_SetTransform(YAC_Object *_mat4) {
   sdvg_int_mvp_matrix->yacOperatorAssign(_mat4);
   sdvg_TransformChanged();
}

YAC_Object *YAC_CALL _sdvg_GetTransformRef(void) {
   return sdvg_int_mvp_matrix;
}

YAC_Object *YAC_CALL _sdvg_GetModelTransformRef(void) {
   return model_mat;
}

YAC_Object *YAC_CALL _sdvg_GetProjTransformRef(void) {
   return proj_mat;
}
#else
// MINNIE_LIB build
void sdvg_SetTransform(Matrix4f *_mat4) {
   ::memcpy((void*)sdvg_int_mvp_matrix->floats, (const void*)_mat4->floats, sizeof(sF32)*4*4);
}

Matrix4f *sdvg_GetTransformRef(void) {
   return sdvg_int_mvp_matrix;
}

Matrix4f *sdvg_GetModelTransformRef(void) {
   return &model_mat;
}

Matrix4f *sdvg_GetProjTransformRef(void) {
   return &proj_mat;
}
#endif // SHADERVG_SCRIPT_API

void YAC_CALL sdvg_SetEnableAA(sBool _bEnable) {
   b_aa = _bEnable;
}

#ifdef SHADERVG_MATRIX_STACK
void YAC_CALL sdvg_PushProjMatrix(void) {
   if(proj_stacki > 0)
   {
      Matrix4f::CopyFromA(proj_stack[--proj_stacki].floats, Dprojmata);
      proj_w_stack[proj_stacki] = proj_w;
      // // trace "xxx PushProjMatrix: proj_mat="+proj_mat+" proj_w="+proj_w;
   }
   else
   {
      Dsdvg_errorprintf("[---] sdvg_PushProjMatrix: stack overflow\n");
   }
}

void YAC_CALL sdvg_PopProjMatrix(void) {
   if(proj_stacki < SHADERVG_MATRIX_STACK_SIZE)
   {
      // // trace "xxx PopProjMatrix: proj_stacki="+proj_stacki;
      Matrix4f::CopyFromA(Dprojmata, proj_stack[proj_stacki].floats);
      proj_w = proj_w_stack[proj_stacki++];
      // // trace "xxx PopProjMatrix: proj_mat="+proj_mat+" proj_w="+proj_w;
      sdvg_UpdateTransform();
      sdvg_UpdatePixelScaling();
   }
   else
   {
      Dsdvg_errorprintf("[---] sdvg_PopProjMatrix: stack underflow (MATRIX_STACK_SIZE=%u)\n", SHADERVG_MATRIX_STACK_SIZE);
   }
}

void YAC_CALL sdvg_PushModelMatrix(void) {
   if(model_stacki > 0)
   {
      Matrix4f::CopyFromA(model_stack[--model_stacki].floats, Dmodelmata);
   }
   else
   {
      Dsdvg_errorprintf("[---] sdvg_PushModelMatrix: stack overflow\n");
   }
}

void YAC_CALL sdvg_PopModelMatrix(void) {
   if(model_stacki < SHADERVG_MATRIX_STACK_SIZE)
   {
      Matrix4f::CopyFromA(Dmodelmata, model_stack[model_stacki++].floats);
      sdvg_UpdateTransform();
   }
   else
   {
      Dsdvg_errorprintf("[---] sdvg_PopModelMatrix: stack underflow (MATRIX_STACK_SIZE=%u)\n", SHADERVG_MATRIX_STACK_SIZE);
   }
}

void YAC_CALL sdvg_ProjInitIdentity(void) {
   Matrix4f::InitIdentityA(Dprojmata);
   sdvg_UpdateTransform();
}

void YAC_CALL sdvg_ProjInit2D(sF32 _w, sF32 _h) {
   Matrix4f::InitOrthoA(Dprojmata,
                        0.0f/*left*/,   _w/*right*/,
                        _h/*bottom*/,   0.0f/*top*/,
                        -1.0f/*znear*/, 1.0f/*zfar*/
                        );
   proj_w = _w;
   sdvg_UpdateTransform();
   sdvg_UpdatePixelScaling();
}

void YAC_CALL sdvg_ProjInitOrtho(sF32 _sx, sF32 _sy) {
   Matrix4f::InitOrthoA(Dprojmata,
                        -_sx, _sx,
                        -_sy, _sy,
                        -1.0f, 1.0f
                        );
   proj_w = _sx * 2.0f;
   sdvg_UpdateTransform();
   sdvg_UpdatePixelScaling();
}

void YAC_CALL sdvg_ProjTranslate2f(sF32 _tx, sF32 _ty) {
   Matrix4f::TranslatefA(Dprojmata, _tx, _ty, 0.0f);
   sdvg_UpdateTransform();
}

void YAC_CALL sdvg_ModelInitIdentity(void) {
   Matrix4f::InitIdentityA(Dmodelmata);
   sdvg_UpdateTransform();
}

void YAC_CALL sdvg_ModelTranslate2f(sF32 _tx, sF32 _ty) {
   Matrix4f::TranslatefA(Dmodelmata, _tx, _ty, 0.0f);
   sdvg_UpdateTransform();
}

void YAC_CALL sdvg_ModelTranslate3f(sF32 _tx, sF32 _ty, sF32 _tz) {
   Matrix4f::TranslatefA(Dmodelmata, _tx, _ty, _tz);
   sdvg_UpdateTransform();
}

void YAC_CALL sdvg_ModelScale2f(sF32 _sx, sF32 _sy) {
   Matrix4f::ScalefA(Dmodelmata, _sx, _sy, 1.0f);
   sdvg_UpdateTransform();
}

void YAC_CALL sdvg_ModelRotatef(sF32 _rad) {
   Matrix4f::RotatefA(Dmodelmata, 0.0f, 0.0f, _rad);
   sdvg_UpdateTransform();
}
#endif // SHADERVG_MATRIX_STACK

void YAC_CALL sdvg_SetAARange(sF32 _aaRange) {
   aa_range = _aaRange;
}

void YAC_CALL sdvg_SetAAExp(sF32 _aaExp) {
   // (todo) remove
   aa_exp   = _aaExp;
}

void YAC_CALL sdvg_SetAlphaSDFRange(sF32 _aMin, sF32 _aMax) {
   if(_aMax > _aMin)
   {
      alpha_sdf_min = _aMin;
      alpha_sdf_max = _aMax;
   }
   else
   {
      // default
      alpha_sdf_min = (128.0f - 26.0f) / 128.0f;
      alpha_sdf_max = (128.0f -  6.0f) / 128.0f;
   }
   alpha_sdf_maxmin_scale = 1.0f / (alpha_sdf_max - alpha_sdf_min);
   Dsdvg_tracecall("[trc] sdvg_SetAlphaSDFRange: alpha_sdf min=%f max=%f scale=%f\n", alpha_sdf_min, alpha_sdf_max, alpha_sdf_maxmin_scale);
}

void YAC_CALL sdvg_SetAlphaSDFExp(sF32 _aExp) {
   alpha_sdf_exp = _aExp;
}

void YAC_CALL sdvg_SetFillRuleEvenOdd(void) {
   b_fillrule_nonzero = YAC_FALSE;
}

void YAC_CALL sdvg_SetFillRuleNonZero(void) {
   b_fillrule_nonzero = YAC_TRUE;
}

void YAC_CALL sdvg_SetFillColor4f(sF32 _fillR, sF32 _fillG, sF32 _fillB, sF32 _fillA) {
   Dsdvg_tracecall("[trc] sdvg_SetFillColor4f: fill_a=%f\n", _fillA);
   sdvg_int_color_fill.r = sdvg_int_color_fill_ga.r = _fillR;
   sdvg_int_color_fill.g = sdvg_int_color_fill_ga.g = _fillG;
   sdvg_int_color_fill.b = sdvg_int_color_fill_ga.b = _fillB;
   sdvg_int_color_fill.a = _fillA;
   sdvg_int_color_fill_ga.a = _fillA * global_a;
   Dsdvg_inc_shape_state(u_color_fill);
}

void YAC_CALL sdvg_SetFillAlpha(sF32 _fillA) {
   Dsdvg_tracecall("[trc] sdvg_SetFillAlpha: fill_a=%f\n", _fillA);
   sdvg_int_color_fill.a = _fillA;
   sdvg_int_color_fill_ga.a = _fillA * global_a;
   Dsdvg_inc_shape_state(u_color_fill);
}

void YAC_CALL sdvg_SetFillColorARGB(sUI _c32) {
   Dsdvg_tracecall("[trc] sdvg_SetFillColorARGB: c32=#%08x\n", _c32);
   sdvg_int_color_fill.r = sdvg_int_color_fill_ga.r = ((_c32 >> 16) & 255u) * (1.0f / 255.0f);
   sdvg_int_color_fill.g = sdvg_int_color_fill_ga.g = ((_c32 >>  8) & 255u) * (1.0f / 255.0f);
   sdvg_int_color_fill.b = sdvg_int_color_fill_ga.b = ((_c32      ) & 255u) * (1.0f / 255.0f);
   sdvg_int_color_fill.a = ((_c32 >> 24) & 255u) * (1.0f / 255.0f);
   sdvg_int_color_fill_ga.a = sdvg_int_color_fill.a * global_a;
   Dsdvg_inc_shape_state(u_color_fill);
}

void YAC_CALL sdvg_SetColor4f(sF32 _r, sF32 _g, sF32 _b, sF32 _a) {
   Dsdvg_tracecall("[trc] sdvg_SetColor4f: rgba=(%f;%f;%f;%f)\n", _r, _g, _b, _a);
   sdvg_int_color_fill.r = sdvg_int_color_fill_ga.r = sdvg_int_color_stroke.r = sdvg_int_color_stroke_ga.r = _r;
   sdvg_int_color_fill.g = sdvg_int_color_fill_ga.g = sdvg_int_color_stroke.g = sdvg_int_color_stroke_ga.g = _g;
   sdvg_int_color_fill.b = sdvg_int_color_fill_ga.b = sdvg_int_color_stroke.b = sdvg_int_color_stroke_ga.b = _b;
   sdvg_int_color_fill.a = sdvg_int_color_stroke.a = _a;
   sdvg_int_color_fill_ga.a = sdvg_int_color_stroke_ga.a = _a * global_a;
   Dsdvg_inc_shape_state(u_color_fill);
   Dsdvg_inc_shape_state(u_color_stroke);
}

void YAC_CALL sdvg_SetColorARGB(sUI _c32) {
   Dsdvg_tracecall("[trc] sdvg_SetColorARGB: c32=#%08x\n", _c32);
   sdvg_SetFillColorARGB(_c32);
   sdvg_SetStrokeColorARGB(_c32);
}

void YAC_CALL sdvg_SetStrokeColor4f(sF32 _strokeR, sF32 _strokeG, sF32 _strokeB, sF32 _strokeA) {
   Dsdvg_tracecall("[trc] sdvg_SetStrokeColor4f: rgba=(%f;%f;%f;%f)\n", _strokeR, _strokeG, _strokeB, _strokeA);
   sdvg_int_color_stroke.r = sdvg_int_color_stroke_ga.r = _strokeR;
   sdvg_int_color_stroke.g = sdvg_int_color_stroke_ga.g = _strokeG;
   sdvg_int_color_stroke.b = sdvg_int_color_stroke_ga.b = _strokeB;
   sdvg_int_color_stroke.a = _strokeA;
   sdvg_int_color_stroke_ga.a = _strokeA * global_a;
   Dsdvg_tracecall("[trc] sdvg_SetStrokeColor4f: stroke_a=%f\n", _strokeA);
   Dsdvg_inc_shape_state(u_color_stroke);
}

void YAC_CALL sdvg_SetStrokeColorARGB(sU32 _c32) {
   Dsdvg_tracecall("[trc] sdvg_SetStrokeColorARGB: c32=#%08x\n", _c32);
   sdvg_int_color_stroke.r = sdvg_int_color_stroke_ga.r = ((_c32 >> 16) & 255u) * (1.0f / 255.0f);
   sdvg_int_color_stroke.g = sdvg_int_color_stroke_ga.g = ((_c32 >>  8) & 255u) * (1.0f / 255.0f);
   sdvg_int_color_stroke.b = sdvg_int_color_stroke_ga.b = ((_c32      ) & 255u) * (1.0f / 255.0f);
   sdvg_int_color_stroke.a = ((_c32 >> 24) & 255u) * (1.0f / 255.0f);
   sdvg_int_color_stroke_ga.a = sdvg_int_color_stroke.a * global_a;
   Dsdvg_inc_shape_state(u_color_stroke);
}

void YAC_CALL sdvg_SetFillAndStrokeColorsARGB(sU32 _c32Fill, sU32 _c32Stroke) {
   Dsdvg_tracecall("[trc] sdvg_SetFillAndStrokeColorsARGB: c32Fill=#%08x c32Stroke=#%08x\n", _c32Fill, _c32Stroke);
   sdvg_int_color_fill.r = sdvg_int_color_fill_ga.r = ((_c32Fill >> 16) & 255u) * (1.0f / 255.0f);
   sdvg_int_color_fill.g = sdvg_int_color_fill_ga.g = ((_c32Fill >>  8) & 255u) * (1.0f / 255.0f);
   sdvg_int_color_fill.b = sdvg_int_color_fill_ga.b = ((_c32Fill      ) & 255u) * (1.0f / 255.0f);
   sdvg_int_color_fill.a = ((_c32Fill >> 24) & 255u) * (1.0f / 255.0f);
   sdvg_int_color_fill_ga.a = sdvg_int_color_fill.a * global_a;
   sdvg_int_color_stroke.r = sdvg_int_color_stroke_ga.r = ((_c32Stroke >> 16) & 255u) * (1.0f / 255.0f);
   sdvg_int_color_stroke.g = sdvg_int_color_stroke_ga.g = ((_c32Stroke >>  8) & 255u) * (1.0f / 255.0f);
   sdvg_int_color_stroke.b = sdvg_int_color_stroke_ga.b = ((_c32Stroke      ) & 255u) * (1.0f / 255.0f);
   sdvg_int_color_stroke.a = ((_c32Stroke >> 24) & 255u) * (1.0f / 255.0f);
   sdvg_int_color_stroke_ga.a = sdvg_int_color_stroke.a * global_a;
   Dsdvg_inc_shape_state(u_color_fill);
   Dsdvg_inc_shape_state(u_color_stroke);
}

void YAC_CALL sdvg_SetGlobalAlpha(sF32 _a) {
   global_a = _a;
   sdvg_int_color_fill_ga.a = sdvg_int_color_fill.a * global_a;
   sdvg_int_color_stroke_ga.a = sdvg_int_color_stroke.a * global_a;
   Dsdvg_inc_shape_state(u_color_fill);
   Dsdvg_inc_shape_state(u_color_stroke);
}

void YAC_CALL sdvg_SetDecalAlpha(sF32 _decalAlpha) {
   decal_alpha = _decalAlpha;
}

void YAC_CALL sdvg_SetStrokeRadiusAAOffset(sF32 _offset) {
   stroke_w_aa_off = _offset;
}

void YAC_CALL sdvg_SetStrokeRadius(sF32 _strokeRadius) {
   stroke_w = _strokeRadius;
}

void YAC_CALL sdvg_SetStrokeWidth(sF32 _lineW) {
   stroke_w = _lineW * 0.5f;
}

void YAC_CALL sdvg_SetStrokeScale(sF32 _scale) {
   stroke_w_scale = _scale;
}

void YAC_CALL sdvg_SetLinePatternScale(sF32 _scale) {
   line_pattern_scale = _scale;
}

void YAC_CALL sdvg_SetLinePatternOffset(sF32 _offset) {
   line_pattern_offset = _offset;
}

void YAC_CALL sdvg_SetLineMiterLimit (sF32 _miterLimit) {
   line_miter_limit = _miterLimit;
}

void YAC_CALL sdvg_SetPointRadius(sF32 _radius) {
   point_radius = _radius;
}

void YAC_CALL sdvg_SetPointSize(sF32 _size) {
   point_radius = _size * 0.5f;
}

void YAC_CALL sdvg_SetPointScale(sF32 _scale) {
   point_scale = _scale;
}

void YAC_CALL sdvg_Clear4f(sF32 _r, sF32 _g, sF32 _b, sF32 _a) {
   Dsdvg_glcall(glClearColor(_r, _g, _b, _a));
   Dsdvg_glcall(glClear(GL_COLOR_BUFFER_BIT));
}

void YAC_CALL sdvg_ClearARGB(sUI _c32) {
   sF32 r = ((_c32 >> 16) & 255) * (1.0f / 255.0f);
   sF32 g = ((_c32 >>  8) & 255) * (1.0f / 255.0f);
   sF32 b = ((_c32      ) & 255) * (1.0f / 255.0f);
   sF32 a = ((_c32 >> 24) & 255) * (1.0f / 255.0f);
   sdvg_Clear4f(r, g, b, a);
}

void YAC_CALL sdvg_ClearStencil(sUI _v) {
#ifdef SHADERVG_STENCIL
   Dsdvg_glcall(glClearStencil(_v));
   Dsdvg_glcall(glClear(GL_STENCIL_BUFFER_BIT));
#else
   (void)_v;
#endif // SHADERVG_STENCIL
}

void YAC_CALL sdvg_ClearDepth(sF32 _v) {
#ifdef SHADERVG_DEPTH
#ifdef SHADERVG_GLES
   Dsdvg_glcall(glClearDepthf(_v));
#else
   Dsdvg_glcall(glClearDepth(_v));
#endif // SHADERVG_GLES
   Dsdvg_glcall(glClear(GL_DEPTH_BUFFER_BIT));
#else
   (void)_v;
#endif // SHADERVG_DEPTH
}

void YAC_CALL sdvg_EnableBlending(void) {
   Dsdvg_glcall(glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA));
   Dsdvg_glcall(glEnable(GL_BLEND));
}

void YAC_CALL sdvg_EnableBlendingKeepAlpha(void) {
   Dsdvg_glcall(glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA,
                                    GL_ZERO,      GL_ONE
                                    )
                );
   Dsdvg_glcall(glEnable(GL_BLEND));
}

void YAC_CALL sdvg_EnableBlendingReplaceAlpha(void) {
   Dsdvg_glcall(glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA,
                                    GL_ONE, GL_ZERO
                                    )
                );
   Dsdvg_glcall(glEnable(GL_BLEND));
}

void YAC_CALL sdvg_EnableBlendingPremultiplied(void) {
   Dsdvg_glcall(glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA));
   Dsdvg_glcall(glEnable(GL_BLEND));
}

void YAC_CALL sdvg_EnableBlendingAdditive(void) {
   Dsdvg_glcall(glBlendFunc(GL_SRC_ALPHA, GL_ONE));
   Dsdvg_glcall(glEnable(GL_BLEND));
}

void YAC_CALL sdvg_EnableBlendingAdditiveKeepAlpha(void) {
   Dsdvg_glcall(glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE,
                                    GL_ZERO, GL_ONE
                                    )
                );
   Dsdvg_glcall(glEnable(GL_BLEND));
}

void YAC_CALL sdvg_EnableBlendingAdditiveReplaceAlpha(void) {
   Dsdvg_glcall(glBlendFuncSeparate(GL_SRC_ALPHA,  GL_ONE,
                                    GL_ONE, GL_ZERO
                                    )
                );
   Dsdvg_glcall(glEnable(GL_BLEND));
}

void YAC_CALL sdvg_EnableBlendingSrcColorKeepAlpha(void) {
   Dsdvg_glcall(glBlendFuncSeparate(GL_SRC_COLOR,  GL_ONE_MINUS_SRC_ALPHA,
                                    GL_ZERO, GL_ONE
                                    )
                );
   Dsdvg_glcall(glEnable(GL_BLEND));
}

void YAC_CALL sdvg_EnableBlendingDstColorKeepAlpha(void) {
   Dsdvg_glcall(glBlendFuncSeparate(GL_SRC_ALPHA,  GL_DST_COLOR,
                                    GL_ZERO, GL_ONE
                                    )
                );
   Dsdvg_glcall(glEnable(GL_BLEND));
}

void YAC_CALL sdvg_DisableBlending(void) {
   Dsdvg_glcall(glDisable(GL_BLEND));
}

void YAC_CALL sdvg_AlphaWrite(sBool _bEnable) {
   Dsdvg_glcall(glColorMask(1,1,1, _bEnable));
}

void YAC_CALL sdvg_EnableStencilMask(void) {
#ifdef SHADERVG_STENCIL
   Dsdvg_glcall(glStencilFunc(GL_NOTEQUAL, 1/*ref*/, 1/*mask*/));
   Dsdvg_glcall(glStencilOp(GL_REPLACE, GL_REPLACE, GL_REPLACE));
   Dsdvg_glcall(glEnable(GL_STENCIL_TEST));
#endif // SHADERVG_STENCIL
}

void YAC_CALL sdvg_DisableStencilMask(void) {
#ifdef SHADERVG_STENCIL
   Dsdvg_glcall(glDisable(GL_STENCIL_TEST));
#endif // SHADERVG_STENCIL
}

// ----------- custom shaders ------------
sUI YAC_CALL sdvg_CreateShader(const char *vs, const char *fs, const char *name) {
   sUI shaderIdx = 1u;
   while(shaderIdx < SHADERVG_MAX_CUSTOM_SHADERS - 1u)
   {
      ShaderVG_CustomShape *cs = &custom_shapes[shaderIdx];
#ifdef SHADERVG_OBJECT_LABELS
      // cs->name = name;  // FreeRTOS gcc literal lifetime issue
      cs->copyName(name);
#else
      (void)name;
#endif // SHADERVG_OBJECT_LABELS
      ShaderVG_Shader *shapeShader = &cs->shape_shader;
      if(0u == shapeShader->prg_id)
      {
         if(cs->createShapeShader(vs, fs))
         {
            return shaderIdx;
         }
         else
         {
            Dsdvg_errorprintf("[---] sdvg_CreateShader: createShapeShader() failed"
#ifdef SHADERVG_OBJECT_LABELS
                              " (name=\"%s\")\n", name
#else
                              "\n"
#endif // SHADERVG_OBJECT_LABELS
                              );
            return 0u;
         }
      }

      // Next shader
      shaderIdx++;
   }

   // Failed
   Dsdvg_errorprintf("[---] sdvg_CreateShader: failed to allocate shader (MAX_CUSTOM_SHADERS=%u exceeded)\n", SHADERVG_MAX_CUSTOM_SHADERS);
   return 0u;
}

#ifdef SHADERVG_SCRIPT_API
sUI YAC_CALL _sdvg_CreateShader(YAC_String *_vs, YAC_String *_fs, YAC_Object *_name) {
   if(YAC_Is_String(_vs) && YAC_Is_String(_fs))
   {
      YAC_CAST_STRING(vs, _vs);
      YAC_CAST_STRING(fs, _fs);
      const char *nameChars = NULL;
      if(YAC_Is_String(_name))
      {
         YAC_CAST_STRING(name, _name);
         nameChars = (const char*)name->chars;
      }
      return sdvg_CreateShader((const char*)vs->chars, (const char*)fs->chars, nameChars);
   }
   return 0u;
}
#endif // SHADERVG_SCRIPT_API

void YAC_CALL sdvg_DestroyShader(sUI _shaderIdx) {
   if(_shaderIdx < SHADERVG_MAX_CUSTOM_SHADERS)
   {
      ShaderVG_CustomShape *cs = &custom_shapes[_shaderIdx];
      ShaderVG_Shader *shapeShader = &cs->shape_shader;
      shapeShader->destroy();
      if(cs == current_shape)
         current_shape = NULL;
   }
}

void YAC_CALL sdvg_BindShader(sUI _shaderIdx) {
   Dsdvg_tracecall("[trc] sdvg_BindShader(shaderIdx=%u)\n", _shaderIdx);
   if(_shaderIdx >= 1u && _shaderIdx < SHADERVG_MAX_CUSTOM_SHADERS)
   {
      ShaderVG_CustomShape *cs = &custom_shapes[_shaderIdx];
      sdvg_int_BindShape(cs);
   }
   else
   {
      // (note) do NOT unbind from GL
      current_shape = NULL;
   }
}

void YAC_CALL sdvg_UnbindShader(void) {
   Dsdvg_glcall(glUseProgram(0));
   sdvg_int_current_prg = 0u;
   current_shape = NULL;
}

sSI YAC_CALL sdvg_GetUniformLocation(const char *_name) {
   sSI loc = -1;
   if(NULL != current_shape)
   {
      ShaderVG_Shader *shapeShader = &current_shape->shape_shader;
      loc = Dsdvg_glcall(glGetUniformLocation(shapeShader->prg_id, _name));
   }
   return loc;
}

sSI YAC_CALL sdvg_GetAttribLocation(const char *_name) {
   sSI a = -1;
   if(NULL != current_shape)
   {
      ShaderVG_Shader *shapeShader = &current_shape->shape_shader;
      a = Dsdvg_glcall(glGetAttribLocation(shapeShader->prg_id, _name));
   }
   return a;
}

void YAC_CALL sdvg_Uniform1f(const char *_name, sF32 _f) {
   if(NULL != current_shape)
   {
      ShaderVG_Shader *shapeShader = &current_shape->shape_shader;
      sSI loc = shapeShader->getUniformLocation(_name);
      if(loc >= 0)
      {
         Dsdvg_uniform_1f(loc, _f);
      }
   }
}

void YAC_CALL sdvg_Uniform2f(const char *_name, sF32 _f1, sF32 _f2) {
   if(NULL != current_shape)
   {
      ShaderVG_Shader *shapeShader = &current_shape->shape_shader;
      sSI loc = shapeShader->getUniformLocation(_name);
      if(loc >= 0)
      {
         Dsdvg_uniform_2f(loc, _f1, _f2);
      }
   }
}

void YAC_CALL sdvg_Uniform3f(const char *_name, sF32 _f1, sF32 _f2, sF32 _f3) {
   if(NULL != current_shape)
   {
      ShaderVG_Shader *shapeShader = &current_shape->shape_shader;
      sSI loc = shapeShader->getUniformLocation(_name);
      if(loc >= 0)
      {
         Dsdvg_uniform_3f(loc, _f1, _f2, _f3);
      }
   }
}

void YAC_CALL sdvg_Uniform4f(const char *_name, sF32 _f1, sF32 _f2, sF32 _f3, sF32 _f4) {
   if(NULL != current_shape)
   {
      ShaderVG_Shader *shapeShader = &current_shape->shape_shader;
      sSI loc = shapeShader->getUniformLocation(_name);
      if(loc >= 0)
      {
         Dsdvg_uniform_4f(loc, _f1, _f2, _f3, _f4);
      }
   }
}

void YAC_CALL sdvg_Uniform1i(const char *_name, sSI _i) {
   if(NULL != current_shape)
   {
      ShaderVG_Shader *shapeShader = &current_shape->shape_shader;
      sSI loc = shapeShader->getUniformLocation(_name);
      if(loc >= 0)
      {
         Dsdvg_uniform_1i(loc, _i);
      }
   }
}

#ifdef SHADERVG_SCRIPT_API
sSI YAC_CALL _sdvg_GetUniformLocation(YAC_String *_name) {
   if(YAC_Is_String(_name))
   {
      YAC_CAST_STRING(name, _name);
      return sdvg_GetUniformLocation((const char*)name->chars);
   }
   return -1;
}

sSI YAC_CALL _sdvg_GetAttribLocation(YAC_String *_name) {
   if(YAC_Is_String(_name))
   {
      YAC_CAST_STRING(name, _name);
      return sdvg_GetAttribLocation((const char*)name->chars);
   }
   return -1;
}

void YAC_CALL _sdvg_UniformMatrix4(YAC_String *_name, YAC_Object *_matRowMajor) {
   if(NULL != current_shape)
   {
      ShaderVG_Shader *shapeShader = &current_shape->shape_shader;

      if(YAC_Is_String(_name))
      {
         YAC_CAST_STRING(name, _name);

         if(YAC_VALID(_matRowMajor))
         {
            sSI a = Dsdvg_glcall(glGetUniformLocation(shapeShader->prg_id, (const char*)name->chars));
            if(a >= 0)
            {
               sdvg_int_UniformMatrix4(a, _matRowMajor);
            }
         }
         else
         {
            Dsdvg_errorprintf("[---] sdvg_UniformMatrix4: 'matRowMajor' is not a valid Object\n");
         }
      }
      else
      {
         Dsdvg_errorprintf("[---] sdvg_UniformMatrix4: 'name' is not a String\n");
      }
   }
   else
   {
      Dsdvg_errorprintf("[---] sdvg_UniformMatrix4: current_shape is NULL\n");
   }
}

void YAC_CALL _sdvg_Uniform1f(YAC_String *_name, sF32 _f) {
   if(YAC_Is_String(_name))
   {
      YAC_CAST_STRING(name, _name);
      sdvg_Uniform1f((const char*)name->chars, _f);
   }
}

void YAC_CALL _sdvg_Uniform2f(YAC_String *_name, sF32 _f1, sF32 _f2) {
   if(YAC_Is_String(_name))
   {
      YAC_CAST_STRING(name, _name);
      sdvg_Uniform2f((const char*)name->chars, _f1, _f2);
   }
}

void YAC_CALL _sdvg_Uniform3f(YAC_String *_name, sF32 _f1, sF32 _f2, sF32 _f3) {
   if(YAC_Is_String(_name))
   {
      YAC_CAST_STRING(name, _name);
      sdvg_Uniform3f((const char*)name->chars, _f1, _f2, _f3);
   }
}

void YAC_CALL _sdvg_Uniform4f(YAC_String *_name, sF32 _f1, sF32 _f2, sF32 _f3, sF32 _f4) {
   if(YAC_Is_String(_name))
   {
      YAC_CAST_STRING(name, _name);
      sdvg_Uniform4f((const char*)name->chars, _f1, _f2, _f3, _f4);
   }
}

void YAC_CALL _sdvg_Uniform1i(YAC_String *_name, sSI _i) {
   if(YAC_Is_String(_name))
   {
      YAC_CAST_STRING(name, _name);
      sdvg_Uniform1i((const char*)name->chars, _i);
   }
}
#endif // SHADERVG_SCRIPT_API

static void loc_get_vbo_size(sUI &bufSize, sBool &bScratch) {
   if(current_vbo_id == scratch_vbo_id)
   {
      bufSize = scratch_buffer->size;
      bScratch = YAC_TRUE;
      Dsdvg_tracecall("[trc] shadervg:loc_get_vbo_size: scratch bufSize=%u (scratch_buffer_sz=%u)\n", bufSize, scratch_buffer_sz);
#if 0
      {
         sUI scrbufSize = Dsdvg_glcall(zglGetBufferParameter(GL_ARRAY_BUFFER, GL_BUFFER_SIZE));
         Dsdvg_debugprintvv("[trc] BeginDraw: scratch_vbo scrbufSize=%u\n", scrbufSize);
      }
#endif
   }
   else
   {
      // User VBO
      bufSize = Dsdvg_glcall(zglGetBufferParameter(GL_ARRAY_BUFFER, GL_BUFFER_SIZE));
      Dsdvg_tracecall("loc_get_vbo_size: user current_vbo_id=%u bufSize=%u\n", current_vbo_id, bufSize);
   }
}

static sBool loc_BeginDraw(sUI _numVertices, sUI _stride, sUI _mult = 1u) {
   Dsdvg_tracecall("[trc] sdvg:loc_BeginDraw: mapped_user_vbo_id=%u current_vbo_id=%u (scratch_vbo_id=%u) numVertices=%u stride=%u mult=%u\n", mapped_user_vbo_id, current_vbo_id, scratch_vbo_id, _numVertices, _stride, _mult);

   if(0u == mapped_user_vbo_id && 0u == current_vbo_id)
      sdvg_int_BindScratchBuffer();

   current_draw_num_vertices       = _numVertices;
   current_draw_stride             = _stride;
   current_draw_num_bytes          = _numVertices * _stride * _mult;
   current_draw_vertex_index       = 0u;
#ifndef SHADERVG_GL_VERTEX_ID
   current_draw_vertex_write_index = 0u;
   b_current_draw_mode_gouraud =
         (DRAW_MODE_LINES_GOURAUD            == current_draw_mode)
      || (DRAW_MODE_LINES_GOURAUD_AA         == current_draw_mode)
      || (DRAW_MODE_POINTS_SQUARE_GOURAUD    == current_draw_mode)
      || (DRAW_MODE_POINTS_SQUARE_GOURAUD_AA == current_draw_mode)
      || (DRAW_MODE_POINTS_ROUND_GOURAUD     == current_draw_mode)
      || (DRAW_MODE_POINTS_ROUND_GOURAUD_AA  == current_draw_mode)
      ;
#endif // SHADERVG_GL_VERTEX_ID
   current_draw_lines_vertex_index = 0u;

   sUI bufSize;
   sBool bScratch = YAC_FALSE;
   loc_get_vbo_size(bufSize, bScratch);

   if(current_draw_num_bytes <= bufSize)
   {
      if(bScratch)
      {
         Dsdvg_debugprintfv("[trc] sdvg:BeginDraw: scratch offset=%u size=%u #vert=%u stride=%u mult=%u => numBytes=%u\n", scratch_buffer->io_offset, scratch_buffer->size, _numVertices, _stride, _mult, current_draw_num_bytes);
         if(scratch_buffer->io_offset + current_draw_num_bytes > scratch_buffer->size)
         {
            Dsdvg_debugprintfv("[trc] sdvg:BeginDraw: flush scratch_buffer\n");
#ifndef SHADERVG_USE_SCRATCHBUFFERSUBDATA
            Dsdvg_glcall(glUnmapBuffer(GL_ARRAY_BUFFER));
            Dsdvg_glcall(glFinish());
            loc_map_buffer(scratch_buffer, scratch_buffer->size);
#else
            Dsdvg_glcall(glFinish());
#endif // SHADERVG_USE_SCRATCHBUFFERSUBDATA
            scratch_buffer->io_offset = 0u;
         }
         current_draw_start_offset  = scratch_buffer->io_offset;
         current_draw_attrib_offset = scratch_buffer->io_offset + ((_mult > 1u) ? 2u : 0u);
      }
      else
      {
         // User VBO
         current_draw_attrib_offset = 0u;
         current_draw_start_offset = 0u;
         if(0u != mapped_user_vbo_id)
            user_vbo_buffer->io_offset = 0u;
         else
            current_draw_vertex_index = current_draw_num_vertices;
      }

      attrib_write_buffer = bScratch ? scratch_buffer : user_vbo_buffer;

      return YAC_TRUE;
   }
   else
   {
      Dsdvg_errorbeginprintf("[---] shadervg:BeginDraw: bufSize exceeded (%u > %u)\n", current_draw_num_bytes, bufSize);
      return YAC_FALSE;
   }
}

void YAC_CALL sdvg_PaintSolid(void) {
   sdvg_int_paint.mode = PAINT_SOLID;
   Dsdvg_inc_shape_state(u_paint);
}

void YAC_CALL sdvg_PaintLinear(sF32 _startX, sF32 _startY, sF32 _dirX, sF32 _dirY) {
   sdvg_int_paint.mode    = PAINT_LINEAR;
   sdvg_int_paint.start_x = _startX;
   sdvg_int_paint.start_y = _startY;
   sdvg_int_paint.dir_x   = _dirX;
   sdvg_int_paint.dir_y   = _dirY;
   Dsdvg_inc_shape_state(u_paint);
}

void YAC_CALL sdvg_PaintRadial(sF32 _startX, sF32 _startY, sF32 _radiusX, sF32 _radiusY) {
   sdvg_int_paint.mode    = PAINT_RADIAL;
   sdvg_int_paint.start_x = _startX;
   sdvg_int_paint.start_y = _startY;
   sdvg_int_paint.dir_x   = _radiusX;  // (todo) remove
   sdvg_int_paint.dir_y   = _radiusY;  // (todo) remove
   sdvg_int_paint.size_x  = _radiusX;
   sdvg_int_paint.size_y  = _radiusY;
   Dsdvg_inc_shape_state(u_paint);
}

void YAC_CALL sdvg_PaintConic(sF32 _startX, sF32 _startY, sF32 _radiusX, sF32 _radiusY, sF32 _angle01) {
   sdvg_int_paint.mode = PAINT_CONIC;
   sdvg_int_paint.start_x = _startX;
   sdvg_int_paint.start_y = _startY;
   sdvg_int_paint.dir_x   = _radiusX;  // (todo) remove
   sdvg_int_paint.dir_y   = _radiusY;  // (todo) remove
   sdvg_int_paint.size_x  = _radiusX;
   sdvg_int_paint.size_y  = _radiusY;
   sdvg_int_paint.angle01 = _angle01 + 0.25f/*north*/;
   Dsdvg_inc_shape_state(u_paint);
}

void YAC_CALL sdvg_PaintPattern(sF32 _startX, sF32 _startY, sF32 _dirX, sF32 _dirY, sF32 _sizeX, sF32 _sizeY) {
   sdvg_int_paint.mode       = PAINT_PATTERN;
   sdvg_int_paint.start_x    = _startX;
   sdvg_int_paint.start_y    = _startY;
   sdvg_int_paint.dir_x      = _dirX;
   sdvg_int_paint.dir_y      = _dirY;
   sdvg_int_paint.size_x     = _sizeX;
   sdvg_int_paint.size_y     = _sizeY;
   Dsdvg_inc_shape_state(u_paint);
}

void YAC_CALL sdvg_PaintPatternAlpha(sF32 _startX, sF32 _startY, sF32 _dirX, sF32 _dirY, sF32 _sizeX, sF32 _sizeY) {
   sdvg_int_paint.mode       = PAINT_PATTERN_ALPHA;
   sdvg_int_paint.start_x    = _startX;
   sdvg_int_paint.start_y    = _startY;
   sdvg_int_paint.dir_x      = _dirX;
   sdvg_int_paint.dir_y      = _dirY;
   sdvg_int_paint.size_x     = _sizeX;
   sdvg_int_paint.size_y     = _sizeY;
   Dsdvg_inc_shape_state(u_paint);
}

void YAC_CALL sdvg_PaintPatternDecal(sF32 _startX, sF32 _startY, sF32 _dirX, sF32 _dirY, sF32 _sizeX, sF32 _sizeY) {
   sdvg_int_paint.mode       = PAINT_PATTERN_DECAL;
   sdvg_int_paint.start_x    = _startX;
   sdvg_int_paint.start_y    = _startY;
   sdvg_int_paint.dir_x      = _dirX;
   sdvg_int_paint.dir_y      = _dirY;
   sdvg_int_paint.size_x     = _sizeX;
   sdvg_int_paint.size_y     = _sizeY;
   Dsdvg_inc_shape_state(u_paint);
}

void YAC_CALL sdvg_PaintPatternDecalAlpha(sF32 _startX, sF32 _startY, sF32 _dirX, sF32 _dirY, sF32 _sizeX, sF32 _sizeY) {
   sdvg_int_paint.mode       = PAINT_PATTERN_DECAL_ALPHA;
   sdvg_int_paint.start_x    = _startX;
   sdvg_int_paint.start_y    = _startY;
   sdvg_int_paint.dir_x      = _dirX;
   sdvg_int_paint.dir_y      = _dirY;
   sdvg_int_paint.size_x     = _sizeX;
   sdvg_int_paint.size_y     = _sizeY;
   Dsdvg_inc_shape_state(u_paint);
}

sBool YAC_CALL sdvg_BeginVBO(sUI _numVertices, sUI _stride) {
   // prepare-buffer mode (no rendering)
   current_draw_mode = DRAW_MODE_NONE;
   return loc_BeginDraw(_numVertices, _stride);
}

sBool YAC_CALL sdvg_BeginVBO32(sUI _numVertices, sUI _stride) {
   // prepare-buffer mode (no rendering)
   current_draw_mode = DRAW_MODE_NONE_32;
   return loc_BeginDraw(_numVertices, _stride);
}

sBool YAC_CALL sdvg_BeginVBO14_2(sUI _numVertices, sUI _stride) {
   // prepare-buffer mode (no rendering)
   current_draw_mode = DRAW_MODE_NONE_14_2;
   return loc_BeginDraw(_numVertices, _stride);
}

sBool YAC_CALL sdvg_BeginTriangles(sUI _numVertices, sUI _stride) {
   current_draw_mode = DRAW_MODE_TRIANGLES;
   return loc_BeginDraw(_numVertices, _stride);
}

sBool YAC_CALL sdvg_BeginTriangles32(sUI _numVertices, sUI _stride) {
   current_draw_mode = DRAW_MODE_TRIANGLES_32;
   return loc_BeginDraw(_numVertices, _stride);
}

sBool YAC_CALL sdvg_BeginTriangles14_2(sUI _numVertices, sUI _stride) {
   current_draw_mode = DRAW_MODE_TRIANGLES_14_2;
   return loc_BeginDraw(_numVertices, _stride);
}

sBool YAC_CALL sdvg_BeginTriangleFan(sUI _numVertices, sUI _stride) {
   current_draw_mode = DRAW_MODE_TRIANGLE_FAN;
   return loc_BeginDraw(_numVertices, _stride);
}

sBool YAC_CALL sdvg_BeginTriangleFan32(sUI _numVertices, sUI _stride) {
   current_draw_mode = DRAW_MODE_TRIANGLE_FAN_32;
   return loc_BeginDraw(_numVertices, _stride);
}

sBool YAC_CALL sdvg_BeginTriangleFan14_2(sUI _numVertices, sUI _stride) {
   current_draw_mode = DRAW_MODE_TRIANGLE_FAN_14_2;
   return loc_BeginDraw(_numVertices, _stride);
}

sBool YAC_CALL sdvg_BeginTriangleStrip(sUI _numVertices, sUI _stride) {
   current_draw_mode = DRAW_MODE_TRIANGLE_STRIP;
   return loc_BeginDraw(_numVertices, _stride);
}

sBool YAC_CALL sdvg_BeginTriangleStrip32(sUI _numVertices, sUI _stride) {
   current_draw_mode = DRAW_MODE_TRIANGLE_STRIP_32;
   return loc_BeginDraw(_numVertices, _stride);
}

sBool YAC_CALL sdvg_BeginTriangleStrip14_2(sUI _numVertices, sUI _stride) {
   current_draw_mode = DRAW_MODE_TRIANGLE_STRIP_14_2;
   return loc_BeginDraw(_numVertices, _stride);
}

sBool YAC_CALL sdvg_BeginFilledTriangles(sUI _numVertices) {
   //
   // VBO vertex format (8 or 4 bytes per vertex):
   //     +0 f32 x     +0 s14.2 x
   //     +4 f32 y     +2 s14.2 y
   //

#ifdef SHADERVG_USE_DEFAULT_TRIANGLE_14_2
   if(NULL == current_shape)
      loc_bind_default_triangles_fill_flat_uniform_shape_14_2();
   if(sdvg_BeginTriangles(_numVertices, (2u*sizeof(sS16))/*stride*/))
   {
      sdvg_VertexOffset2fi16();
      return YAC_TRUE;
   }
#else
   if(NULL == current_shape)
      loc_bind_default_triangles_fill_flat_uniform_shape_32();
   if(sdvg_BeginTriangles(_numVertices, (2u*sizeof(sF32))/*stride*/))
   {
      sdvg_VertexOffset2f();
      return YAC_TRUE;
   }
#endif // SHADERVG_USE_DEFAULT_TRIANGLE_14_2
   else
   {
      Dsdvg_errorbeginprintf("[---] sdvg_BeginFilledTriangles: sdvg_BeginTriangleFan(numVertices=%u) failed\n", _numVertices);
   }
   return YAC_FALSE;
}

sBool YAC_CALL sdvg_BeginFilledTriangles32(sUI _numVertices) {
   //
   // VBO vertex format (8 bytes per vertex):
   //     +0 f32 x
   //     +4 f32 y
   //

   if(NULL == current_shape)
      loc_bind_default_triangles_fill_flat_uniform_shape_32();
   if(sdvg_BeginTriangles32(_numVertices, (2u*sizeof(sF32))/*stride*/))
   {
      sdvg_VertexOffset2f();
      return YAC_TRUE;
   }
   else
   {
      Dsdvg_errorbeginprintf("[---] sdvg_BeginFilledTriangles32: sdvg_BeginTriangleFan(numVertices=%u) failed\n", _numVertices);
   }
   return YAC_FALSE;
}

sBool YAC_CALL sdvg_BeginFilledTriangles14_2(sUI _numVertices) {
   //
   // VBO vertex format (8 or 4 bytes per vertex):
   //     +0 f32 x     +0 s14.2 x
   //     +4 f32 y     +2 s14.2 y
   //

   if(NULL == current_shape)
      loc_bind_default_triangles_fill_flat_uniform_shape_14_2();
   if(sdvg_BeginTriangles14_2(_numVertices, (2u*sizeof(sS16))/*stride*/))
   {
      sdvg_VertexOffset2fi16();
      return YAC_TRUE;
   }
   else
   {
      Dsdvg_errorbeginprintf("[---] sdvg_BeginFilledTriangles14_2: sdvg_BeginTriangleFan(numVertices=%u) failed\n", _numVertices);
   }
   return YAC_FALSE;
}

sBool YAC_CALL sdvg_BeginFilledTriangleFan(sUI _numVertices) {
   //
   // VBO vertex format (8 or 4 bytes per vertex):
   //     +0 f32 x    +0 s14.2 x
   //     +4 f32 y    +2 s14.2 x
   //
#ifdef SHADERVG_USE_DEFAULT_TRIANGLE_14_2
   if(NULL == current_shape)
      loc_bind_default_triangles_fill_flat_uniform_shape_14_2();
   if(sdvg_BeginTriangleFan(_numVertices, (2u*sizeof(sS16))/*stride*/))
   {
      sdvg_VertexOffset2fi16();
      return YAC_TRUE;
   }
#else
   if(NULL == current_shape)
      loc_bind_default_triangles_fill_flat_uniform_shape_32();
   if(sdvg_BeginTriangleFan(_numVertices, (2u*sizeof(sF32))/*stride*/))
   {
      sdvg_VertexOffset2f();
      return YAC_TRUE;
   }
#endif // SHADERVG_USE_DEFAULT_TRIANGLE_14_2
   else
   {
      Dsdvg_errorbeginprintf("[---] sdvg_BeginFilledTriangleFan: sdvg_BeginTriangleFan(numVertices=%u) failed\n", _numVertices);
   }
   return YAC_FALSE;
}

sBool YAC_CALL sdvg_BeginFilledTriangleFan32(sUI _numVertices) {
   //
   // VBO vertex format (8 bytes per vertex):
   //     +0 f32 x
   //     +4 f32 y
   //
   if(NULL == current_shape)
      loc_bind_default_triangles_fill_flat_uniform_shape_32();
   if(sdvg_BeginTriangleFan32(_numVertices, (2u*sizeof(sF32))/*stride*/))
   {
      sdvg_VertexOffset2f();
      return YAC_TRUE;
   }
   else
   {
      Dsdvg_errorbeginprintf("[---] sdvg_BeginFilledTriangleFan32: sdvg_BeginTriangleFan(numVertices=%u) failed\n", _numVertices);
   }
   return YAC_FALSE;
}

sBool YAC_CALL sdvg_BeginFilledTriangleFan14_2(sUI _numVertices) {
   //
   // VBO vertex format (4 bytes per vertex):
   //     +0 s14.2 x
   //     +2 s14.2 x
   //
   if(NULL == current_shape)
      loc_bind_default_triangles_fill_flat_uniform_shape_14_2();
   if(sdvg_BeginTriangleFan14_2(_numVertices, (2u*sizeof(sS16))/*stride*/))
   {
      sdvg_VertexOffset2fi16();
      return YAC_TRUE;
   }
   else
   {
      Dsdvg_errorbeginprintf("[---] sdvg_BeginFilledTriangleFan14_2: sdvg_BeginTriangleFan(numVertices=%u) failed\n", _numVertices);
   }
   return YAC_FALSE;
}

sBool YAC_CALL sdvg_BeginFilledTriangleStrip(sUI _numVertices) {
   //
   // VBO vertex format (8 or 4 bytes per vertex):
   //     +0 f32 x    +0 s14.2 x
   //     +4 f32 y    +2 s14.2 y
   //
#ifdef SHADERVG_USE_DEFAULT_TRIANGLE_14_2
   if(NULL == current_shape)
      loc_bind_default_triangles_fill_flat_uniform_shape_14_2();
   if(sdvg_BeginTriangleStrip(_numVertices, (2u*sizeof(sS16))/*stride*/))
   {
      sdvg_VertexOffset2fi16();
      return YAC_TRUE;
   }
#else
   if(NULL == current_shape)
      loc_bind_default_triangles_fill_flat_uniform_shape_32();
   if(sdvg_BeginTriangleStrip(_numVertices, (2u*sizeof(sF32))/*stride*/))
   {
      sdvg_VertexOffset2f();
      return YAC_TRUE;
   }
#endif // SHADERVG_USE_DEFAULT_TRIANGLE_14_2
   return YAC_FALSE;
}

sBool YAC_CALL sdvg_BeginFilledTriangleStrip32(sUI _numVertices) {
   //
   // VBO vertex format (8 bytes per vertex):
   //     +0 f32 x
   //     +4 f32 y
   //
   if(NULL == current_shape)
      loc_bind_default_triangles_fill_flat_uniform_shape_32();
   if(sdvg_BeginTriangleStrip32(_numVertices, (2u*sizeof(sF32))/*stride*/))
   {
      sdvg_VertexOffset2f();
      return YAC_TRUE;
   }
   else
   {
      Dsdvg_errorbeginprintf("[---] sdvg_BeginFilledTriangleStrip32: sdvg_BeginTriangleStrip(numVertices=%u) failed\n", _numVertices);
   }
   return YAC_FALSE;
}

sBool YAC_CALL sdvg_BeginFilledTriangleStrip14_2(sUI _numVertices) {
   //
   // VBO vertex format (4 bytes per vertex):
   //     +0 s14.2 x
   //     +2 s14.2 y
   //
   if(NULL == current_shape)
      loc_bind_default_triangles_fill_flat_uniform_shape_14_2();
   if(sdvg_BeginTriangleStrip14_2(_numVertices, (2u*sizeof(sS16))/*stride*/))
   {
      sdvg_VertexOffset2fi16();
      return YAC_TRUE;
   }
   else
   {
      Dsdvg_errorbeginprintf("[---] sdvg_BeginFilledTriangleStrip14_2: sdvg_BeginTriangleStrip(numVertices=%u) failed\n", _numVertices);
   }
   return YAC_FALSE;
}

sBool YAC_CALL sdvg_BeginFilledGouraudTriangles(sUI _numVertices) {
   //
   // VBO vertex format (12 or 8 bytes per vertex):
   //     +0 u8  r    +0 u8    r
   //     +1 u8  g    +1 u8    g
   //     +2 u8  b    +2 u8    b
   //     +3 u8  a    +3 u8    a
   //     +4 f32 x    +4 s14.2 x
   //     +8 f32 y    +6 s14.2 y
   //
#ifdef SHADERVG_USE_DEFAULT_TRIANGLE_14_2
   if(NULL == current_shape)
      sdvg_int_BindShape(&triangles_fill_gouraud_14_2);
   if(sdvg_BeginTriangles(_numVertices, 4u+(2u*sizeof(sS16))/*stride*/))
   {
      sdvg_AttribOffsetARGB("a_color");
      sdvg_VertexOffset2fi16();
      return YAC_TRUE;
   }
#else
   if(NULL == current_shape)
      sdvg_int_BindShape(&triangles_fill_gouraud_32);
   if(sdvg_BeginTriangles(_numVertices, 4u+(2u*sizeof(sF32))/*stride*/))
   {
      sdvg_AttribOffsetARGB("a_color");
      sdvg_VertexOffset2f();
      return YAC_TRUE;
   }
#endif // SHADERVG_USE_DEFAULT_TRIANGLE_14_2
   return YAC_FALSE;
}

sBool YAC_CALL sdvg_BeginFilledGouraudTriangles32(sUI _numVertices) {
   //
   // VBO vertex format (12 or 8 bytes per vertex):
   //     +0 u8  r    +0 u8    r
   //     +1 u8  g    +1 u8    g
   //     +2 u8  b    +2 u8    b
   //     +3 u8  a    +3 u8    a
   //     +4 f32 x    +4 s14.2 x
   //     +8 f32 y    +6 s14.2 y
   //
   if(NULL == current_shape)
      sdvg_int_BindShape(&triangles_fill_gouraud_32);
   if(sdvg_BeginTriangles32(_numVertices, 4u+(2u*sizeof(sF32))/*stride*/))
   {
      sdvg_AttribOffsetARGB("a_color");
      sdvg_VertexOffset2f();
      return YAC_TRUE;
   }
   else
   {
      Dsdvg_errorbeginprintf("[---] sdvg_BeginFilledGouraudTriangles32: sdvg_BeginTriangles(numVertices=%u) failed\n", _numVertices);
   }
   return YAC_FALSE;
}

sBool YAC_CALL sdvg_BeginFilledGouraudTriangles14_2(sUI _numVertices) {
   //
   // VBO vertex format (8 bytes per vertex):
   //     +0 u8    r
   //     +1 u8    g
   //     +2 u8    b
   //     +3 u8    a
   //     +4 s14.2 x
   //     +6 s14.2 y
   //
   if(NULL == current_shape)
      sdvg_int_BindShape(&triangles_fill_gouraud_14_2);
   if(sdvg_BeginTriangles14_2(_numVertices, 4u+(2u*sizeof(sS16))/*stride*/))
   {
      sdvg_AttribOffsetARGB("a_color");
      sdvg_VertexOffset2fi16();
      return YAC_TRUE;
   }
   else
   {
      Dsdvg_errorbeginprintf("[---] sdvg_BeginFilledGouraudTriangles14_2: sdvg_BeginTriangles(numVertices=%u) failed\n", _numVertices);
   }
   return YAC_FALSE;
}

sBool YAC_CALL sdvg_BeginFilledGouraudModulateTriangles(sUI _numVertices) {
   //
   // VBO vertex format (12 or 8 bytes per vertex):
   //     +0 u8  r    +0 u8    r
   //     +1 u8  g    +1 u8    g
   //     +2 u8  b    +2 u8    b
   //     +3 u8  a    +3 u8    a
   //     +4 f32 x    +4 s14.2 x
   //     +8 f32 y    +6 s14.2 y
   //
#ifdef SHADERVG_USE_DEFAULT_TRIANGLE_14_2
   if(NULL == current_shape)
      sdvg_int_BindShape(&triangles_fill_gouraud_modulate_14_2);
   if(sdvg_BeginTriangles(_numVertices, 4u+(2u*sizeof(sS16))/*stride*/))
   {
      sdvg_AttribOffsetARGB("a_color");
      sdvg_VertexOffset2fi16();
      return YAC_TRUE;
   }
#else
   if(NULL == current_shape)
      sdvg_int_BindShape(&triangles_fill_gouraud_modulate_32);
   if(sdvg_BeginTriangles(_numVertices, 4u+(2u*sizeof(sF32))/*stride*/))
   {
      sdvg_AttribOffsetARGB("a_color");
      sdvg_VertexOffset2f();
      return YAC_TRUE;
   }
#endif // SHADERVG_USE_DEFAULT_TRIANGLE_14_2
   return YAC_FALSE;
}

sBool YAC_CALL sdvg_BeginFilledGouraudModulateTriangles32(sUI _numVertices) {
   //
   // VBO vertex format (12 bytes per vertex):
   //     +0 u8  r
   //     +1 u8  g
   //     +2 u8  b
   //     +3 u8  a
   //     +4 f32 x
   //     +8 f32 y
   //
   if(NULL == current_shape)
      sdvg_int_BindShape(&triangles_fill_gouraud_modulate_32);
   if(sdvg_BeginTriangles32(_numVertices, 4u+(2u*sizeof(sF32))/*stride*/))
   {
      sdvg_AttribOffsetARGB("a_color");
      sdvg_VertexOffset2f();
      return YAC_TRUE;
   }
   else
   {
      Dsdvg_errorbeginprintf("[---] sdvg_BeginFilledGouraudModulateTriangles32: sdvg_BeginTriangles(numVertices=%u) failed\n", _numVertices);
   }
   return YAC_FALSE;
}

sBool YAC_CALL sdvg_BeginFilledGouraudModulateTriangles14_2(sUI _numVertices) {
   //
   // VBO vertex format (8 bytes per vertex):
   //     +0 u8    r
   //     +1 u8    g
   //     +2 u8    b
   //     +3 u8    a
   //     +4 s14.2 x
   //     +6 s14.2 y
   //
   if(NULL == current_shape)
      sdvg_int_BindShape(&triangles_fill_gouraud_modulate_14_2);
   if(sdvg_BeginTriangles14_2(_numVertices, 4u+(2u*sizeof(sS16))/*stride*/))
   {
      sdvg_AttribOffsetARGB("a_color");
      sdvg_VertexOffset2fi16();
      return YAC_TRUE;
   }
   else
   {
      Dsdvg_errorbeginprintf("[---] sdvg_BeginFilledGouraudTriangles14_2: sdvg_BeginTriangles(numVertices=%u) failed\n", _numVertices);
   }
   return YAC_FALSE;
}

sBool YAC_CALL sdvg_BeginFilledGouraudTriangleFan(sUI _numVertices) {
   //
   // VBO vertex format (12 or 8 bytes per vertex):
   //     +0 u8  r    +0 u8    r
   //     +1 u8  g    +1 u8    g
   //     +2 u8  b    +2 u8    b
   //     +3 u8  a    +3 u8    a
   //     +4 f32 x    +4 s14.2 x
   //     +8 f32 y    +6 s14.2 y
   //
#ifdef SHADERVG_USE_DEFAULT_TRIANGLE_14_2
   if(NULL == current_shape)
      sdvg_int_BindShape(&triangles_fill_gouraud_14_2);
   if(sdvg_BeginTriangleFan(_numVertices, 4+(2u*sizeof(sS16))/*stride*/))
   {
      sdvg_AttribOffsetARGB("a_color");
      sdvg_VertexOffset2fi16();
      return YAC_TRUE;
   }
#else
   if(NULL == current_shape)
      sdvg_int_BindShape(&triangles_fill_gouraud_32);
   if(sdvg_BeginTriangleFan(_numVertices, 4+(2u*sizeof(sF32))/*stride*/))
   {
      sdvg_AttribOffsetARGB("a_color");
      sdvg_VertexOffset2f();
      return YAC_TRUE;
   }
#endif // SHADERVG_USE_DEFAULT_TRIANGLE_14_2
   return YAC_FALSE;
}

sBool YAC_CALL sdvg_BeginFilledGouraudTriangleFan32(sUI _numVertices) {
   //
   // VBO vertex format (12 bytes per vertex):
   //     +0 u8  r
   //     +1 u8  g
   //     +2 u8  b
   //     +3 u8  a
   //     +4 f32 x
   //     +8 f32 y
   //
   if(NULL == current_shape)
      sdvg_int_BindShape(&triangles_fill_gouraud_32);
   if(sdvg_BeginTriangleFan32(_numVertices, 4+(2u*sizeof(sF32))/*stride*/))
   {
      sdvg_AttribOffsetARGB("a_color");
      sdvg_VertexOffset2f();
      return YAC_TRUE;
   }
   else
   {
      Dsdvg_errorbeginprintf("[---] sdvg_BeginFilledGouraudTriangleFan32: sdvg_BeginTriangleFan(numVertices=%u) failed\n", _numVertices);
   }
   return YAC_FALSE;
}

sBool YAC_CALL sdvg_BeginFilledGouraudTriangleFan14_2(sUI _numVertices) {
   //
   // VBO vertex format (8 bytes per vertex):
   //     +0 u8    r
   //     +1 u8    g
   //     +2 u8    b
   //     +3 u8    a
   //     +4 s14.2 x
   //     +6 s14.2 y
   //
   if(NULL == current_shape)
      sdvg_int_BindShape(&triangles_fill_gouraud_14_2);
   if(sdvg_BeginTriangleFan14_2(_numVertices, 4+(2u*sizeof(sS16))/*stride*/))
   {
      sdvg_AttribOffsetARGB("a_color");
      sdvg_VertexOffset2fi16();
      return YAC_TRUE;
   }
   else
   {
      Dsdvg_errorbeginprintf("[---] sdvg_BeginFilledGouraudTriangleFan14_2: sdvg_BeginTriangleFan(numVertices=%u) failed\n", _numVertices);
   }
   return YAC_FALSE;
}

sBool YAC_CALL sdvg_BeginFilledGouraudModulateTriangleFan(sUI _numVertices) {
   //
   // VBO vertex format (12 or 8 bytes per vertex):
   //     +0 u8  r    +0 u8    r
   //     +1 u8  g    +1 u8    g
   //     +2 u8  b    +2 u8    b
   //     +3 u8  a    +3 u8    a
   //     +4 f32 x    +4 s14.2 x
   //     +8 f32 y    +6 s14.2 y
   //
#ifdef SHADERVG_USE_DEFAULT_TRIANGLE_14_2
   if(NULL == current_shape)
      sdvg_int_BindShape(&triangles_fill_gouraud_modulate_14_2);
   if(sdvg_BeginTriangleFan(_numVertices, 4+(2u*sizeof(sS16))/*stride*/))
   {
      sdvg_AttribOffsetARGB("a_color");
      sdvg_VertexOffset2fi16();
      return YAC_TRUE;
   }
#else
   if(NULL == current_shape)
      sdvg_int_BindShape(&triangles_fill_gouraud_modulate_32);
   if(sdvg_BeginTriangleFan(_numVertices, 4+(2u*sizeof(sF32))/*stride*/))
   {
      sdvg_AttribOffsetARGB("a_color");
      sdvg_VertexOffset2f();
      return YAC_TRUE;
   }
#endif // SHADERVG_USE_DEFAULT_TRIANGLE_14_2
   return YAC_FALSE;
}

sBool YAC_CALL sdvg_BeginFilledGouraudModulateTriangleFan32(sUI _numVertices) {
   //
   // VBO vertex format (12 bytes per vertex):
   //     +0 u8  r
   //     +1 u8  g
   //     +2 u8  b
   //     +3 u8  a
   //     +4 f32 x
   //     +8 f32 y
   //
   if(NULL == current_shape)
      sdvg_int_BindShape(&triangles_fill_gouraud_modulate_32);
   if(sdvg_BeginTriangleFan32(_numVertices, 4+(2u*sizeof(sF32))/*stride*/))
   {
      sdvg_AttribOffsetARGB("a_color");
      sdvg_VertexOffset2f();
      return YAC_TRUE;
   }
   else
   {
      Dsdvg_errorbeginprintf("[---] sdvg_BeginFilledGouraudModulateTriangleFan32: sdvg_BeginTriangleFan(numVertices=%u) failed\n", _numVertices);
   }
   return YAC_FALSE;
}

sBool YAC_CALL sdvg_BeginFilledGouraudModulateTriangleFan14_2(sUI _numVertices) {
   //
   // VBO vertex format (8 bytes per vertex):
   //     +0 u8    r
   //     +1 u8    g
   //     +2 u8    b
   //     +3 u8    a
   //     +4 s14.2 x
   //     +6 s14.2 y
   //
   if(NULL == current_shape)
      sdvg_int_BindShape(&triangles_fill_gouraud_modulate_14_2);
   if(sdvg_BeginTriangleFan14_2(_numVertices, 4+(2u*sizeof(sS16))/*stride*/))
   {
      sdvg_AttribOffsetARGB("a_color");
      sdvg_VertexOffset2fi16();
      return YAC_TRUE;
   }
   else
   {
      Dsdvg_errorbeginprintf("[---] sdvg_BeginFilledGouraudModulateTriangleFan14_2: sdvg_BeginTriangleFan(numVertices=%u) failed\n", _numVertices);
   }
   return YAC_FALSE;
}

sBool YAC_CALL sdvg_BeginFilledGouraudTriangleStrip(sUI _numVertices) {
   //
   // VBO vertex format (12 or 8 bytes per vertex):
   //     +0 u8  r    +0 u8    r
   //     +1 u8  g    +1 u8    g
   //     +2 u8  b    +2 u8    b
   //     +3 u8  a    +3 u8    a
   //     +4 f32 x    +4 s14.2 x
   //     +8 f32 y    +6 s14.2 y
   //
#ifdef SHADERVG_USE_DEFAULT_TRIANGLE_14_2
   if(NULL == current_shape)
      sdvg_int_BindShape(&triangles_fill_gouraud_14_2);
   if(sdvg_BeginTriangleStrip(_numVertices, 4+(2u*sizeof(sS16))/*stride*/))
   {
      sdvg_AttribOffsetARGB("a_color");
      sdvg_VertexOffset2fi16();
      return YAC_TRUE;
   }
#else
   if(NULL == current_shape)
      sdvg_int_BindShape(&triangles_fill_gouraud_32);
   if(sdvg_BeginTriangleStrip(_numVertices, 4+(2u*sizeof(sF32))/*stride*/))
   {
      sdvg_AttribOffsetARGB("a_color");
      sdvg_VertexOffset2f();
      return YAC_TRUE;
   }
#endif // SHADERVG_USE_DEFAULT_TRIANGLE_14_2
   return YAC_FALSE;
}

sBool YAC_CALL sdvg_BeginFilledGouraudTriangleStrip32(sUI _numVertices) {
   //
   // VBO vertex format (12 bytes per vertex):
   //     +0 u8  r
   //     +1 u8  g
   //     +2 u8  b
   //     +3 u8  a
   //     +4 f32 x
   //     +8 f32 y
   //
   if(NULL == current_shape)
      sdvg_int_BindShape(&triangles_fill_gouraud_32);
   if(sdvg_BeginTriangleStrip32(_numVertices, 4+(2u*sizeof(sF32))/*stride*/))
   {
      sdvg_AttribOffsetARGB("a_color");
      sdvg_VertexOffset2f();
      return YAC_TRUE;
   }
   else
   {
      Dsdvg_errorbeginprintf("[---] sdvg_BeginFilledGouraudTriangleStrip32: sdvg_BeginTriangleStrip(numVertices=%u) failed\n", _numVertices);
   }
   return YAC_FALSE;
}

sBool YAC_CALL sdvg_BeginFilledGouraudTriangleStrip14_2(sUI _numVertices) {
   //
   // VBO vertex format (8 bytes per vertex):
   //     +0 u8    r
   //     +1 u8    g
   //     +2 u8    b
   //     +3 u8    a
   //     +4 s14.2 x
   //     +6 s14.2 y
   //
   if(NULL == current_shape)
      sdvg_int_BindShape(&triangles_fill_gouraud_14_2);
   if(sdvg_BeginTriangleStrip14_2(_numVertices, 4+(2u*sizeof(sS16))/*stride*/))
   {
      sdvg_AttribOffsetARGB("a_color");
      sdvg_VertexOffset2fi16();
      return YAC_TRUE;
   }
   else
   {
      Dsdvg_errorbeginprintf("[---] sdvg_BeginFilledGouraudTriangleStrip14_2: sdvg_BeginTriangleStrip(numVertices=%u) failed\n", _numVertices);
   }
   return YAC_FALSE;
}

sBool YAC_CALL sdvg_BeginFilledGouraudModulateTriangleStrip(sUI _numVertices) {
   //
   // VBO vertex format (12 or 8 bytes per vertex):
   //     +0 u8  r    +0 u8    r
   //     +1 u8  g    +1 u8    g
   //     +2 u8  b    +2 u8    b
   //     +3 u8  a    +3 u8    a
   //     +4 f32 x    +4 s14.2 x
   //     +8 f32 y    +6 s14.2 y
   //
#ifdef SHADERVG_USE_DEFAULT_TRIANGLE_14_2
   if(NULL == current_shape)
      sdvg_int_BindShape(&triangles_fill_gouraud_modulate_14_2);
   if(sdvg_BeginTriangleStrip(_numVertices, 4+(2u*sizeof(sS16))/*stride*/))
   {
      sdvg_AttribOffsetARGB("a_color");
      sdvg_VertexOffset2f();
      return YAC_TRUE;
   }
#else
   if(NULL == current_shape)
      sdvg_int_BindShape(&triangles_fill_gouraud_modulate_32);
   if(sdvg_BeginTriangleStrip(_numVertices, 4+(2u*sizeof(sF32))/*stride*/))
   {
      sdvg_AttribOffsetARGB("a_color");
      sdvg_VertexOffset2f();
      return YAC_TRUE;
   }
#endif // SHADERVG_USE_DEFAULT_TRIANGLE_14_2
   return YAC_FALSE;
}

sBool YAC_CALL sdvg_BeginFilledGouraudModulateTriangleStrip32(sUI _numVertices) {
   //
   // VBO vertex format (12 bytes per vertex):
   //     +0 u8  r
   //     +1 u8  g
   //     +2 u8  b
   //     +3 u8  a
   //     +4 f32 x
   //     +8 f32 y
   //
   if(NULL == current_shape)
      sdvg_int_BindShape(&triangles_fill_gouraud_modulate_32);
   if(sdvg_BeginTriangleStrip32(_numVertices, 4+(2u*sizeof(sF32))/*stride*/))
   {
      sdvg_AttribOffsetARGB("a_color");
      sdvg_VertexOffset2f();
      return YAC_TRUE;
   }
   else
   {
      Dsdvg_errorbeginprintf("[---] sdvg_BeginFilledGouraudModulateTriangleStrip32: sdvg_BeginTriangleStrip(numVertices=%u) failed\n", _numVertices);
   }
   return YAC_FALSE;
}

sBool YAC_CALL sdvg_BeginFilledGouraudModulateTriangleStrip14_2(sUI _numVertices) {
   //
   // VBO vertex format (8 bytes per vertex):
   //     +0 u8    r
   //     +1 u8    g
   //     +2 u8    b
   //     +3 u8    a
   //     +4 s14.2 x
   //     +6 s14.2 y
   //
   if(NULL == current_shape)
      sdvg_int_BindShape(&triangles_fill_gouraud_modulate_14_2);
   if(sdvg_BeginTriangleStrip14_2(_numVertices, 4+(2u*sizeof(sS16))/*stride*/))
   {
      sdvg_AttribOffsetARGB("a_color");
      sdvg_VertexOffset2f();
      return YAC_TRUE;
   }
   else
   {
      Dsdvg_errorbeginprintf("[---] sdvg_BeginFilledGouraudModulateTriangleStrip14_2: sdvg_BeginTriangleStrip(numVertices=%u) failed\n", _numVertices);
   }
   return YAC_FALSE;
}

static sBool loc_BeginTexturedTriangles(sUI _numVertices, ShaderVG_Shape *_defaultShape) {
   //
   // VBO vertex format (16 or 12 bytes per vertex):
   //     +0  f32 u    +0  f32   u
   //     +4  f32 v    +4  f32   v
   //     +8  f32 x    +8  s14.2 x
   //     +12 f32 y    +10 s14.2 y
   //
   if(NULL == current_shape)
   {
      sdvg_int_BindShape(_defaultShape);
   }
#ifdef SHADERVG_USE_DEFAULT_TRIANGLE_14_2
   if(sdvg_BeginTriangles(_numVertices, (2u*sizeof(sF32)+2u*sizeof(sS16))/*stride*/))
   {
      sdvg_AttribOffset2f("a_uv");
      sdvg_VertexOffset2fi16();
      return YAC_TRUE;
   }
#else
   if(sdvg_BeginTriangles(_numVertices, (4u*sizeof(sF32))/*stride*/))
   {
      sdvg_AttribOffset2f("a_uv");
      sdvg_VertexOffset2f();
      return YAC_TRUE;
   }
#endif // SHADERVG_USE_DEFAULT_TRIANGLE_14_2
   return YAC_FALSE;
}

static sBool loc_BeginTexturedTriangles32(sUI _numVertices, ShaderVG_Shape *_defaultShape) {
   //
   // VBO vertex format (16 bytes per vertex):
   //     +0  f32 u
   //     +4  f32 v
   //     +8  f32 x
   //     +12 f32 y
   //
   if(NULL == current_shape)
   {
      sdvg_int_BindShape(_defaultShape);
   }
   if(sdvg_BeginTriangles32(_numVertices, (4u*sizeof(sF32))/*stride*/))
   {
      sdvg_AttribOffset2f("a_uv");
      sdvg_VertexOffset2f();
      return YAC_TRUE;
   }
   return YAC_FALSE;
}

static sBool loc_BeginTexturedTriangles14_2(sUI _numVertices, ShaderVG_Shape *_defaultShape) {
   //
   // VBO vertex format (12 bytes per vertex):
   //     +0  f32   u
   //     +4  f32   v
   //     +8  s14.2 x
   //     +10 s14.2 y
   //
   if(NULL == current_shape)
   {
      sdvg_int_BindShape(_defaultShape);
   }
   if(sdvg_BeginTriangles14_2(_numVertices, (2u*sizeof(sF32)+2u*sizeof(sS16))/*stride*/))
   {
      sdvg_AttribOffset2f("a_uv");
      sdvg_VertexOffset2fi16();
      return YAC_TRUE;
   }
   return YAC_FALSE;
}

static sBool loc_BeginTexturedTriangleFan(sUI _numVertices, ShaderVG_Shape *_defaultShape) {
   //
   // VBO vertex format (16 or 12 bytes per vertex):
   //     +0  f32 u    +0  f32   u
   //     +4  f32 v    +4  f32   v
   //     +8  f32 x    +8  s14.2 x
   //     +12 f32 y    +10 s14.2 y
   //
   if(NULL == current_shape)
   {
      sdvg_int_BindShape(_defaultShape);
   }
#ifdef SHADERVG_USE_DEFAULT_TRIANGLE_14_2
   if(sdvg_BeginTriangleFan(_numVertices, (2u*sizeof(sF32)+2u*sizeof(sS16))/*stride*/))
   {
      sdvg_AttribOffset2f("a_uv");
      sdvg_VertexOffset2fi16();
      return YAC_TRUE;
   }
#else
   if(sdvg_BeginTriangleFan(_numVertices, (2u*sizeof(sF32)+2u*sizeof(sF32))/*stride*/))
   {
      sdvg_AttribOffset2f("a_uv");
      sdvg_VertexOffset2f();
      return YAC_TRUE;
   }
#endif // SHADERVG_USE_DEFAULT_TRIANGLE_14_2
   return YAC_FALSE;
}

static sBool loc_BeginTexturedTriangleFan32(sUI _numVertices, ShaderVG_Shape *_defaultShape) {
   //
   // VBO vertex format (16 bytes per vertex):
   //     +0  f32 u
   //     +4  f32 v
   //     +8  f32 x
   //     +12 f32 y
   //
   if(NULL == current_shape)
   {
      sdvg_int_BindShape(_defaultShape);
   }
   if(sdvg_BeginTriangleFan32(_numVertices, (2u*sizeof(sF32)+2u*sizeof(sF32))/*stride*/))
   {
      sdvg_AttribOffset2f("a_uv");
      sdvg_VertexOffset2f();
      return YAC_TRUE;
   }
   else
   {
      Dsdvg_errorbeginprintf("[---] loc_BeginTexturedTriangleFan32: sdvg_BeginTriangleFan(numVertices=%u) failed\n", _numVertices);
   }
   return YAC_FALSE;
}

static sBool loc_BeginTexturedTriangleFan14_2(sUI _numVertices, ShaderVG_Shape *_defaultShape) {
   //
   // VBO vertex format (12 bytes per vertex):
   //     +0  f32   u
   //     +4  f32   v
   //     +8  s14.2 x
   //     +10 s14.2 y
   //
   if(NULL == current_shape)
   {
      sdvg_int_BindShape(_defaultShape);
   }
   if(sdvg_BeginTriangleFan14_2(_numVertices, (2u*sizeof(sF32)+2u*sizeof(sS16))/*stride*/))
   {
      sdvg_AttribOffset2f("a_uv");
      sdvg_VertexOffset2fi16();
      return YAC_TRUE;
   }
   else
   {
      Dsdvg_errorbeginprintf("[---] loc_BeginTexturedTriangleFan14_2: sdvg_BeginTriangleFan(numVertices=%u) failed\n", _numVertices);
   }
   return YAC_FALSE;
}

static sBool loc_BeginTexturedTriangleStrip(sUI _numVertices, ShaderVG_Shape *_defaultShape) {
   //
   // VBO vertex format (16 or 12 bytes per vertex):
   //     +0  f32 u    +0  f32   u
   //     +4  f32 v    +4  f32   v
   //     +8  f32 x    +8  s14.2 x
   //     +12 f32 y    +10 s14.2 y
   //
   if(NULL == current_shape)
   {
      sdvg_int_BindShape(_defaultShape);
   }
#ifdef SHADERVG_USE_DEFAULT_TRIANGLE_14_2
   if(sdvg_BeginTriangleStrip(_numVertices, (2u*sizeof(sF32)+2u*sizeof(sS16))/*stride*/))
   {
      sdvg_AttribOffset2f("a_uv");
      sdvg_VertexOffset2fi16();
      return YAC_TRUE;
   }
#else
   if(sdvg_BeginTriangleStrip(_numVertices, (4u*sizeof(sF32))/*stride*/))
   {
      sdvg_AttribOffset2f("a_uv");
      sdvg_VertexOffset2f();
      return YAC_TRUE;
   }
#endif // SHADERVG_USE_DEFAULT_TRIANGLE_14_2
   else
   {
      Dsdvg_errorbeginprintf("[---] loc_BeginTexturedTriangleStrip: sdvg_BeginTriangleStrip(numVertices=%u) failed\n", _numVertices);
   }
   return YAC_FALSE;
}

static sBool loc_BeginTexturedTriangleStrip32(sUI _numVertices, ShaderVG_Shape *_defaultShape) {
   //
   // VBO vertex format (12 bytes per vertex):
   //     +0  f32 u
   //     +4  f32 v
   //     +8  f32 x
   //     +12 f32 y
   //
   if(NULL == current_shape)
   {
      sdvg_int_BindShape(_defaultShape);
   }
   if(sdvg_BeginTriangleStrip32(_numVertices, (4u*sizeof(sF32))/*stride*/))
   {
      sdvg_AttribOffset2f("a_uv");
      sdvg_VertexOffset2f();
      return YAC_TRUE;
   }
   else
   {
      Dsdvg_errorbeginprintf("[---] loc_BeginTexturedTriangleStrip3: sdvg_BeginTriangleStrip(numVertices=%u) failed\n", _numVertices);
   }
   return YAC_FALSE;
}

static sBool loc_BeginTexturedTriangleStrip14_2(sUI _numVertices, ShaderVG_Shape *_defaultShape) {
   //
   // VBO vertex format (16 or 12 bytes per vertex):
   //     +0  f32   u
   //     +4  f32   v
   //     +8  s14.2 x
   //     +10 s14.2 y
   //
   if(NULL == current_shape)
   {
      sdvg_int_BindShape(_defaultShape);
   }
   if(sdvg_BeginTriangleStrip14_2(_numVertices, (2u*sizeof(sF32)+2u*sizeof(sS16))/*stride*/))
   {
      sdvg_AttribOffset2f("a_uv");
      sdvg_VertexOffset2fi16();
      return YAC_TRUE;
   }
   else
   {
      Dsdvg_errorbeginprintf("[---] loc_BeginTexturedTriangleStrip14_2: sdvg_BeginTriangleStrip(numVertices=%u) failed\n", _numVertices);
   }
   return YAC_FALSE;
}

static sBool loc_BeginTexturedGouraudTriangles(sUI _numVertices, ShaderVG_Shape *_defaultShape) {
   //
   // VBO vertex format (20 or 16 bytes per vertex):
   //     +0  f32 u    +0  f32 u
   //     +4  f32 v    +4  f32 v
   //     +8  u8  r    +8  u8  r
   //     +9  u8  g    +9  u8  g
   //     +10 u8  b    +10 u8  b
   //     +11 u8  a    +11 u8  a
   //     +12 f32 x    +12 s14.2 x
   //     +16 f32 y    +14 s14.2 y
   //
   if(NULL == current_shape)
   {
      sdvg_int_BindShape(_defaultShape);
   }
#ifdef SHADERVG_USE_DEFAULT_TRIANGLE_14_2
   if(sdvg_BeginTriangles(_numVertices, (2u*sizeof(sF32))+4u+(2u*sizeof(sS16))/*stride*/))
   {
      sdvg_AttribOffset2f("a_uv");
      sdvg_AttribOffsetARGB("a_color");
      sdvg_VertexOffset2fi16();
      return YAC_TRUE;
   }
#else
   if(sdvg_BeginTriangles(_numVertices, (2u*sizeof(sF32))+4u+(2u*sizeof(sF32))/*stride*/))
   {
      sdvg_AttribOffset2f("a_uv");
      sdvg_AttribOffsetARGB("a_color");
      sdvg_VertexOffset2f();
      return YAC_TRUE;
   }
#endif // SHADERVG_USE_DEFAULT_TRIANGLE_14_2
   else
   {
      Dsdvg_errorbeginprintf("[---] loc_BeginTexturedGouraudTriangles: sdvg_BeginTriangles(numVertices=%u) failed\n", _numVertices);
   }
   return YAC_FALSE;
}

static sBool loc_BeginTexturedGouraudTriangles32(sUI _numVertices, ShaderVG_Shape *_defaultShape) {
   //
   // VBO vertex format (20 bytes per vertex):
   //     +0  f32 u
   //     +4  f32 v
   //     +8  u8  r
   //     +9  u8  g
   //     +10 u8  b
   //     +11 u8  a
   //     +12 f32 x
   //     +16 f32 y
   //
   if(NULL == current_shape)
   {
      sdvg_int_BindShape(_defaultShape);
   }
   if(sdvg_BeginTriangles32(_numVertices, (2u*sizeof(sF32))+4u+(2u*sizeof(sF32))/*stride*/))
   {
      sdvg_AttribOffset2f("a_uv");
      sdvg_AttribOffsetARGB("a_color");
      sdvg_VertexOffset2f();
      return YAC_TRUE;
   }
   else
   {
      Dsdvg_errorbeginprintf("[---] loc_BeginTexturedGouraudTriangles32: sdvg_BeginTriangles(numVertices=%u) failed\n", _numVertices);
   }
   return YAC_FALSE;
}

static sBool loc_BeginTexturedGouraudTriangles14_2(sUI _numVertices, ShaderVG_Shape *_defaultShape) {
   //
   // VBO vertex format (16 bytes per vertex):
   //     +0  f32 u
   //     +4  f32 v
   //     +8  u8  r
   //     +9  u8  g
   //     +10 u8  b
   //     +11 u8  a
   //     +12 s14.2 x
   //     +14 s14.2 y
   //
   if(NULL == current_shape)
   {
      sdvg_int_BindShape(_defaultShape);
   }
   if(sdvg_BeginTriangles14_2(_numVertices, (2u*sizeof(sF32))+4u+(2u*sizeof(sS16))/*stride*/))
   {
      sdvg_AttribOffset2f("a_uv");
      sdvg_AttribOffsetARGB("a_color");
      sdvg_VertexOffset2fi16();
      return YAC_TRUE;
   }
   else
   {
      Dsdvg_errorbeginprintf("[---] loc_BeginTexturedGouraudTriangles14_2: sdvg_BeginTriangles(numVertices=%u) failed\n", _numVertices);
   }
   return YAC_FALSE;
}

static sBool loc_BeginTexturedGouraudTriangleFan(sUI _numVertices, ShaderVG_Shape *_defaultShape) {
   //
   // VBO vertex format (20 or 16 bytes per vertex):
   //     +0  f32 u    +0  f32 u
   //     +4  f32 v    +4  f32 v
   //     +8  u8  r    +8  u8  r
   //     +9  u8  g    +9  u8  g
   //     +10 u8  b    +10 u8  b
   //     +11 u8  a    +11 u8  a
   //     +12 f32 x    +12 s14.2 x
   //     +16 f32 y    +14 s14.2 y
   //
   if(NULL == current_shape)
   {
      sdvg_int_BindShape(_defaultShape);
   }
#ifdef SHADERVG_USE_DEFAULT_TRIANGLE_14_2
   if(sdvg_BeginTriangleFan(_numVertices, (2u*sizeof(sF32))+4u+(2u*sizeof(sS16))/*stride*/))
   {
      sdvg_AttribOffset2f("a_uv");
      sdvg_AttribOffsetARGB("a_color");
      sdvg_VertexOffset2fi16();
      return YAC_TRUE;
   }
#else
   if(sdvg_BeginTriangleFan(_numVertices, (2u*sizeof(sF32))+4u+(2u*sizeof(sF32))/*stride*/))
   {
      sdvg_AttribOffset2f("a_uv");
      sdvg_AttribOffsetARGB("a_color");
      sdvg_VertexOffset2f();
      return YAC_TRUE;
   }
#endif // SHADERVG_USE_DEFAULT_TRIANGLE_14_2
   else
   {
      Dsdvg_errorbeginprintf("[---] loc_BeginTexturedGouraudTriangleFan: sdvg_BeginTriangleFan(numVertices=%u) failed\n", _numVertices);
   }
   return YAC_FALSE;
}

static sBool loc_BeginTexturedGouraudTriangleFan32(sUI _numVertices, ShaderVG_Shape *_defaultShape) {
   //
   // VBO vertex format (20 bytes per vertex):
   //     +0  f32 u
   //     +4  f32 v
   //     +8  u8  r
   //     +9  u8  g
   //     +10 u8  b
   //     +11 u8  a
   //     +12 f32 x
   //     +16 f32 y
   //
   if(NULL == current_shape)
   {
      sdvg_int_BindShape(_defaultShape);
   }
   if(sdvg_BeginTriangleFan32(_numVertices, (2u*sizeof(sF32))+4u+(2u*sizeof(sF32))/*stride*/))
   {
      sdvg_AttribOffset2f("a_uv");
      sdvg_AttribOffsetARGB("a_color");
      sdvg_VertexOffset2f();
      return YAC_TRUE;
   }
   else
   {
      Dsdvg_errorbeginprintf("[---] loc_BeginTexturedGouraudTriangleFan32: sdvg_BeginTriangleFan(numVertices=%u) failed\n", _numVertices);
   }
   return YAC_FALSE;
}

static sBool loc_BeginTexturedGouraudTriangleFan14_2(sUI _numVertices, ShaderVG_Shape *_defaultShape) {
   //
   // VBO vertex format (16 bytes per vertex):
   //     +0  f32 u
   //     +4  f32 v
   //     +8  u8  r
   //     +9  u8  g
   //     +10 u8  b
   //     +11 u8  a
   //     +12 s14.2 x
   //     +14 s14.2 y
   //
   if(NULL == current_shape)
   {
      sdvg_int_BindShape(_defaultShape);
   }
   if(sdvg_BeginTriangleFan14_2(_numVertices, (2u*sizeof(sF32))+4u+(2u*sizeof(sS16))/*stride*/))
   {
      sdvg_AttribOffset2f("a_uv");
      sdvg_AttribOffsetARGB("a_color");
      sdvg_VertexOffset2fi16();
      return YAC_TRUE;
   }
   else
   {
      Dsdvg_errorbeginprintf("[---] loc_BeginTexturedGouraudTriangleFan14_2: sdvg_BeginTriangleFan(numVertices=%u) failed\n", _numVertices);
   }
   return YAC_FALSE;
}

static sBool loc_BeginTexturedGouraudTriangleStrip(sUI _numVertices, ShaderVG_Shape *_defaultShape) {
   //
   // VBO vertex format (20 or 16 bytes per vertex):
   //     +0  f32 u    +0  f32 u
   //     +4  f32 v    +4  f32 v
   //     +8  u8  r    +8  u8  r
   //     +9  u8  g    +9  u8  g
   //     +10 u8  b    +10 u8  b
   //     +11 u8  a    +11 u8  a
   //     +12 f32 x    +12 s14.2 x
   //     +16 f32 y    +14 s14.2 y
   //
   if(NULL == current_shape)
   {
      sdvg_int_BindShape(_defaultShape);
   }
#ifdef SHADERVG_USE_DEFAULT_TRIANGLE_14_2
   if(sdvg_BeginTriangleStrip(_numVertices, (2u*sizeof(sF32))+4u+(2u*sizeof(sS16))/*stride*/))
   {
      sdvg_AttribOffset2f("a_uv");
      sdvg_AttribOffsetARGB("a_color");
      sdvg_VertexOffset2fi16();
      return YAC_TRUE;
   }
#else
   if(sdvg_BeginTriangleStrip(_numVertices, (2u*sizeof(sF32))+4u+(2u*sizeof(sF32))/*stride*/))
   {
      sdvg_AttribOffset2f("a_uv");
      sdvg_AttribOffsetARGB("a_color");
      sdvg_VertexOffset2f();
      return YAC_TRUE;
   }
#endif // SHADERVG_USE_DEFAULT_TRIANGLE_14_2
   else
   {
      Dsdvg_errorbeginprintf("[---] loc_BeginTexturedGouraudTriangleStrip: sdvg_BeginTriangleStrip(numVertices=%u) failed\n", _numVertices);
   }
   return YAC_FALSE;
}

static sBool loc_BeginTexturedGouraudTriangleStrip32(sUI _numVertices, ShaderVG_Shape *_defaultShape) {
   //
   // VBO vertex format (20 bytes per vertex):
   //     +0  f32 u
   //     +4  f32 v
   //     +8  u8  r
   //     +9  u8  g
   //     +10 u8  b
   //     +11 u8  a
   //     +12 f32 x
   //     +16 f32 y
   //
   if(NULL == current_shape)
   {
      sdvg_int_BindShape(_defaultShape);
   }
   if(sdvg_BeginTriangleStrip32(_numVertices, (2u*sizeof(sF32))+4u+(2u*sizeof(sF32))/*stride*/))
   {
      sdvg_AttribOffset2f("a_uv");
      sdvg_AttribOffsetARGB("a_color");
      sdvg_VertexOffset2f();
      return YAC_TRUE;
   }
   else
   {
      Dsdvg_errorbeginprintf("[---] loc_BeginTexturedGouraudTriangleStrip32: sdvg_BeginTriangleStrip(numVertices=%u) failed\n", _numVertices);
   }
   return YAC_FALSE;
}

static sBool loc_BeginTexturedGouraudTriangleStrip14_2(sUI _numVertices, ShaderVG_Shape *_defaultShape) {
   //
   // VBO vertex format (16 bytes per vertex):
   //     +0  f32 u
   //     +4  f32 v
   //     +8  u8  r
   //     +9  u8  g
   //     +10 u8  b
   //     +11 u8  a
   //     +12 s14.2 x
   //     +14 s14.2 y
   //
   if(NULL == current_shape)
   {
      sdvg_int_BindShape(_defaultShape);
   }
   if(sdvg_BeginTriangleStrip14_2(_numVertices, (2u*sizeof(sF32))+4u+(2u*sizeof(sS16))/*stride*/))
   {
      sdvg_AttribOffset2f("a_uv");
      sdvg_AttribOffsetARGB("a_color");
      sdvg_VertexOffset2fi16();
      return YAC_TRUE;
   }
   else
   {
      Dsdvg_errorbeginprintf("[---] loc_BeginTexturedGouraudTriangleStrip14_2: sdvg_BeginTriangleStrip(numVertices=%u) failed\n", _numVertices);
   }
   return YAC_FALSE;
}

sBool YAC_CALL sdvg_BeginTexturedTriangles(sUI _numVertices) {
   //
   // VBO vertex format (16 or 12 bytes per vertex):
   //     +0  f32 u    +0  f32   u
   //     +4  f32 v    +4  f32   v
   //     +8  f32 x    +8  s14.2 x
   //     +12 f32 y    +10 s14.2 y
   //
#ifdef SHADERVG_USE_DEFAULT_TRIANGLE_14_2
   return loc_BeginTexturedTriangles(_numVertices, &triangles_tex_uv_flat_14_2);
#else
   return loc_BeginTexturedTriangles(_numVertices, &triangles_tex_uv_flat_32);
#endif // SHADERVG_USE_DEFAULT_TRIANGLE_14_2
}

sBool YAC_CALL sdvg_BeginTexturedTriangles32(sUI _numVertices) {
   //
   // VBO vertex format (16 bytes per vertex):
   //     +0  f32 u
   //     +4  f32 v
   //     +8  f32 x
   //     +12 f32 y
   //
   return loc_BeginTexturedTriangles32(_numVertices, &triangles_tex_uv_flat_14_2);
}

sBool YAC_CALL sdvg_BeginTexturedTriangles14_2(sUI _numVertices) {
   //
   // VBO vertex format (16 or 12 bytes per vertex):
   //     +0  f32 u    +0  f32   u
   //     +4  f32 v    +4  f32   v
   //     +8  f32 x    +8  s14.2 x
   //     +12 f32 y    +10 s14.2 y
   //
   return loc_BeginTexturedTriangles14_2(_numVertices, &triangles_tex_uv_flat_14_2);
}

sBool YAC_CALL sdvg_BeginTexturedTriangleFan(sUI _numVertices) {
   //
   // VBO vertex format (16 or 12 bytes per vertex):
   //     +0  f32 u    +0  f32   u
   //     +4  f32 v    +4  f32   v
   //     +8  f32 x    +8  s14.2 x
   //     +12 f32 y    +10 s14.2 y
   //
#ifdef SHADERVG_USE_DEFAULT_TRIANGLE_14_2
   return loc_BeginTexturedTriangleFan(_numVertices, &triangles_tex_uv_flat_14_2);
#else
   return loc_BeginTexturedTriangleFan(_numVertices, &triangles_tex_uv_flat_32);
#endif // SHADERVG_USE_DEFAULT_TRIANGLE_14_2
}

sBool YAC_CALL sdvg_BeginTexturedTriangleFan32(sUI _numVertices) {
   //
   // VBO vertex format (16 bytes per vertex):
   //     +0  f32 u
   //     +4  f32 v
   //     +8  f32 x
   //     +12 f32 y
   //
   return loc_BeginTexturedTriangleFan32(_numVertices, &triangles_tex_uv_flat_32);
}

sBool YAC_CALL sdvg_BeginTexturedTriangleFan14_2(sUI _numVertices) {
   //
   // VBO vertex format (12 bytes per vertex):
   //     +0  f32   u
   //     +4  f32   v
   //     +8  s14.2 x
   //     +10 s14.2 y
   //
   return loc_BeginTexturedTriangleFan14_2(_numVertices, &triangles_tex_uv_flat_14_2);
}

sBool YAC_CALL sdvg_BeginTexturedTriangleStrip(sUI _numVertices) {
   //
   // VBO vertex format (16 or 12 bytes per vertex):
   //     +0  f32 u    +0  f32   u
   //     +4  f32 v    +4  f32   v
   //     +8  f32 x    +8  s14.2 x
   //     +12 f32 y    +10 s14.2 y
   //
#ifdef SHADERVG_USE_DEFAULT_TRIANGLE_14_2
   return loc_BeginTexturedTriangleStrip(_numVertices, &triangles_tex_uv_flat_14_2);
#else
   return loc_BeginTexturedTriangleStrip(_numVertices, &triangles_tex_uv_flat_32);
#endif // SHADERVG_USE_DEFAULT_TRIANGLE_14_2
}

sBool YAC_CALL sdvg_BeginTexturedTriangleStrip32(sUI _numVertices) {
   //
   // VBO vertex format (16 bytes per vertex):
   //     +0  f32 u
   //     +4  f32 v
   //     +8  f32 x
   //     +12 f32 y
   //
   return loc_BeginTexturedTriangleStrip32(_numVertices, &triangles_tex_uv_flat_32);
}

sBool YAC_CALL sdvg_BeginTexturedTriangleStrip14_2(sUI _numVertices) {
   //
   // VBO vertex format (12 bytes per vertex):
   //     +0  f32   u
   //     +4  f32   v
   //     +8  s14.2 x
   //     +10 s14.2 y
   //
   return loc_BeginTexturedTriangleStrip14_2(_numVertices, &triangles_tex_uv_flat_14_2);
}

sBool YAC_CALL sdvg_BeginTexturedGouraudTriangles(sUI _numVertices) {
   //
   // VBO vertex format (20 or 16 bytes per vertex):
   //     +0  f32 u    +0  f32 u
   //     +4  f32 v    +4  f32 v
   //     +8  u8  r    +8  u8  r
   //     +9  u8  g    +9  u8  g
   //     +10 u8  b    +10 u8  b
   //     +11 u8  a    +11 u8  a
   //     +12 f32 x    +12 s14.2 x
   //     +16 f32 y    +14 s14.2 y
   //
#ifdef SHADERVG_USE_DEFAULT_TRIANGLE_14_2
   return loc_BeginTexturedGouraudTriangles(_numVertices, &triangles_tex_uv_gouraud_14_2);
#else
   return loc_BeginTexturedGouraudTriangles(_numVertices, &triangles_tex_uv_gouraud_32);
#endif // SHADERVG_USE_DEFAULT_TRIANGLE_14_2
}

sBool YAC_CALL sdvg_BeginTexturedGouraudTriangles32(sUI _numVertices) {
   //
   // VBO vertex format (20 bytes per vertex):
   //     +0  f32 u
   //     +4  f32 v
   //     +8  u8  r
   //     +9  u8  g
   //     +10 u8  b
   //     +11 u8  a
   //     +12 f32 x
   //     +16 f32 y
   //
   return loc_BeginTexturedGouraudTriangles32(_numVertices, &triangles_tex_uv_gouraud_14_2);
}

sBool YAC_CALL sdvg_BeginTexturedGouraudTriangles14_2(sUI _numVertices) {
   //
   // VBO vertex format (16 bytes per vertex):
   //     +0  f32 u
   //     +4  f32 v
   //     +8  u8  r
   //     +9  u8  g
   //     +10 u8  b
   //     +11 u8  a
   //     +12 s14.2 x
   //     +14 s14.2 y
   //
   return loc_BeginTexturedGouraudTriangles14_2(_numVertices, &triangles_tex_uv_gouraud_14_2);
}

sBool YAC_CALL sdvg_BeginTexturedGouraudTriangleFan(sUI _numVertices) {
   //
   // VBO vertex format (20 or 16 bytes per vertex):
   //     +0  f32 u    +0  f32 u
   //     +4  f32 v    +4  f32 v
   //     +8  u8  r    +8  u8  r
   //     +9  u8  g    +9  u8  g
   //     +10 u8  b    +10 u8  b
   //     +11 u8  a    +11 u8  a
   //     +12 f32 x    +12 s14.2 x
   //     +16 f32 y    +14 s14.2 y
   //
#ifdef SHADERVG_USE_DEFAULT_TRIANGLE_14_2
   return loc_BeginTexturedGouraudTriangleFan(_numVertices, &triangles_tex_uv_gouraud_14_2);
#else
   return loc_BeginTexturedGouraudTriangleFan(_numVertices, &triangles_tex_uv_gouraud_32);
#endif // SHADERVG_USE_DEFAULT_TRIANGLE_14_2
}

sBool YAC_CALL sdvg_BeginTexturedGouraudTriangleFan32(sUI _numVertices) {
   //
   // VBO vertex format (20 bytes per vertex):
   //     +0  f32 u
   //     +4  f32 v
   //     +8  u8  r
   //     +9  u8  g
   //     +10 u8  b
   //     +11 u8  a
   //     +12 f32 x
   //     +16 f32 y
   //
   return loc_BeginTexturedGouraudTriangleFan32(_numVertices, &triangles_tex_uv_gouraud_32);
}

sBool YAC_CALL sdvg_BeginTexturedGouraudTriangleFan14_2(sUI _numVertices) {
   //
   // VBO vertex format (16 bytes per vertex):
   //     +0  f32 u
   //     +4  f32 v
   //     +8  u8  r
   //     +9  u8  g
   //     +10 u8  b
   //     +11 u8  a
   //     +12 s14.2 x
   //     +14 s14.2 y
   //
   return loc_BeginTexturedGouraudTriangleFan14_2(_numVertices, &triangles_tex_uv_gouraud_14_2);
}

sBool YAC_CALL sdvg_BeginTexturedGouraudTriangleStrip(sUI _numVertices) {
   //
   // VBO vertex format (20 or 16 bytes per vertex):
   //     +0  f32 u    +0  f32 u
   //     +4  f32 v    +4  f32 v
   //     +8  u8  r    +8  u8  r
   //     +9  u8  g    +9  u8  g
   //     +10 u8  b    +10 u8  b
   //     +11 u8  a    +11 u8  a
   //     +12 f32 x    +12 s14.2 x
   //     +16 f32 y    +14 s14.2 y
   //
#ifdef SHADERVG_USE_DEFAULT_TRIANGLE_14_2
   return loc_BeginTexturedGouraudTriangleStrip(_numVertices, &triangles_tex_uv_gouraud_14_2);
#else
   return loc_BeginTexturedGouraudTriangleStrip(_numVertices, &triangles_tex_uv_gouraud_32);
#endif // SHADERVG_USE_DEFAULT_TRIANGLE_14_2
}

sBool YAC_CALL sdvg_BeginTexturedGouraudTriangleStrip32(sUI _numVertices) {
   //
   // VBO vertex format (20 bytes per vertex):
   //     +0  f32 u
   //     +4  f32 v
   //     +8  u8  r
   //     +9  u8  g
   //     +10 u8  b
   //     +11 u8  a
   //     +12 f32 x
   //     +16 f32 y
   //
   return loc_BeginTexturedGouraudTriangleStrip32(_numVertices, &triangles_tex_uv_gouraud_32);
}

sBool YAC_CALL sdvg_BeginTexturedGouraudTriangleStrip14_2(sUI _numVertices) {
   //
   // VBO vertex format (16 bytes per vertex):
   //     +0  f32 u
   //     +4  f32 v
   //     +8  u8  r
   //     +9  u8  g
   //     +10 u8  b
   //     +11 u8  a
   //     +12 s14.2 x
   //     +14 s14.2 y
   //
   return loc_BeginTexturedGouraudTriangleStrip14_2(_numVertices, &triangles_tex_uv_gouraud_14_2);
}

sBool YAC_CALL sdvg_BeginTexturedTrianglesAlpha(sUI _numVertices) {
   //
   // VBO vertex format (16 or 12 bytes per vertex):
   //     +0  f32 u    +0  f32   u
   //     +4  f32 v    +4  f32   v
   //     +8  f32 x    +8  s14.2 x
   //     +12 f32 y    +10 s14.2 y
   //
#ifdef SHADERVG_USE_DEFAULT_TRIANGLE_14_2
   return loc_BeginTexturedTriangles(_numVertices, &triangles_tex_uv_flat_14_2_alpha);
#else
   return loc_BeginTexturedTriangles(_numVertices, &triangles_tex_uv_flat_32_alpha);
#endif // SHADERVG_USE_DEFAULT_TRIANGLE_14_2
}

sBool YAC_CALL sdvg_BeginTexturedTrianglesAlpha32(sUI _numVertices) {
   //
   // VBO vertex format (16 bytes per vertex):
   //     +0  f32 u
   //     +4  f32 v
   //     +8  f32 x
   //     +12 f32 y
   //
   return loc_BeginTexturedTriangles32(_numVertices, &triangles_tex_uv_flat_32_alpha);
}

sBool YAC_CALL sdvg_BeginTexturedTrianglesAlpha14_2(sUI _numVertices) {
   //
   // VBO vertex format (12 bytes per vertex):
   //     +0  f32   u
   //     +4  f32   v
   //     +8  s14.2 x
   //     +10 s14.2 y
   //
   return loc_BeginTexturedTriangles14_2(_numVertices, &triangles_tex_uv_flat_14_2_alpha);
}

sBool YAC_CALL sdvg_BeginTexturedTriangleFanAlpha(sUI _numVertices) {
   //
   // VBO vertex format (16 or 12 bytes per vertex):
   //     +0  f32 u    +0  f32   u
   //     +4  f32 v    +4  f32   v
   //     +8  f32 x    +8  s14.2 x
   //     +12 f32 y    +10 s14.2 y
   //
#ifdef SHADERVG_USE_DEFAULT_TRIANGLE_14_2
   return loc_BeginTexturedTriangleFan(_numVertices, &triangles_tex_uv_flat_14_2_alpha);
#else
   return loc_BeginTexturedTriangleFan(_numVertices, &triangles_tex_uv_flat_32_alpha);
#endif // SHADERVG_USE_DEFAULT_TRIANGLE_14_2
}

sBool YAC_CALL sdvg_BeginTexturedTriangleFanAlpha32(sUI _numVertices) {
   //
   // VBO vertex format (16 bytes per vertex):
   //     +0  f32 u
   //     +4  f32 v
   //     +8  f32 x
   //     +12 f32 y
   //
   return loc_BeginTexturedTriangleFan32(_numVertices, &triangles_tex_uv_flat_32_alpha);
}

sBool YAC_CALL sdvg_BeginTexturedTriangleFanAlpha14_2(sUI _numVertices) {
   //
   // VBO vertex format (12 bytes per vertex):
   //     +0  f32   u
   //     +4  f32   v
   //     +8  s14.2 x
   //     +10 s14.2 y
   //
   return loc_BeginTexturedTriangleFan14_2(_numVertices, &triangles_tex_uv_flat_14_2_alpha);
}

sBool YAC_CALL sdvg_BeginTexturedTriangleStripAlpha(sUI _numVertices) {
   //
   // VBO vertex format (16 or 12 bytes per vertex):
   //     +0  f32 u    +0  f32   u
   //     +4  f32 v    +4  f32   v
   //     +8  f32 x    +8  s14.2 x
   //     +12 f32 y    +10 s14.2 y
   //
#ifdef SHADERVG_USE_DEFAULT_TRIANGLE_14_2
   return loc_BeginTexturedTriangleStrip(_numVertices, &triangles_tex_uv_flat_14_2_alpha);
#else
   return loc_BeginTexturedTriangleStrip(_numVertices, &triangles_tex_uv_flat_32_alpha);
#endif // SHADERVG_USE_DEFAULT_TRIANGLE_14_2
}

sBool YAC_CALL sdvg_BeginTexturedTriangleStripAlpha32(sUI _numVertices) {
   //
   // VBO vertex format (16 bytes per vertex):
   //     +0  f32 u
   //     +4  f32 v
   //     +8  f32 x
   //     +12 f32 y
   //
   return loc_BeginTexturedTriangleStrip32(_numVertices, &triangles_tex_uv_flat_32_alpha);
}

sBool YAC_CALL sdvg_BeginTexturedTriangleStripAlpha14_2(sUI _numVertices) {
   //
   // VBO vertex format (12 bytes per vertex):
   //     +0  f32   u
   //     +4  f32   v
   //     +8  s14.2 x
   //     +10 s14.2 y
   //
   return loc_BeginTexturedTriangleStrip14_2(_numVertices, &triangles_tex_uv_flat_14_2_alpha);
}

sBool YAC_CALL sdvg_BeginTexturedGouraudTrianglesAlpha(sUI _numVertices) {
   //
   // VBO vertex format (20 bytes per vertex):
   //     +0  f32 u
   //     +4  f32 v
   //     +8  u8  r
   //     +9  u8  g
   //     +10 u8  b
   //     +11 u8  a
   //     +12 f32 x
   //     +16 f32 y
   //
#ifdef SHADERVG_USE_DEFAULT_TRIANGLE_14_2
   return loc_BeginTexturedGouraudTriangles(_numVertices, &triangles_tex_uv_gouraud_14_2_alpha);
#else
   return loc_BeginTexturedGouraudTriangles(_numVertices, &triangles_tex_uv_gouraud_32_alpha);
#endif // SHADERVG_USE_DEFAULT_TRIANGLE_14_2
}

sBool YAC_CALL sdvg_BeginTexturedGouraudTrianglesAlpha32(sUI _numVertices) {
   //
   // VBO vertex format (20 bytes per vertex):
   //     +0  f32 u
   //     +4  f32 v
   //     +8  u8  r
   //     +9  u8  g
   //     +10 u8  b
   //     +11 u8  a
   //     +12 f32 x
   //     +16 f32 y
   //
   return loc_BeginTexturedGouraudTriangles32(_numVertices, &triangles_tex_uv_gouraud_32_alpha);
}

sBool YAC_CALL sdvg_BeginTexturedGouraudTrianglesAlpha14_2(sUI _numVertices) {
   //
   // VBO vertex format (16 bytes per vertex):
   //     +0  f32   u
   //     +4  f32   v
   //     +8  u8    r
   //     +9  u8    g
   //     +10 u8    b
   //     +11 u8    a
   //     +12 s14.2 x
   //     +14 s14.2 y
   //
   return loc_BeginTexturedGouraudTriangles14_2(_numVertices, &triangles_tex_uv_gouraud_14_2_alpha);
}

sBool YAC_CALL sdvg_BeginTexturedGouraudTriangleFanAlpha(sUI _numVertices) {
   //
   // VBO vertex format (20 or 16 bytes per vertex):
   //     +0  f32 u    +0  f32 u
   //     +4  f32 v    +4  f32 v
   //     +8  u8  r    +8  u8  r
   //     +9  u8  g    +9  u8  g
   //     +10 u8  b    +10 u8  b
   //     +11 u8  a    +11 u8  a
   //     +12 f32 x    +12 s14.2 x
   //     +16 f32 y    +14 s14.2 y
   //
#ifdef SHADERVG_USE_DEFAULT_TRIANGLE_14_2
   return loc_BeginTexturedGouraudTriangleFan(_numVertices, &triangles_tex_uv_gouraud_14_2_alpha);
#else
   return loc_BeginTexturedGouraudTriangleFan(_numVertices, &triangles_tex_uv_gouraud_32_alpha);
#endif // SHADERVG_USE_DEFAULT_TRIANGLE_14_2
}

sBool YAC_CALL sdvg_BeginTexturedGouraudTriangleFanAlpha32(sUI _numVertices) {
   //
   // VBO vertex format (20 bytes per vertex):
   //     +0  f32 u
   //     +4  f32 v
   //     +8  u8  r
   //     +9  u8  g
   //     +10 u8  b
   //     +11 u8  a
   //     +12 f32 x
   //     +16 f32 y
   //
   return loc_BeginTexturedGouraudTriangleFan32(_numVertices, &triangles_tex_uv_gouraud_32_alpha);
}

sBool YAC_CALL sdvg_BeginTexturedGouraudTriangleFanAlpha14_2(sUI _numVertices) {
   //
   // VBO vertex format (16 bytes per vertex):
   //     +0  f32 u
   //     +4  f32 v
   //     +8  u8  r
   //     +9  u8  g
   //     +10 u8  b
   //     +11 u8  a
   //     +12 s14.2 x
   //     +14 s14.2 y
   //
   return loc_BeginTexturedGouraudTriangleFan14_2(_numVertices, &triangles_tex_uv_gouraud_14_2_alpha);
}

sBool YAC_CALL sdvg_BeginTexturedGouraudTriangleStripAlpha(sUI _numVertices) {
   //
   // VBO vertex format (20 or 16 bytes per vertex):
   //     +0  f32 u    +0  f32 u
   //     +4  f32 v    +4  f32 v
   //     +8  u8  r    +8  u8  r
   //     +9  u8  g    +9  u8  g
   //     +10 u8  b    +10 u8  b
   //     +11 u8  a    +11 u8  a
   //     +12 f32 x    +12 s14.2 x
   //     +16 f32 y    +14 s14.2 y
   //
#ifdef SHADERVG_USE_DEFAULT_TRIANGLE_14_2
   return loc_BeginTexturedGouraudTriangleStrip(_numVertices, &triangles_tex_uv_gouraud_14_2_alpha);
#else
   return loc_BeginTexturedGouraudTriangleStrip(_numVertices, &triangles_tex_uv_gouraud_32_alpha);
#endif // SHADERVG_USE_DEFAULT_TRIANGLE_14_2
}

sBool YAC_CALL sdvg_BeginTexturedGouraudTriangleStripAlpha32(sUI _numVertices) {
   //
   // VBO vertex format (20 bytes per vertex):
   //     +0  f32 u
   //     +4  f32 v
   //     +8  u8  r
   //     +9  u8  g
   //     +10 u8  b
   //     +11 u8  a
   //     +12 f32 x
   //     +16 f32 y
   //
   return loc_BeginTexturedGouraudTriangleStrip32(_numVertices, &triangles_tex_uv_gouraud_32_alpha);
}

sBool YAC_CALL sdvg_BeginTexturedGouraudTriangleStripAlpha14_2(sUI _numVertices) {
   //
   // VBO vertex format (16 bytes per vertex):
   //     +0  f32 u
   //     +4  f32 v
   //     +8  u8  r
   //     +9  u8  g
   //     +10 u8  b
   //     +11 u8  a
   //     +12 s14.2 x
   //     +14 s14.2 y
   //
   return loc_BeginTexturedGouraudTriangleStrip14_2(_numVertices, &triangles_tex_uv_gouraud_14_2_alpha);
}

sBool YAC_CALL sdvg_BeginTexturedTrianglesAlphaSDF(sUI _numVertices) {
   //
   // VBO vertex format (16 or 12 bytes per vertex):
   //     +0  f32 u    +0  f32   u
   //     +4  f32 v    +4  f32   v
   //     +8  f32 x    +8  s14.2 x
   //     +12 f32 y    +10 s14.2 y
   //
#ifdef SHADERVG_USE_DEFAULT_TRIANGLE_14_2
   return loc_BeginTexturedTriangles14_2(_numVertices, &triangles_tex_uv_flat_14_2_alpha_sdf);
#else
   return loc_BeginTexturedTriangles32(_numVertices, &triangles_tex_uv_flat_32_alpha_sdf);
#endif // SHADERVG_USE_DEFAULT_TRIANGLE_14_2
}

sBool YAC_CALL sdvg_BeginTexturedTrianglesAlphaSDF32(sUI _numVertices) {
   //
   // VBO vertex format (16 bytes per vertex):
   //     +0  f32 u
   //     +4  f32 v
   //     +8  f32 x
   //     +12 f32 y
   //
   return loc_BeginTexturedTriangles32(_numVertices, &triangles_tex_uv_flat_32_alpha_sdf);
}

sBool YAC_CALL sdvg_BeginTexturedTrianglesAlphaSDF14_2(sUI _numVertices) {
   //
   // VBO vertex format (12 bytes per vertex):
   //     +0  f32   u
   //     +4  f32   v
   //     +8  s14.2 x
   //     +10 s14.2 y
   //
   return loc_BeginTexturedTriangles14_2(_numVertices, &triangles_tex_uv_flat_14_2_alpha_sdf);
}

sBool YAC_CALL sdvg_BeginLineStrip(sUI _numPoints) {
   current_draw_mode = DRAW_MODE_LINE_STRIP;
#ifdef SHADERVG_GL_VERTEX_ID
#ifdef SHADERVG_USE_DEFAULT_LINE_14_2
   return loc_BeginDraw(_numPoints, 4u/*stride*/);
#else
   return loc_BeginDraw(_numPoints, 8u/*stride*/);
#endif // SHADERVG_USE_DEFAULT_LINE_14_2
#else
#ifndef SHADERVG_LINE_JOINTS
   loc_line_strip_sub_num_points = 0u;
#endif // SHADERVG_LINE_JOINTS
#ifdef SHADERVG_USE_DEFAULT_LINE_14_2
   return loc_BeginDraw(_numPoints, 6u/*stride*/, 6u/*mult*/);
#else
   return loc_BeginDraw(_numPoints, 10u/*stride*/, 6u/*mult*/);
#endif // SHADERVG_USE_DEFAULT_LINE_14_2
#endif // SHADERVG_GL_VERTEX_ID
}

sBool YAC_CALL sdvg_BeginLineStripAA(sUI _numPoints) {
   current_draw_mode = DRAW_MODE_LINE_STRIP_AA;
#ifdef SHADERVG_GL_VERTEX_ID
#ifdef SHADERVG_USE_DEFAULT_LINE_14_2
   return loc_BeginDraw(_numPoints, 4u/*stride*/);
#else
   return loc_BeginDraw(_numPoints, 8u/*stride*/);
#endif // SHADERVG_USE_DEFAULT_LINE_14_2
#else
#ifndef SHADERVG_LINE_JOINTS
   loc_line_strip_sub_num_points = 0u;
#endif // SHADERVG_LINE_JOINTS
#ifdef SHADERVG_USE_DEFAULT_LINE_14_2
   return loc_BeginDraw(_numPoints, 6u/*stride*/, 6u/*mult*/);
#else
   return loc_BeginDraw(_numPoints, 10u/*stride*/, 6u/*mult*/);
#endif // SHADERVG_USE_DEFAULT_LINE_14_2
#endif // SHADERVG_GL_VERTEX_ID
}

static sBool loc_BeginLineStripPattern(GLenum _mode, sUI _numPoints) {
   current_draw_mode = _mode;
   draw_last_x = -99999999.0f;
   draw_last_pattern = 0.0f;
#ifdef SHADERVG_GL_VERTEX_ID
#ifdef SHADERVG_USE_DEFAULT_LINE_14_2
   return loc_BeginDraw(_numPoints, 6u/*stride*/);
#else
   return loc_BeginDraw(_numPoints, 12u/*stride*/);
#endif // SHADERVG_USE_DEFAULT_LINE_14_2
#else
#ifndef SHADERVG_LINE_JOINTS
   loc_line_strip_sub_num_points = 0u;
#endif // SHADERVG_LINE_JOINTS
#ifdef SHADERVG_USE_DEFAULT_LINE_14_2
   return loc_BeginDraw(_numPoints, 8u/*stride*/, 6u/*mult*/);
#else
   return loc_BeginDraw(_numPoints, 14u/*stride*/, 6u/*mult*/);
#endif // SHADERVG_USE_DEFAULT_LINE_14_2
#endif // SHADERVG_GL_VERTEX_ID
}

sBool YAC_CALL sdvg_BeginLineStripPattern(sUI _numPoints) {
   return loc_BeginLineStripPattern(DRAW_MODE_LINE_STRIP_PATTERN, _numPoints);
}

sBool YAC_CALL sdvg_BeginLineStripPatternAA(sUI _numPoints) {
   return loc_BeginLineStripPattern(DRAW_MODE_LINE_STRIP_PATTERN_AA, _numPoints);
}

sBool YAC_CALL sdvg_BeginLineStripPatternDecal(sUI _numPoints) {
   return loc_BeginLineStripPattern(DRAW_MODE_LINE_STRIP_PATTERN_DECAL, _numPoints);
}

sBool YAC_CALL sdvg_BeginLineStripPatternDecalAA(sUI _numPoints) {
   return loc_BeginLineStripPattern(DRAW_MODE_LINE_STRIP_PATTERN_DECAL_AA, _numPoints);
}

sBool YAC_CALL sdvg_BeginLineStripBevel(sUI _numPoints) {
#ifndef SHADERVG_LINE_JOINTS
   return sdvg_BeginLineStrip(_numPoints);
#else
   current_draw_mode = DRAW_MODE_LINE_STRIP_BEVEL;
#ifdef SHADERVG_USE_DEFAULT_LINE_14_2
   return loc_BeginDraw(_numPoints, 4u/*stride*/);
#else
   return loc_BeginDraw(_numPoints, 8u/*stride*/);
#endif // SHADERVG_USE_DEFAULT_LINE_14_2
#endif // !SHADERVG_LINE_JOINTS
}

sBool YAC_CALL sdvg_BeginLineStripBevelClosed(sUI _numPoints) {
#ifndef SHADERVG_LINE_JOINTS
   return sdvg_BeginLineStrip(_numPoints);
#else
   current_draw_mode = DRAW_MODE_LINE_STRIP_BEVEL_CLOSED;
#ifdef SHADERVG_USE_DEFAULT_LINE_14_2
   return loc_BeginDraw(_numPoints, 4u/*stride*/);
#else
   return loc_BeginDraw(_numPoints, 8u/*stride*/);
#endif // SHADERVG_USE_DEFAULT_LINE_14_2
#endif // !SHADERVG_LINE_JOINTS
}

sBool YAC_CALL sdvg_BeginLineStripBevelAA(sUI _numPoints) {
#ifndef SHADERVG_LINE_JOINTS
   return sdvg_BeginLineStripAA(_numPoints);
#else
   current_draw_mode = DRAW_MODE_LINE_STRIP_BEVEL_AA;
#ifdef SHADERVG_USE_DEFAULT_LINE_14_2
   return loc_BeginDraw(_numPoints, 4u/*stride*/);
#else
   return loc_BeginDraw(_numPoints, 8u/*stride*/);
#endif // SHADERVG_USE_DEFAULT_LINE_14_2
#endif // !SHADERVG_LINE_JOINTS
}

sBool YAC_CALL sdvg_BeginLineStripBevelAAClosed(sUI _numPoints) {
#ifndef SHADERVG_LINE_JOINTS
   return sdvg_BeginLineStripAA(_numPoints);
#else
   current_draw_mode = DRAW_MODE_LINE_STRIP_BEVEL_AA_CLOSED;
#ifdef SHADERVG_USE_DEFAULT_LINE_14_2
   return loc_BeginDraw(_numPoints, 4u/*stride*/);
#else
   return loc_BeginDraw(_numPoints, 8u/*stride*/);
#endif // SHADERVG_USE_DEFAULT_LINE_14_2
#endif // !SHADERVG_LINE_JOINTS
}

sBool YAC_CALL sdvg_BeginLineStripPatternBevel(sUI _numPoints) {
#ifdef SHADERVG_LINE_JOINTS
   return loc_BeginLineStripPattern(DRAW_MODE_LINE_STRIP_PATTERN_BEVEL, _numPoints);
#else
   return loc_BeginLineStripPattern(DRAW_MODE_LINE_STRIP_PATTERN, _numPoints);
#endif // SHADERVG_LINE_JOINTS
}

sBool YAC_CALL sdvg_BeginLineStripPatternBevelClosed(sUI _numPoints) {
#ifdef SHADERVG_LINE_JOINTS
   return loc_BeginLineStripPattern(DRAW_MODE_LINE_STRIP_PATTERN_BEVEL_CLOSED, _numPoints);
#else
   return loc_BeginLineStripPattern(DRAW_MODE_LINE_STRIP_PATTERN, _numPoints);
#endif // SHADERVG_LINE_JOINTS
}

sBool YAC_CALL sdvg_BeginLineStripPatternBevelAA(sUI _numPoints) {
#ifdef SHADERVG_LINE_JOINTS
   return loc_BeginLineStripPattern(DRAW_MODE_LINE_STRIP_PATTERN_BEVEL_AA, _numPoints);
#else
   return loc_BeginLineStripPattern(DRAW_MODE_LINE_STRIP_PATTERN_AA, _numPoints);
#endif // SHADERVG_LINE_JOINTS
}

sBool YAC_CALL sdvg_BeginLineStripPatternBevelAAClosed(sUI _numPoints) {
#ifdef SHADERVG_LINE_JOINTS
   return loc_BeginLineStripPattern(DRAW_MODE_LINE_STRIP_PATTERN_BEVEL_AA_CLOSED, _numPoints);
#else
   return loc_BeginLineStripPattern(DRAW_MODE_LINE_STRIP_PATTERN_AA, _numPoints);
#endif // SHADERVG_LINE_JOINTS
}

sBool YAC_CALL sdvg_BeginLineStripPatternDecalBevel(sUI _numPoints) {
#ifdef SHADERVG_LINE_JOINTS
   return loc_BeginLineStripPattern(DRAW_MODE_LINE_STRIP_PATTERN_DECAL_BEVEL, _numPoints);
#else
   return loc_BeginLineStripPattern(DRAW_MODE_LINE_STRIP_PATTERN_DECAL, _numPoints);
#endif // SHADERVG_LINE_JOINTS
}

sBool YAC_CALL sdvg_BeginLineStripPatternDecalBevelClosed(sUI _numPoints) {
#ifdef SHADERVG_LINE_JOINTS
   return loc_BeginLineStripPattern(DRAW_MODE_LINE_STRIP_PATTERN_DECAL_BEVEL_CLOSED, _numPoints);
#else
   return loc_BeginLineStripPattern(DRAW_MODE_LINE_STRIP_PATTERN_DECAL, _numPoints);
#endif // SHADERVG_LINE_JOINTS
}

sBool YAC_CALL sdvg_BeginLineStripPatternDecalBevelAA(sUI _numPoints) {
#ifdef SHADERVG_LINE_JOINTS
   return loc_BeginLineStripPattern(DRAW_MODE_LINE_STRIP_PATTERN_DECAL_BEVEL_AA, _numPoints);
#else
   return loc_BeginLineStripPattern(DRAW_MODE_LINE_STRIP_PATTERN_DECAL_AA, _numPoints);
#endif // SHADERVG_LINE_JOINTS
}

sBool YAC_CALL sdvg_BeginLineStripPatternDecalBevelAAClosed(sUI _numPoints) {
#ifdef SHADERVG_LINE_JOINTS
   return loc_BeginLineStripPattern(DRAW_MODE_LINE_STRIP_PATTERN_DECAL_BEVEL_AA_CLOSED, _numPoints);
#else
   return loc_BeginLineStripPattern(DRAW_MODE_LINE_STRIP_PATTERN_DECAL_AA, _numPoints);
#endif // SHADERVG_LINE_JOINTS
}

sBool YAC_CALL sdvg_BeginLineStripMiter(sUI _numPoints) {
#ifndef SHADERVG_LINE_JOINTS
   sBool r = sdvg_BeginLineStrip(_numPoints);
   loc_line_strip_sub_num_points = 1u;
   return r;
#else
   current_draw_mode = DRAW_MODE_LINE_STRIP_MITER;
#ifdef SHADERVG_USE_DEFAULT_LINE_14_2
   return loc_BeginDraw(_numPoints, 4u/*stride*/);
#else
   return loc_BeginDraw(_numPoints, 8u/*stride*/);
#endif // SHADERVG_USE_DEFAULT_LINE_14_2
#endif // !SHADERVG_LINE_JOINTS
}

sBool YAC_CALL sdvg_BeginLineStripMiterClosed(sUI _numPoints) {
#ifndef SHADERVG_LINE_JOINTS
   sBool r = sdvg_BeginLineStrip(_numPoints);
   loc_line_strip_sub_num_points = 1u;
   return r;
#else
   current_draw_mode = DRAW_MODE_LINE_STRIP_MITER_CLOSED;
#ifdef SHADERVG_USE_DEFAULT_LINE_14_2
   return loc_BeginDraw(_numPoints, 4u/*stride*/);
#else
   return loc_BeginDraw(_numPoints, 8u/*stride*/);
#endif // SHADERVG_USE_DEFAULT_LINE_14_2
#endif // !SHADERVG_LINE_JOINTS
}

sBool YAC_CALL sdvg_BeginLineStripMiterAA(sUI _numPoints) {
#ifndef SHADERVG_LINE_JOINTS
   sBool r = sdvg_BeginLineStripAA(_numPoints);
   loc_line_strip_sub_num_points = 1u;
   return r;
#else
   current_draw_mode = DRAW_MODE_LINE_STRIP_MITER_AA;
#ifdef SHADERVG_USE_DEFAULT_LINE_14_2
   return loc_BeginDraw(_numPoints, 4u/*stride*/);
#else
   return loc_BeginDraw(_numPoints, 8u/*stride*/);
#endif // SHADERVG_USE_DEFAULT_LINE_14_2
#endif // !SHADERVG_LINE_JOINTS
}

sBool YAC_CALL sdvg_BeginLineStripMiterAAClosed(sUI _numPoints) {
#ifndef SHADERVG_LINE_JOINTS
   sBool r = sdvg_BeginLineStripAA(_numPoints);
   loc_line_strip_sub_num_points = 1u;
   return r;
#else
   current_draw_mode = DRAW_MODE_LINE_STRIP_MITER_AA_CLOSED;
#ifdef SHADERVG_USE_DEFAULT_LINE_14_2
   return loc_BeginDraw(_numPoints, 4u/*stride*/);
#else
   return loc_BeginDraw(_numPoints, 8u/*stride*/);
#endif // SHADERVG_USE_DEFAULT_LINE_14_2
#endif // SHADERVG_LINE_JOINTS
}

sBool YAC_CALL sdvg_BeginLineStripPatternMiter(sUI _numPoints) {
#ifdef SHADERVG_LINE_JOINTS
   return loc_BeginLineStripPattern(DRAW_MODE_LINE_STRIP_PATTERN_MITER, _numPoints);
#else
   return loc_BeginLineStripPattern(DRAW_MODE_LINE_STRIP_PATTERN, _numPoints);
#endif // SHADERVG_LINE_JOINTS
}

sBool YAC_CALL sdvg_BeginLineStripPatternMiterClosed(sUI _numPoints) {
#ifdef SHADERVG_LINE_JOINTS
   return loc_BeginLineStripPattern(DRAW_MODE_LINE_STRIP_PATTERN_MITER_CLOSED, _numPoints);
#else
   return loc_BeginLineStripPattern(DRAW_MODE_LINE_STRIP_PATTERN, _numPoints);
#endif // SHADERVG_LINE_JOINTS
}

sBool YAC_CALL sdvg_BeginLineStripPatternMiterAA(sUI _numPoints) {
#ifdef SHADERVG_LINE_JOINTS
   return loc_BeginLineStripPattern(DRAW_MODE_LINE_STRIP_PATTERN_MITER_AA, _numPoints);
#else
   return loc_BeginLineStripPattern(DRAW_MODE_LINE_STRIP_PATTERN_AA, _numPoints);
#endif // SHADERVG_LINE_JOINTS
}

sBool YAC_CALL sdvg_BeginLineStripPatternMiterAAClosed(sUI _numPoints) {
#ifdef SHADERVG_LINE_JOINTS
   return loc_BeginLineStripPattern(DRAW_MODE_LINE_STRIP_PATTERN_MITER_AA_CLOSED, _numPoints);
#else
   return loc_BeginLineStripPattern(DRAW_MODE_LINE_STRIP_PATTERN_AA, _numPoints);
#endif // SHADERVG_LINE_JOINTS
}

sBool YAC_CALL sdvg_BeginLineStripPatternDecalMiter(sUI _numPoints) {
#ifdef SHADERVG_LINE_JOINTS
   return loc_BeginLineStripPattern(DRAW_MODE_LINE_STRIP_PATTERN_DECAL_MITER, _numPoints);
#else
   return loc_BeginLineStripPattern(DRAW_MODE_LINE_STRIP_PATTERN_DECAL, _numPoints);
#endif // SHADERVG_LINE_JOINTS
}

sBool YAC_CALL sdvg_BeginLineStripPatternDecalMiterClosed(sUI _numPoints) {
#ifdef SHADERVG_LINE_JOINTS
   return loc_BeginLineStripPattern(DRAW_MODE_LINE_STRIP_PATTERN_DECAL_MITER_CLOSED, _numPoints);
#else
   return loc_BeginLineStripPattern(DRAW_MODE_LINE_STRIP_PATTERN_DECAL, _numPoints);
#endif // SHADERVG_LINE_JOINTS
}

sBool YAC_CALL sdvg_BeginLineStripPatternDecalMiterAA(sUI _numPoints) {
#ifdef SHADERVG_LINE_JOINTS
   return loc_BeginLineStripPattern(DRAW_MODE_LINE_STRIP_PATTERN_DECAL_MITER_AA, _numPoints);
#else
   return loc_BeginLineStripPattern(DRAW_MODE_LINE_STRIP_PATTERN_DECAL_AA, _numPoints);
#endif // SHADERVG_LINE_JOINTS
}

sBool YAC_CALL sdvg_BeginLineStripPatternDecalMiterAAClosed(sUI _numPoints) {
#ifdef SHADERVG_LINE_JOINTS
   return loc_BeginLineStripPattern(DRAW_MODE_LINE_STRIP_PATTERN_DECAL_MITER_AA_CLOSED, _numPoints);
#else
   return loc_BeginLineStripPattern(DRAW_MODE_LINE_STRIP_PATTERN_DECAL_AA, _numPoints);
#endif // SHADERVG_LINE_JOINTS
}

static sBool loc_BeginLines(GLenum _mode, sUI _numPoints) {
   current_draw_mode = _mode;
#ifdef SHADERVG_GL_VERTEX_ID
#ifdef SHADERVG_USE_DEFAULT_LINE_14_2
   return loc_BeginDraw(_numPoints, 4u/*stride*/);
#else
   return loc_BeginDraw(_numPoints, 8u/*stride*/);
#endif // SHADERVG_USE_DEFAULT_LINE_14_2
#else
#ifdef SHADERVG_USE_DEFAULT_LINE_14_2
   return loc_BeginDraw(_numPoints, 6u/*stride*/, 6u/*mult*/);
#else
   return loc_BeginDraw(_numPoints, 10u/*stride*/, 6u/*mult*/);
#endif // SHADERVG_USE_DEFAULT_LINE_14_2
#endif // SHADERVG_GL_VERTEX_ID
}

sBool YAC_CALL sdvg_BeginLines(sUI _numPoints) {
   return loc_BeginLines(DRAW_MODE_LINES, _numPoints);
}

sBool YAC_CALL sdvg_BeginLinesAA(sUI _numPoints) {
   return loc_BeginLines(DRAW_MODE_LINES_AA, _numPoints);
}

static sBool loc_BeginLinesGouraud(GLenum _mode, sUI _numPoints) {
   current_draw_mode = _mode;
#ifdef SHADERVG_GL_VERTEX_ID
#ifdef SHADERVG_USE_DEFAULT_LINE_14_2
   return loc_BeginDraw(_numPoints, 8u/*stride*/);
#else
   return loc_BeginDraw(_numPoints, 12u/*stride*/);
#endif // SHADERVG_USE_DEFAULT_LINE_14_2
#else
#ifdef SHADERVG_USE_DEFAULT_LINE_14_2
   return loc_BeginDraw(_numPoints, 10u/*stride*/, 6u/*mult*/);
#else
   return loc_BeginDraw(_numPoints, 14u/*stride*/, 6u/*mult*/);
#endif // SHADERVG_USE_DEFAULT_LINE_14_2
#endif // SHADERVG_GL_VERTEX_ID
}

sBool YAC_CALL sdvg_BeginLinesGouraud(sUI _numPoints) {
   return loc_BeginLinesGouraud(DRAW_MODE_LINES_GOURAUD, _numPoints);
}

sBool YAC_CALL sdvg_BeginLinesGouraudAA(sUI _numPoints) {
   return loc_BeginLinesGouraud(DRAW_MODE_LINES_GOURAUD_AA, _numPoints);
}

static sBool loc_BeginLinesPattern(GLenum _mode, sUI _numPoints) {
   current_draw_mode = _mode;
#ifdef SHADERVG_GL_VERTEX_ID
#ifdef SHADERVG_USE_DEFAULT_LINE_14_2
   return loc_BeginDraw(_numPoints, 6u/*stride*/);
#else
   return loc_BeginDraw(_numPoints, 12u/*stride*/);
#endif // SHADERVG_USE_DEFAULT_LINE_14_2
#else
#ifdef SHADERVG_USE_DEFAULT_LINE_14_2
   return loc_BeginDraw(_numPoints, 8u/*stride*/, 6u/*mult*/);
#else
   return loc_BeginDraw(_numPoints, 14u/*stride*/, 6u/*mult*/);
#endif // SHADERVG_USE_DEFAULT_LINE_14_2
#endif // !SHADERVG_GL_VERTEX_ID
}

sBool YAC_CALL sdvg_BeginLinesPattern(sUI _numPoints) {
   return loc_BeginLinesPattern(DRAW_MODE_LINES_PATTERN, _numPoints);
}

sBool YAC_CALL sdvg_BeginLinesPatternAA(sUI _numPoints) {
   return loc_BeginLinesPattern(DRAW_MODE_LINES_PATTERN_AA, _numPoints);
}

static sBool loc_BeginPoints(GLenum _mode, sUI _numPoints) {
   current_draw_mode = _mode;
#ifdef SHADERVG_GL_VERTEX_ID
   return loc_BeginDraw(_numPoints, 8u/*stride*/);
#else
   return loc_BeginDraw(_numPoints, 10u/*stride*/, 6u/*mult*/);
#endif // SHADERVG_GL_VERTEX_ID
}

static sBool loc_BeginPointsGouraud(GLenum _mode, sUI _numPoints) {
   current_draw_mode = _mode;
#ifdef SHADERVG_GL_VERTEX_ID
#ifdef SHADERVG_USE_DEFAULT_POINT_14_2
   return loc_BeginDraw(_numPoints, 8u/*stride*/);
#else
   return loc_BeginDraw(_numPoints, 12u/*stride*/);
#endif // SHADERVG_USE_DEFAULT_POINT_14_2
#else
#ifdef SHADERVG_USE_DEFAULT_POINT_14_2
   return loc_BeginDraw(_numPoints, 10u/*stride*/, 6u/*mult*/);
#else
   return loc_BeginDraw(_numPoints, 14u/*stride*/, 6u/*mult*/);
#endif // SHADERVG_USE_DEFAULT_POINT_14_2
#endif // SHADERVG_GL_VERTEX_ID
}

sBool YAC_CALL sdvg_BeginPointsSquare(sUI _numPoints) {
   return loc_BeginPoints(DRAW_MODE_POINTS_SQUARE, _numPoints);
}

sBool YAC_CALL sdvg_BeginPointsSquareAA(sUI _numPoints) {
   return loc_BeginPoints(DRAW_MODE_POINTS_SQUARE_AA, _numPoints);
}

sBool YAC_CALL sdvg_BeginPointsSquareGouraud(sUI _numPoints) {
   return loc_BeginPointsGouraud(DRAW_MODE_POINTS_SQUARE_GOURAUD, _numPoints);
}

sBool YAC_CALL sdvg_BeginPointsSquareGouraudAA(sUI _numPoints) {
   return loc_BeginPointsGouraud(DRAW_MODE_POINTS_SQUARE_GOURAUD_AA, _numPoints);
}

sBool YAC_CALL sdvg_BeginPointsRound(sUI _numPoints) {
   return loc_BeginPoints(DRAW_MODE_POINTS_ROUND, _numPoints);
}

sBool YAC_CALL sdvg_BeginPointsRoundAA(sUI _numPoints) {
   return loc_BeginPoints(DRAW_MODE_POINTS_ROUND_AA, _numPoints);
}

sBool YAC_CALL sdvg_BeginPointsRoundGouraud(sUI _numPoints) {
   return loc_BeginPointsGouraud(DRAW_MODE_POINTS_ROUND_GOURAUD, _numPoints);
}

sBool YAC_CALL sdvg_BeginPointsRoundGouraudAA(sUI _numPoints) {
   return loc_BeginPointsGouraud(DRAW_MODE_POINTS_ROUND_GOURAUD_AA, _numPoints);
}

sBool YAC_CALL sdvg_BeginPolygon(sUI _numVertices, sUI _stride) {
   current_draw_mode = DRAW_MODE_POLYGON;
   return loc_BeginDraw(_numVertices, _stride);
}

sBool YAC_CALL sdvg_BeginPolygon32(sUI _numVertices, sUI _stride) {
   current_draw_mode = DRAW_MODE_POLYGON_32;
   return loc_BeginDraw(_numVertices, _stride);
}

sBool YAC_CALL sdvg_BeginPolygon14_2(sUI _numVertices, sUI _stride) {
   current_draw_mode = DRAW_MODE_POLYGON_14_2;
   return loc_BeginDraw(_numVertices, _stride);
}

sBool YAC_CALL sdvg_BeginPolygonAA(sUI _numVertices, sUI _stride) {
   current_draw_mode = DRAW_MODE_POLYGON_AA;
   return loc_BeginDraw(_numVertices, _stride);
}

sBool YAC_CALL sdvg_BeginPolygonAA32(sUI _numVertices, sUI _stride) {
   current_draw_mode = DRAW_MODE_POLYGON_AA_32;
   return loc_BeginDraw(_numVertices, _stride);
}

sBool YAC_CALL sdvg_BeginPolygonAA14_2(sUI _numVertices, sUI _stride) {
   current_draw_mode = DRAW_MODE_POLYGON_AA_14_2;
   return loc_BeginDraw(_numVertices, _stride);
}

static sBool loc_BeginFilledPolygon(sUI _numVertices, sBool _bAA) {
   //
   // VBO vertex format (8 bytes per vertex):
   //     +0 f32 x
   //     +4 f32 y
   //

   if(NULL == current_shape)
   {
#ifdef SHADERVG_USE_POLYGON_SHADERS
#ifdef SHADERVG_USE_DEFAULT_POLYGON_14_2
      loc_bind_default_polygon_fill_flat_shape_14_2();
#else
      loc_bind_default_polygon_fill_flat_shape_32();
#endif // SHADERVG_USE_DEFAULT_POLYGON_14_2
#elif defined(SHADERVG_STENCIL_POLYGONS)
#ifdef SHADERVG_USE_DEFAULT_POLYGON_14_2
      loc_bind_default_triangles_fill_flat_uniform_shape_14_2();
#else
      loc_bind_default_triangles_fill_flat_uniform_shape_32();
#endif // SHADERVG_USE_DEFAULT_POLYGON_14_2
#endif // SHADERVG_USE_POLYGON_SHADERS
   }

   current_draw_mode = _bAA ? DRAW_MODE_POLYGON_AA : DRAW_MODE_POLYGON;
   if(loc_BeginDraw(_numVertices + (_bAA ? 1u : 0u),
#ifdef SHADERVG_USE_DEFAULT_POLYGON_14_2
                    (2u*sizeof(sS16))/*stride*/
#else
                    (2u*sizeof(sF32))/*stride*/
#endif // SHADERVG_USE_DEFAULT_POLYGON_14_2
                    )
      )
   {
#ifdef SHADERVG_USE_DEFAULT_POLYGON_14_2
      sdvg_VertexOffset2fi16();
#else
      sdvg_VertexOffset2f();
#endif // SHADERVG_USE_DEFAULT_POLYGON_14_2
      return YAC_TRUE;
   }
   return YAC_FALSE;
}

sBool YAC_CALL sdvg_BeginFilledPolygon(sUI _numVertices) {
   return loc_BeginFilledPolygon(_numVertices, YAC_FALSE/*bAA*/);
}

sBool YAC_CALL sdvg_BeginFilledPolygonAA(sUI _numVertices) {
   draw_first_x = -99999999.0f;
   return loc_BeginFilledPolygon(_numVertices, YAC_TRUE/*bAA*/);
}

void YAC_CALL sdvg_VertexOffset2f(void) {
   if(NULL != current_shape && 0u == mapped_user_vbo_id)
   {
      sSI a = current_shape->shape_a_vertex;
      Dsdvg_attrib_offset(a, 2/*size*/, GL_FLOAT, GL_FALSE/*normalize*/, current_draw_stride, current_draw_attrib_offset);
      Dsdvg_queue_attrib_enable(a);
      if(SHADERVG_MAX_ATTRIB_ENABLES != num_draw_attrib_enables)
      {
         current_draw_attrib_enables[num_draw_attrib_enables++] = a;
         current_draw_attrib_offset += 2u * 4u;
      }
      else
      {
         Dsdvg_errorprintf("[---] sdvg_VertexOffset2f: SHADERVG_MAX_ATTRIB_ENABLES(%u) exceeded\n", SHADERVG_MAX_ATTRIB_ENABLES);
      }
   }
}

void YAC_CALL sdvg_VertexOffset2fi16(void) {
   if(NULL != current_shape && 0u == mapped_user_vbo_id)
   {
      sSI a = current_shape->shape_a_vertex;
      Dsdvg_attrib_offset(a, 2/*size*/, GL_SHORT, GL_FALSE/*normalize*/, current_draw_stride, current_draw_attrib_offset);
      Dsdvg_queue_attrib_enable(a);
      if(SHADERVG_MAX_ATTRIB_ENABLES != num_draw_attrib_enables)
      {
         current_draw_attrib_enables[num_draw_attrib_enables++] = a;
         current_draw_attrib_offset += 2u * 2u;
      }
      else
      {
         Dsdvg_errorprintf("[---] sdvg_VertexOffset2fi16: SHADERVG_MAX_ATTRIB_ENABLES(%u) exceeded\n", SHADERVG_MAX_ATTRIB_ENABLES);
      }
   }
}

void YAC_CALL sdvg_AttribOffsetf(const char *_name, sUI _size) {
   if(NULL != current_shape)
   {
      ShaderVG_Shader *shapeShader = &current_shape->shape_shader;
      sSI a = shapeShader->getAttribLocation(_name);
      if(a >= 0)
      {
         Dsdvg_attrib_offset(a, _size, GL_FLOAT, GL_FALSE/*normalize*/, current_draw_stride, current_draw_attrib_offset);
         Dsdvg_queue_attrib_enable(a);
         if(SHADERVG_MAX_ATTRIB_ENABLES != num_draw_attrib_enables)
         {
            current_draw_attrib_enables[num_draw_attrib_enables++] = a;
            current_draw_attrib_offset += _size * 4u;
         }
         else
         {
            Dsdvg_errorprintf("[---] sdvg_AttribOffsetf: SHADERVG_MAX_ATTRIB_ENABLES(%u) exceeded\n", SHADERVG_MAX_ATTRIB_ENABLES);
         }
      }
      else
      {
         Dsdvg_errorprintf("[---] sdvg_AttribOffsetf: failed to resolve attribute \"%s\" (size=%u)\n", _name, _size);
      }
   }
}

void YAC_CALL sdvg_AttribOffset1f(const char *_name) {
   sdvg_AttribOffsetf(_name, 1u);
}

void YAC_CALL sdvg_AttribOffset2f(const char *_name) {
   sdvg_AttribOffsetf(_name, 2u);
}

void YAC_CALL sdvg_AttribOffset3f(const char *_name) {
   sdvg_AttribOffsetf(_name, 3u);
}

void YAC_CALL sdvg_AttribOffset4f(const char *_name) {
   sdvg_AttribOffsetf(_name, 4u);
}

void YAC_CALL sdvg_AttribOffsetARGB(const char *_name) {
   if(NULL != current_shape)
   {
      ShaderVG_Shader *shapeShader = &current_shape->shape_shader;
      sSI a = shapeShader->getAttribLocation(_name);
      if(a >= 0)
      {
         Dsdvg_attrib_offset(a, 4, GL_UNSIGNED_BYTE, GL_TRUE/*normalize*/, current_draw_stride, current_draw_attrib_offset);
         Dsdvg_queue_attrib_enable(a);
         if(SHADERVG_MAX_ATTRIB_ENABLES != num_draw_attrib_enables)
         {
            current_draw_attrib_enables[num_draw_attrib_enables++] = a;
            current_draw_attrib_offset += 4u;
         }
         else
         {
            Dsdvg_errorprintf("[---] sdvg_AttribOffsetARGB: SHADERVG_MAX_ATTRIB_ENABLES(%u) exceeded\n", SHADERVG_MAX_ATTRIB_ENABLES);
         }
      }
      else
      {
         Dsdvg_errorprintf("[---] sdvg_AttribOffsetARGB: failed to resolve attribute \"%s\"\n", _name);
      }
   }
}

#ifdef SHADERVG_SCRIPT_API
void YAC_CALL _sdvg_AttribOffsetf(YAC_String *_name, sUI _size) {
   if(YAC_Is_String(_name))
   {
      YAC_CAST_STRING(name, _name);
      sdvg_AttribOffsetf((const char*)name->chars, _size);
   }
}

void YAC_CALL _sdvg_AttribOffset1f(YAC_String *_name) {
   _sdvg_AttribOffsetf(_name, 1u);
}

void YAC_CALL _sdvg_AttribOffset2f(YAC_String *_name) {
   _sdvg_AttribOffsetf(_name, 2u);
}

void YAC_CALL _sdvg_AttribOffset3f(YAC_String *_name) {
   _sdvg_AttribOffsetf(_name, 3u);
}

void YAC_CALL _sdvg_AttribOffset4f(YAC_String *_name) {
   _sdvg_AttribOffsetf(_name, 4u);
}

void YAC_CALL _sdvg_AttribOffsetARGB(YAC_String *_name) {
   if(YAC_Is_String(_name))
   {
      YAC_CAST_STRING(name, _name);
      sdvg_AttribOffsetARGB((const char*)name->chars);
   }
}
#endif // SHADERVG_SCRIPT_API

void YAC_CALL sdvg_Attrib1f(sF32 _f) {
   Dstream_write_f32(attrib_write_buffer, _f);
}

void YAC_CALL sdvg_Attrib1i16(sS16 _i) {
   Dstream_write_s16(attrib_write_buffer, _i);
}

void YAC_CALL _sdvg_Attrib1i16(sSI _i) {
   Dstream_write_s16(attrib_write_buffer, sS16(_i));
}

void YAC_CALL sdvg_Attrib1fx(sF32 _f) {
   Dstream_write_s16(attrib_write_buffer, sS16(4.0f * _f));
}

void YAC_CALL sdvg_Attrib2f(sF32 _f1, sF32 _f2) {
   Dstream_write_2f(attrib_write_buffer, _f1, _f2);
}

void YAC_CALL sdvg_Attrib2i16(sS16 _i1, sS16 _i2) {
   Dstream_write_s16(attrib_write_buffer, _i1);
   Dstream_write_s16(attrib_write_buffer, _i2);
}

void YAC_CALL _sdvg_Attrib2i16(sSI _i1, sSI _i2) {
   Dstream_write_s16(attrib_write_buffer, sS16(_i1));
   Dstream_write_s16(attrib_write_buffer, sS16(_i2));
}

void YAC_CALL sdvg_Attrib2fx(sF32 _f1, sF32 _f2) {
   Dstream_write_s16(attrib_write_buffer, sS16(_f1 * 4.0f));
   Dstream_write_s16(attrib_write_buffer, sS16(_f2 * 4.0f));
}

void YAC_CALL sdvg_Attrib2xf(sS16 _i1, sS16 _i2) {
   Dstream_write_f32(attrib_write_buffer, _i1 * 0.25f);
   Dstream_write_f32(attrib_write_buffer, _i2 * 0.25f);
}

#ifdef SHADERVG_SCRIPT_API
void YAC_CALL _sdvg_Attrib2xf(sSI _i1, sSI _i2) {
   Dstream_write_f32(attrib_write_buffer, sS16(_i1) * 0.25f);
   Dstream_write_f32(attrib_write_buffer, sS16(_i2) * 0.25f);
}
#endif // SHADERVG_SCRIPT_API

void YAC_CALL sdvg_Vertex2f(sF32 _x, sF32 _y) {
   // Dprintf("xxx Vertex2f: (%f;%f)\n", _x, _y);

   // (todo) use fxnptr ?
   switch(current_draw_mode)
   {
      default:
      case DRAW_MODE_NONE_32:
      case DRAW_MODE_TRIANGLES_32:
      case DRAW_MODE_TRIANGLE_FAN_32:
      case DRAW_MODE_TRIANGLE_STRIP_32:
         sdvg_Attrib2f(_x, _y);
         break;

      case DRAW_MODE_NONE:
      case DRAW_MODE_TRIANGLES:
      case DRAW_MODE_TRIANGLE_FAN:
      case DRAW_MODE_TRIANGLE_STRIP:
#ifdef SHADERVG_USE_DEFAULT_TRIANGLE_14_2
         sdvg_Attrib2fx(_x, _y);
#else
         sdvg_Attrib2f(_x, _y);
#endif // SHADERVG_USE_DEFAULT_TRIANGLE_14_2
         break;

      case DRAW_MODE_NONE_14_2:
      case DRAW_MODE_TRIANGLES_14_2:
      case DRAW_MODE_TRIANGLE_FAN_14_2:
      case DRAW_MODE_TRIANGLE_STRIP_14_2:
#ifdef SHADERVG_USE_DEFAULT_TRIANGLE_14_2
         sdvg_Attrib2fx(_x, _y);
#else
         sdvg_Attrib2f(_x, _y);
#endif // SHADERVG_USE_DEFAULT_TRIANGLE_14_2
         break;

      case DRAW_MODE_POLYGON:
#ifdef SHADERVG_USE_DEFAULT_POLYGON_14_2
         sdvg_Attrib2fx(_x, _y);
#else
         sdvg_Attrib2f(_x, _y);
#endif // SHADERVG_USE_DEFAULT_POLYGON_14_2
         break;

      case DRAW_MODE_POLYGON_32:
         sdvg_Attrib2f(_x, _y);
         break;

      case DRAW_MODE_POLYGON_14_2:
         sdvg_Attrib2fx(_x, _y);
         break;

      case DRAW_MODE_POLYGON_AA:
         if(-99999999.0f == draw_first_x)
         {
            draw_first_x = _x;
            draw_first_y = _y;
         }
#ifdef SHADERVG_USE_DEFAULT_POLYGON_14_2
         sdvg_Attrib2fx(_x, _y);
#else
         sdvg_Attrib2f(_x, _y);
#endif // SHADERVG_USE_DEFAULT_POLYGON_14_2
         break;

      case DRAW_MODE_POLYGON_AA_32:
         if(-99999999.0f == draw_first_x)
         {
            draw_first_x = _x;
            draw_first_y = _y;
         }
         sdvg_Attrib2f(_x, _y);
         break;

      case DRAW_MODE_POLYGON_AA_14_2:
         if(-99999999.0f == draw_first_x)
         {
            draw_first_x = _x;
            draw_first_y = _y;
         }
         sdvg_Attrib2fx(_x, _y);
         break;

      case DRAW_MODE_LINE_STRIP:
      case DRAW_MODE_LINE_STRIP_AA:
#ifdef SHADERVG_GL_VERTEX_ID
#ifdef SHADERVG_USE_DEFAULT_LINE_14_2
         sdvg_Attrib2fx(_x, _y);
#else
         sdvg_Attrib2f(_x, _y);
#endif // SHADERVG_USE_DEFAULT_LINE_14_2
#else
         for(sUI i = 0u; i < 6u; i++)
         {
            Dsdvg_debugprintfvv("xxx write i16 current_draw_vertex_write_index=%u\n", (current_draw_vertex_write_index % 6u));
            Dstream_write_i16(attrib_write_buffer, (current_draw_vertex_write_index++ % 6u));
#ifdef SHADERVG_USE_DEFAULT_LINE_14_2
            sdvg_Attrib2fx(_x, _y);
#else
            Dsdvg_debugprintfvv("xxx write f32 p=(%f;%f)\n", _x, _y);
            sdvg_Attrib2f(_x, _y);
#endif // SHADERVG_USE_DEFAULT_LINE_14_2
         }
#endif // SHADERVG_GL_VERTEX_ID
         break;

      case DRAW_MODE_LINES:
      case DRAW_MODE_LINES_AA:
#ifdef SHADERVG_USE_DEFAULT_LINE_14_2
         loc_BufferAddLinesPointFlat14_2(attrib_write_buffer, _x, _y);
#else
         loc_BufferAddLinesPointFlat32(attrib_write_buffer, _x, _y);
#endif // SHADERVG_USE_DEFAULT_LINE_14_2
         break;

      case DRAW_MODE_LINES_GOURAUD:
      case DRAW_MODE_LINES_GOURAUD_AA:
#ifdef SHADERVG_USE_DEFAULT_LINE_14_2
         loc_BufferAddLinesPointGouraud14_2(attrib_write_buffer, _x, _y);
#else
         loc_BufferAddLinesPointGouraud32(attrib_write_buffer, _x, _y);
#endif // SHADERVG_USE_DEFAULT_LINE_14_2
         break;

      case DRAW_MODE_LINES_PATTERN:
      case DRAW_MODE_LINES_PATTERN_AA:
#ifdef SHADERVG_USE_DEFAULT_LINE_14_2
         loc_BufferAddLinesPointPattern14_2(attrib_write_buffer, _x, _y);
#else
         loc_BufferAddLinesPointPattern32(attrib_write_buffer, _x, _y);
#endif // SHADERVG_USE_DEFAULT_LINE_14_2
         break;

#ifdef SHADERVG_LINE_JOINTS
      case DRAW_MODE_LINE_STRIP_BEVEL:
      case DRAW_MODE_LINE_STRIP_BEVEL_CLOSED:
      case DRAW_MODE_LINE_STRIP_BEVEL_AA:
      case DRAW_MODE_LINE_STRIP_BEVEL_AA_CLOSED:
#ifdef SHADERVG_USE_DEFAULT_LINE_14_2
         sdvg_Attrib2fx(_x, _y);
#else
         sdvg_Attrib2f(_x, _y);
#endif // SHADERVG_USE_DEFAULT_LINE_14_2
         break;
#endif // SHADERVG_LINE_JOINTS

      case DRAW_MODE_LINE_STRIP_PATTERN:
      case DRAW_MODE_LINE_STRIP_PATTERN_AA:
      case DRAW_MODE_LINE_STRIP_PATTERN_DECAL:
      case DRAW_MODE_LINE_STRIP_PATTERN_DECAL_AA:
#ifdef SHADERVG_LINE_JOINTS
      case DRAW_MODE_LINE_STRIP_PATTERN_BEVEL:
      case DRAW_MODE_LINE_STRIP_PATTERN_BEVEL_CLOSED:
      case DRAW_MODE_LINE_STRIP_PATTERN_BEVEL_AA:
      case DRAW_MODE_LINE_STRIP_PATTERN_BEVEL_AA_CLOSED:
      case DRAW_MODE_LINE_STRIP_PATTERN_DECAL_BEVEL:
      case DRAW_MODE_LINE_STRIP_PATTERN_DECAL_BEVEL_CLOSED:
      case DRAW_MODE_LINE_STRIP_PATTERN_DECAL_BEVEL_AA:
      case DRAW_MODE_LINE_STRIP_PATTERN_DECAL_BEVEL_AA_CLOSED:
      case DRAW_MODE_LINE_STRIP_PATTERN_MITER:
      case DRAW_MODE_LINE_STRIP_PATTERN_MITER_CLOSED:
      case DRAW_MODE_LINE_STRIP_PATTERN_MITER_AA:
      case DRAW_MODE_LINE_STRIP_PATTERN_MITER_AA_CLOSED:
      case DRAW_MODE_LINE_STRIP_PATTERN_DECAL_MITER:
      case DRAW_MODE_LINE_STRIP_PATTERN_DECAL_MITER_CLOSED:
      case DRAW_MODE_LINE_STRIP_PATTERN_DECAL_MITER_AA:
      case DRAW_MODE_LINE_STRIP_PATTERN_DECAL_MITER_AA_CLOSED:
#endif // SHADERVG_LINE_JOINTS
#ifdef SHADERVG_USE_DEFAULT_LINE_14_2
         loc_BufferLinePatternVertex2x(attrib_write_buffer, sS16(_x*4.0f), sS16(_y*4.0f));
#else
         loc_BufferLinePatternVertex2f(attrib_write_buffer, _x, _y);
#endif // SHADERVG_USE_DEFAULT_LINE_14_2
         break;

#ifdef SHADERVG_LINE_JOINTS
      case DRAW_MODE_LINE_STRIP_MITER:
      case DRAW_MODE_LINE_STRIP_MITER_CLOSED:
      case DRAW_MODE_LINE_STRIP_MITER_AA:
      case DRAW_MODE_LINE_STRIP_MITER_AA_CLOSED:
#endif // SHADERVG_LINE_JOINTS
#ifdef SHADERVG_USE_DEFAULT_LINE_14_2
         sdvg_Attrib2fx(_x, _y);
#else
         sdvg_Attrib2f(_x, _y);
#endif // SHADERVG_USE_DEFAULT_LINE_14_2
         break;

      case DRAW_MODE_POINTS_SQUARE:
      case DRAW_MODE_POINTS_SQUARE_AA:
      case DRAW_MODE_POINTS_ROUND:
      case DRAW_MODE_POINTS_ROUND_AA:
#ifdef SHADERVG_GL_VERTEX_ID
#ifdef SHADERVG_USE_DEFAULT_POINT_14_2
         sdvg_Attrib2fx(_x, _y);
#else
         sdvg_Attrib2f(_x, _y);
#endif // SHADERVG_USE_DEFAULT_POINT_14_2
#else
         for(sUI i = 0u; i < 6u; i++)
         {
            Dstream_write_i16(attrib_write_buffer, (current_draw_vertex_write_index++ % 6u));
#ifdef SHADERVG_USE_DEFAULT_POINT_14_2
            sdvg_Attrib2fx(_x, _y);
#else
            // Dprintf("xxx f POINTS_SQUARE_GOURAUD vtx idx=%u\n", current_draw_vertex_write_index);
            sdvg_Attrib2f(_x, _y);
#endif // SHADERVG_USE_DEFAULT_POINT_14_2
         }
#endif // SHADERVG_GL_VERTEX_ID
         break;

      case DRAW_MODE_POINTS_SQUARE_GOURAUD:
      case DRAW_MODE_POINTS_SQUARE_GOURAUD_AA:
      case DRAW_MODE_POINTS_ROUND_GOURAUD:
      case DRAW_MODE_POINTS_ROUND_GOURAUD_AA:
#ifdef SHADERVG_GL_VERTEX_ID
#ifdef SHADERVG_USE_DEFAULT_POINT_14_2
         sdvg_Attrib2fx(_x, _y);
#else
         sdvg_Attrib2f(_x, _y);
#endif // SHADERVG_USE_DEFAULT_POINT_14_2
#else
         for(sUI i = 0u; i < 6u; i++)
         {
            Dstream_write_i16(attrib_write_buffer, i);
            sdvg_WriteC32AsRGBA8(attrib_write_buffer, last_attrib_argb);
#ifdef SHADERVG_USE_DEFAULT_POINT_14_2
            sdvg_Attrib2fx(_x, _y);
#else
            sdvg_Attrib2f(_x, _y);
#endif // SHADERVG_USE_DEFAULT_POINT_14_2
         }
#endif // SHADERVG_GL_VERTEX_ID
         break;
   }

   Dsdvg_debugprintfvv("[trc] sdvg_Vertex2f: current_draw_vertex_index=%u\n", current_draw_vertex_index);
   current_draw_vertex_index++;
}

void YAC_CALL sdvg_Vertex2x(sS16 _x, sS16 _y) {
   // Dprintf("xxx Vertex2x: (%f;%f)\n", _x*0.25f, _y*0.25f);

   // (todo) use fxnptr ?
   switch(current_draw_mode)
   {
      default:
      case DRAW_MODE_NONE_32:
      case DRAW_MODE_TRIANGLES_32:
      case DRAW_MODE_TRIANGLE_FAN_32:
      case DRAW_MODE_TRIANGLE_STRIP_32:
         sdvg_Attrib2xf(_x, _y);
         break;

      case DRAW_MODE_NONE:
      case DRAW_MODE_TRIANGLES:
      case DRAW_MODE_TRIANGLE_FAN:
      case DRAW_MODE_TRIANGLE_STRIP:
#ifdef SHADERVG_USE_DEFAULT_TRIANGLE_14_2
         sdvg_Attrib2i16(_x, _y);
#else
         sdvg_Attrib2xf(_x, _y);
#endif // SHADERVG_USE_DEFAULT_TRIANGLE_14_2
         break;

      case DRAW_MODE_NONE_14_2:
      case DRAW_MODE_TRIANGLES_14_2:
      case DRAW_MODE_TRIANGLE_FAN_14_2:
      case DRAW_MODE_TRIANGLE_STRIP_14_2:
#ifdef SHADERVG_USE_DEFAULT_TRIANGLE_14_2
         sdvg_Attrib2i16(_x, _y);
#else
         sdvg_Attrib2xf(_x, _y);
#endif // SHADERVG_USE_DEFAULT_TRIANGLE_14_2
         break;

      case DRAW_MODE_POLYGON:
#ifdef SHADERVG_USE_DEFAULT_POLYGON_14_2
         sdvg_Attrib2i16(_x, _y);
#else
         sdvg_Attrib2xf(_x, _y);
#endif // SHADERVG_USE_DEFAULT_POLYGON_14_2
         break;

      case DRAW_MODE_POLYGON_32:
         sdvg_Attrib2xf(_x, _y);
         break;

      case DRAW_MODE_POLYGON_14_2:
         sdvg_Attrib2i16(_x, _y);
         break;

      case DRAW_MODE_POLYGON_AA:
         if(-99999999.0f == draw_first_x)
         {
            draw_first_x = _x*0.25f;
            draw_first_y = _y*0.25f;
         }
#ifdef SHADERVG_USE_DEFAULT_POLYGON_14_2
         sdvg_Attrib2i16(_x, _y);
#else
         sdvg_Attrib2xf(_x, _y);
#endif // SHADERVG_USE_DEFAULT_POLYGON_14_2
         break;

      case DRAW_MODE_POLYGON_AA_32:
         if(-99999999.0f == draw_first_x)
         {
            draw_first_x = _x * 0.25f;
            draw_first_y = _y * 0.25f;
         }
         sdvg_Attrib2xf(_x, _y);
         break;

      case DRAW_MODE_POLYGON_AA_14_2:
         if(-99999999.0f == draw_first_x)
         {
            draw_first_x = _x * 0.25f;
            draw_first_y = _y * 0.25f;
         }
         sdvg_Attrib2i16(_x, _y);
         break;

      case DRAW_MODE_LINE_STRIP:
      case DRAW_MODE_LINE_STRIP_AA:
#ifdef SHADERVG_GL_VERTEX_ID
#ifdef SHADERVG_USE_DEFAULT_LINE_14_2
         sdvg_Attrib2i16(_x, _y);
#else
         sdvg_Attrib2xf(_x, _y);
#endif // SHADERVG_USE_DEFAULT_LINE_14_2
#else
         for(sUI i = 0u; i < 6u; i++)
         {
            Dstream_write_i16(attrib_write_buffer, (current_draw_vertex_write_index++ % 6u));
#ifdef SHADERVG_USE_DEFAULT_LINE_14_2
            sdvg_Attrib2i16(_x, _y);
#else
            sdvg_Attrib2xf(_x, _y);
#endif // SHADERVG_USE_DEFAULT_LINE_14_2
         }
#endif // SHADERVG_GL_VERTEX_ID
         break;

      case DRAW_MODE_LINES:
      case DRAW_MODE_LINES_AA:
#ifdef SHADERVG_USE_DEFAULT_LINE_14_2
         loc_BufferAddLinesPointFlat14_2(attrib_write_buffer, _x, _y);
#else
         loc_BufferAddLinesPointFlat32(attrib_write_buffer, _x, _y);
#endif // SHADERVG_USE_DEFAULT_LINE_14_2
         break;

      case DRAW_MODE_LINES_GOURAUD:
      case DRAW_MODE_LINES_GOURAUD_AA:
#ifdef SHADERVG_USE_DEFAULT_LINE_14_2
         loc_BufferAddLinesPointGouraud14_2(attrib_write_buffer, _x, _y);
#else
         loc_BufferAddLinesPointGouraud32(attrib_write_buffer, _x, _y);
#endif // SHADERVG_USE_DEFAULT_LINE_14_2
         break;

      case DRAW_MODE_LINES_PATTERN:
      case DRAW_MODE_LINES_PATTERN_AA:
#ifdef SHADERVG_USE_DEFAULT_LINE_14_2
         loc_BufferAddLinesPointPattern14_2(attrib_write_buffer, _x, _y);
#else
         loc_BufferAddLinesPointPattern32(attrib_write_buffer, _x, _y);
#endif // SHADERVG_USE_DEFAULT_LINE_14_2
         break;

#ifdef SHADERVG_LINE_JOINTS
      case DRAW_MODE_LINE_STRIP_BEVEL:
      case DRAW_MODE_LINE_STRIP_BEVEL_CLOSED:
      case DRAW_MODE_LINE_STRIP_BEVEL_AA:
      case DRAW_MODE_LINE_STRIP_BEVEL_AA_CLOSED:
#ifdef SHADERVG_USE_DEFAULT_LINE_14_2
         sdvg_Attrib2i16(_x, _y);
#else
         sdvg_Attrib2xf(_x, _y);
#endif // SHADERVG_USE_DEFAULT_LINE_14_2
         break;
#endif // SHADERVG_LINE_JOINTS

      case DRAW_MODE_LINE_STRIP_PATTERN:
      case DRAW_MODE_LINE_STRIP_PATTERN_AA:
      case DRAW_MODE_LINE_STRIP_PATTERN_DECAL:
      case DRAW_MODE_LINE_STRIP_PATTERN_DECAL_AA:
#ifdef SHADERVG_LINE_JOINTS
      case DRAW_MODE_LINE_STRIP_PATTERN_BEVEL:
      case DRAW_MODE_LINE_STRIP_PATTERN_BEVEL_CLOSED:
      case DRAW_MODE_LINE_STRIP_PATTERN_BEVEL_AA:
      case DRAW_MODE_LINE_STRIP_PATTERN_BEVEL_AA_CLOSED:
      case DRAW_MODE_LINE_STRIP_PATTERN_DECAL_BEVEL:
      case DRAW_MODE_LINE_STRIP_PATTERN_DECAL_BEVEL_CLOSED:
      case DRAW_MODE_LINE_STRIP_PATTERN_DECAL_BEVEL_AA:
      case DRAW_MODE_LINE_STRIP_PATTERN_DECAL_BEVEL_AA_CLOSED:
      case DRAW_MODE_LINE_STRIP_PATTERN_MITER:
      case DRAW_MODE_LINE_STRIP_PATTERN_MITER_CLOSED:
      case DRAW_MODE_LINE_STRIP_PATTERN_MITER_AA:
      case DRAW_MODE_LINE_STRIP_PATTERN_MITER_AA_CLOSED:
      case DRAW_MODE_LINE_STRIP_PATTERN_DECAL_MITER:
      case DRAW_MODE_LINE_STRIP_PATTERN_DECAL_MITER_CLOSED:
      case DRAW_MODE_LINE_STRIP_PATTERN_DECAL_MITER_AA:
      case DRAW_MODE_LINE_STRIP_PATTERN_DECAL_MITER_AA_CLOSED:
#endif // SHADERVG_LINE_JOINTS
#ifdef SHADERVG_USE_DEFAULT_LINE_14_2
         loc_BufferLinePatternVertex2x(attrib_write_buffer, _x, _y);
#else
         loc_BufferLinePatternVertex2f(attrib_write_buffer, _x*0.25f, _y*0.25f);
#endif // SHADERVG_USE_DEFAULT_LINE_14_2
         break;

#ifdef SHADERVG_LINE_JOINTS
      case DRAW_MODE_LINE_STRIP_MITER:
      case DRAW_MODE_LINE_STRIP_MITER_CLOSED:
      case DRAW_MODE_LINE_STRIP_MITER_AA:
      case DRAW_MODE_LINE_STRIP_MITER_AA_CLOSED:
#ifdef SHADERVG_USE_DEFAULT_LINE_14_2
         sdvg_Attrib2i16(_x, _y);
#else
         sdvg_Attrib2xf(_x, _y);
#endif // SHADERVG_USE_DEFAULT_LINE_14_2
         break;
#endif // SHADERVG_LINE_JOINTS

      case DRAW_MODE_POINTS_SQUARE:
      case DRAW_MODE_POINTS_SQUARE_AA:
      case DRAW_MODE_POINTS_ROUND:
      case DRAW_MODE_POINTS_ROUND_AA:
#ifdef SHADERVG_GL_VERTEX_ID
#ifdef SHADERVG_USE_DEFAULT_POINT_14_2
         sdvg_Attrib2i16(_x, _y);
#else
         sdvg_Attrib2xf(_x, _y);
#endif // SHADERVG_USE_DEFAULT_POINT_14_2
#else
         for(sUI i = 0u; i < 6u; i++)
         {
            Dstream_write_i16(attrib_write_buffer, (current_draw_vertex_write_index++ % 6u));
#ifdef SHADERVG_USE_DEFAULT_POINT_14_2
            sdvg_Attrib2i16(_x, _y);
#else
            sdvg_Attrib2xf(_x, _y);
#endif // SHADERVG_USE_DEFAULT_POINT_14_2
         }
#endif // SHADERVG_GL_VERTEX_ID
         break;

      case DRAW_MODE_POINTS_SQUARE_GOURAUD:
      case DRAW_MODE_POINTS_SQUARE_GOURAUD_AA:
      case DRAW_MODE_POINTS_ROUND_GOURAUD:
      case DRAW_MODE_POINTS_ROUND_GOURAUD_AA:
#ifdef SHADERVG_GL_VERTEX_ID
#ifdef SHADERVG_USE_DEFAULT_POINT_14_2
         sdvg_Attrib2i16(_x, _y);
#else
         sdvg_Attrib2xf(_x, _y);
#endif // SHADERVG_USE_DEFAULT_POINT_14_2
#else
         for(sUI i = 0u; i < 6u; i++)
         {
            Dstream_write_i16(attrib_write_buffer, i);
            sdvg_WriteC32AsRGBA8(attrib_write_buffer, last_attrib_argb);
#ifdef SHADERVG_USE_DEFAULT_POINT_14_2
            sdvg_Attrib2i16(_x, _y);
#else
            sdvg_Attrib2xf(_x, _y);
#endif // SHADERVG_USE_DEFAULT_POINT_14_2
         }
#endif // SHADERVG_GL_VERTEX_ID
         break;
   }

   current_draw_vertex_index++;
}

#ifdef SHADERVG_SCRIPT_API
void YAC_CALL _sdvg_Vertex2x(sSI _x, sSI _y) {
   sdvg_Vertex2x(sS16(_x), sS16(_y));
}
#endif // SHADERVG_SCRIPT_API

void YAC_CALL sdvg_TexCoord2f(sF32 _u, sF32 _v) {
   // (todo) convert as required
   sdvg_Attrib2f(_u, _v);
}

void YAC_CALL sdvg_Attrib3f(sF32 _f1, sF32 _f2, sF32 _f3) {
   Dstream_write_f32(attrib_write_buffer, _f1);
   Dstream_write_f32(attrib_write_buffer, _f2);
   Dstream_write_f32(attrib_write_buffer, _f3);
}

void YAC_CALL sdvg_Attrib3i16(sS16 _i1, sS16 _i2, sS16 _i3) {
   Dstream_write_s16(attrib_write_buffer, _i1);
   Dstream_write_s16(attrib_write_buffer, _i2);
   Dstream_write_s16(attrib_write_buffer, _i3);
}

#ifdef SHADERVG_SCRIPT_API
void YAC_CALL _sdvg_Attrib3i16(sSI _i1, sSI _i2, sSI _i3) {
   Dstream_write_s16(attrib_write_buffer, sS16(_i1));
   Dstream_write_s16(attrib_write_buffer, sS16(_i2));
   Dstream_write_s16(attrib_write_buffer, sS16(_i3));
}
#endif // SHADERVG_SCRIPT_API

void YAC_CALL sdvg_Attrib3fx(sF32 _f1, sF32 _f2, sF32 _f3) {
   Dstream_write_s16(attrib_write_buffer, sS16(4.0f * _f1));
   Dstream_write_s16(attrib_write_buffer, sS16(4.0f * _f2));
   Dstream_write_s16(attrib_write_buffer, sS16(4.0f * _f3));
}

void YAC_CALL sdvg_Attrib3xf(sS16 _i1, sS16 _i2, sS16 _i3) {
   Dstream_write_f32(attrib_write_buffer, _i1 * 0.25f);
   Dstream_write_f32(attrib_write_buffer, _i2 * 0.25f);
   Dstream_write_f32(attrib_write_buffer, _i3 * 0.25f);
}

#ifdef SHADERVG_SCRIPT_API
void YAC_CALL _sdvg_Attrib3xf(sSI _f1, sSI _f2, sSI _f3) {
   Dstream_write_f32(attrib_write_buffer, sS16(_f1) * 0.25f);
   Dstream_write_f32(attrib_write_buffer, sS16(_f2) * 0.25f);
   Dstream_write_f32(attrib_write_buffer, sS16(_f3) * 0.25f);
}
#endif // SHADERVG_SCRIPT_API

void YAC_CALL sdvg_Vertex3f(sF32 _x, sF32 _y, sF32 _z) {
   // (todo) convert as required
   sdvg_Attrib3f(_x, _y, _z);
}

void YAC_CALL sdvg_Vertex3x(sS16 _x, sS16 _y, sS16 _z) {
   // (todo) convert as required
   sdvg_Attrib3i16(_x, _y, _z);
}

#ifdef SHADERVG_SCRIPT_API
void YAC_CALL _sdvg_Vertex3x(sSI _x, sSI _y, sSI _z) {
   sdvg_Vertex3x(sS16(_x), sS16(_y), sS16(_z));
}
#endif // SHADERVG_SCRIPT_API

void YAC_CALL sdvg_Color3f(sF32 _r, sF32 _g, sF32 _b) {
   // (todo) convert as required
   sdvg_Attrib3f(_r, _g, _b);
}

void YAC_CALL sdvg_Attrib4f(sF32 _f1, sF32 _f2, sF32 _f3, sF32 _f4) {
   Dstream_write_f32(attrib_write_buffer, _f1);
   Dstream_write_f32(attrib_write_buffer, _f2);
   Dstream_write_f32(attrib_write_buffer, _f3);
   Dstream_write_f32(attrib_write_buffer, _f4);
}

void YAC_CALL sdvg_Attrib4i16(sS16 _i1, sS16 _i2, sS16 _i3, sS16 _i4) {
   Dstream_write_s16(attrib_write_buffer, _i1);
   Dstream_write_s16(attrib_write_buffer, _i2);
   Dstream_write_s16(attrib_write_buffer, _i3);
   Dstream_write_s16(attrib_write_buffer, _i4);
}

#ifdef SHADERVG_SCRIPT_API
void YAC_CALL _sdvg_Attrib4i16(sSI _i1, sSI _i2, sSI _i3, sSI _i4) {
   Dstream_write_s16(attrib_write_buffer, sS16(_i1));
   Dstream_write_s16(attrib_write_buffer, sS16(_i2));
   Dstream_write_s16(attrib_write_buffer, sS16(_i3));
   Dstream_write_s16(attrib_write_buffer, sS16(_i4));
}
#endif // SHADERVG_SCRIPT_API

void YAC_CALL sdvg_Attrib4fx(sF32 _f1, sF32 _f2, sF32 _f3, sF32 _f4) {
   Dstream_write_s16(attrib_write_buffer, sS16(4.0f * _f1));
   Dstream_write_s16(attrib_write_buffer, sS16(4.0f * _f2));
   Dstream_write_s16(attrib_write_buffer, sS16(4.0f * _f3));
   Dstream_write_s16(attrib_write_buffer, sS16(4.0f * _f4));
}

void YAC_CALL sdvg_Attrib4xf(sS16 _i1, sS16 _i2, sS16 _i3, sS16 _i4) {
   Dstream_write_f32(attrib_write_buffer, _i1 * 0.25f);
   Dstream_write_f32(attrib_write_buffer, _i2 * 0.25f);
   Dstream_write_f32(attrib_write_buffer, _i3 * 0.25f);
   Dstream_write_f32(attrib_write_buffer, _i4 * 0.25f);
}

#ifdef SHADERVG_SCRIPT_API
void YAC_CALL _sdvg_Attrib4xf(sSI _i1, sSI _i2, sSI _i3, sSI _i4) {
   Dstream_write_f32(attrib_write_buffer, sS16(_i1) * 0.25f);
   Dstream_write_f32(attrib_write_buffer, sS16(_i2) * 0.25f);
   Dstream_write_f32(attrib_write_buffer, sS16(_i3) * 0.25f);
   Dstream_write_f32(attrib_write_buffer, sS16(_i4) * 0.25f);
}
#endif // SHADERVG_SCRIPT_API

void YAC_CALL sdvg_Color4f(sF32 _r, sF32 _g, sF32 _b, sF32 _a) {
   // (todo) convert as required
   sdvg_Attrib4f(_r, _g, _b, _a);
}

void YAC_CALL sdvg_AttribARGB(sUI _c32) {
#ifdef SHADERVG_GL_VERTEX_ID
   // (todo) convert as required
   sdvg_WriteC32AsRGBA8(attrib_write_buffer, _c32);
#else
   if(b_current_draw_mode_gouraud)
   {
      last_attrib_argb = _c32;
   }
   else
   {
      sdvg_WriteC32AsRGBA8(attrib_write_buffer, _c32);
   }
#endif // SHADERVG_GL_VERTEX_ID;
}

void YAC_CALL sdvg_ColorARGB(sUI _c32) {
#ifdef SHADERVG_GL_VERTEX_ID
   // (todo) convert as required
   sdvg_WriteC32AsRGBA8(attrib_write_buffer, _c32);
#else
   if(b_current_draw_mode_gouraud)
   {
      last_attrib_argb = _c32;
   }
   else
   {
      sdvg_WriteC32AsRGBA8(attrib_write_buffer, _c32);
   }
#endif // SHADERVG_GL_VERTEX_ID;
}

#ifdef SHADERVG_USE_SCRATCHBUFFERSUBDATA
void sdvg_int_UploadScratchToVBO(void) {
   const sUI off = current_draw_start_offset;
   const sUI len = scratch_buffer->io_offset - current_draw_start_offset;
   Dsdvg_debugprintfvv("[trc] sdvg_int_UploadScratchToVBO: offset=%u numBytes=%u\n", off, len);
   Dsdvg_glcall(zglBufferSubDataOffset(GL_ARRAY_BUFFER,
                                       off, len,
                                       scratch_buffer, off
                                       )
                );
}

void sdvg_int_UpdateScratchOffset(void) {
   current_draw_start_offset = scratch_buffer->io_offset;
}
#endif // SHADERVG_USE_SCRATCHBUFFERSUBDATA

void YAC_CALL sdvg_End(void) {
   if(GL_NONE != current_draw_mode || 0u != mapped_user_vbo_id)
   {
      sUI bytesAvail = 0u;
      sBool bSizeOk;

      if(DRAW_MODE_POLYGON_AA      == current_draw_mode ||
         DRAW_MODE_POLYGON_AA_32   == current_draw_mode ||
         DRAW_MODE_POLYGON_AA_14_2 == current_draw_mode
         )
      {
         // close AA polyline
         sdvg_Vertex2f(draw_first_x, draw_first_y);
      }

      if(0u == mapped_user_vbo_id && 0u != current_vbo_id)
      {
         if(current_vbo_id == scratch_vbo_id)
         {
            bytesAvail = attrib_write_buffer->io_offset - current_draw_start_offset;
            bSizeOk = (bytesAvail <= current_draw_num_bytes);
         }
         else
         {
            // pre-initialized VBO
            sUI bufSize;
            sBool bScratch = YAC_FALSE;
            loc_get_vbo_size(bufSize, bScratch);
            bSizeOk = (current_draw_num_bytes <= bufSize);
            // Dprintf("xxx sdvg_End: bScratch=%d bufSize=%u current_draw_num_bytes=%u bSizeOk=%d\n", bScratch, bufSize, current_draw_num_bytes, bSizeOk);
         }
      }
      else
      {
         // initializing VBO (don't draw)
         bytesAvail = attrib_write_buffer->io_offset - current_draw_start_offset;
         bSizeOk = (bytesAvail <= current_draw_num_bytes);
      }

      if(bSizeOk)
      {
         if(0u != current_vbo_id)
         {
            if(bytesAvail > 0u)
            {
#ifdef SHADERVG_USE_SCRATCHBUFFERSUBDATA
               if(scratch_vbo_id == current_vbo_id)
               {
                  Dsdvg_debugprintfvv("[trc] sdvg_End: call zglBufferSubDataOffset offset=%u bytesAvail=%u scratch_buffer->size=%u\n", current_draw_start_offset, bytesAvail, scratch_buffer->size);
                  UploadScratchToVBO();
               }
               else
#endif // SHADERVG_USE_SCRATCHBUFFERSUBDATA
               {
                  if(sdvg_int_b_glcore && 0u != mapped_user_vbo_id)
                  {
                     Dsdvg_glcall(glFlushMappedBufferRange(GL_ARRAY_BUFFER, current_draw_start_offset, bytesAvail));
                  }
               }
            }
         }

         Dsdvg_debugprintfvv("[trc] sdvg_End: drawMode=%d current_draw_vertex_index=%u\n", current_draw_mode, current_draw_vertex_index);
         if(0u == mapped_user_vbo_id && current_draw_vertex_index > 0)
         {
            Dsdvg_unmap_scratch_before_draw;

            switch(current_draw_mode)
            {
               default:
               case DRAW_MODE_TRIANGLES:
               case DRAW_MODE_TRIANGLES_32:
               case DRAW_MODE_TRIANGLES_14_2:
                  // Dprintf("xxx sdvg_End: call loc_UpdateShaderUniforms\n");
                  if(loc_UpdateShaderUniforms(YAC_FALSE/*bPolygon*/))
                  {
                     // Dprintf("xxx sdvg_End: call glDrawArrays mode=%d current_draw_vertex_index=%u\n", current_draw_mode, current_draw_vertex_index);
                     Dsdvg_handle_queued_attrib_enable_and_divisor();
                     Dsdvg_draw_arrays_vbo(GL_TRIANGLES, 0/*first*/, current_draw_vertex_index);
                  }
                  else
                  {
                     // Dprintf("xxx sdvg_End: loc_UpdateShaderUniforms FAILED\n");
                  }
                  break;

               case DRAW_MODE_TRIANGLE_STRIP:
               case DRAW_MODE_TRIANGLE_STRIP_32:
               case DRAW_MODE_TRIANGLE_STRIP_14_2:
                  // Dprintf("xxx sdvg_End: call loc_UpdateShaderUniforms\n");
                  if(loc_UpdateShaderUniforms(YAC_FALSE/*bPolygon*/))
                  {
                     // Dprintf("xxx sdvg_End: call glDrawArrays mode=%d current_draw_vertex_index=%u\n", current_draw_mode, current_draw_vertex_index);
                     Dsdvg_handle_queued_attrib_enable_and_divisor();
                     Dsdvg_draw_arrays_vbo(GL_TRIANGLE_STRIP, 0/*first*/, current_draw_vertex_index);
                  }
                  else
                  {
                     // Dprintf("xxx sdvg_End: loc_UpdateShaderUniforms FAILED\n");
                  }
                  break;

               case DRAW_MODE_TRIANGLE_FAN:
               case DRAW_MODE_TRIANGLE_FAN_32:
               case DRAW_MODE_TRIANGLE_FAN_14_2:
                  // Dprintf("xxx sdvg_End: call loc_UpdateShaderUniforms\n");
                  if(loc_UpdateShaderUniforms(YAC_FALSE/*bPolygon*/))
                  {
                     // Dprintf("xxx sdvg_End: call glDrawArrays mode=%d current_draw_vertex_index=%u\n", current_draw_mode, current_draw_vertex_index);
                     Dsdvg_handle_queued_attrib_enable_and_divisor();
                     Dsdvg_draw_arrays_vbo(GL_TRIANGLE_FAN, 0/*first*/, current_draw_vertex_index);
                  }
                  else
                  {
                     // Dprintf("xxx sdvg_End: loc_UpdateShaderUniforms FAILED\n");
                  }
                  break;

               case DRAW_MODE_POLYGON:
               case DRAW_MODE_POLYGON_32:
               case DRAW_MODE_POLYGON_14_2:
                  if(loc_UpdateShaderUniforms(YAC_TRUE/*bPolygon*/))
                  {
#if defined(SHADERVG_HW_NPOLYGONS) && defined(GL_TES_npolygons)
                     loc_drawTESDaveNXPolygon(current_draw_vertex_index/*numVerts*/);
#elif defined(SHADERVG_STENCIL_POLYGONS)
                     if(b_fillrule_nonzero)
                        loc_drawStencilPolygonNonZero(current_draw_vertex_index/*numVerts*/);
                     else
                        loc_drawStencilPolygonEvenOdd(current_draw_vertex_index/*numVerts*/);
#else
#error SHADERVG_STENCIL_POLYGONS is not enabled and GL_TES_npolygons is not available
#endif // SHADERVG_HW_NPOLYGONS && GL_TES_npolygons
                  }
                  break;

               case DRAW_MODE_POLYGON_AA:
                  if(loc_UpdateShaderUniforms(YAC_TRUE/*bPolygon*/))
                  {
                     if(current_draw_vertex_index >= 4u)
                     {
                        // Draw interior
#if defined(SHADERVG_HW_NPOLYGONS) && defined(GL_TES_npolygons)
                        loc_drawTESDaveNXPolygon(current_draw_vertex_index - 1u/*numVerts*/);
#elif defined(SHADERVG_STENCIL_POLYGONS)
                        Dsdvg_tracecallv("xxx POLYGON_AA: draw inner shape->name=\"%s\"\n", current_shape->getName());
                        if(b_fillrule_nonzero)
                           loc_drawStencilPolygonNonZero(current_draw_vertex_index - 1u/*numVerts*/);
                        else
                           loc_drawStencilPolygonEvenOdd(current_draw_vertex_index - 1u/*numVerts*/);
#else
#error SHADERVG_STENCIL_POLYGONS is not enabled and GL_TES_npolygons is not available
#endif // SHADERVG_HW_NPOLYGONS && GL_TES_npolygons
#if defined(SHADERVG_POLYGON_AA_OUTLINES) && defined(SHADERVG_GL_VERTEX_ID)
                        // Draw AA outline
                        const sF32 oldStrokeW = stroke_w;
                        const sF32 oldStrokeWScale = stroke_w_scale;
                        stroke_w_scale = 1.0f;
#ifdef SHADERVG_USE_DEFAULT_POLYGON_14_2
                        ShaderVG_Shape *shape = loc_get_default_line_strip_flat_aa_shape_14_2();
#else
                        ShaderVG_Shape *shape = loc_get_default_line_strip_flat_aa_shape_32();
#endif // SHADERVG_USE_DEFAULT_POLYGON_14_2
                        Dsdvg_tracecallv("xxx POLYGON_AA: draw outline shape->name=\"%s\" cFillGA=(%f;%f;%f;%f) cStrokeGA=(%f;%f;%f;%f)\n", shape->getName(), sdvg_int_color_fill_ga.r, sdvg_int_color_fill_ga.g, sdvg_int_color_fill_ga.b, sdvg_int_color_fill_ga.a, sdvg_int_color_stroke_ga.r, sdvg_int_color_stroke_ga.g, sdvg_int_color_stroke_ga.b, sdvg_int_color_stroke_ga.a);
                        stroke_w = SHADERVG_POLYGON_AA_STROKE_W;
                        loc_DrawLineStripFlatAAVBOPaint(0u/*vboId*/,
                                                        shape,
                                                        current_draw_start_offset,
                                                        current_draw_num_vertices,
#ifdef SHADERVG_USE_DEFAULT_POLYGON_14_2
                                                        YAC_TRUE/*b14_2*/,
#else
                                                        YAC_FALSE/*b14_2*/,
#endif // SHADERVG_USE_DEFAULT_POLYGON_14_2
                                                        YAC_FALSE/*bBevel*/,
                                                        YAC_FALSE/*bMiter*/,
                                                        b_aa/*bAA*/,
                                                        YAC_FALSE/*bSkipLastLineJoint*/
                                                        );
                        stroke_w = oldStrokeW;
                        stroke_w_scale = oldStrokeWScale;
#endif // defined(SHADERVG_POLYGON_AA_OUTLINES) && defined(SHADERVG_GL_VERTEX_ID)
                        loc_RebindCurrentShape();
                     }
                  }
                  break;

               case DRAW_MODE_POLYGON_AA_32:
                  if(loc_UpdateShaderUniforms(YAC_TRUE/*bPolygon*/))
                  {
                     if(current_draw_vertex_index >= 4u)
                     {
                        // Draw interior
#if defined(SHADERVG_HW_NPOLYGONS) && defined(GL_TES_npolygons)
                        loc_drawTESDaveNXPolygon(current_draw_vertex_index - 1u/*numVerts*/);
#elif defined(SHADERVG_STENCIL_POLYGONS)
                        if(b_fillrule_nonzero)
                           loc_drawStencilPolygonNonZero(current_draw_vertex_index - 1u/*numVerts*/);
                        else
                           loc_drawStencilPolygonEvenOdd(current_draw_vertex_index - 1u/*numVerts*/);
#else
#error SHADERVG_STENCIL_POLYGONS is not enabled and GL_TES_npolygons is not available
#endif // SHADERVG_HW_NPOLYGONS && GL_TES_npolygons
#if defined(SHADERVG_POLYGON_AA_OUTLINES) && defined(SHADERVG_GL_VERTEX_ID)
                        // Draw AA outline
                        const sF32 oldStrokeW = stroke_w;
                        const sF32 oldStrokeWScale = stroke_w_scale;
                        stroke_w_scale = 1.0f;
                        ShaderVG_Shape *shape = loc_get_default_line_strip_flat_aa_shape_32();
                        stroke_w = SHADERVG_POLYGON_AA_STROKE_W;
                        loc_DrawLineStripFlatAAVBOPaint(0u/*vboId*/,
                                                        shape,
                                                        current_draw_start_offset,
                                                        current_draw_num_vertices,
                                                        YAC_FALSE/*b14_2*/,
                                                        YAC_FALSE/*bBevel*/,
                                                        YAC_FALSE/*bMiter*/,
                                                        b_aa/*bAA*/,
                                                        YAC_FALSE/*bSkipLastLineJoint*/
                                                        );
                        stroke_w = oldStrokeW;
                        stroke_w_scale = oldStrokeWScale;
#endif // defined(SHADERVG_POLYGON_AA_OUTLINES) && defined(SHADERVG_GL_VERTEX_ID)
                        loc_RebindCurrentShape();
                     }
                  }
                  break;

               case DRAW_MODE_POLYGON_AA_14_2:
                  if(loc_UpdateShaderUniforms(YAC_TRUE/*bPolygon*/))
                  {
                     if(current_draw_vertex_index >= 4u)
                     {
                        // Draw interior
#if defined(SHADERVG_HW_NPOLYGONS) && defined(GL_TES_npolygons)
                        loc_drawTESDaveNXPolygon(current_draw_vertex_index - 1u/*numVerts*/);
#elif defined(SHADERVG_STENCIL_POLYGONS)
                        if(b_fillrule_nonzero)
                           loc_drawStencilPolygonNonZero(current_draw_vertex_index - 1u/*numVerts*/);
                        else
                           loc_drawStencilPolygonEvenOdd(current_draw_vertex_index - 1u/*numVerts*/);
#else
#error SHADERVG_STENCIL_POLYGONS is not enabled and GL_TES_npolygons is not available
#endif // SHADERVG_HW_NPOLYGONS && GL_TES_npolygons
#if defined(SHADERVG_POLYGON_AA_OUTLINES) && defined(SHADERVG_GL_VERTEX_ID)
                        // Draw AA outline
                        const sF32 oldStrokeW = stroke_w;
                        const sF32 oldStrokeWScale = stroke_w_scale;
                        stroke_w_scale = 1.0f;
                        ShaderVG_Shape *shape = loc_get_default_line_strip_flat_aa_shape_14_2();
                        stroke_w = SHADERVG_POLYGON_AA_STROKE_W;
                        loc_DrawLineStripFlatAAVBOPaint(0u/*vboId*/,
                                                        shape,
                                                        current_draw_start_offset,
                                                        current_draw_num_vertices,
                                                        YAC_TRUE/*b14_2*/,
                                                        YAC_FALSE/*bBevel*/,
                                                        YAC_FALSE/*bMiter*/,
                                                        b_aa/*bAA*/,
                                                        YAC_FALSE/*bSkipLastLineJoint*/
                                                        );
                        stroke_w = oldStrokeW;
                        stroke_w_scale = oldStrokeWScale;
#endif // defined(SHADERVG_POLYGON_AA_OUTLINES) && defined(SHADERVG_GL_VERTEX_ID)
                        loc_RebindCurrentShape();
                     }
                  }
                  break;

               case DRAW_MODE_LINE_STRIP:
#ifdef SHADERVG_GL_VERTEX_ID
#ifdef SHADERVG_USE_DEFAULT_LINE_14_2
                  sdvg_DrawLineStripFlatVBO14_2(current_vbo_id,
                                                current_draw_start_offset,
#ifdef SHADERVG_LINE_JOINTS
                                                current_draw_vertex_index
#else
                                                current_draw_vertex_index - loc_line_strip_sub_num_points
#endif // SHADERVG_LINE_JOINTS
                                                );
#else
                  sdvg_DrawLineStripFlatVBO32(current_vbo_id,
                                              current_draw_start_offset,
#ifdef SHADERVG_LINE_JOINTS
                                                current_draw_vertex_index
#else
                                                current_draw_vertex_index - loc_line_strip_sub_num_points
#endif // SHADERVG_LINE_JOINTS
                                              );
#endif // SHADERVG_USE_DEFAULT_LINE_14_2
#else
                  {
                     sBool bAA = b_aa;
                     b_aa = YAC_FALSE;
                     // support paints
#ifdef SHADERVG_USE_DEFAULT_LINE_14_2
                     sdvg_DrawLineStripFlatAAVBO14_2(current_vbo_id,
                                                     current_draw_start_offset,
#ifdef SHADERVG_LINE_JOINTS
                                                     current_draw_vertex_index
#else
                                                     current_draw_vertex_index - loc_line_strip_sub_num_points
#endif // SHADERVG_LINE_JOINTS
                                                     );
#else
                     sdvg_DrawLineStripFlatAAVBO32(current_vbo_id,
                                                   current_draw_start_offset,
#ifdef SHADERVG_LINE_JOINTS
                                                   current_draw_vertex_index
#else
                                                   current_draw_vertex_index - loc_line_strip_sub_num_points
#endif // SHADERVG_LINE_JOINTS
                                                   );
#endif // SHADERVG_USE_DEFAULT_LINE_14_2
                     b_aa = bAA;
                  }
#endif // SHADERVG_GL_VERTEX_ID

                  break;

                case DRAW_MODE_LINE_STRIP_AA:
#ifdef SHADERVG_USE_DEFAULT_LINE_14_2
                  sdvg_DrawLineStripFlatAAVBO14_2(current_vbo_id,
                                                  current_draw_start_offset,
#ifdef SHADERVG_LINE_JOINTS
                                                  current_draw_vertex_index
#else
                                                  current_draw_vertex_index - loc_line_strip_sub_num_points
#endif // SHADERVG_LINE_JOINTS
                                                  );
#else
                  sdvg_DrawLineStripFlatAAVBO32(current_vbo_id,
                                                current_draw_start_offset,
#ifdef SHADERVG_LINE_JOINTS
                                                current_draw_vertex_index
#else
                                                current_draw_vertex_index - loc_line_strip_sub_num_points
#endif // SHADERVG_LINE_JOINTS
                                                );
#endif // SHADERVG_USE_DEFAULT_LINE_14_2
                  break;

               case DRAW_MODE_LINE_STRIP_PATTERN:
#ifdef SHADERVG_USE_DEFAULT_LINE_14_2
                  sdvg_DrawLineStripPatternVBO14_2(current_vbo_id,
                                                   current_draw_start_offset,
#ifdef SHADERVG_LINE_JOINTS
                                                   current_draw_vertex_index
#else
                                                   current_draw_vertex_index - loc_line_strip_sub_num_points
#endif // SHADERVG_LINE_JOINTS
                                                   );
#else
                  sdvg_DrawLineStripPatternVBO32(current_vbo_id,
                                                 current_draw_start_offset,
#ifdef SHADERVG_LINE_JOINTS
                                                 current_draw_vertex_index
#else
                                                 current_draw_vertex_index - loc_line_strip_sub_num_points
#endif // SHADERVG_LINE_JOINTS
                                                 );
#endif // SHADERVG_USE_DEFAULT_LINE_14_2
                  break;

               case DRAW_MODE_LINE_STRIP_PATTERN_AA:
#ifdef SHADERVG_USE_DEFAULT_LINE_14_2
                  sdvg_DrawLineStripPatternAAVBO14_2(current_vbo_id,
                                                     current_draw_start_offset,
#ifdef SHADERVG_LINE_JOINTS
                                                     current_draw_vertex_index
#else
                                                     current_draw_vertex_index - loc_line_strip_sub_num_points
#endif // SHADERVG_LINE_JOINTS
                                                     );
#else
                  sdvg_DrawLineStripPatternAAVBO32(current_vbo_id,
                                                   current_draw_start_offset,
#ifdef SHADERVG_LINE_JOINTS
                                                   current_draw_vertex_index
#else
                                                   current_draw_vertex_index - loc_line_strip_sub_num_points
#endif // SHADERVG_LINE_JOINTS
                                                   );
#endif // SHADERVG_USE_DEFAULT_LINE_14_2
                  break;

               case DRAW_MODE_LINE_STRIP_PATTERN_DECAL:
#ifdef SHADERVG_USE_DEFAULT_LINE_14_2
                  sdvg_DrawLineStripPatternDecalVBO14_2(current_vbo_id,
                                                        current_draw_start_offset,
#ifdef SHADERVG_LINE_JOINTS
                                                        current_draw_vertex_index
#else
                                                        current_draw_vertex_index - loc_line_strip_sub_num_points
#endif // SHADERVG_LINE_JOINTS
                                                        );
#else
                  sdvg_DrawLineStripPatternDecalVBO32(current_vbo_id,
                                                      current_draw_start_offset,
#ifdef SHADERVG_LINE_JOINTS
                                                      current_draw_vertex_index
#else
                                                      current_draw_vertex_index - loc_line_strip_sub_num_points
#endif // SHADERVG_LINE_JOINTS
                                                      );
#endif // SHADERVG_USE_DEFAULT_LINE_14_2
                  break;

               case DRAW_MODE_LINE_STRIP_PATTERN_DECAL_AA:
#ifdef SHADERVG_USE_DEFAULT_LINE_14_2
                  sdvg_DrawLineStripPatternDecalAAVBO14_2(current_vbo_id,
                                                          current_draw_start_offset,
#ifdef SHADERVG_LINE_JOINTS
                                                          current_draw_vertex_index
#else
                                                          current_draw_vertex_index - loc_line_strip_sub_num_points
#endif // SHADERVG_LINE_JOINTS
                                                          );
#else
                  sdvg_DrawLineStripPatternDecalAAVBO32(current_vbo_id,
                                                        current_draw_start_offset,
#ifdef SHADERVG_LINE_JOINTS
                                                        current_draw_vertex_index
#else
                                                        current_draw_vertex_index - loc_line_strip_sub_num_points
#endif // SHADERVG_LINE_JOINTS
                                                        );
#endif // SHADERVG_USE_DEFAULT_LINE_14_2
                  break;

#ifdef SHADERVG_LINE_JOINTS
               case DRAW_MODE_LINE_STRIP_BEVEL:
#ifdef SHADERVG_USE_DEFAULT_LINE_14_2
                  sdvg_DrawLineStripFlatBevelVBO14_2(current_vbo_id,
                                                     current_draw_start_offset,
                                                     current_draw_vertex_index,
                                                     YAC_TRUE/*bSkipLastLineJoint*/
                                                     );
#else
                  sdvg_DrawLineStripFlatBevelVBO32(current_vbo_id,
                                                   current_draw_start_offset,
                                                   current_draw_vertex_index,
                                                   YAC_TRUE/*bSkipLastLineJoint*/
                                                   );
#endif // SHADERVG_USE_DEFAULT_LINE_14_2
                  break;
#endif // SHADERVG_LINE_JOINTS

#ifdef SHADERVG_LINE_JOINTS
               case DRAW_MODE_LINE_STRIP_BEVEL_CLOSED:
#ifdef SHADERVG_USE_DEFAULT_LINE_14_2
                  sdvg_DrawLineStripFlatBevelVBO14_2(current_vbo_id,
                                                     current_draw_start_offset,
                                                     current_draw_vertex_index,
                                                     YAC_FALSE/*bSkipLastLineJoint*/
                                                     );
#else
                  sdvg_DrawLineStripFlatBevelVBO32(current_vbo_id,
                                                   current_draw_start_offset,
                                                   current_draw_vertex_index,
                                                   YAC_FALSE/*bSkipLastLineJoint*/
                                                   );
#endif // SHADERVG_USE_DEFAULT_LINE_14_2
                  break;
#endif // SHADERVG_LINE_JOINTS

#ifdef SHADERVG_LINE_JOINTS
               case DRAW_MODE_LINE_STRIP_BEVEL_AA:
#ifdef SHADERVG_USE_DEFAULT_LINE_14_2
                  sdvg_DrawLineStripFlatBevelAAVBO14_2(current_vbo_id,
                                                       current_draw_start_offset,
                                                       current_draw_vertex_index,
                                                       YAC_TRUE/*bSkipLastLineJoint*/
                                                       );
#else
                  sdvg_DrawLineStripFlatBevelAAVBO32(current_vbo_id,
                                                     current_draw_start_offset,
                                                     current_draw_vertex_index,
                                                     YAC_TRUE/*bSkipLastLineJoint*/
                                                     );
#endif // SHADERVG_USE_DEFAULT_LINE_14_2
                  break;
#endif // SHADERVG_LINE_JOINTS

#ifdef SHADERVG_LINE_JOINTS
               case DRAW_MODE_LINE_STRIP_BEVEL_AA_CLOSED:
#ifdef SHADERVG_USE_DEFAULT_LINE_14_2
                  sdvg_DrawLineStripFlatBevelAAVBO14_2(current_vbo_id,
                                                       current_draw_start_offset,
                                                       current_draw_vertex_index,
                                                       YAC_FALSE/*bSkipLastLineJoint*/
                                                       );
#else
                  sdvg_DrawLineStripFlatBevelAAVBO32(current_vbo_id,
                                                     current_draw_start_offset,
                                                     current_draw_vertex_index,
                                                     YAC_FALSE/*bSkipLastLineJoint*/
                                                     );
#endif // SHADERVG_USE_DEFAULT_LINE_14_2
                  break;
#endif // SHADERVG_LINE_JOINTS

#ifdef SHADERVG_LINE_JOINTS
               case DRAW_MODE_LINE_STRIP_PATTERN_BEVEL:
#ifdef SHADERVG_USE_DEFAULT_LINE_14_2
                  sdvg_DrawLineStripPatternBevelVBO14_2(current_vbo_id,
                                                        current_draw_start_offset,
                                                        current_draw_vertex_index,
                                                        YAC_TRUE/*bSkipLastLineJoint*/
                                                        );
#else
                  sdvg_DrawLineStripPatternBevelVBO32(current_vbo_id,
                                                      current_draw_start_offset,
                                                      current_draw_vertex_index,
                                                      YAC_TRUE/*bSkipLastLineJoint*/
                                                      );
#endif // SHADERVG_USE_DEFAULT_LINE_14_2
                  break;
#endif // SHADERVG_LINE_JOINTS

#ifdef SHADERVG_LINE_JOINTS
               case DRAW_MODE_LINE_STRIP_PATTERN_BEVEL_CLOSED:
#ifdef SHADERVG_USE_DEFAULT_LINE_14_2
                  sdvg_DrawLineStripPatternBevelVBO14_2(current_vbo_id,
                                                        current_draw_start_offset,
                                                        current_draw_vertex_index,
                                                        YAC_FALSE/*bSkipLastLineJoint*/
                                                        );
#else
                  sdvg_DrawLineStripPatternBevelVBO32(current_vbo_id,
                                                      current_draw_start_offset,
                                                      current_draw_vertex_index,
                                                      YAC_FALSE/*bSkipLastLineJoint*/
                                                      );
#endif // SHADERVG_USE_DEFAULT_LINE_14_2
                  break;
#endif // SHADERVG_LINE_JOINTS

#ifdef SHADERVG_LINE_JOINTS
               case DRAW_MODE_LINE_STRIP_PATTERN_BEVEL_AA:
#ifdef SHADERVG_USE_DEFAULT_LINE_14_2
                  sdvg_DrawLineStripPatternBevelAAVBO14_2(current_vbo_id,
                                                          current_draw_start_offset,
                                                          current_draw_vertex_index,
                                                          YAC_TRUE/*bSkipLastLineJoint*/
                                                          );
#else
                  sdvg_DrawLineStripPatternBevelAAVBO32(current_vbo_id,
                                                        current_draw_start_offset,
                                                        current_draw_vertex_index,
                                                        YAC_TRUE/*bSkipLastLineJoint*/
                                                        );
#endif // SHADERVG_USE_DEFAULT_LINE_14_2
                  break;
#endif // SHADERVG_LINE_JOINTS

#ifdef SHADERVG_LINE_JOINTS
               case DRAW_MODE_LINE_STRIP_PATTERN_BEVEL_AA_CLOSED:
#ifdef SHADERVG_USE_DEFAULT_LINE_14_2
                  sdvg_DrawLineStripPatternBevelAAVBO14_2(current_vbo_id,
                                                          current_draw_start_offset,
                                                          current_draw_vertex_index,
                                                          YAC_FALSE/*bSkipLastLineJoint*/
                                                          );
#else
                  sdvg_DrawLineStripPatternBevelAAVBO32(current_vbo_id,
                                                        current_draw_start_offset,
                                                        current_draw_vertex_index,
                                                        YAC_FALSE/*bSkipLastLineJoint*/
                                                        );
#endif // SHADERVG_USE_DEFAULT_LINE_14_2
                  break;
#endif // SHADERVG_LINE_JOINTS

#ifdef SHADERVG_LINE_JOINTS
               case DRAW_MODE_LINE_STRIP_PATTERN_DECAL_BEVEL:
#ifdef SHADERVG_USE_DEFAULT_LINE_14_2
                  sdvg_DrawLineStripPatternDecalBevelVBO14_2(current_vbo_id,
                                                             current_draw_start_offset,
                                                             current_draw_vertex_index,
                                                             YAC_TRUE/*bSkipLastLineJoint*/
                                                             );
#else
                  sdvg_DrawLineStripPatternDecalBevelVBO32(current_vbo_id,
                                                           current_draw_start_offset,
                                                           current_draw_vertex_index,
                                                           YAC_TRUE/*bSkipLastLineJoint*/
                                                           );
#endif // SHADERVG_USE_DEFAULT_LINE_14_2
                  break;
#endif // SHADERVG_LINE_JOINTS

#ifdef SHADERVG_LINE_JOINTS
               case DRAW_MODE_LINE_STRIP_PATTERN_DECAL_BEVEL_CLOSED:
#ifdef SHADERVG_USE_DEFAULT_LINE_14_2
                  sdvg_DrawLineStripPatternDecalBevelVBO14_2(current_vbo_id,
                                                             current_draw_start_offset,
                                                             current_draw_vertex_index,
                                                             YAC_FALSE/*bSkipLastLineJoint*/
                                                             );
#else
                  sdvg_DrawLineStripPatternDecalBevelVBO32(current_vbo_id,
                                                           current_draw_start_offset,
                                                           current_draw_vertex_index,
                                                           YAC_FALSE/*bSkipLastLineJoint*/
                                                           );
#endif // SHADERVG_USE_DEFAULT_LINE_14_2
                  break;
#endif // SHADERVG_LINE_JOINTS

#ifdef SHADERVG_LINE_JOINTS
               case DRAW_MODE_LINE_STRIP_PATTERN_DECAL_BEVEL_AA:
#ifdef SHADERVG_USE_DEFAULT_LINE_14_2
                  sdvg_DrawLineStripPatternDecalBevelAAVBO14_2(current_vbo_id,
                                                               current_draw_start_offset,
                                                               current_draw_vertex_index,
                                                               YAC_TRUE/*bSkipLastLineJoint*/
                                                               );
#else
                  sdvg_DrawLineStripPatternDecalBevelAAVBO32(current_vbo_id,
                                                             current_draw_start_offset,
                                                             current_draw_vertex_index,
                                                             YAC_TRUE/*bSkipLastLineJoint*/
                                                             );
#endif // SHADERVG_USE_DEFAULT_LINE_14_2
                  break;
#endif // SHADERVG_LINE_JOINTS

#ifdef SHADERVG_LINE_JOINTS
               case DRAW_MODE_LINE_STRIP_PATTERN_DECAL_BEVEL_AA_CLOSED:
#ifdef SHADERVG_USE_DEFAULT_LINE_14_2
                  sdvg_DrawLineStripPatternDecalBevelAAVBO14_2(current_vbo_id,
                                                               current_draw_start_offset,
                                                               current_draw_vertex_index,
                                                               YAC_FALSE/*bSkipLastLineJoint*/
                                                               );
#else
                  sdvg_DrawLineStripPatternDecalBevelAAVBO32(current_vbo_id,
                                                             current_draw_start_offset,
                                                             current_draw_vertex_index,
                                                             YAC_FALSE/*bSkipLastLineJoint*/
                                                             );
#endif // SHADERVG_USE_DEFAULT_LINE_14_2
                  break;
#endif // SHADERVG_LINE_JOINTS

#ifdef SHADERVG_LINE_JOINTS
               case DRAW_MODE_LINE_STRIP_MITER:
#ifdef SHADERVG_USE_DEFAULT_LINE_14_2
                  sdvg_DrawLineStripFlatMiterVBO14_2(current_vbo_id,
                                                     current_draw_start_offset,
                                                     current_draw_vertex_index,
                                                     YAC_TRUE/*bSkipLastLineJoint*/
                                                     );
#else
                  sdvg_DrawLineStripFlatMiterVBO32(current_vbo_id,
                                                   current_draw_start_offset,
                                                   current_draw_vertex_index,
                                                   YAC_TRUE/*bSkipLastLineJoint*/
                                                   );
#endif // SHADERVG_USE_DEFAULT_LINE_14_2
                  break;
#endif // SHADERVG_LINE_JOINTS

#ifdef SHADERVG_LINE_JOINTS
               case DRAW_MODE_LINE_STRIP_MITER_CLOSED:
#ifdef SHADERVG_USE_DEFAULT_LINE_14_2
                  sdvg_DrawLineStripFlatMiterVBO14_2(current_vbo_id,
                                                     current_draw_start_offset,
                                                     current_draw_vertex_index,
                                                     YAC_FALSE/*bSkipLastLineJoint*/
                                                     );
#else
                  sdvg_DrawLineStripFlatMiterVBO32(current_vbo_id,
                                                   current_draw_start_offset,
                                                   current_draw_vertex_index,
                                                   YAC_FALSE/*bSkipLastLineJoint*/
                                                   );
#endif // SHADERVG_USE_DEFAULT_LINE_14_2
                  break;
#endif // SHADERVG_LINE_JOINTS

#ifdef SHADERVG_LINE_JOINTS
               case DRAW_MODE_LINE_STRIP_MITER_AA:
#ifdef SHADERVG_USE_DEFAULT_LINE_14_2
                  sdvg_DrawLineStripFlatMiterAAVBO14_2(current_vbo_id,
                                                       current_draw_start_offset,
#ifdef SHADERVG_LINE_JOINTS
                                                       current_draw_vertex_index
#else
                                                       current_draw_vertex_index - loc_line_strip_sub_num_points
#endif // SHADERVG_LINE_JOINTS
                                                       , YAC_TRUE/*bSkipLastLineJoint*/
                                                       );
#else
                  sdvg_DrawLineStripFlatMiterAAVBO32(current_vbo_id,
                                                     current_draw_start_offset,
#ifdef SHADERVG_LINE_JOINTS
                                                     current_draw_vertex_index
#else
                                                     current_draw_vertex_index - loc_line_strip_sub_num_points
#endif // SHADERVG_LINE_JOINTS
                                                     , YAC_TRUE/*bSkipLastLineJoint*/
                                                     );
#endif // SHADERVG_USE_DEFAULT_LINE_14_2
                  break;
#endif // SHADERVG_LINE_JOINTS

#ifdef SHADERVG_LINE_JOINTS
               case DRAW_MODE_LINE_STRIP_MITER_AA_CLOSED:
#ifdef SHADERVG_USE_DEFAULT_LINE_14_2
                  sdvg_DrawLineStripFlatMiterAAVBO14_2(current_vbo_id,
                                                       current_draw_start_offset,
                                                       current_draw_vertex_index,
                                                       YAC_FALSE/*bSkipLastLineJoint*/
                                                       );
#else
                  sdvg_DrawLineStripFlatMiterAAVBO32(current_vbo_id,
                                                     current_draw_start_offset,
                                                     current_draw_vertex_index,
                                                     YAC_FALSE/*bSkipLastLineJoint*/
                                                     );
#endif // SHADERVG_USE_DEFAULT_LINE_14_2
                  break;
#endif // SHADERVG_LINE_JOINTS

#ifdef SHADERVG_LINE_JOINTS
               case DRAW_MODE_LINE_STRIP_PATTERN_MITER:
#ifdef SHADERVG_USE_DEFAULT_LINE_14_2
                  sdvg_DrawLineStripPatternMiterVBO14_2(current_vbo_id,
                                                        current_draw_start_offset,
                                                        current_draw_vertex_index,
                                                        YAC_TRUE/*bSkipLastLineJoint*/
                                                        );
#else
                  sdvg_DrawLineStripPatternMiterVBO32(current_vbo_id,
                                                      current_draw_start_offset,
                                                      current_draw_vertex_index,
                                                      YAC_TRUE/*bSkipLastLineJoint*/
                                                      );
#endif // SHADERVG_USE_DEFAULT_LINE_14_2
                  break;
#endif // SHADERVG_LINE_JOINTS

#ifdef SHADERVG_LINE_JOINTS
               case DRAW_MODE_LINE_STRIP_PATTERN_MITER_CLOSED:
#ifdef SHADERVG_USE_DEFAULT_LINE_14_2
                  sdvg_DrawLineStripPatternMiterVBO14_2(current_vbo_id,
                                                        current_draw_start_offset,
                                                        current_draw_vertex_index,
                                                        YAC_FALSE/*bSkipLastLineJoint*/
                                                        );
#else
                  sdvg_DrawLineStripPatternMiterVBO32(current_vbo_id,
                                                      current_draw_start_offset,
                                                      current_draw_vertex_index,
                                                      YAC_FALSE/*bSkipLastLineJoint*/
                                                      );
#endif // SHADERVG_USE_DEFAULT_LINE_14_2
                  break;
#endif // SHADERVG_LINE_JOINTS

#ifdef SHADERVG_LINE_JOINTS
               case DRAW_MODE_LINE_STRIP_PATTERN_MITER_AA:
#ifdef SHADERVG_USE_DEFAULT_LINE_14_2
                  sdvg_DrawLineStripPatternMiterAAVBO14_2(current_vbo_id,
                                                          current_draw_start_offset,
                                                          current_draw_vertex_index,
                                                          YAC_TRUE/*bSkipLastLineJoint*/
                                                          );
#else
                  sdvg_DrawLineStripPatternMiterAAVBO32(current_vbo_id,
                                                        current_draw_start_offset,
                                                        current_draw_vertex_index,
                                                        YAC_TRUE/*bSkipLastLineJoint*/
                                                        );
#endif // SHADERVG_USE_DEFAULT_LINE_14_2
                  break;
#endif // SHADERVG_LINE_JOINTS

#ifdef SHADERVG_LINE_JOINTS
               case DRAW_MODE_LINE_STRIP_PATTERN_MITER_AA_CLOSED:
#ifdef SHADERVG_USE_DEFAULT_LINE_14_2
                  sdvg_DrawLineStripPatternMiterAAVBO14_2(current_vbo_id,
                                                          current_draw_start_offset,
                                                          current_draw_vertex_index,
                                                          YAC_FALSE/*bSkipLastLineJoint*/
                                                          );
#else
                  sdvg_DrawLineStripPatternMiterAAVBO32(current_vbo_id,
                                                        current_draw_start_offset,
                                                        current_draw_vertex_index,
                                                        YAC_FALSE/*bSkipLastLineJoint*/
                                                        );
#endif // SHADERVG_USE_DEFAULT_LINE_14_2
                  break;
#endif // SHADERVG_LINE_JOINTS

#ifdef SHADERVG_LINE_JOINTS
               case DRAW_MODE_LINE_STRIP_PATTERN_DECAL_MITER:
#ifdef SHADERVG_USE_DEFAULT_LINE_14_2
                  sdvg_DrawLineStripPatternDecalMiterVBO14_2(current_vbo_id,
                                                             current_draw_start_offset,
                                                             current_draw_vertex_index,
                                                             YAC_TRUE/*bSkipLastLineJoint*/
                                                             );
#else
                  sdvg_DrawLineStripPatternDecalMiterVBO32(current_vbo_id,
                                                           current_draw_start_offset,
                                                           current_draw_vertex_index,
                                                           YAC_TRUE/*bSkipLastLineJoint*/
                                                           );
#endif // SHADERVG_USE_DEFAULT_LINE_14_2
                  break;
#endif // SHADERVG_LINE_JOINTS

#ifdef SHADERVG_LINE_JOINTS
               case DRAW_MODE_LINE_STRIP_PATTERN_DECAL_MITER_CLOSED:
#ifdef SHADERVG_USE_DEFAULT_LINE_14_2
                  sdvg_DrawLineStripPatternDecalMiterVBO14_2(current_vbo_id,
                                                             current_draw_start_offset,
                                                             current_draw_vertex_index,
                                                             YAC_FALSE/*bSkipLastLineJoint*/
                                                             );
#else
                  sdvg_DrawLineStripPatternDecalMiterVBO32(current_vbo_id,
                                                           current_draw_start_offset,
                                                           current_draw_vertex_index,
                                                           YAC_FALSE/*bSkipLastLineJoint*/
                                                           );
#endif // SHADERVG_USE_DEFAULT_LINE_14_2
                  break;
#endif // SHADERVG_LINE_JOINTS

#ifdef SHADERVG_LINE_JOINTS
               case DRAW_MODE_LINE_STRIP_PATTERN_DECAL_MITER_AA:
#ifdef SHADERVG_USE_DEFAULT_LINE_14_2
                  sdvg_DrawLineStripPatternDecalMiterAAVBO14_2(current_vbo_id,
                                                               current_draw_start_offset,
                                                               current_draw_vertex_index,
                                                               YAC_TRUE/*bSkipLastLineJoint*/
                                                               );
#else
                  sdvg_DrawLineStripPatternDecalMiterAAVBO32(current_vbo_id,
                                                             current_draw_start_offset,
                                                             current_draw_vertex_index,
                                                             YAC_TRUE/*bSkipLastLineJoint*/
                                                             );
#endif // SHADERVG_USE_DEFAULT_LINE_14_2
                  break;
#endif // SHADERVG_LINE_JOINTS

#ifdef SHADERVG_LINE_JOINTS
               case DRAW_MODE_LINE_STRIP_PATTERN_DECAL_MITER_AA_CLOSED:
#ifdef SHADERVG_USE_DEFAULT_LINE_14_2
                  sdvg_DrawLineStripPatternDecalMiterAAVBO14_2(current_vbo_id,
                                                               current_draw_start_offset,
                                                               current_draw_vertex_index,
                                                               YAC_FALSE/*bSkipLastLineJoint*/
                                                               );
#else
                  sdvg_DrawLineStripPatternDecalMiterAAVBO32(current_vbo_id,
                                                             current_draw_start_offset,
                                                             current_draw_vertex_index,
                                                             YAC_FALSE/*bSkipLastLineJoint*/
                                                             );
#endif // SHADERVG_USE_DEFAULT_LINE_14_2
                  break;
#endif // SHADERVG_LINE_JOINTS

               case DRAW_MODE_LINES:
#ifdef SHADERVG_USE_DEFAULT_LINE_14_2
                  sdvg_DrawLinesFlatVBO14_2(current_vbo_id,
                                            current_draw_start_offset,
                                            current_draw_vertex_index
                                            );
#else
                  sdvg_DrawLinesFlatVBO32(current_vbo_id,
                                          current_draw_start_offset,
                                          current_draw_vertex_index
                                          );
#endif // SHADERVG_USE_DEFAULT_LINE_14_2
                  break;

               case DRAW_MODE_LINES_AA:
#ifdef SHADERVG_USE_DEFAULT_LINE_14_2
                  sdvg_DrawLinesFlatAAVBO14_2(current_vbo_id,
                                              current_draw_start_offset,
                                              current_draw_vertex_index
                                              );
#else
                  sdvg_DrawLinesFlatAAVBO32(current_vbo_id,
                                            current_draw_start_offset,
                                            current_draw_vertex_index
                                            );
#endif // SHADERVG_USE_DEFAULT_LINE_14_2
                  break;

               case DRAW_MODE_LINES_GOURAUD:
#ifdef SHADERVG_USE_DEFAULT_LINE_14_2
                  sdvg_DrawLinesGouraudVBO14_2(current_vbo_id,
                                               current_draw_start_offset,
                                               current_draw_vertex_index
                                               );
#else
                  sdvg_DrawLinesGouraudVBO32(current_vbo_id,
                                             current_draw_start_offset,
                                             current_draw_vertex_index
                                             );
#endif // SHADERVG_USE_DEFAULT_LINE_14_2
                  break;

               case DRAW_MODE_LINES_GOURAUD_AA:
#ifdef SHADERVG_USE_DEFAULT_LINE_14_2
                  sdvg_DrawLinesGouraudAAVBO14_2(current_vbo_id,
                                                 current_draw_start_offset,
                                                 current_draw_vertex_index
                                                 );
#else
                  sdvg_DrawLinesGouraudAAVBO32(current_vbo_id,
                                               current_draw_start_offset,
                                               current_draw_vertex_index
                                               );
#endif // SHADERVG_USE_DEFAULT_LINE_14_2
                  break;

               case DRAW_MODE_LINES_PATTERN:
#ifdef SHADERVG_USE_DEFAULT_LINE_14_2
                  sdvg_DrawLinesPatternVBO14_2(current_vbo_id,
                                               current_draw_start_offset,
                                               current_draw_vertex_index
                                               );
#else
                  sdvg_DrawLinesPatternVBO32(current_vbo_id,
                                             current_draw_start_offset,
                                             current_draw_vertex_index
                                             );
#endif // SHADERVG_USE_DEFAULT_LINE_14_2
                  break;

               case DRAW_MODE_LINES_PATTERN_AA:
#ifdef SHADERVG_USE_DEFAULT_LINE_14_2
                  sdvg_DrawLinesPatternAAVBO14_2(current_vbo_id,
                                                 current_draw_start_offset,
                                                 current_draw_vertex_index
                                                 );
#else
                  sdvg_DrawLinesPatternAAVBO32(current_vbo_id,
                                               current_draw_start_offset,
                                               current_draw_vertex_index
                                               );
#endif // SHADERVG_USE_DEFAULT_LINE_14_2
                  break;

               case DRAW_MODE_POINTS_SQUARE:
#ifdef SHADERVG_USE_DEFAULT_POINT_14_2
                  sdvg_DrawPointsSquareVBO14_2(current_vbo_id,
                                               current_draw_start_offset,
                                               current_draw_vertex_index
                                               );
#else
                  sdvg_DrawPointsSquareVBO32(current_vbo_id,
                                             current_draw_start_offset,
                                             current_draw_vertex_index
                                             );
#endif // SHADERVG_USE_DEFAULT_POINT_14_2
                  break;

               case DRAW_MODE_POINTS_SQUARE_AA:
#ifdef SHADERVG_USE_DEFAULT_POINT_14_2
                  sdvg_DrawPointsSquareAAVBO14_2(current_vbo_id,
                                                 current_draw_start_offset,
                                                 current_draw_vertex_index
                                                 );
#else
                  sdvg_DrawPointsSquareAAVBO32(current_vbo_id,
                                               current_draw_start_offset,
                                               current_draw_vertex_index
                                               );
#endif // SHADERVG_USE_DEFAULT_POINT_14_2
                  break;

               case DRAW_MODE_POINTS_SQUARE_GOURAUD:
#ifdef SHADERVG_USE_DEFAULT_POINT_14_2
                  sdvg_DrawPointsSquareGouraudVBO14_2(current_vbo_id,
                                                      current_draw_start_offset,
                                                      current_draw_vertex_index
                                                      );
#else
                  sdvg_DrawPointsSquareGouraudVBO32(current_vbo_id,
                                                    current_draw_start_offset,
                                                    current_draw_vertex_index
                                                    );
#endif // SHADERVG_USE_DEFAULT_POINT_14_2
                  break;

               case DRAW_MODE_POINTS_SQUARE_GOURAUD_AA:
#ifdef SHADERVG_USE_DEFAULT_POINT_14_2
                  sdvg_DrawPointsSquareGouraudAAVBO14_2(current_vbo_id,
                                                        current_draw_start_offset,
                                                        current_draw_vertex_index
                                                        );
#else
                  sdvg_DrawPointsSquareGouraudAAVBO32(current_vbo_id,
                                                      current_draw_start_offset,
                                                      current_draw_vertex_index
                                                      );
#endif // SHADERVG_USE_DEFAULT_POINT_14_2
                  break;

               case DRAW_MODE_POINTS_ROUND:
#ifdef SHADERVG_USE_DEFAULT_POINT_14_2
                  sdvg_DrawPointsRoundVBO14_2(current_vbo_id,
                                              current_draw_start_offset,
                                              current_draw_vertex_index
                                              );
#else
                  sdvg_DrawPointsRoundVBO32(current_vbo_id,
                                            current_draw_start_offset,
                                            current_draw_vertex_index
                                            );
#endif // SHADERVG_USE_DEFAULT_POINT_14_2
                  break;

               case DRAW_MODE_POINTS_ROUND_AA:
#ifdef SHADERVG_USE_DEFAULT_POINT_14_2
                  sdvg_DrawPointsRoundAAVBO14_2(current_vbo_id,
                                                current_draw_start_offset,
                                                current_draw_vertex_index
                                                );
#else
                  sdvg_DrawPointsRoundAAVBO32(current_vbo_id,
                                              current_draw_start_offset,
                                              current_draw_vertex_index
                                              );
#endif // SHADERVG_USE_DEFAULT_POINT_14_2
                  break;

               case DRAW_MODE_POINTS_ROUND_GOURAUD:
#ifdef SHADERVG_USE_DEFAULT_POINT_14_2
                  sdvg_DrawPointsRoundGouraudVBO14_2(current_vbo_id,
                                                     current_draw_start_offset,
                                                     current_draw_vertex_index
                                                     );
#else
                  sdvg_DrawPointsRoundGouraudVBO32(current_vbo_id,
                                                   current_draw_start_offset,
                                                   current_draw_vertex_index
                                                   );
#endif // SHADERVG_USE_DEFAULT_POINT_14_2
                  break;

               case DRAW_MODE_POINTS_ROUND_GOURAUD_AA:
#ifdef SHADERVG_USE_DEFAULT_POINT_14_2
                  sdvg_DrawPointsRoundGouraudAAVBO14_2(current_vbo_id,
                                                       current_draw_start_offset,
                                                       current_draw_vertex_index
                                                       );
#else
                  sdvg_DrawPointsRoundGouraudAAVBO32(current_vbo_id,
                                                     current_draw_start_offset,
                                                     current_draw_vertex_index
                                                     );
#endif // SHADERVG_USE_DEFAULT_POINT_14_2
                  break;

            } // switch draw_mode

            Dsdvg_remap_scratch_after_draw;
         }
      }
      else
      {
         Dsdvg_errorprintf("[---] sdvg_End: data size mismatch (expect=%u(%u verts), have=%u(%u verts), stride=%u) draw_mode=%d current_vbo_id=%u(scratch=%u) mapped_user_vbo_id=%u \n", current_draw_num_bytes, current_draw_num_bytes/current_draw_stride, bytesAvail, bytesAvail/current_draw_stride, current_draw_stride, current_draw_mode, current_vbo_id, scratch_vbo_id, mapped_user_vbo_id);
      }

      if(0u == mapped_user_vbo_id && current_draw_mode < DRAW_MODE_LINE_STRIP)
      {
         for(sUI enableIdx = 0u; enableIdx < num_draw_attrib_enables; enableIdx++)
         {
            sSI a = current_draw_attrib_enables[enableIdx];
            Dsdvg_queue_attrib_disable(a);
         }
         num_draw_attrib_enables = 0u;
      }

      current_draw_mode = GL_NONE;
   }

   sdvg_int_UnsetShapeIfBuiltIn();
}

void YAC_CALL sdvg_DrawFilledRectangle(sF32 _x, sF32 _y, sF32 _w, sF32 _h) {

   sdvg_int_BindScratchBuffer();

   sSI aVertexFill = sdvg_int_BindFillShader();

   sdvg_int_AllocScratchBuffer(aVertexFill, scratch_buffer, (4*2/*xy*/*4/*float*/));

   Dstream_write_2f(scratch_buffer, _x,      _y     );
   Dstream_write_2f(scratch_buffer, _x + _w, _y     );
   Dstream_write_2f(scratch_buffer, _x + _w, _y + _h);
   Dstream_write_2f(scratch_buffer, _x,      _y + _h);

   Dsdvg_handle_queued_attrib_enable_and_divisor();

   Dsdvg_draw_triangle_fan(0, 4);

   sdvg_int_EndFillShader();
}

void YAC_CALL sdvg_DrawRectangle(sF32 _x, sF32 _y, sF32 _w, sF32 _h, sF32 _b) {

   sdvg_int_BindScratchBuffer();

   sSI aVertexFill = sdvg_int_BindFillShader();

   sdvg_int_AllocScratchBuffer(aVertexFill, scratch_buffer, (8*3*2/*xy*/*4/*float*/));

   ShaderVG_Shape::EmitRectangleVertices(scratch_buffer,
                                         _x, _y,
                                         _w, _h,
                                         _b
                                         );

   Dsdvg_handle_queued_attrib_enable_and_divisor();

   Dsdvg_draw_triangles(0, 8*3);

   sdvg_int_EndFillShader();
}

sU32 sdvg_ARGB(sU8 _a, sU8 _r, sU8 _g, sU8 _b) {
   return (_a << 24) | (_r << 16) | (_g << 8) | _b;
}

sU32 sdvg_ARGBf(sF32 _a, sF32 _r, sF32 _g, sF32 _b) {
   sUI a = sUI(_a * 255.0f); if(a > 255u) a = 255u;
   sUI r = sUI(_r * 255.0f); if(r > 255u) r = 255u;
   sUI g = sUI(_g * 255.0f); if(g > 255u) g = 255u;
   sUI b = sUI(_b * 255.0f); if(b > 255u) b = 255u;
   return (a << 24) | (r << 16) | (g << 8) | b;
}

sU32 sdvg_MixARGBx(sU32 _x, sU32 _y, sU16 _t) {

   // (todo) optimize ag / rb

   const sSI ax = sSI((_x >> 24) & 255u);
   const sSI rx = sSI((_x >> 16) & 255u);
   const sSI gx = sSI((_x >>  8) & 255u);
   const sSI bx = sSI((_x      ) & 255u);

   const sSI ay = sSI((_y >> 24) & 255u);
   const sSI ry = sSI((_y >> 16) & 255u);
   const sSI gy = sSI((_y >>  8) & 255u);
   const sSI by = sSI((_y      ) & 255u);

   const sUI a = sUI(ax + ((sS16(ay - ax) * _t) >> 8));
   const sUI r = sUI(rx + ((sS16(ry - rx) * _t) >> 8));
   const sUI g = sUI(gx + ((sS16(gy - gx) * _t) >> 8));
   const sUI b = sUI(bx + ((sS16(by - bx) * _t) >> 8));

   return (a << 24) | (r << 16) | (g << 8) | b;
}

sU32 sdvg_MixARGBf(sU32 _x, sU32 _y, sF32 _t) {
   return sdvg_MixARGBx(_x, _y, sU16(_t * 256.0f));
}

sU32 sdvg_MixRGBx(sU32 _x, sU32 _y, sU16 _t) {
   // (todo) optimize g / rb

   const sSI rx = sSI((_x >> 16) & 255u);
   const sSI gx = sSI((_x >>  8) & 255u);
   const sSI bx = sSI((_x      ) & 255u);

   const sSI ry = sSI((_y >> 16) & 255u);
   const sSI gy = sSI((_y >>  8) & 255u);
   const sSI by = sSI((_y      ) & 255u);

   const sUI r = sUI(rx + ((sS16(ry - rx) * _t) >> 8));
   const sUI g = sUI(gx + ((sS16(gy - gx) * _t) >> 8));
   const sUI b = sUI(bx + ((sS16(by - bx) * _t) >> 8));

   return (r << 16) | (g << 8) | b;
}

sU32 sdvg_MixRGBf(sU32 _x, sU32 _y, sF32 _t) {
   return sdvg_MixARGBx(_x, _y, sU16(_t * 256.0f));
}

sU32 sdvg_TintARGB(sU32 _x, sU32 _y) {
   sU16 t16 = ((_y >> 24) & 255u);
   t16 += (t16 >> 7);
   return sdvg_MixARGBx(_x, (_y | 0xFF000000u), t16);
}

sU32 sdvg_TintRGBAlpha(sU32 _x, sU32 _y, sU8 _a8) {
   sU16 t16 = ((_y >> 24) & 255u);
   t16 += (t16 >> 7);
   return sdvg_MixRGBx(_x, _y, t16) | (_a8 << 24);
}

sU32 sdvg_RGBAlpha(sU32 _c32, sU8 _a8) {
   return (_c32 & 0x00FFFFFFu) | (_a8 << 24);
}

sU32 sdvg_HSVAToARGB(sF32 _h, sF32 _s, sF32 _v, sU8 _a8) {
   // converts alpha '_a' (0..255) + hue (0..360) + saturation/value (0..1) to ARGB32 int

   if(_h >= 360.0f)
      _h -= 360.0f;

   _h *= (1.0f / 60.0f);

   const sSI i = (sSI)_h;
   const sF32 f = _h - i;

   const sSI p = sSI( 255.0f * _v * ( 1.0f - _s ) );
   const sSI q = sSI( 255.0f * _v * ( 1.0f - _s * f ) );
   const sSI t = sSI( 255.0f * _v * ( 1.0f - _s * ( 1.0f - f ) ) );

   _v *= 255.0f;

   switch(i)
   {
      case 0:
         return sdvg_ARGB(_a8, sU8(_v), sU8(t), sU8(p));
      case 1:
         return sdvg_ARGB(_a8, sU8(q), sU8(_v), sU8(p));
      case 2:
         return sdvg_ARGB(_a8, sU8(p), sU8(_v), sU8(t));
      case 3:
         return sdvg_ARGB(_a8, sU8(p), sU8(q), sU8(_v));
      case 4:
         return sdvg_ARGB(_a8, sU8(t), sU8(p), sU8(_v));
      default:
         return sdvg_ARGB(_a8, sU8(_v), sU8(p), sU8(q));
   }
}

sU8 sdvg_ARGBToHSVA(sU32 _c32, sF32 *_retH, sF32 *_retS, sF32 *_retV) {

   sF32 r = ( (_c32 >> 16) & 255u ) * (1.0f / 255.0f);
   sF32 g = ( (_c32 >>  8) & 255u ) * (1.0f / 255.0f);
   sF32 b = ( (_c32      ) & 255u ) * (1.0f / 255.0f);

   sF32 h, s, v;

   v = sMAX(r, g);
   v = sMAX(v, b);

   sF32 t = sMIN(r, g);
   t = sMIN(t, b);

   if(v < 0.00001f)
      s = 0.0f;
   else
      s = (v - t) / v;

   const sF32 cr = (v - r) / (v - t);
   const sF32 cg = (v - g) / (v - t);
   const sF32 cb = (v - b) / (v - t);

   if(r == v)
      h = cb - cg;
   else if(g == v)
      h = 2.0f + cr - cb;
   else // if(b == v)
      h = 4.0f + cg - cr;

   h *= 60.0f;

   if(h < 0.0f)
      h += 360.0f;

   *_retH = h;
   *_retS = s;
   *_retV = v;
   return (_c32 >> 24) & 255u;
}

void YAC_CALL sdvg_GradientToTexture(sU32 *_dst, sU32 _dstW,
                                     const sU32 *_colors, sU32 _numColors,
                                     const sSI *_starts, sUI _numStarts,
                                     sBool _bSmoothStep
                                     ) {
   // // Dprintf("xxx sdvg_GradientToTexture: dstW=%u numColors=%U numStarts=%u\n", _dstW, _numColors, _numStarts);
   if(_dstW > 0u && _numColors >= 2u && _numStarts >= _numColors)
   {
      const sSI gradientSize = _starts[_numStarts - 1u];
      const sF32 gradientToTexScl = sF32(_dstW) / gradientSize;
      sUI num = sMIN(_numStarts, _numColors);
      sSI texPosPrev = 0u;
      sU32 c32Prev = _colors[0];
      sSI startPrev = _starts[0];
      sUI gradientIdx = 1u;
      while(gradientIdx < num)
      {
         // // Dprintf("xxx gradientIdx=%u num=%u gradientSize=%d\n", gradientIdx, num, gradientSize);
         sU32 c32 = _colors[gradientIdx];
         sSI start = _starts[gradientIdx];
         sSI texPos = sSI(start * gradientToTexScl + 0.5f);
         sSI spanSz = start - startPrev;
         // // Dprintf("xxx gradientIdx=%u c32=#%08x start=%d texPos=%d spanSz=%d\n", gradientIdx, c32, start, texPos, spanSz);

         if(spanSz > 0)
         {
            sSI texNum = texPos - texPosPrev;
            sSI texCur = texPosPrev;
            if(texPos >= 0 && texNum > 0)
            {
               sF32 t = 0.0f;
               sF32 tStep = 1.0f / sF32(texNum);
               while(texCur < texPos)
               {
                  // // Dprintf("xxx texCur=%d texW=%U\n", texCur, _dstW);
                  if(_bSmoothStep)
                  {
                     sF32 u = t * t * (3.0f - 2.0f * t);
                     _dst[texCur++] = sdvg_MixARGBf(c32Prev, c32, u);
                  }
                  else
                  {
                     _dst[texCur++] = sdvg_MixARGBf(c32Prev, c32, t);
                  }
                  t += tStep;
               }
            }
         }

         // Next gradient element
         texPosPrev = texPos;
         c32Prev = c32;
         startPrev = start;
         gradientIdx++;
      }
   }
}

#ifdef SHADERVG_SCRIPT_API
sU32 _sdvg_ARGB(sUI _a, sUI _r, sUI _g, sUI _b) {
   return sdvg_ARGB(sU8(_a), sU8(_r), sU8(_g), sU8(_b));
}

sU32 _sdvg_MixARGBx(sU32 _x, sU32 _y, sUI _t) {
   return sdvg_MixARGBx(_x, _y, sU16(_t));
}

sU32 _sdvg_MixRGBx(sU32 _x, sU32 _y, sUI _t) {
   return sdvg_MixRGBx(_x, _y, sU16(_t));
}

sU32 _sdvg_TintRGBAlpha(sU32 _x, sU32 _y, sUI _a8) {
   return sdvg_TintRGBAlpha(_x, _y, sU8(_a8));
}

sU32 _sdvg_RGBAlpha(sU32 _c32, sUI _a8) {
   return sdvg_RGBAlpha(_c32, sU8(_a8));
}

sU32 _sdvg_HSVAToARGB(sF32 _h, sF32 _s, sF32 _v, sUI _a8) {
   return sdvg_HSVAToARGB(_h, _s, _v, sU8(_a8));
}

sUI _sdvg_ARGBToHSVA(sU32 _c32, YAC_Object *_retH, YAC_Object *_retS, YAC_Object *_retV) {
   if(YAC_VALID(_retH) &&
      YAC_VALID(_retS) &&
      YAC_VALID(_retV)
      )
   {
      sF32 h, s, v;
      sU8 a8 = sdvg_ARGBToHSVA(_c32, &h, &s, &v);
      _retH->yacValueOfF32(h);
      _retS->yacValueOfF32(s);
      _retV->yacValueOfF32(v);
      return a8;
   }
   return 0u;
}

void YAC_CALL _sdvg_GradientToTexture(YAC_Object *_tex, YAC_Object *_colors, YAC_Object *_starts, sBool _bSmoothStep) {
   if(YAC_VALID(_tex))
   {
      if(YAC_TYPE_INT == _tex->yacArrayGetElementType() && sizeof(sU32) == _tex->yacArrayGetElementByteSize())
      {
         sU32 *texData = (sU32*)_tex->yacArrayGetPointer();

         if(YAC_VALID(_colors))
         {
            const sU32 *colorData = (sU32*)_colors->yacArrayGetPointer();

            if(YAC_TYPE_INT == _colors->yacArrayGetElementType() && sizeof(sU32) == _colors->yacArrayGetElementByteSize())
            {
               const sSI *startData = (sSI*)_starts->yacArrayGetPointer();

               if(YAC_VALID(_starts))
               {
                  if(YAC_TYPE_INT == _starts->yacArrayGetElementType() && sizeof(sSI) == _starts->yacArrayGetElementByteSize())
                  {
                     const sUI texW = _tex->yacArrayGetWidth();
                     const sUI numColors = _colors->yacArrayGetNumElements();
                     const sUI numStarts = _starts->yacArrayGetNumElements();

                     sdvg_GradientToTexture(texData, texW, colorData, numColors, startData, numStarts, _bSmoothStep);
                  }
               }
            }
         }
      }
   }
}

#endif // SHADERVG_SCRIPT_API

sF32 YAC_CALL sdvg_SmoothStepf(sF32 _a, sF32 _b, sF32 _s) {
   sF32 t = _s * _s * (3.0f - 2.0f * _s);
   return _a + (_b - _a) * t;
}

sF32 YAC_CALL sdvg_Wrapf(sF32 _a, sF32 _b, sF32 _c) {
   sF32 b, c;
   if(_b < _c)
   {
      b = _b;
      c = _c;
   }
   else
   {
      b = _c;
      c = _b;
   }
   sF32 r = (c - b);
   if(0.0f != r)
   {
      if(_a < b)
      {
         sF32 d = b - _a;
         if(d > r)
            d = d - r * floorf(d / r);
         if(d <= YAC_FLT_EPSILON)
            return b;
         return c - d;
      }
      else
      {
         sF32 d = _a - b;
         if(d >= r)
            d = d - r * floorf(d / r);
         return b + d;
      }
   }
   // b == c
   return _b;
}
