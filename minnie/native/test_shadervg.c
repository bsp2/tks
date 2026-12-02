// ----
// ---- file   : test_shadervg.c
// ---- author : Bastian Spiegel <bs@tkscript.de>
// ---- legal  : Distributed under terms of the MIT license (https://opensource.org/licenses/MIT)
// ----          Copyright 2025-2026 by bsp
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
// ---- info   : "minnie" low-level render utilities (ShaderVG) test case / benchmark
// ---- note   : C99
// ----          $ ./test_shadervg [[<testidx_or_-1=benchmark_all> [<single_test_benchmark_num_frames> <num_iter>]]]
// ----
// ----          e.g.:
// ----          $ m clean; m bin && ./test_shadervg 177 10 200000
// ----          [...] auto_exit after 10 frames (2000000 iteration(s)) / 11111 millisec => 180001.80 fps
// ----          => (1000*180001.80)=> 180.00 million lines per second
// ----
// ----
// ----

/// When defined (in Makefile), auto-exit after <n> frames (benchmark single test)
// #define SHADERVG_AUTO_EXIT_FRAMES  10000

#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>  // getenv
#include <math.h>

static void RandAngles (void);

#if 1
#define DISPLAY_WIDTH   640
#define DISPLAY_HEIGHT  480
#define VP_W  640
#define VP_H  480
#else
#define DISPLAY_WIDTH   454
#define DISPLAY_HEIGHT  454
#define VP_W  640
#define VP_H  480
#endif


#include "../inc_minnie.h"
#include "hal.h"

static sBool b_glcore     = 1;     // 1=GL3.x/GL4.x/GLES2.0/GLES3.x (updated during init)  0=GL2/GLES2(e.g.Raspberry Pi)
static sBool b_glvertexid = 1;     // updated during init
static sBool b_anim       = 1;     // SPACE
static sBool b_anim_xy    = 1;     // TAB
static sBool b_anim_whc   = 1;     // lctrl-TAB
static sBool b_slomo      = 0;     // lctrl-SPACE
static sBool b_rand_anim  = 0;     // randomize anim params in each iteration (RandAngles())
static sBool b_aa         = 1;     // 'a'
static sBool b_vsync      = 1;     // 'v'
static sF32  aa_range     = 1.5f;  // (todo) m/lshift-m
static sF32  aa_exp       = 1.0f;  // (todo) 'k', lshift-k
static sF32  stroke_w     = 4.0f;  // LEFT/RIGHT   half width
static sF32  fill_alpha   = 1.0f;  // 'r', 't'
static sF32  decal_alpha  = 1.0f;  // (todo) lshift-'r', lshift-'t'
static sF32  radius_sclx  = 1.0f;  // (todo) 'f', 'g'
static sF32  radius_scly  = 1.0f;  // (todo) 'h', 'j'
static sBool b_sym_radius = 0;     // 'l'
static sBool b_sym_size   = 0;     // lctrl-'l'
static sF32  size_sclx    = 1.0f;  // 'q', 'w'
static sF32  size_scly    = 1.0f;  // 'z', 'x'
static sBool b_benchmark  = 0;

static sUI auto_exit_frames =
#ifdef AUTO_EXIT_FRAMES
   AUTO_EXIT_FRAMES
#else
   0u
#endif // AUTO_EXIT_FRAMES
   ;
static sUI auto_exit_num_iter = 1u;

static sUI display_width;
static sUI display_height;

static sU32 last_ticks = 0u;  // 1000 ticks per second
static sU32 num_frames_rendered = 0u;
static sUI total_num_frames_rendered = 0u;
static sUI total_num_iterations = 0u;
static sU32 ticks_start = 0u;

static sF32 ang_x = 0.0f;
static sF32 ang_y = 0.0f;
static sF32 ang_w = 0.0f;
static sF32 ang_h = 0.0f;
static sF32 ang_c = 0.0f;

// (note) UP/DOWN
#define RENDER_RECT_FILL_AA                                        0
#define RENDER_RECT_FILL_STROKE_AA                                 1
#define RENDER_RECT_STROKE_AA                                      2
#define RENDER_ELLIPSE_FILL_AA                                     3
#define RENDER_ELLIPSE_FILL_STROKE_AA                              4
#define RENDER_ELLIPSE_STROKE_AA                                   5
#define RENDER_ROUNDRECT_FILL_AA                                   6
#define RENDER_ROUNDRECT_FILL_STROKE_AA                            7
#define RENDER_ROUNDRECT_STROKE_AA                                 8
#define RENDER_TRIANGLES_TEX_UV_FLAT                               9
#define RENDER_TRIANGLES_TEX_UV_GOURAUD                           10
#define RENDER_TRIANGLES_TEX_UV_FLAT_DECAL                        11
#define RENDER_TRIANGLES_TEX_UV_GOURAUD_DECAL                     12
#define RENDER_LINE_STRIP_FLAT_1                                  13
#define RENDER_LINE_STRIP_FLAT_2                                  14
#define RENDER_LINE_STRIP_FLAT_AA_1                               15
#define RENDER_LINE_STRIP_FLAT_AA_2                               16
#define RENDER_LINE_STRIP_FLAT_BEVEL                              17
#define RENDER_LINE_STRIP_FLAT_BEVEL_AA                           18
#define RENDER_CUSTOM_SHADER_1                                    19
#define RENDER_CUSTOM_SHADER_2                                    20
#define RENDER_CUSTOM_SHADER_3_VBO                                21
#define RENDER_LINES                                              22
#define RENDER_LINES_AA                                           23
#define RENDER_BEGIN_LINE_STRIP                                   24
#define RENDER_BEGIN_LINE_STRIP_AA                                25
#define RENDER_BEGIN_LINE_STRIP_BEVEL                             26
#define RENDER_BEGIN_LINE_STRIP_BEVEL_AA                          27
#define RENDER_BEGIN_LINES                                        28
#define RENDER_BEGIN_LINES_AA                                     29
#define RENDER_FILLED_RECTANGLE                                   30
#define RENDER_BEGIN_POINTS_SQUARE                                31
#define RENDER_BEGIN_POINTS_SQUARE_AA                             32
#define RENDER_BEGIN_POINTS_ROUND                                 33
#define RENDER_BEGIN_POINTS_ROUND_AA                              34
#define RENDER_BEGIN_FILLED_TRIANGLES                             35
#define RENDER_BEGIN_FILLED_TRIANGLE_FAN                          36
#define RENDER_BEGIN_FILLED_TRIANGLE_STRIP                        37
#define RENDER_BEGIN_FILLED_GOURAUD_MODULATE_TRIANGLES            38
#define RENDER_BEGIN_FILLED_GOURAUD_MODULATE_TRIANGLE_FAN         39
#define RENDER_BEGIN_FILLED_GOURAUD_MODULATE_TRIANGLE_STRIP       40
#define RENDER_BEGIN_TEXTURED_TRIANGLES                           41
#define RENDER_BEGIN_TEXTURED_TRIANGLES_ALPHA                     42
#define RENDER_BEGIN_TEXTURED_TRIANGLE_FAN                        43
#define RENDER_BEGIN_TEXTURED_TRIANGLE_FAN_ALPHA                  44
#define RENDER_BEGIN_TEXTURED_TRIANGLE_STRIP                      45
#define RENDER_BEGIN_TEXTURED_TRIANGLE_STRIP_ALPHA                46
#define RENDER_BEGIN_TEXTURED_GOURAUD_TRIANGLES                   47
#define RENDER_BEGIN_TEXTURED_GOURAUD_TRIANGLES_ALPHA             48
#define RENDER_BEGIN_TEXTURED_GOURAUD_TRIANGLE_FAN                49
#define RENDER_BEGIN_TEXTURED_GOURAUD_TRIANGLE_FAN_ALPHA          50
#define RENDER_BEGIN_TEXTURED_GOURAUD_TRIANGLE_STRIP              51
#define RENDER_BEGIN_TEXTURED_GOURAUD_TRIANGLE_STRIP_ALPHA        52
#define RENDER_TEXT_1                                             53
#define RENDER_TEXT_2_CLIP                                        54
#define RENDER_TEXT_3_SWIRL                                       55
#define RENDER_TEXT_4_UL                                          56
#define RENDER_TEXT_5_UL_CLIP                                     57
#define RENDER_TEXT_6_ACCEL                                       58
#define RENDER_TEXT_7_ACCEL_CLIP                                  59
#define RENDER_TEXT_8_ZOOM                                        60
#define RENDER_TEXT_9_ZOOM_SDF                                    61
#define RENDER_GRADIENT_TO_TEXTURE                                62
#define RENDER_TRIANGLES_GRADIENT_LINEAR                          63
#define RENDER_TRIANGLES_GRADIENT_RADIAL                          64
#define RENDER_TRIANGLES_GRADIENT_CONIC                           65
#define RENDER_POLYGON_VBO                                        66
#define RENDER_POLYGON_AA_VBO                                     67
#define RENDER_BEGIN_POLYGON                                      68
#define RENDER_BEGIN_POLYGON_AA                                   69
#define RENDER_BEGIN_POLYGON_GRADIENT_LINEAR                      70
#define RENDER_BEGIN_POLYGON_GRADIENT_LINEAR_AA                   71
#define RENDER_BEGIN_POLYGON_GRADIENT_RADIAL                      72
#define RENDER_BEGIN_POLYGON_GRADIENT_RADIAL_AA                   73
#define RENDER_BEGIN_POLYGON_GRADIENT_CONIC                       74
#define RENDER_BEGIN_POLYGON_GRADIENT_CONIC_AA                    75
#define RENDER_BEGIN_POLYGON_CUSTOM_SHADER                        76
#define RENDER_BEGIN_POLYGON_PATTERN                              77
#define RENDER_BEGIN_POLYGON_PATTERN_AA                           78
#define RENDER_BEGIN_POLYGON_PATTERN_ALPHA                        79
#define RENDER_BEGIN_POLYGON_PATTERN_ALPHA_AA                     80
#define RENDER_BEGIN_POLYGON_PATTERN_DECAL                        81
#define RENDER_BEGIN_POLYGON_PATTERN_DECAL_AA                     82
#define RENDER_BEGIN_POLYGON_PATTERN_DECAL_ALPHA                  83
#define RENDER_BEGIN_POLYGON_PATTERN_DECAL_ALPHA_AA               84
#define RENDER_ELLIPSE_FILL_AA_LINEAR                             85
#define RENDER_ELLIPSE_FILL_STROKE_AA_LINEAR                      86
#define RENDER_ELLIPSE_FILL_AA_RADIAL                             87
#define RENDER_ELLIPSE_FILL_STROKE_AA_RADIAL                      88
#define RENDER_ELLIPSE_FILL_AA_CONIC                              89
#define RENDER_ELLIPSE_FILL_STROKE_AA_CONIC                       90
#define RENDER_ELLIPSE_FILL_AA_PATTERN                            91
#define RENDER_ELLIPSE_FILL_STROKE_AA_PATTERN                     92
#define RENDER_ELLIPSE_FILL_AA_PATTERN_ALPHA                      93
#define RENDER_ELLIPSE_FILL_STROKE_AA_PATTERN_ALPHA               94
#define RENDER_ELLIPSE_FILL_AA_PATTERN_DECAL                      95
#define RENDER_ELLIPSE_FILL_STROKE_AA_PATTERN_DECAL               96
#define RENDER_ELLIPSE_FILL_AA_PATTERN_DECAL_ALPHA                97
#define RENDER_ELLIPSE_FILL_STROKE_AA_PATTERN_DECAL_ALPHA         98
#define RENDER_ROUNDRECT_FILL_AA_LINEAR                           99
#define RENDER_ROUNDRECT_FILL_STROKE_AA_LINEAR                   100
#define RENDER_ROUNDRECT_FILL_AA_RADIAL                          101
#define RENDER_ROUNDRECT_FILL_STROKE_AA_RADIAL                   102
#define RENDER_ROUNDRECT_FILL_AA_CONIC                           103
#define RENDER_ROUNDRECT_FILL_STROKE_AA_CONIC                    104
#define RENDER_ROUNDRECT_FILL_AA_PATTERN                         105
#define RENDER_ROUNDRECT_FILL_STROKE_AA_PATTERN                  106
#define RENDER_ROUNDRECT_FILL_AA_PATTERN_ALPHA                   107
#define RENDER_ROUNDRECT_FILL_STROKE_AA_PATTERN_ALPHA            108
#define RENDER_ROUNDRECT_FILL_AA_PATTERN_DECAL                   109
#define RENDER_ROUNDRECT_FILL_STROKE_AA_PATTERN_DECAL            110
#define RENDER_ROUNDRECT_FILL_AA_PATTERN_DECAL_ALPHA             111
#define RENDER_ROUNDRECT_FILL_STROKE_AA_PATTERN_DECAL_ALPHA      112
#define RENDER_RECT_FILL_AA_LINEAR                               113
#define RENDER_RECT_FILL_STROKE_AA_LINEAR                        114
#define RENDER_RECT_FILL_AA_RADIAL                               115
#define RENDER_RECT_FILL_STROKE_AA_RADIAL                        116
#define RENDER_RECT_FILL_AA_CONIC                                117
#define RENDER_RECT_FILL_STROKE_AA_CONIC                         118
#define RENDER_RECT_FILL_AA_PATTERN                              119
#define RENDER_RECT_FILL_STROKE_AA_PATTERN                       120
#define RENDER_RECT_FILL_AA_PATTERN_ALPHA                        121
#define RENDER_RECT_FILL_STROKE_AA_PATTERN_ALPHA                 122
#define RENDER_RECT_FILL_AA_PATTERN_DECAL                        123
#define RENDER_RECT_FILL_STROKE_AA_PATTERN_DECAL                 124
#define RENDER_RECT_FILL_AA_PATTERN_DECAL_ALPHA                  125
#define RENDER_RECT_FILL_STROKE_AA_PATTERN_DECAL_ALPHA           126
#define RENDER_RECT_STROKE_AA_LINEAR                             127
#define RENDER_RECT_STROKE_AA_RADIAL                             128
#define RENDER_RECT_STROKE_AA_CONIC                              129
#define RENDER_RECT_STROKE_AA_PATTERN                            130
#define RENDER_RECT_STROKE_AA_PATTERN_ALPHA                      131
#define RENDER_RECT_STROKE_AA_PATTERN_DECAL                      132
#define RENDER_RECT_STROKE_AA_PATTERN_DECAL_ALPHA                133
#define RENDER_ELLIPSE_STROKE_AA_LINEAR                          134
#define RENDER_ELLIPSE_STROKE_AA_RADIAL                          135
#define RENDER_ELLIPSE_STROKE_AA_CONIC                           136
#define RENDER_ELLIPSE_STROKE_AA_PATTERN                         137
#define RENDER_ELLIPSE_STROKE_AA_PATTERN_ALPHA                   138
#define RENDER_ELLIPSE_STROKE_AA_PATTERN_DECAL                   139
#define RENDER_ELLIPSE_STROKE_AA_PATTERN_DECAL_ALPHA             140
#define RENDER_ROUNDRECT_STROKE_AA_LINEAR                        141
#define RENDER_ROUNDRECT_STROKE_AA_RADIAL                        142
#define RENDER_ROUNDRECT_STROKE_AA_CONIC                         143
#define RENDER_ROUNDRECT_STROKE_AA_PATTERN                       144
#define RENDER_ROUNDRECT_STROKE_AA_PATTERN_ALPHA                 145
#define RENDER_ROUNDRECT_STROKE_AA_PATTERN_DECAL                 146
#define RENDER_ROUNDRECT_STROKE_AA_PATTERN_DECAL_ALPHA           147
#define RENDER_BEGIN_LINE_STRIP_PATTERN                          148
#define RENDER_BEGIN_LINE_STRIP_PATTERN_AA                       149
#define RENDER_BEGIN_LINE_STRIP_PATTERN_BEVEL                    150
#define RENDER_BEGIN_LINE_STRIP_PATTERN_BEVEL_AA                 151
#define RENDER_BEGIN_LINE_STRIP_PATTERN_DECAL                    152
#define RENDER_BEGIN_LINE_STRIP_PATTERN_DECAL_AA                 153
#define RENDER_BEGIN_LINE_STRIP_PATTERN_DECAL_BEVEL              154
#define RENDER_BEGIN_LINE_STRIP_PATTERN_DECAL_BEVEL_AA           155
#define RENDER_BEGIN_LINE_STRIP_PATTERN_DIAGONAL                 156
#define RENDER_BEGIN_LINE_STRIP_PATTERN_DIAGONAL_AA              157
#define RENDER_BEGIN_LINE_STRIP_PATTERN_BEVEL_DIAGONAL           158
#define RENDER_BEGIN_LINE_STRIP_PATTERN_BEVEL_DIAGONAL_AA        159
#define RENDER_BEGIN_LINE_STRIP_PATTERN_DECAL_DIAGONAL           160
#define RENDER_BEGIN_LINE_STRIP_PATTERN_DECAL_DIAGONAL_AA        161
#define RENDER_BEGIN_LINE_STRIP_PATTERN_DECAL_BEVEL_DIAGONAL     162
#define RENDER_BEGIN_LINE_STRIP_PATTERN_DECAL_BEVEL_DIAGONAL_AA  163
#define RENDER_BEGIN_LINES_GOURAUD                               164
#define RENDER_BEGIN_LINES_GOURAUD_AA                            165
#define RENDER_BEGIN_POINTS_SQUARE_GOURAUD                       166
#define RENDER_BEGIN_POINTS_SQUARE_GOURAUD_AA                    167
#define RENDER_BEGIN_POINTS_ROUND_GOURAUD                        168
#define RENDER_BEGIN_POINTS_ROUND_GOURAUD_AA                     169
#define RENDER_BEGIN_LINES_PATTERN                               170
#define RENDER_BEGIN_LINES_PATTERN_AA                            171
#define RENDER_BEGIN_LINE_STRIP_MITER                            172
#define RENDER_BEGIN_LINE_STRIP_MITER_AA                         173
#define RENDER_LINES_RAND_AA_VBO                                 174
#define RENDER_BEGIN_LINE_STRIP_MITER_CLOSED                     175
#define RENDER_BEGIN_LINE_STRIP_MITER_AA_CLOSED                  176
#define RENDER_LINES_RAND2_AA_VBO                                177
#define RENDER_LINE_STRIP_FLAT_BEVEL_32_PATTERN                  178
#define RENDER_LINE_STRIP_FLAT_BEVEL_AA_32_PATTERN               179
#define RENDER_LINE_STRIP_FLAT_BEVEL_14_2_PATTERN                180
#define RENDER_LINE_STRIP_FLAT_BEVEL_AA_14_2_PATTERN             181
#define RENDER_BEGIN_LINE_STRIP_BEVEL_PATTERN                    182
#define RENDER_BEGIN_LINE_STRIP_BEVEL_AA_PATTERN                 183
#define RENDER_BEGIN_LINE_STRIP_BEVEL_PATTERN_CLOSED             184
#define RENDER_BEGIN_LINE_STRIP_BEVEL_AA_PATTERN_CLOSED          185
#define RENDER_BEGIN_LINE_STRIP_BEVEL_PATTERN_ALPHA              186
#define RENDER_BEGIN_LINE_STRIP_BEVEL_AA_PATTERN_ALPHA           187
#define RENDER_BEGIN_LINE_STRIP_BEVEL_PATTERN_ALPHA_CLOSED       188
#define RENDER_BEGIN_LINE_STRIP_BEVEL_AA_PATTERN_ALPHA_CLOSED    189
#define RENDER_BEGIN_LINE_STRIP_BEVEL_PATTERN_DECAL              190
#define RENDER_BEGIN_LINE_STRIP_BEVEL_AA_PATTERN_DECAL           191
#define RENDER_BEGIN_LINE_STRIP_BEVEL_PATTERN_DECAL_CLOSED       192
#define RENDER_BEGIN_LINE_STRIP_BEVEL_AA_PATTERN_DECAL_CLOSED    193
#define RENDER_BEGIN_LINE_STRIP_BEVEL_LINEAR                     194
#define RENDER_BEGIN_LINE_STRIP_BEVEL_AA_LINEAR                  195
#define RENDER_BEGIN_LINE_STRIP_BEVEL_RADIAL                     196
#define RENDER_BEGIN_LINE_STRIP_BEVEL_AA_RADIAL                  197
#define RENDER_BEGIN_LINE_STRIP_BEVEL_CONIC_CLOSED               198
#define RENDER_BEGIN_LINE_STRIP_BEVEL_AA_CONIC_CLOSED            199
#define RENDER_BEGIN_POLYGON_EVENODD                             200
#define RENDER_BEGIN_POLYGON_NONZERO                             201
#define RENDER_BEGIN_POLYGON_EVENODD_RADIAL                      202
#define RENDER_BEGIN_POLYGON_NONZERO_RADIAL                      203
#define RENDER_BEGIN_POINTS_ROUND_AA_LINEAR                      204
#define RENDER_BEGIN_POINTS_ROUND_AA_RADIAL                      205
#define RENDER_BEGIN_POINTS_ROUND_AA_CONIC                       206
#define RENDER_BEGIN_POINTS_ROUND_AA_PATTERN                     207
#define RENDER_BEGIN_POINTS_ROUND_AA_PATTERN_ALPHA               208
#define RENDER_BEGIN_POINTS_ROUND_AA_PATTERN_DECAL               209
#define RENDER_BEGIN_POINTS_ROUND_AA_PATTERN_DECAL_ALPHA         210
#define RENDER_BEGIN_LINE_STRIP_PATTERN_MITER                    211
#define RENDER_BEGIN_LINE_STRIP_PATTERN_MITER_AA                 212
#define RENDER_BEGIN_LINE_STRIP_PATTERN_DECAL_MITER              213
#define RENDER_BEGIN_LINE_STRIP_PATTERN_DECAL_MITER_AA           214
#define RENDER_BEGIN_LINE_STRIP_PATTERN_MITER_DIAGONAL           215
#define RENDER_BEGIN_LINE_STRIP_PATTERN_MITER_DIAGONAL_AA        216
#define RENDER_BEGIN_LINE_STRIP_PATTERN_DECAL_MITER_DIAGONAL     217
#define RENDER_BEGIN_LINE_STRIP_PATTERN_DECAL_MITER_DIAGONAL_AA  218
#define RENDER_BEGIN_LINE_STRIP_MITER_PATTERN                    219
#define RENDER_BEGIN_LINE_STRIP_MITER_AA_PATTERN                 220
#define RENDER_BEGIN_LINE_STRIP_MITER_PATTERN_CLOSED             221
#define RENDER_BEGIN_LINE_STRIP_MITER_AA_PATTERN_CLOSED          222
#define RENDER_BEGIN_LINE_STRIP_MITER_PATTERN_ALPHA              223
#define RENDER_BEGIN_LINE_STRIP_MITER_AA_PATTERN_ALPHA           224
#define RENDER_BEGIN_LINE_STRIP_MITER_PATTERN_ALPHA_CLOSED       225
#define RENDER_BEGIN_LINE_STRIP_MITER_AA_PATTERN_ALPHA_CLOSED    226
#define RENDER_BEGIN_LINE_STRIP_MITER_PATTERN_DECAL              227
#define RENDER_BEGIN_LINE_STRIP_MITER_AA_PATTERN_DECAL           228
#define RENDER_BEGIN_LINE_STRIP_MITER_PATTERN_DECAL_CLOSED       229
#define RENDER_BEGIN_LINE_STRIP_MITER_AA_PATTERN_DECAL_CLOSED    230
#define RENDER_BEGIN_LINE_STRIP_MITER_LINEAR                     231
#define RENDER_BEGIN_LINE_STRIP_MITER_AA_LINEAR                  232
#define RENDER_BEGIN_LINE_STRIP_MITER_RADIAL                     233
#define RENDER_BEGIN_LINE_STRIP_MITER_AA_RADIAL                  234
#define RENDER_BEGIN_LINE_STRIP_MITER_CONIC_CLOSED               235
#define RENDER_BEGIN_LINE_STRIP_MITER_AA_CONIC_CLOSED            236
#define RENDER_BEGIN_LINE_STRIP_PATTERN_BEVEL_VBO                237
#define NUM_RENDER_MODES                                         238

static sSI render_mode = RENDER_RECT_FILL_AA;  // UP/DOWN

static sSI benchmark_start_render_mode = 0;

static sUI auto_cycle_num_frames =     // >0:auto-cycle tests (any key stroke interrupts this)
#ifdef AUTO_CYCLE_NUM_FRAMES
   AUTO_CYCLE_NUM_FRAMES
#else
   0u
#endif // AUTO_CYCLE_NUM_FRAMES
   ;

static const char *mode_names[NUM_RENDER_MODES] = {
   /*   0 */ "rect_fill_aa",
   /*   1 */ "rect_fill_stroke_aa",
   /*   2 */ "rect_stroke_aa",
   /*   3 */ "ellipse_fill_aa",
   /*   4 */ "ellipse_fill_stroke_aa",
   /*   5 */ "ellipse_stroke_aa",
   /*   6 */ "roundrect_fill_aa",
   /*   7 */ "roundrect_fill_stroke_aa",
   /*   8 */ "roundrect_stroke_aa",
   /*   9 */ "triangles_tex_uv_flat",
   /*  10 */ "triangles_tex_uv_gouraud",
   /*  11 */ "triangles_tex_uv_flat_decal",
   /*  12 */ "triangles_tex_uv_gouraud_decal",
   /*  13 */ "line_strip_flat_1",
   /*  14 */ "line_strip_flat_2",
   /*  15 */ "line_strip_flat_aa_1",
   /*  16 */ "line_strip_flat_aa_2",
   /*  17 */ "line_strip_flat_bevel",
   /*  18 */ "line_strip_flat_bevel_aa",
   /*  19 */ "custom_shader_1",
   /*  20 */ "custom_shader_2",
   /*  21 */ "custom_shader_3(vbo)",
   /*  22 */ "lines",
   /*  23 */ "lines_aa",
   /*  24 */ "begin_line_strip",
   /*  25 */ "begin_line_strip_aa",
   /*  26 */ "begin_line_strip_bevel",
   /*  27 */ "begin_line_strip_bevel_aa",
   /*  28 */ "begin_lines",
   /*  29 */ "begin_lines_aa",
   /*  30 */ "draw_filled_rectangle",
   /*  31 */ "begin_points_square",
   /*  32 */ "begin_points_square_aa",
   /*  33 */ "begin_points_round",
   /*  34 */ "begin_points_round_aa",
   /*  35 */ "begin_filled_triangles",
   /*  36 */ "begin_filled_triangle_fan",
   /*  37 */ "begin_filled_triangle_strip",
   /*  38 */ "begin_filled_gouraud_modulate_triangles",
   /*  39 */ "begin_filled_gouraud_modulate_triangle_fan",
   /*  40 */ "begin_filled_gouraud_modulate_triangle_strip",
   /*  41 */ "begin_textured_triangles",
   /*  42 */ "begin_textured_triangles_alpha",
   /*  43 */ "begin_textured_triangle_fan",
   /*  44 */ "begin_textured_triangle_fan_alpha",
   /*  45 */ "begin_textured_triangle_strip",
   /*  46 */ "begin_textured_triangle_strip_alpha",
   /*  47 */ "begin_textured_gouraud_triangles",
   /*  48 */ "begin_textured_gouraud_triangles_alpha",
   /*  49 */ "begin_textured_gouraud_triangle_fan",
   /*  50 */ "begin_textured_gouraud_triangle_fan_alpha",
   /*  51 */ "begin_textured_gouraud_triangle_strip",
   /*  52 */ "begin_textured_gouraud_triangle_strip_alpha",
   /*  53 */ "text_1",
   /*  54 */ "text_2_clip",
   /*  55 */ "text_3_swirl",
   /*  56 */ "text_4_ul",
   /*  57 */ "text_5_ul_clip",
   /*  58 */ "text_6_accel",
   /*  59 */ "text_7_accel_clip",
   /*  60 */ "text_8_zoom",
   /*  61 */ "text_9_zoom_sdf",
   /*  62 */ "gradient_to_texture",
   /*  63 */ "triangles_gradient_linear",
   /*  64 */ "triangles_gradient_radial",
   /*  65 */ "triangles_gradient_conic",
   /*  66 */ "polygon_vbo",
   /*  67 */ "polygon_aa_vbo",
   /*  68 */ "begin_polygon",
   /*  69 */ "begin_polygon_aa",
   /*  70 */ "begin_polygon_gradient_linear",
   /*  71 */ "begin_polygon_gradient_linear_aa",
   /*  72 */ "begin_polygon_gradient_radial",
   /*  73 */ "begin_polygon_gradient_radial_aa",
   /*  74 */ "begin_polygon_gradient_conic",
   /*  75 */ "begin_polygon_gradient_conic_aa",
   /*  76 */ "begin_polygon_custom_shader",
   /*  77 */ "begin_polygon_pattern",
   /*  78 */ "begin_polygon_pattern_aa",
   /*  79 */ "begin_polygon_pattern_alpha",
   /*  80 */ "begin_polygon_pattern_alpha_aa",
   /*  81 */ "begin_polygon_pattern_decal",
   /*  82 */ "begin_polygon_pattern_decal_aa",
   /*  83 */ "begin_polygon_pattern_decal_alpha",
   /*  84 */ "begin_polygon_pattern_decal_alpha_aa",
   /*  85 */ "ellipse_fill_aa_linear",
   /*  86 */ "ellipse_fill_stroke_aa_linear",
   /*  87 */ "ellipse_fill_aa_radial",
   /*  88 */ "ellipse_fill_stroke_aa_radial",
   /*  89 */ "ellipse_fill_aa_conic",
   /*  90 */ "ellipse_fill_stroke_aa_conic",
   /*  91 */ "ellipse_fill_aa_pattern",
   /*  92 */ "ellipse_fill_stroke_aa_pattern",
   /*  93 */ "ellipse_fill_aa_pattern_alpha",
   /*  94 */ "ellipse_fill_stroke_aa_pattern_alpha",
   /*  95 */ "ellipse_fill_aa_pattern_decal",
   /*  96 */ "ellipse_fill_stroke_aa_pattern_decal",
   /*  97 */ "ellipse_fill_aa_pattern_decal_alpha",
   /*  98 */ "ellipse_fill_stroke_aa_pattern_decal_alpha",
   /*  99 */ "roundrect_fill_aa_linear",
   /* 100 */ "roundrect_fill_stroke_aa_linear",
   /* 101 */ "roundrect_fill_aa_radial",
   /* 102 */ "roundrect_fill_stroke_aa_radial",
   /* 103 */ "roundrect_fill_aa_conic",
   /* 104 */ "roundrect_fill_stroke_aa_conic",
   /* 105 */ "roundrect_fill_aa_pattern",
   /* 106 */ "roundrect_fill_stroke_aa_pattern",
   /* 107 */ "roundrect_fill_aa_pattern_alpha",
   /* 108 */ "roundrect_fill_stroke_aa_pattern_alpha",
   /* 109 */ "roundrect_fill_aa_pattern_decal",
   /* 110 */ "roundrect_fill_stroke_aa_pattern_decal",
   /* 111 */ "roundrect_fill_aa_pattern_decal_alpha",
   /* 112 */ "roundrect_fill_stroke_aa_pattern_decal_alpha",
   /* 113 */ "rect_fill_aa_linear",
   /* 114 */ "rect_fill_stroke_aa_linear",
   /* 115 */ "rect_fill_aa_radial",
   /* 116 */ "rect_fill_stroke_aa_radial",
   /* 117 */ "rect_fill_aa_conic",
   /* 118 */ "rect_fill_stroke_aa_conic",
   /* 119 */ "rect_fill_aa_pattern",
   /* 120 */ "rect_fill_stroke_aa_pattern",
   /* 121 */ "rect_fill_aa_pattern_alpha",
   /* 122 */ "rect_fill_stroke_aa_pattern_alpha",
   /* 123 */ "rect_fill_aa_pattern_decal",
   /* 124 */ "rect_fill_stroke_aa_pattern_decal",
   /* 125 */ "rect_fill_aa_pattern_decal_alpha",
   /* 126 */ "rect_fill_stroke_aa_pattern_decal_alpha",
   /* 127 */ "rect_stroke_aa_linear",
   /* 128 */ "rect_stroke_aa_radial",
   /* 129 */ "rect_stroke_aa_conic",
   /* 130 */ "rect_stroke_aa_pattern",
   /* 131 */ "rect_stroke_aa_pattern_alpha",
   /* 132 */ "rect_stroke_aa_pattern_decal",
   /* 133 */ "rect_stroke_aa_pattern_decal_alpha",
   /* 134 */ "ellipse_stroke_aa_linear",
   /* 135 */ "ellipse_stroke_aa_radial",
   /* 136 */ "ellipse_stroke_aa_conic",
   /* 137 */ "ellipse_stroke_aa_pattern",
   /* 138 */ "ellipse_stroke_aa_pattern_alpha",
   /* 139 */ "ellipse_stroke_aa_pattern_decal",
   /* 140 */ "ellipse_stroke_aa_pattern_decal_alpha",
   /* 141 */ "roundrect_stroke_aa_linear",
   /* 142 */ "roundrect_stroke_aa_radial",
   /* 143 */ "roundrect_stroke_aa_conic",
   /* 144 */ "roundrect_stroke_aa_pattern",
   /* 145 */ "roundrect_stroke_aa_pattern_alpha",
   /* 146 */ "roundrect_stroke_aa_pattern_decal",
   /* 147 */ "roundrect_stroke_aa_pattern_decal_alpha",
   /* 148 */ "begin_line_strip_pattern",
   /* 149 */ "begin_line_strip_pattern_aa",
   /* 150 */ "begin_line_strip_pattern_bevel",
   /* 151 */ "begin_line_strip_pattern_bevel_aa",
   /* 152 */ "begin_line_strip_pattern_decal",
   /* 153 */ "begin_line_strip_pattern_decal_aa",
   /* 154 */ "begin_line_strip_pattern_decal_bevel",
   /* 155 */ "begin_line_strip_pattern_decal_bevel_aa",
   /* 156 */ "begin_line_strip_pattern_diagonal",
   /* 157 */ "begin_line_strip_pattern_diagonal_aa",
   /* 158 */ "begin_line_strip_pattern_bevel_diagonal",
   /* 159 */ "begin_line_strip_pattern_bevel_diagonal_aa",
   /* 160 */ "begin_line_strip_pattern_decal_diagonal",
   /* 161 */ "begin_line_strip_pattern_decal_diagonal_aa",
   /* 162 */ "begin_line_strip_pattern_decal_bevel_diagonal",
   /* 163 */ "begin_line_strip_pattern_decal_bevel_diagonal_aa",
   /* 164 */ "begin_lines_gouraud",
   /* 165 */ "begin_lines_gouraud_aa",
   /* 166 */ "begin_points_square_gouraud",
   /* 167 */ "begin_points_square_gouraud_aa",
   /* 168 */ "begin_points_round_gouraud",
   /* 169 */ "begin_points_round_gouraud_aa",
   /* 170 */ "begin_lines_pattern",
   /* 171 */ "begin_lines_pattern_aa",
   /* 172 */ "begin_line_strip_miter",
   /* 173 */ "begin_line_strip_miter_aa",
   /* 174 */ "lines_rand_aa_vbo",
   /* 175 */ "begin_line_strip_miter_closed",
   /* 176 */ "begin_line_strip_miter_aa_closed",
   /* 177 */ "lines_rand2_aa_vbo",
   /* 178 */ "line_strip_flat_bevel_32_pattern",
   /* 179 */ "line_strip_flat_bevel_aa_32_pattern",
   /* 180 */ "line_strip_flat_bevel_14_2_pattern",
   /* 181 */ "line_strip_flat_bevel_aa_14_2_pattern",
   /* 182 */ "begin_line_strip_bevel_pattern",
   /* 183 */ "begin_line_strip_bevel_aa_pattern",
   /* 184 */ "begin_line_strip_bevel_pattern_closed",
   /* 185 */ "begin_line_strip_bevel_aa_pattern_closed",
   /* 186 */ "begin_line_strip_bevel_pattern_alpha",
   /* 187 */ "begin_line_strip_bevel_aa_pattern_alpha",
   /* 188 */ "begin_line_strip_bevel_pattern_alpha_closed",
   /* 189 */ "begin_line_strip_bevel_aa_pattern_alpha_closed",
   /* 190 */ "begin_line_strip_bevel_pattern_decal",
   /* 191 */ "begin_line_strip_bevel_aa_pattern_decal",
   /* 192 */ "begin_line_strip_bevel_pattern_decal_closed",
   /* 193 */ "begin_line_strip_bevel_aa_pattern_decal_closed",
   /* 194 */ "begin_line_strip_bevel_linear",
   /* 195 */ "begin_line_strip_bevel_aa_linear",
   /* 196 */ "begin_line_strip_bevel_radial",
   /* 197 */ "begin_line_strip_bevel_aa_radial",
   /* 198 */ "begin_line_strip_bevel_conic_closed",
   /* 199 */ "begin_line_strip_bevel_aa_conic_closed",
   /* 200 */ "begin_polygon_evenodd",
   /* 201 */ "begin_polygon_nonzero",
   /* 202 */ "begin_polygon_evenodd_radial",
   /* 203 */ "begin_polygon_nonzero_radial",
   /* 204 */ "begin_points_round_aa_linear",
   /* 205 */ "begin_points_round_aa_radial",
   /* 206 */ "begin_points_round_aa_conic",
   /* 207 */ "begin_points_round_aa_pattern",
   /* 208 */ "begin_points_round_aa_pattern_alpha",
   /* 209 */ "begin_points_round_aa_pattern_decal",
   /* 210 */ "begin_points_round_aa_pattern_decal_alpha",
   /* 211 */ "begin_line_strip_pattern_miter",
   /* 212 */ "begin_line_strip_pattern_miter_aa",
   /* 213 */ "begin_line_strip_pattern_decal_miter",
   /* 214 */ "begin_line_strip_pattern_decal_miter_aa",
   /* 215 */ "begin_line_strip_pattern_miter_diagonal",
   /* 216 */ "begin_line_strip_pattern_miter_diagonal_aa",
   /* 217 */ "begin_line_strip_pattern_decal_miter_diagonal",
   /* 218 */ "begin_line_strip_pattern_decal_miter_diagonal_aa",
   /* 219 */ "begin_line_strip_miter_pattern",
   /* 220 */ "begin_line_strip_miter_aa_pattern",
   /* 221 */ "begin_line_strip_miter_pattern_closed",
   /* 222 */ "begin_line_strip_miter_aa_pattern_closed",
   /* 223 */ "begin_line_strip_miter_pattern_alpha",
   /* 224 */ "begin_line_strip_miter_aa_pattern_alpha",
   /* 225 */ "begin_line_strip_miter_pattern_alpha_closed",
   /* 226 */ "begin_line_strip_miter_aa_pattern_alpha_closed",
   /* 227 */ "begin_line_strip_miter_pattern_decal",
   /* 228 */ "begin_line_strip_miter_aa_pattern_decal",
   /* 229 */ "begin_line_strip_miter_pattern_decal_closed",
   /* 230 */ "begin_line_strip_miter_aa_pattern_decal_closed",
   /* 231 */ "begin_line_strip_miter_linear",
   /* 232 */ "begin_line_strip_miter_aa_linear",
   /* 233 */ "begin_line_strip_miter_radial",
   /* 234 */ "begin_line_strip_miter_aa_radial",
   /* 235 */ "begin_line_strip_miter_conic_closed",
   /* 236 */ "begin_line_strip_miter_aa_conic_closed",
   /* 237 */ "begin_line_strip_pattern_bevel_vbo",
};

static YAC_Buffer buf_vbo;
static sUI        buf_vbo_id;

#define TEX_SX  498
#define TEX_SY  365
#define BIN2C_DECL
#include "res/escher.c"                    // const unsigned char mem_base_tex_escher_argb32[727080]
#include "res/escher_alpha.c"              // const unsigned char mem_base_tex_escher_alpha[181770]
#include "res/font_default_30.c"           // const unsigned char mem_base_font_default_30[1368]
#include "res/font_default_30_tex.c"       // const unsigned char mem_base_font_default_30_tex[103424]
#include "res/font_default_256.c"          // const unsigned char mem_base_font_default_256[1368]
#include "res/font_default_256_tex.c"      // const unsigned char mem_base_font_default_256_tex[299008]
#include "res/font_default_256_sdf.c"      // const unsigned char mem_base_font_default_256_sdf[1368]
#include "res/font_default_256_sdf_tex.c"  // const unsigned char mem_base_font_default_256_sdf_tex[299008]
#include "res/pattern_1_alpha.c"           // const unsigned char mem_base_tex_pattern_1_alpha[65536]
#undef BIN2C_DECL

static sUI tex_id = 0u;
static sUI tex_alpha_id = 0u;

static sUI tex_pattern_1_alpha_id = 0u;

static sdvg_font_t font;
static sdvg_font_t font_zoom;
static sdvg_font_t font_zoom_sdf;

static sU32 gradient_colors[5] = {0xFF00ffffu, 0xFF10cf40u, 0xFFefdf30u, 0xFF2040ffu, 0xFF00ffffu};
static sSI  gradient_starts[5] = {0,           200,         400,         500,         1000};
static sU32 tex_gradient[256];
static sUI tex_gradient_id = 0u;

static sUI tex_line_pattern_alpha_id;
static sU8 tex_line_pattern_alpha_data[112];
static sUI line_patterns[] = {
   16u, 0x00000FFu /* 0b0000000011111111 */,
   16u, 0x0000F0Fu /* 0b0000111100001111 */,
   16u, 0x0003333u /* 0b0011001100110011 */,
   16u, 0x0005555u /* 0b0101010101010101 */,
   14u, 0x0000CF3u /* 0b0000110011110011 */,
   14u, 0x0000E73u /* 0b0000111001110011 */,
   28u, 0x0FC3F0Fu /* 0b0000111111000011111100001111 */,
   28u, 0x333CF33u /* 0b0011001100111100111100110011 */,
   28u, 0x0F00C30u /* 0b0000111100000000110000110000 */,
   16u, 0x0000C30u /* 0b0000110000110000 */,
};
static sSI line_pattern_idx = 0;  // 'u' / lctrl-u

static sUI tex_diagonal_line_pattern_alpha_id;
static sU8 tex_diagonal_line_pattern_alpha_data[16*16];
static sUI diagonal_line_patterns[] ={
   16u, 1u, 0x00FFu /* 0b0000000011111111 */,
   16u, 2u, 0x00FFu /* 0b0000000011111111 */,
   16u, 4u, 0x0F0Fu /* 0b0000111100001111 */,
   16u, 4u, 0x3333u /* 0b0011001100110011 */,
   16u, 5u, 0x5555u /* 0b0101010101010101 */,
   16u, 5u, 0x3CCFu /* 0b0011110011001111 */,
};
static sSI diagonal_line_pattern_idx = 0;  // 's' / lctrl-s

#define BENCHMARK_NUM_FRAMES                    1
#ifdef DNX_POKY
#define BENCHMARK_NUM_FRAMES_BASELINE          10
#define BENCHMARK_NUM_ITERATIONS_PER_FRAME    100
#else
#define BENCHMARK_NUM_FRAMES_BASELINE           1
#define BENCHMARK_NUM_ITERATIONS_PER_FRAME   2000
#endif // DNX_POKY
static sSI benchmark_frames_left = BENCHMARK_NUM_FRAMES_BASELINE;
static sF32 benchmark_ms_start = 0.0f;
static sF32 benchmark_ms_avg = 0.0f;
static sF32 benchmark_ms_avg_baseline = 0.0f;


// ---------------------------------------------------------------------------- rand
static sU32 loc_rand = 0u;
static void loc_rand_seed(sU32 _seed) {
   loc_rand = _seed ^ 78163u;
}

static sU32 loc_randu(void) {
   sU32 x = ( (loc_rand >> 16) + 3715436908ul ) * 0x1fd8dae7u;
   loc_rand += x;
   return loc_rand;
}

#if 0
static sS32 loc_rands(void) {
   union {
      sU32 u32;
      sS32 s32;
   } ret;
   ret.u32 = loc_randu();
   return ret.s32;
}
#endif

static sF32 loc_randf(sF32 _max) {
   union {
      sU32 u32;
      sF32 f32;
   } ret;
   ret.u32 = 0x3f800000u | (loc_randu() & ((1u << 23) - 1u));
   ret.f32 = (ret.f32 - 1.0f) * _max;
   return ret.f32;
}

static sU32 loc_randu_sys(void) {
   return rand();
}

static sF32 loc_randf_sys(sF32 _max) {
   union {
      sU32 u32;
      sF32 f32;
   } ret;
   ret.u32 = 0x3f800000u | (loc_randu_sys() & ((1u << 23) - 1u));
   ret.f32 = (ret.f32 - 1.0f) * _max;
   return ret.f32;
}

// ---------------------------------------------------------------------------- TestLineStripFlat_1 (13+15)
#ifdef SHADERVG_GL_VERTEX_ID
static void TestLineStripFlat_1(sBool _bAA) {
   buf_vbo.io_offset = 0u;
   yac_buffer_write_2fx(&buf_vbo, 100.0f, 360.0f);
   yac_buffer_write_2fx(&buf_vbo, 540.0f, 120.0f);
   sdvg_UpdateVBO(buf_vbo_id, 0u/*offset*/, buf_vbo.io_offset/*size*/, &buf_vbo);
   if(_bAA)
      sdvg_DrawLineStripFlatAAVBO14_2(buf_vbo_id, 0u/*offset*/, 2u/*numPoints*/);
   else
      sdvg_DrawLineStripFlatVBO14_2(buf_vbo_id, 0u/*offset*/, 2u/*numPoints*/);
}
#else
static void TestLineStripFlat_1_GLES2(sBool _bAA) {
   // (note) use sdvg_BeginLineStrip*() to avoid special case handling for GLES2
   sS16 idx;
   buf_vbo.io_offset = 0u;
   for(idx = 0; idx < 6; idx++)
   {
      yac_buffer_write_s16(&buf_vbo, idx);
      yac_buffer_write_2fx(&buf_vbo, 100.0f, 360.0f);
   }
   for(idx = 0; idx < 6; idx++)
   {
      yac_buffer_write_s16(&buf_vbo, idx);
      yac_buffer_write_2fx(&buf_vbo, 540.0f, 120.0f);
   }
   sdvg_UpdateVBO(buf_vbo_id, 0u/*offset*/, buf_vbo.io_offset/*size*/, &buf_vbo);
   if(_bAA)
      sdvg_DrawLineStripFlatAAVBO14_2(buf_vbo_id, 0u/*offset*/, 2u/*numPoints*/);
   else
      sdvg_DrawLineStripFlatVBO14_2(buf_vbo_id, 0u/*offset*/, 2u/*numPoints*/);
}
#endif // SHADERVG_GL_VERTEX_ID

// ---------------------------------------------------------------------------- TestLineStripFlat_2 (14+16)
#ifdef SHADERVG_GL_VERTEX_ID
static void TestLineStripFlat_2(sBool _bAA) {
   sUI numSeg = 64u;
   sUI numPoints = numSeg + 1u;
   sF32 w = (sM_2PIf / numSeg);
   sF32 a = ang_x;
   sF32 x = 100.0f;
   sF32 xStep = 440.0f / numSeg;
   buf_vbo.io_offset = 0u;
   for(sUI i = 0u; i < numPoints; i++)
   {
      sF32 y = sinf(a) * 120.0f + 240.0f;
      yac_buffer_write_2fx(&buf_vbo, x, y);
      a += w;
      x += xStep;
   }
   sdvg_UpdateVBO(buf_vbo_id, 0u/*offset*/, buf_vbo.io_offset/*size*/, &buf_vbo);
   if(_bAA)
      sdvg_DrawLineStripFlatAAVBO14_2(buf_vbo_id, 0u/*offset*/, numPoints);
   else
      sdvg_DrawLineStripFlatVBO14_2(buf_vbo_id, 0u/*offset*/, numPoints);
}
#else
static void TestLineStripFlat_2_GLES2(sBool _bAA) {
   // (note) use sdvg_BeginLineStrip*() to avoid special case handling for GLES2
   sS16 idx;
   sUI numSeg = 64u;
   sUI numPoints = numSeg + 1u;
   sF32 w = (sM_2PIf / numSeg);
   sF32 a = ang_x;
   sF32 x = 100.0f;
   sF32 xStep = 440.0f / numSeg;
   buf_vbo.io_offset = 0u;
   for(sUI i = 0u; i < numPoints; i++)
   {
      sF32 y = sinf(a) * 120.0f + 240.0f;
      for(idx = 0; idx < 6; idx++)
      {
         yac_buffer_write_s16(&buf_vbo, idx);
         yac_buffer_write_2fx(&buf_vbo, x, y);
      }
      a += w;
      x += xStep;
   }
   sdvg_UpdateVBO(buf_vbo_id, 0u/*offset*/, buf_vbo.io_offset/*size*/, &buf_vbo);
   if(_bAA)
      sdvg_DrawLineStripFlatAAVBO14_2(buf_vbo_id, 0u/*offset*/, numPoints);
   else
      sdvg_DrawLineStripFlatVBO14_2(buf_vbo_id, 0u/*offset*/, numPoints);
}
#endif // SHADERVG_GL_VERTEX_ID

// ---------------------------------------------------------------------------- TestLineStripFlatBevel14_2 (17+18+180+181)
#ifdef SHADERVG_GL_VERTEX_ID
static void TestLineStripFlatBevel14_2(sBool _bAA) {
   sUI numSeg = 64u;
   sUI numPoints = numSeg + 1u;
   sF32 w = (sM_2PIf / numSeg);
   sF32 a = ang_x;
   sF32 x = 100.0f;
   sF32 xStep = 440.0f / numSeg;
   buf_vbo.io_offset = 0u;
   for(sUI i = 0u; i < numPoints; i++)
   {
      sF32 y = sinf(a) * 120.0f + 240.0f;
      yac_buffer_write_2fx(&buf_vbo, x, y);
      a += w;
      x += xStep;
   }
   sdvg_UpdateVBO(buf_vbo_id, 0u/*offset*/, buf_vbo.io_offset/*size*/, &buf_vbo);
   if(_bAA)
      sdvg_DrawLineStripFlatBevelAAVBO14_2(buf_vbo_id, 0u, numPoints, YAC_TRUE/*bSkipLastLineJoint*/);
   else
      sdvg_DrawLineStripFlatBevelVBO14_2(buf_vbo_id, 0u, numPoints, YAC_TRUE/*bSkipLastLineJoint*/);
}
#else
static void TestLineStripFlatBevel14_2_GLES2(sBool _bAA) {
   // (note) use sdvg_BeginLineStrip*() to avoid special case handling for GLES2
   sS16 idx;
   sUI numSeg = 64u;
   sUI numPoints = numSeg + 1u;
   sF32 w = (sM_2PIf / numSeg);
   sF32 a = ang_x;
   sF32 x = 100.0f;
   sF32 xStep = 440.0f / numSeg;
   buf_vbo.io_offset = 0u;
   for(sUI i = 0u; i < numPoints; i++)
   {
      sF32 y = sinf(a) * 120.0f + 240.0f;
      for(idx = 0; idx < 6; idx++)
      {
         yac_buffer_write_s16(&buf_vbo, idx);
         yac_buffer_write_2fx(&buf_vbo, x, y);
      }
      a += w;
      x += xStep;
   }
   sdvg_UpdateVBO(buf_vbo_id, 0u/*offset*/, buf_vbo.io_offset/*size*/, &buf_vbo);
   if(_bAA)
      sdvg_DrawLineStripFlatBevelAAVBO14_2(buf_vbo_id, 0u, numPoints, YAC_TRUE/*bSkipLastLineJoint*/);
   else
      sdvg_DrawLineStripFlatBevelVBO14_2(buf_vbo_id, 0u, numPoints, YAC_TRUE/*bSkipLastLineJoint*/);
}
#endif // SHADERVG_GL_VERTEX_ID

// ---------------------------------------------------------------------------- TestCustomShader_1 (19)
static sUI custom_shader_idx_1 = 0u;
static void LazyCreateCustomShader_1(void) {
   if(0u == custom_shader_idx_1)
   {
      const char *vs =
         "uniform mat4 u_transform; \n"
         " \n"
         "ATTRIBUTE vec2 a_vertex; \n"
         " \n"
         "void main(void) { \n"
         "  gl_Position = u_transform * vec4(a_vertex,0,1); \n"
         "} \n"
         ;
      const char *fs =
         "uniform vec4 u_color_fill; \n"
         "uniform float u_off; \n"
         "uniform float u_l2; \n"
         "uniform float u_mod; \n"
         "uniform float u_ioff; \n"
         "uniform float u_scl_y; \n"
        " \n"
         "void main(void) { \n"
         "   float l = (gl_FragCoord.y * u_scl_y) * 16.0f; \n"
         "   float l2 = (length(gl_FragCoord.xy - vec2(320,240)) * u_scl_y) * 16.0f; \n"
         "   l = l + (l2 - l)*u_l2; \n"
         "   float d = floor( (l ) / u_mod); \n"
         "   l += d * u_ioff; \n"
         "   l += (gl_FragCoord.y * u_scl_y) * 64.0f; \n"
         "   l = sin(l - u_off)*1.5+1.5; \n"
         "   float cr = (l >= 2.0) ? (l - 2.0) : 0.0; \n"
         "   float cg = (l >= 1.0) ? min(1.0, (l - 1.0)) : 0.0; \n"
         "   cg *= cg; \n"
         "   float cb = (l  < 1.0) ? l : 1.0; \n"
         "   vec3 c = vec3(cr, cg, cb); \n"
         "   OUT_FRAGCOLOR = vec4(u_color_fill.rgb * c, u_color_fill.a); \n"
         "} \n"
         ;
      custom_shader_idx_1 = sdvg_CreateShader(vs, fs, "test_shadervg/custom_shader_1");
   }
}
static sBool BindCustomShader_1() {
   sBool r = (custom_shader_idx_1 >= 0u);
   if(r)
   {
      sdvg_BindShader(custom_shader_idx_1);
      sdvg_Uniform1f("u_off", ang_x*2.0f);
      sdvg_Uniform1f("u_l2", (sinf(ang_c)*0.5f+0.5f)*(sinf(ang_y*0.5f+4.5f)*0.71f+0.71f));
      sdvg_Uniform1f("u_mod", 0.73f);
      sdvg_Uniform1f("u_ioff", 2.15f);
      sdvg_Uniform1f("u_scl_y", 0.5f/480.0f);
      sdvg_SetFillColorARGB(0xffffffffu);
      sdvg_SetFillAlpha(fill_alpha);
   }
   return r;
}
static void TestCustomShader_1(sF32 sizeX, sF32 sizeY) {
   LazyCreateCustomShader_1();
   if(BindCustomShader_1())
   {
      if(sdvg_BeginTriangles32(6u, 2u*4u))
      {
         sizeX *= 2.0f;
         sizeY *= 2.0f;
         float x = sinf(ang_x*0.5f) * 170.0f + 320.0f - sizeX*0.5f;
         float y = sinf(ang_y*0.5f) * 170.0f + 240.0f - sizeY*0.5f;

         sdvg_VertexOffset2f();

         // tri 1
         sdvg_Vertex2f(x,       y);
         sdvg_Vertex2f(x+sizeX, y);
         sdvg_Vertex2f(x+sizeX, y+sizeY);

         // tri 2
         sdvg_Vertex2f(x,       y      );
         sdvg_Vertex2f(x+sizeX, y+sizeY);
         sdvg_Vertex2f(x,       y+sizeY);

         sdvg_End();
      }
   }
}

// ---------------------------------------------------------------------------- TestCustomShader_2 (20)
static sUI custom_shader_idx_2 = 0u;
static void TestCustomShader_2(sF32 sizeX, sF32 sizeY) {
   if(0u == custom_shader_idx_2)
   {
      const char *vs =
         "uniform mat4 u_transform; \n"
         " \n"
         "ATTRIBUTE vec2 a_vertex; \n"
         "ATTRIBUTE vec4 a_color; \n"
         " \n"
         "VARYING_OUT vec4 v_color; \n"
         " \n"
         "void main(void) { \n"
         "  gl_Position = u_transform * vec4(a_vertex,0,1); \n"
         "  v_color = a_color; \n"
         "} \n"
         ;
      const char *fs =
         "uniform float u_global_alpha; \n"
         " \n"
         "VARYING_IN vec4 v_color; \n"
         " \n"
         "void main(void) { \n"
         "   OUT_FRAGCOLOR = vec4(v_color.rgb, v_color.a * u_global_alpha); \n"
         "} \n"
         ;
      custom_shader_idx_2 = sdvg_CreateShader(vs, fs, "test_shadervg/custom_shader_2");
   }
   if(custom_shader_idx_2 >= 0u)
   {
      sdvg_BindShader(custom_shader_idx_2);
      sdvg_SetGlobalAlpha( (sinf(ang_w) * 0.5f + 0.5f) * fill_alpha );

      if(sdvg_BeginTriangleFan32(4u, 4u*1u + 2u*4u))
      {
         float x = sinf(ang_x*0.5f) * 170.0f + 320.0f - sizeX*0.5f;
         float y = sinf(ang_y*0.5f) * 170.0f + 240.0f - sizeY*0.5f;

         sdvg_AttribOffsetARGB("a_color");
         sdvg_VertexOffset2f();

         sdvg_ColorARGB(0xffff0000u);
         sdvg_Vertex2f(x, y);

         sdvg_ColorARGB(0xffffFF00u);
         sdvg_Vertex2f(x+sizeX, y);

         sdvg_ColorARGB(0xff00FFFFu);
         sdvg_Vertex2f(x+sizeX, y+sizeY);

         sdvg_ColorARGB(0xff5FaFFFu);
         sdvg_Vertex2f(x, y+sizeY);

         sdvg_End();
      }
   }
}

// ---------------------------------------------------------------------------- TestCustomShader_3_VBO (21)
static sUI custom_shader_idx_3 = 0u;
static sUI custom_vbo_id_3 = 0u;
static void TestCustomShader_3_VBO(Matrix4f *mProj, sF32 sizeX, sF32 sizeY) {
   if(0u == custom_shader_idx_3)
   {
      const char *vs =
         "uniform mat4 u_transform; \n"
         " \n"
         "ATTRIBUTE vec2 a_vertex; \n"
         "ATTRIBUTE vec4 a_color; \n"
         " \n"
         "VARYING_OUT vec4 v_color; \n"
         " \n"
         "void main(void) { \n"
         "  gl_Position = u_transform * vec4(a_vertex,0,1); \n"
         "  v_color = a_color; \n"
         "} \n"
         ;
      const char *fs =
         "uniform float u_global_alpha; \n"
         " \n"
         "VARYING_IN vec4 v_color; \n"
         " \n"
         "void main(void) { \n"
         "   OUT_FRAGCOLOR = vec4(v_color.rgb, v_color.a * u_global_alpha); \n"
         "} \n"
         ;
      custom_shader_idx_3 = sdvg_CreateShader(vs, fs, "test_shadervg/custom_shader_3");

      // Create + initialize VBO
      custom_vbo_id_3 = sdvg_CreateVBO(256);
      sdvg_MapVBO(custom_vbo_id_3);
      if(sdvg_BeginVBO32(4u, 4u*1u + 2u*sizeof(sF32)))
      {
         sdvg_AttribOffsetARGB("a_color");  // ignored
         sdvg_VertexOffset2f();             // ignored

         sdvg_ColorARGB(0xffff0000u);
         sdvg_Vertex2f(0, 0);

         sdvg_ColorARGB(0xffffFF00u);
         sdvg_Vertex2f(1, 0);

         sdvg_ColorARGB(0xff00FFFFu);
         sdvg_Vertex2f(1, 1);

         sdvg_ColorARGB(0xff5FaFFFu);
         sdvg_Vertex2f(0, 1);

         sdvg_End();
      }
      // trace "[dbg] TestCustomShader_3_VBO: sdvg_GetMappedVBOOffset()="+sdvg_GetMappedVBOOffset();  // => 48
      sdvg_UnmapVBO();
      // trace "[dbg] TestCustomShader_3_VBO: sdvg_GetVBOSize()="+sdvg_GetVBOSize();  // => 256
   }
   if(custom_shader_idx_3 >= 0u)
   {
      sdvg_BindShader(custom_shader_idx_3);
      sdvg_SetGlobalAlpha( (sinf(ang_w) * 0.5f + 0.5f) * fill_alpha );

      sF32 x = sinf(ang_x*0.5f) * 170.0f + 320.0f - sizeX*0.5f;
      sF32 y = sinf(ang_y*0.5f) * 170.0f + 240.0f - sizeY*0.5f;

      Matrix4f mModel;
      minnie_matrix4f_initIdentity(&mModel);
      minnie_matrix4f_translatef(&mModel, x, y, 0.0f);
      minnie_matrix4f_scalef(&mModel, sizeX, sizeY, 1.0f);

      Matrix4f mvp;
      minnie_matrix4f_mulr(mProj, &mModel, &mvp);
      sdvg_SetTransform(&mvp);

      // Draw pre-initialized VBO
      sdvg_BindVBO(custom_vbo_id_3);
      if(sdvg_BeginTriangleFan32(4u, 4u*1u + 2u*4u))
      {
         sdvg_AttribOffsetARGB("a_color");
         sdvg_VertexOffset2f();

         sdvg_End();
      }
      sdvg_BindVBO(0u);
   }
}

// ---------------------------------------------------------------------------- TestLinesFlat (22+23)
#ifdef SHADERVG_GL_VERTEX_ID
static void TestLinesFlat(sBool _bAA) {
   sUI numSeg = 64u;
   sUI numPoints = numSeg * 2u;
   sF32 w = (sM_2PIf / numSeg);
   sF32 a = ang_x * 0.5f;
   buf_vbo.io_offset = 0u;
   for(sUI i = 0u; i < (numPoints / 2u); i++)
   {
      sF32 x1 = sinf(a) * 200.0f + (VP_W * 0.5f);
      sF32 y1 = cosf(a) * 200.0f + (VP_H * 0.5f);
      sF32 x2 = sinf(a) * 120.0f + (VP_W * 0.5f);
      sF32 y2 = cosf(a) * 120.0f + (VP_H * 0.5f);
      yac_buffer_write_4fx(&buf_vbo, x1, y1, x2, y2);
      a += w;
   }
   sdvg_UpdateVBO(buf_vbo_id, 0u/*offset*/, buf_vbo.io_offset/*size*/, &buf_vbo);
   if(_bAA)
      sdvg_DrawLinesFlatAAVBO14_2(buf_vbo_id, 0u/*offset*/, numPoints);
   else
      sdvg_DrawLinesFlatVBO14_2(buf_vbo_id, 0u/*offset*/, numPoints);
}
#else
static void TestLinesFlat_GLES2(sBool _bAA) {
   // (note) use sdvg_BeginLineStrip*() to avoid special case handling for GLES2
   sS16 idx;
   sUI numSeg = 64u;
   sUI numPoints = numSeg * 2u;
   sF32 w = (sM_2PIf / numSeg);
   sF32 a = ang_x * 0.5f;
   buf_vbo.io_offset = 0u;
   for(sUI i = 0u; i < (numPoints / 2u); i++)
   {
      sF32 x1 = sinf(a) * 200.0f + (VP_W * 0.5f);
      sF32 y1 = cosf(a) * 200.0f + (VP_H * 0.5f);
      sF32 x2 = sinf(a) * 120.0f + (VP_W * 0.5f);
      sF32 y2 = cosf(a) * 120.0f + (VP_H * 0.5f);
      for(idx = 0; idx < 6; idx++)
      {
         yac_buffer_write_s16(&buf_vbo, idx);
         yac_buffer_write_2fx(&buf_vbo, x1, y1);
      }
      for(idx = 6; idx < 12; idx++)
      {
         yac_buffer_write_s16(&buf_vbo, idx);
         yac_buffer_write_2fx(&buf_vbo, x2, y2);
      }
      a += w;
   }
   sdvg_UpdateVBO(buf_vbo_id, 0u/*offset*/, buf_vbo.io_offset/*size*/, &buf_vbo);
   if(_bAA)
      sdvg_DrawLinesFlatAAVBO14_2(buf_vbo_id, 0u/*offset*/, numPoints);
   else
      sdvg_DrawLinesFlatVBO14_2(buf_vbo_id, 0u/*offset*/, numPoints);
}
#endif // SHADERVG_GL_VERTEX_ID

// ---------------------------------------------------------------------------- TestBeginLineStripFlat (24+25)
static void TestBeginLineStripFlat(sBool _bAA) {
   sUI numSeg = 64u;
   sUI numPoints = numSeg + 1u;
   sF32 w = (sM_2PIf / numSeg);
   sF32 a = ang_x;
   sF32 x = 100.0f;
   sF32 xStep = 440.0f / numSeg;
   if(_bAA
      ? sdvg_BeginLineStripAA(numPoints)
      : sdvg_BeginLineStrip(numPoints)
      )
   {
      for(sUI i = 0u; i < numPoints; i++)
      {
         sF32 y = sinf(a) * 120.0f + 240.0f;
         sdvg_Vertex2f(x, y);
         a += w;
         x += xStep;
      }
      sdvg_End();
   }
}

// ---------------------------------------------------------------------------- TestBeginLineStripFlatBevel (26+27+182+183)
static void TestBeginLineStripFlatBevel(sBool _bAA) {
   sUI numSeg = 64u;
   sUI numPoints = numSeg + 1u;
   sF32 w = (sM_2PIf / numSeg);
   sF32 a = ang_x;
   sF32 x = 100.0f;
   sF32 xStep = 440.0f / numSeg;
   if(_bAA
      ? sdvg_BeginLineStripBevelAA(numPoints)
      : sdvg_BeginLineStripBevel(numPoints)
      )
   {
      for(sUI i = 0u; i < numPoints; i++)
      {
         sF32 y = sinf(a) * 120.0f + 240.0f;
         sdvg_Vertex2f(x, y);
         a += w;
         x += xStep;
      }
      sdvg_End();
   }
}

// ---------------------------------------------------------------------------- TestBeginLinesFlat (28+29)
static void TestBeginLinesFlat(sBool _bAA) {
   sdvg_SetStrokeWidth(stroke_w * 0.25f);
   sSI numSeg = 96;
   sSI numPoints = numSeg * 2;
   sF32 w = (sM_2PIf / numSeg);
   sF32 a = ang_x * 0.5f;
   sF32 x1, y1;
   sF32 x2, y2;
   if(1)
   {
      sSI maxPoints = 4096;
      sSI pointIdx = 0;
      if(_bAA
         ? sdvg_BeginLinesAA(maxPoints)
         : sdvg_BeginLines(maxPoints)
         )
      {
         for(sSI i = 0; i < numPoints/2; i++)
         {
            if(pointIdx == maxPoints)
            {
               sdvg_End();

               if(_bAA)
                  sdvg_BeginLinesAA(maxPoints);
               else
                  sdvg_BeginLines(maxPoints);
               pointIdx = 0;
            }

            x1 = sinf(a) * 200.0f + (VP_W * 0.5f);
            y1 = cosf(a) * 200.0f + (VP_H * 0.5f);
            sdvg_Vertex2f(x1, y1);

            x2 = sinf(a) * 120.0f + (VP_W * 0.5f);
            y2 = cosf(a) * 120.0f + (VP_H * 0.5f);
            sdvg_Vertex2f(x2, y2);

            a += w;
            pointIdx += 2;
         }
         // trace "xxx t="+(milliSeconds()-t);
         sdvg_End();
      }
   }
   else
   {
      if(_bAA
         ? sdvg_BeginLinesAA(numPoints)
         : sdvg_BeginLines(numPoints)
         )
      {
         for(sSI i = 0; i < numPoints / 2; i++)
         {
            x1 = sinf(a) * 200.0f + (VP_W * 0.5f);
            y1 = cosf(a) * 200.0f + (VP_H * 0.5f);
            sdvg_Vertex2f(x1, y1);

            x2 = sinf(a) * 120.0f + (VP_W * 0.5f);
            y2 = cosf(a) * 120.0f + (VP_H * 0.5f);
            sdvg_Vertex2f(x2, y2);

            a += w;
         }
         sdvg_End();
      }
   }
}

// ---------------------------------------------------------------------------- TestBeginPointsSquare (31+32)
static void TestBeginPointsSquare(sBool _bAA) {
   sdvg_SetPointRadius(stroke_w * 2.0f);
   sUI numPoints = 32u;
   sF32 w = (sM_2PIf / numPoints);
   sF32 a = ang_x * 0.5f;
   if(_bAA
      ? sdvg_BeginPointsSquareAA(numPoints)
      : sdvg_BeginPointsSquare(numPoints)
      )
   {
      for(sUI i = 0u; i < numPoints; i++)
      {
         sF32 x = sinf(a) * 200.0f + (VP_W * 0.5f);
         sF32 y = cosf(a) * 200.0f + (VP_H * 0.5f);
         sdvg_Vertex2f(x, y);

         a += w;
      }
      sdvg_End();
   }
}

// ---------------------------------------------------------------------------- TestBeginPointsRound (33+34)
static void TestBeginPointsRound(sBool _bAA) {
   sdvg_SetPointRadius(stroke_w * 2.0f);
   sUI numPoints = 32u;
   sF32 w = (sM_2PIf / numPoints);
   sF32 a = ang_x * 0.5f;
   if(_bAA
      ? sdvg_BeginPointsRoundAA(numPoints)
      : sdvg_BeginPointsRound(numPoints)
      )
   {
      for(sUI i = 0u; i < numPoints; i++)
      {
         sF32 x = sinf(a) * 200.0f + (VP_W * 0.5f);
         sF32 y = cosf(a) * 200.0f + (VP_H * 0.5f);
         sdvg_Vertex2f(x, y);

         a += w;
      }
      sdvg_End();
   }
}

// ---------------------------------------------------------------------------- TestBeginFilledTriangles (35)
static void TestBeginFilledTriangles(void) {
   sdvg_SetFillColor4f(1.0f, 0.5f, 0.5f, fill_alpha);
   sF32 a = ang_x * 0.5f;
   sF32 w = 240.0f;
   sF32 h = 180.0f;
   sF32 x = sinf(a) * 200.0f + (VP_W * 0.5f) - w*0.5f;
   sF32 y = cosf(a) * 200.0f + (VP_H * 0.5f) - h*0.5f;
   sdvg_BindShader(0u);  // use built-in shader
   if(sdvg_BeginFilledTriangles(2u*3u))
   {
      // 1
      sdvg_Vertex2f(x, y);
      sdvg_Vertex2f(x+w, y);
      sdvg_Vertex2f(x+w, y+h);

      // 2
      sdvg_Vertex2f(x, y);
      sdvg_Vertex2f(x+w, y+h);
      sdvg_Vertex2f(x, y+h);

      sdvg_End();
   }
}

// ---------------------------------------------------------------------------- TestBeginFilledTriangleFan (36)
static void TestBeginFilledTriangleFan(void) {
   sdvg_SetFillColor4f(0.5f, 0.5f, 1.0f, fill_alpha);
   sF32 a = ang_x * 0.5f;
   sF32 w = 240.0f;
   sF32 h = 180.0f;
   sF32 x = sinf(a) * 200.0f + (VP_W*0.5f) - w*0.5f;
   sF32 y = cosf(a) * 200.0f + (VP_H*0.5f) - h*0.5f;
   sdvg_BindShader(0u);  // use built-in shader
   if(sdvg_BeginFilledTriangleFan(4u))
   {
      sdvg_Vertex2f(x, y);
      sdvg_Vertex2f(x+w, y);
      sdvg_Vertex2f(x+w, y+h);
      sdvg_Vertex2f(x, y+h);

      sdvg_End();
   }
}

// ---------------------------------------------------------------------------- TestBeginFilledTriangleStrip (37)
static void TestBeginFilledTriangleStrip(void) {
   sdvg_SetFillColor4f(0.5f, 1.0f, 0.5f, fill_alpha);
   sF32 a = ang_x * 0.5f;
   sF32 w = 240.0f;
   sF32 h = 180.0f;
   sF32 x = sinf(a) * 200.0f + (VP_W*0.5f) - w*0.5f;
   sF32 y = cosf(a) * 200.0f + (VP_H*0.5f) - h*0.5f;
   sdvg_BindShader(0u);  // use built-in shader
   if(sdvg_BeginFilledTriangleStrip(4u))
   {
      sdvg_Vertex2f(x+w, y);
      sdvg_Vertex2f(x+w, y+h);
      sdvg_Vertex2f(x,   y);
      sdvg_Vertex2f(x,   y+h);  // caution: CCW

      sdvg_End();
   }
}

// ---------------------------------------------------------------------------- TestBeginFilledGouraudModulateTriangles (38)
static void TestBeginFilledGouraudModulateTriangles(void) {
   sdvg_SetFillColor4f(1.0f, 1.0f, 1.0f, 1.0f);
   sdvg_SetGlobalAlpha(fill_alpha);
   sF32 a = ang_x * 0.5f;
   sF32 w = 240.0f;
   sF32 h = 180.0f;
   sF32 x = sinf(a) * 200.0f + (VP_W*0.5f) - w*0.5f;
   sF32 y = cosf(a) * 200.0f + (VP_H*0.5f) - h*0.5f;
   sdvg_BindShader(0u);  // use built-in shader
   if(sdvg_BeginFilledGouraudTriangles(2u*3u))
   {
      // 1
      sdvg_ColorARGB(0xffff0000u);
      sdvg_Vertex2f(x, y);

      sdvg_ColorARGB(0xffffFF00u);
      sdvg_Vertex2f(x+w, y);

      sdvg_ColorARGB(0xff00FFFFu);
      sdvg_Vertex2f(x+w, y+h);

      // 2
      sdvg_ColorARGB(0xffff0000u);
      sdvg_Vertex2f(x, y);

      sdvg_ColorARGB(0xff00FFFFu);
      sdvg_Vertex2f(x+w, y+h);

      sdvg_ColorARGB(0xff5FaFFFu);
      sdvg_Vertex2f(x, y+h);

      sdvg_End();
   }
}

// ---------------------------------------------------------------------------- TestBeginFilledGouraudModulateTriangleFan (39)
static void TestBeginFilledGouraudModulateTriangleFan(void) {
   sdvg_SetFillColor4f(1.0f, 1.0f, 1.0f, 1.0f);
   sdvg_SetGlobalAlpha(fill_alpha);
   sF32 a = ang_x * 0.5f;
   sF32 w = 240.0f;
   sF32 h = 180.0f;
   sF32 x = sinf(a) * 200.0f + (VP_W*0.5f) - w*0.5f;
   sF32 y = cosf(a) * 200.0f + (VP_H*0.5f) - h*0.5f;
   sdvg_BindShader(0u);  // use built-in shader
   if(sdvg_BeginFilledGouraudTriangleFan(4u))
   {
      sdvg_ColorARGB(0xffff0000u);
      sdvg_Vertex2f(x, y);

      sdvg_ColorARGB(0xffffFF00u);
      sdvg_Vertex2f(x+w, y);

      sdvg_ColorARGB(0xff00FFFFu);
      sdvg_Vertex2f(x+w, y+h);

      sdvg_ColorARGB(0xff5FaFFFu);
      sdvg_Vertex2f(x, y+h);

      sdvg_End();
   }
}

// ---------------------------------------------------------------------------- TestBeginFilledGouraudModulateTriangleStrip (40)
static void TestBeginFilledGouraudModulateTriangleStrip(void) {
   sdvg_SetFillColor4f(1.0f, 1.0f, 1.0f, 1.0f);
   sdvg_SetGlobalAlpha(fill_alpha);
   sF32 a = ang_x * 0.5f;
   sF32 w = 240.0f;
   sF32 h = 180.0f;
   sF32 x = sinf(a) * 200.0f + (VP_W*0.5f) - w*0.5f;
   sF32 y = cosf(a) * 200.0f + (VP_H*0.5f) - h*0.5f;
   sdvg_BindShader(0u);  // use built-in shader
   if(sdvg_BeginFilledGouraudTriangleStrip(4u))
   {
      sdvg_ColorARGB(0xffffFF00u);
      sdvg_Vertex2f(x+w, y);

      sdvg_ColorARGB(0xff00FFFFu);
      sdvg_Vertex2f(x+w, y+h);

      sdvg_ColorARGB(0xffff0000u);
      sdvg_Vertex2f(x, y);

      sdvg_ColorARGB(0xff5FaFFFu);
      sdvg_Vertex2f(x, y+h);  // caution: CCW

      sdvg_End();
   }
}

// ---------------------------------------------------------------------------- TestBeginTexturedTriangles (41+42)
static void TestBeginTexturedTriangles(sBool _bAlpha) {
   sdvg_BindTexture2D(_bAlpha ? tex_alpha_id : tex_id, YAC_FALSE/*bRepeat*/, YAC_TRUE/*bFilter*/);
   sdvg_SetFillColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
   sF32 a = ang_x * 0.5f;
   sF32 w = 240.0f;
   sF32 h = 180.0f;
   sF32 x = sinf(a) * 200.0f + (VP_W*0.5f) - w*0.5f;
   sF32 y = cosf(a) * 200.0f + (VP_H*0.5f) - h*0.5f;
   sdvg_BindShader(0u);  // use built-in shader
   if(_bAlpha
      ? sdvg_BeginTexturedTrianglesAlpha(2u*3u)
      : sdvg_BeginTexturedTriangles(2u*3u)
      )
   {
      // 1
      sdvg_TexCoord2f(0.0f, 0.0f);
      sdvg_Vertex2f(x, y);

      sdvg_TexCoord2f(1.0f, 0.0f);
      sdvg_Vertex2f(x+w, y);

      sdvg_TexCoord2f(1.0f, 1.0f);
      sdvg_Vertex2f(x+w, y+h);

      // 2
      sdvg_TexCoord2f(0.0f, 0.0f);
      sdvg_Vertex2f(x, y);

      sdvg_TexCoord2f(1.0f, 1.0f);
      sdvg_Vertex2f(x+w, y+h);

      sdvg_TexCoord2f(0.0f, 1.0f);
      sdvg_Vertex2f(x, y+h);

      sdvg_End();
   }
   sdvg_UnbindTexture2D();
}

// ---------------------------------------------------------------------------- TestBeginTexturedTriangleFan (43+44)
static void TestBeginTexturedTriangleFan(sBool _bAlpha) {
   sdvg_BindTexture2D(_bAlpha ? tex_alpha_id : tex_id, YAC_FALSE/*bRepeat*/, YAC_TRUE/*bFilter*/);
   sdvg_SetFillColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
   sF32 a = ang_x * 0.5f;
   sF32 w = 240.0f;
   sF32 h = 180.0f;
   sF32 x = sinf(a) * 200.0f + (VP_W*0.5f) - w*0.5f;
   sF32 y = cosf(a) * 200.0f + (VP_H*0.5f) - h*0.5f;
   sdvg_BindShader(0u);  // use built-in shader
   if(_bAlpha
      ? sdvg_BeginTexturedTriangleFanAlpha(4u)
      : sdvg_BeginTexturedTriangleFan(4u)
      )
   {
      sdvg_TexCoord2f(0.0f, 0.0f);
      sdvg_Vertex2f(x, y);

      sdvg_TexCoord2f(1.0f, 0.0f);
      sdvg_Vertex2f(x+w, y);

      sdvg_TexCoord2f(1.0f, 1.0f);
      sdvg_Vertex2f(x+w, y+h);

      sdvg_TexCoord2f(0.0f, 1.0f);
      sdvg_Vertex2f(x, y+h);

      sdvg_End();
   }
   sdvg_UnbindTexture2D();
}

// ---------------------------------------------------------------------------- TestBeginTexturedTriangleStrip (45+46)
static void TestBeginTexturedTriangleStrip(sBool _bAlpha) {
   sdvg_BindTexture2D(_bAlpha ? tex_alpha_id : tex_id, YAC_FALSE/*bRepeat*/, YAC_TRUE/*bFilter*/);
   sdvg_SetFillColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
   sF32 a = ang_x * 0.5f;
   sF32 w = 240.0f;
   sF32 h = 180.0f;
   sF32 x = sinf(a) * 200.0f + (VP_W*0.5f) - w*0.5f;
   sF32 y = cosf(a) * 200.0f + (VP_H*0.5f) - h*0.5f;
   sdvg_BindShader(0u);  // use built-in shader
   if(_bAlpha
      ? sdvg_BeginTexturedTriangleStripAlpha(4u)
      : sdvg_BeginTexturedTriangleStrip(4u)
      )
   {
      sdvg_TexCoord2f(1.0f, 0.0f);
      sdvg_Vertex2f(x+w, y);

      sdvg_TexCoord2f(1.0f, 1.0f);
      sdvg_Vertex2f(x+w, y+h);

      sdvg_TexCoord2f(0.0f, 0.0f);
      sdvg_Vertex2f(x, y);

      sdvg_TexCoord2f(0.0f, 1.0f);
      sdvg_Vertex2f(x, y+h);  // caution: CCW

      sdvg_End();
   }
   sdvg_UnbindTexture2D();
}

// ---------------------------------------------------------------------------- TestBeginTexturedGouraudTriangles (47)
static void TestBeginTexturedGouraudTriangles(sBool _bAlpha) {
   sdvg_BindTexture2D(_bAlpha ? tex_alpha_id : tex_id, YAC_FALSE/*bRepeat*/, YAC_TRUE/*bFilter*/);
   sdvg_SetFillColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
   sF32 a = ang_x * 0.5f;
   sF32 w = 240.0f;
   sF32 h = 180.0f;
   sF32 x = sinf(a) * 200.0f + (VP_W*0.5f) - w*0.5f;
   sF32 y = cosf(a) * 200.0f + (VP_H*0.5f) - h*0.5f;
   sdvg_BindShader(0u);  // use built-in shader
   if(_bAlpha
      ? sdvg_BeginTexturedGouraudTrianglesAlpha(2u*3u)
      : sdvg_BeginTexturedGouraudTriangles(2u*3u)
      )
   {
      // 1
      sdvg_TexCoord2f(0.0f, 0.0f);
      sdvg_ColorARGB(0xFFFF4040u);
      sdvg_Vertex2f(x, y);

      sdvg_TexCoord2f(1.0f, 0.0f);
      sdvg_ColorARGB(0xFFFFFF40u);
      sdvg_Vertex2f(x+w, y);

      sdvg_TexCoord2f(1.0f, 1.0f);
      sdvg_ColorARGB(0xFF4040FFu);
      sdvg_Vertex2f(x+w, y+h);

      // 2
      sdvg_TexCoord2f(0.0f, 0.0f);
      sdvg_ColorARGB(0xFFFF4040u);
      sdvg_Vertex2f(x, y);

      sdvg_TexCoord2f(1.0f, 1.0f);
      sdvg_ColorARGB(0xFF4040FFu);
      sdvg_Vertex2f(x+w, y+h);

      sdvg_TexCoord2f(0.0f, 1.0f);
      sdvg_ColorARGB(0xFF40FFFFu);
      sdvg_Vertex2f(x, y+h);

      sdvg_End();
   }
   sdvg_UnbindTexture2D();
}

// ---------------------------------------------------------------------------- TestBeginTexturedGouraudTriangleFan (49+50)
static void TestBeginTexturedGouraudTriangleFan(sBool _bAlpha) {
   sdvg_BindTexture2D(_bAlpha ? tex_alpha_id : tex_id, YAC_FALSE/*bRepeat*/, YAC_TRUE/*bFilter*/);
   sdvg_SetFillColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
   sF32 a = ang_x * 0.5f;
   sF32 w = 240.0f;
   sF32 h = 180.0f;
   sF32 x = sinf(a) * 200.0f + (VP_W*0.5f) - w*0.5f;
   sF32 y = cosf(a) * 200.0f + (VP_H*0.5f) - h*0.5f;
   sdvg_BindShader(0u);  // use built-in shader
   if(_bAlpha
      ? sdvg_BeginTexturedGouraudTriangleFanAlpha(4u)
      : sdvg_BeginTexturedGouraudTriangleFan(4u)
      )
   {
      sdvg_TexCoord2f(0.0f, 0.0f);
      sdvg_ColorARGB(0xFFFF4040u);
      sdvg_Vertex2f(x, y);

      sdvg_TexCoord2f(1.0f, 0.0f);
      sdvg_ColorARGB(0xFFFFFF40u);
      sdvg_Vertex2f(x+w, y);

      sdvg_TexCoord2f(1.0f, 1.0f);
      sdvg_ColorARGB(0xFF4040FFu);
      sdvg_Vertex2f(x+w, y+h);

      sdvg_TexCoord2f(0.0f, 1.0f);
      sdvg_ColorARGB(0xFF40FFFFu);
      sdvg_Vertex2f(x, y+h);

      sdvg_End();
   }
   sdvg_UnbindTexture2D();
}

// ---------------------------------------------------------------------------- TestBeginTexturedGouraudTriangleStrip (51+52)
static void TestBeginTexturedGouraudTriangleStrip(sBool _bAlpha) {
   sdvg_BindTexture2D(_bAlpha ? tex_alpha_id : tex_id, YAC_FALSE/*bRepeat*/, YAC_TRUE/*bFilter*/);
   sdvg_SetFillColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
   sF32 a = ang_x * 0.5f;
   sF32 w = 240.0f;
   sF32 h = 180.0f;
   sF32 x = sinf(a) * 200.0f + (VP_W*0.5f) - w*0.5f;
   sF32 y = cosf(a) * 200.0f + (VP_H*0.5f) - h*0.5f;
   sdvg_BindShader(0u);  // use built-in shader
   if(_bAlpha
      ? sdvg_BeginTexturedGouraudTriangleStripAlpha(4u)
      : sdvg_BeginTexturedGouraudTriangleStrip(4u)
      )
   {
      sdvg_TexCoord2f(1.0f, 0.0f);
      sdvg_ColorARGB(0xFFFFFF40u);
      sdvg_Vertex2f(x+w, y);

      sdvg_TexCoord2f(1.0f, 1.0f);
      sdvg_ColorARGB(0xFF4040FFu);
      sdvg_Vertex2f(x+w, y+h);

      sdvg_TexCoord2f(0.0f, 0.0f);
      sdvg_ColorARGB(0xFFFF4040u);
      sdvg_Vertex2f(x, y);

      sdvg_TexCoord2f(0.0f, 1.0f);
      sdvg_ColorARGB(0xFF40FFFFu);
      sdvg_Vertex2f(x, y+h);  // caution: CCW

      sdvg_End();
   }
   sdvg_UnbindTexture2D();
}

// ---------------------------------------------------------------------------- TestText_1 (53)
static void TestText_1(void) {
   sdvg_BindFont(&font, YAC_FALSE/*bFilter*/);
   sdvg_EnableBlending();
   sdvg_SetFillColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
   const char *s = "hello, world.\nmulti\nline\ntext.";

   sF32 minX, maxX, minY, maxY;
   sdvg_TextBBox(&font, s, &minX, &maxX, &minY, &maxY);
   sF32 w = (maxX - minX);
   sF32 h = (maxY - minY);
   // trace "xxx min=("+minX+","+minY+") max=("+maxX+","+maxY+")";

   sF32 x = sinf(ang_x*0.5f) * (640.0f-w)*0.5f + 320.0f - w*0.5f;
   sF32 y = sinf(ang_y*0.5f) * (480.0f-h)*0.5f + 240.0f - h*0.5f;

   sdvg_DrawText(s, x - minX, y - minY);

   sdvg_UnbindFont();
}

// ---------------------------------------------------------------------------- TestText_2_Clip (54)
static void TestText_2_Clip(void) {
   sdvg_BindFont(&font, YAC_FALSE/*bFilter*/);
   sdvg_EnableBlending();
   sdvg_SetFillColor4f(1.0f, 1.0f, 1.0f, fill_alpha);

   const char *s = "############\ntext*text*text*text\nclip*clip*clip*clip*\ntest*test*test*test.\n############";

   sF32 minX, maxX, minY, maxY;
   sdvg_TextBBox(&font, s, &minX, &maxX, &minY, &maxY);
   sF32 w = (maxX - minX);
   sF32 h = (maxY - minY);

   sF32 x = sinf(ang_x*0.5f) * (640.0f-w)*0.5f + 320.0f - w*0.5f - minX;
   sF32 y = sinf(ang_y*0.5f) * (480.0f-h)*0.5f + 240.0f - h*0.5f - minY;
   w += minX;
   h += minY;

   sF32 clipW = sinf(ang_w*8.0f) * w*0.5f + w*0.5f;
   sF32 clipH = sinf(ang_h*8.0f) * h*0.5f + h*0.5f;

   sF32 clipLeft  = x + w*0.5f - clipW*0.5f;
   sF32 clipRight = clipLeft + clipW;

   sF32 clipTop    = y + h*0.5f - clipH*0.5f;
   sF32 clipBottom = clipTop + clipH;

   sdvg_DrawTextClipped(s, x, y, clipLeft, clipTop, clipRight, clipBottom);

   sdvg_UnbindFont();
}

// ---------------------------------------------------------------------------- TestText_3_Swirl (55)
static sUI test_text_3_shader_idx = 0u;
static void TestText_3_draw(const char *_s, sF32 _scl, sF32 _ang, sF32 _deltaC, sU8 _a, sF32 _hue) {
   char sFloor[256];
   char sCeil[256];
   sSI i = 0;
   sF32 deltaCF = 0;
   if(_deltaC >= 0.5f)
      deltaCF = (_deltaC-0.5f) * 2.0f * 26.0f;
   else if(_deltaC <= -0.5f)
      deltaCF = -(_deltaC+0.5f) * 2.0f * -26.0f;
   sF32 deltaCFrac = sFRAC(deltaCF);
   if(deltaCFrac < 0.0f)
      deltaCFrac += 1.0f;
   sSI deltaCFloor = (sSI)floorf(deltaCF);
   sSI deltaCCeil = (sSI)ceilf(deltaCF);
   sUI numChars = (sUI)strlen(_s);
   for(sUI charIdx = 0u; charIdx < numChars; charIdx++)
   {
      sFloor[i] = _s[i];
      sCeil [i] = _s[i];
      if(' ' != _s[i])
      {
         char c = sFloor[i] + deltaCFloor;
         if(c < 33)
            c = (c - 33) + 'z';
         else if(c > 'z')
            c = (c - 'z') + 33;
         sFloor[i] = c;

         c = sCeil[i] + deltaCCeil;
         if(c < 33)
            c = (c - 33) + 'z';
         else if(c > 'z')
            c = (c - 'z') + 33;
         sCeil[i] = c;
      }
      i++;
   }

   sdvg_Uniform2f("u_scale", _scl, _scl);
   sdvg_Uniform1f("u_ang", _ang);
   sU8 a;

   if(_hue < 0.0f)
      _hue += 360.0f;
   sU32 c24 = sdvg_HSVAToARGB(_hue, 0.3f/*s*/, 1.0f/*v*/, 0u/*a*/);

   deltaCFrac = deltaCFrac + ((deltaCFrac * deltaCFrac * (3.0f - 2.0f * deltaCFrac))-deltaCFrac) * 0.5f;

   // if(255 == _a) trace "xxx deltaCFloor="+deltaCFloor+" deltaCCeil="+deltaCCeil+" deltaCFrac="+deltaCFrac;
   a = (sU8)(_a * (1.0f - deltaCFrac) * fill_alpha);
   if(a > 0u)
   {
      sdvg_Uniform1f("u_scale_to_ang", sM_2PIf / sdvg_TextWidth(&font, sFloor));
      sdvg_SetColorARGB( (a << 24) | c24 );
      sdvg_DrawText(sFloor, 0, 0);
   }

   a = (sU8)(_a * deltaCFrac * fill_alpha);
   if(a > 0u)
   {
      sdvg_Uniform1f("u_scale_to_ang", sM_2PIf / sdvg_TextWidth(&font, sCeil));
      sdvg_SetColorARGB( (a << 24) | c24 );
      sdvg_DrawText(sCeil, 0, 0);
   }
}
static void TestText_3_Swirl(void) {
   if(0u == test_text_3_shader_idx)
   {
      const char *vs =
         "uniform mat4 u_transform; \n"
         "uniform float u_ang; \n"
         "uniform float u_scale_to_ang; \n"
         "uniform float u_scale_to_dist; \n"
         "uniform vec2  u_scale; \n"
         "uniform vec2 u_center; \n"
         " \n"
         "ATTRIBUTE vec2 a_vertex; \n"
         "ATTRIBUTE vec2 a_uv; \n"
         " \n"
         "VARYING_OUT vec2 v_uv; \n"
         " \n"
         "void main(void) { \n"
         "  float a = a_vertex.x * u_scale_to_ang; \n"
         "  vec2 n = vec2(sin(u_ang + a), cos(u_ang + a)); \n"
         "  vec2 v = vec2(n.x * u_scale.x, n.y * u_scale.y); \n"
         "  v += n * a_vertex.y * u_scale_to_dist; \n"
         "  v += u_center; \n"
         "  gl_Position = u_transform * vec4(v,0,1); \n"
         "  v_uv = a_uv; \n"
         "} \n"
         ;
      const char *fs =
         "uniform sampler2D u_sampler; \n"
         "uniform vec4      u_color_fill; \n"
         " \n"
         "VARYING_IN vec2 v_uv; \n"
         " \n"
         "void main(void) { \n"
         "  OUT_FRAGCOLOR = vec4(u_color_fill.rgb, TEXTURE2D(u_sampler, v_uv).TEX_ALPHA * u_color_fill.a); \n"
         "} \n"
         ;
      test_text_3_shader_idx = sdvg_CreateShader(vs, fs, "test_shadervg/test_text_3_swirl");
      if(0u == test_text_3_shader_idx)
      {
         Derrorprintf("failed to created test_text_3_shader_idx");
      }
   }
   if(test_text_3_shader_idx >= 1u)
   {
      sdvg_BindFont(&font, YAC_TRUE/*bFilter*/);
      sdvg_EnableBlending();

      sdvg_BindShader(test_text_3_shader_idx);
      sdvg_Uniform2f("u_center", 320.0f, 240.0f);
      sdvg_Uniform1f("u_scale_to_dist", 1.3f);

      const char *s = "hello, world. round and round.";  // 26 glyphs =>  (26*2*7*2 = 728 triangles)

      sF32 rotBaseA = ang_h * 2.0f;
      sF32 rotStepA = sM_2PIf / 16.0f;
      sF32 rotA;

      sF32 rotBaseB = ang_w * 4.0f;
      sF32 rotStepB = sM_2PIf / 24.0f;

      sF32 rotBaseC = ang_c;
      sF32 rotStepC = sM_2PIf / 43.0f;

      sF32 baseScale = 240.0f;
      sF32 scaleStep = 40.0f;
      sF32 scaleMod  = 25.0f;

      sF32 rotBaseHue = ang_x * (360.0f / sM_2PIf);
      sF32 hueStep = 360.0 / 5.0;

      rotA = sinf(rotBaseA + rotStepA*0.0f) * sM_PIf;
      TestText_3_draw(s,
                      baseScale - scaleStep*0.0f + sinf(rotBaseB + rotStepB*0.0f)*scaleMod+scaleMod,
                      rotA,
                      sinf(rotBaseC + rotStepC*0.0f),
                      255u,
                      rotBaseHue + sinf(rotBaseB + rotStepB*0.0f)*hueStep
                      );

      rotA = sinf(rotBaseA + rotStepA*1.0f) * sM_PIf;
      TestText_3_draw(s,
                      baseScale - scaleStep*1.0f + sinf(rotBaseB + rotStepB*1.0f)*scaleMod+scaleMod,
                      rotA,
                      sinf(rotBaseC + rotStepC*1.0f),
                      175u,
                      rotBaseHue + sinf(rotBaseB + rotStepB*1.0f)*hueStep
                      );

      rotA = sinf(rotBaseA + rotStepA*2.0f) * sM_PIf;
      TestText_3_draw(s,
                      baseScale - scaleStep*2.0f + sinf(rotBaseB + rotStepB*2.0f)*scaleMod+scaleMod,
                      rotA,
                      sinf(rotBaseC + rotStepC*2.0f),
                      127u,
                      rotBaseHue + sinf(rotBaseB + rotStepB*2.0f)*hueStep
                      );

      rotA = sinf(rotBaseA + rotStepA*3.0f) * sM_PIf;
      TestText_3_draw(s,
                      baseScale - scaleStep*3.0f + sinf(rotBaseB + rotStepB*3.0f)*scaleMod+scaleMod,
                      rotA,
                      sinf(rotBaseC + rotStepC*3.0f),
                      79u,
                      rotBaseHue + sinf(rotBaseB + rotStepB*3.0f)*hueStep
                      );

      rotA = sinf(rotBaseA + rotStepA*4.0f) * sM_PIf;
      TestText_3_draw(s,
                      baseScale - scaleStep*4.0f + sinf(rotBaseB + rotStepB*4.0f)*scaleMod+scaleMod,
                      rotA,
                      sinf(rotBaseC + rotStepC*4.0f),
                      31u,
                      rotBaseHue + sinf(rotBaseB + rotStepB*4.0f)*45.0f
                      );

      rotA = sinf(rotBaseA + rotStepA*5.0f) * sM_PIf;
      TestText_3_draw(s,
                      baseScale - scaleStep*5.0f + sinf(rotBaseB + rotStepB*4.0f)*scaleMod+scaleMod,
                      rotA,
                      sinf(rotBaseC + rotStepC*5.0f),
                      18u,
                      rotBaseHue + sinf(rotBaseB + rotStepB*5.0f)*45.0f
                      );

      rotA = sinf(rotBaseA + rotStepA*6.0f) * sM_PIf;
      TestText_3_draw(s,
                      baseScale - scaleStep*6.0f + sinf(rotBaseB + rotStepB*4.0f)*scaleMod+scaleMod,
                      rotA,
                      sinf(rotBaseC + rotStepC*6.0f),
                      10u,
                      rotBaseHue + sinf(rotBaseB + rotStepB*6.0f)*45.0f
                      );

      sdvg_UnbindFont();
      sdvg_UnbindShader();
   }
}

// ---------------------------------------------------------------------------- TestText_4_Ul (56)
static void TestText_4_Ul(void) {
   sdvg_BindFont(&font, YAC_FALSE/*bFilter*/);
   sdvg_EnableBlending();

   const char *s = "hell\ao, wo\arld.\n\amulti\nlin\ae\nte\axt.";

   sF32 minX, maxX, minY, maxY;
   sdvg_TextBBox(&font, s, &minX, &maxX, &minY, &maxY);
   sF32 w = (maxX - minX);
   sF32 h = (maxY - minY);

   sF32 x = sinf(ang_x*0.5f) * (640.0f-w)*0.5f + 320.0f - w*0.5f;
   sF32 y = sinf(ang_y*0.5f) * (480.0f-h)*0.5f + 240.0f - h*0.5f;

   x -= minX;
   y -= minY;

   // trace "xxx TestText_4_Ul: p=("+x+";"+y+") s=("+w+","+h+") minX="+minX+" minY="+minY;

   sdvg_SetFillColor4f(1.0f, 1.0f, 1.0f, fill_alpha*0.25f);
   sdvg_DrawTextUnderline(s, x, y);

   sdvg_SetFillColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
   sdvg_DrawText(s, x, y);

   sdvg_UnbindFont();
}

// ---------------------------------------------------------------------------- TestText_5_Ul_Clip (57)
static void TestText_5_Ul_Clip(void) {
   sdvg_BindFont(&font, YAC_FALSE/*bFilter*/);
   sdvg_EnableBlending();

   const char *s = "############\ntext*text*text*text\nclip*clip*clip*clip*\ntest*test*test*test.\n############";

   sF32 minX, maxX, minY, maxY;
   sdvg_TextBBox(&font, s, &minX, &maxX, &minY, &maxY);
   sF32 w = (maxX - minX);
   sF32 h = (maxY - minY);

   sF32 x = sinf(ang_x*0.5f) * (640.0f-w)*0.5f + 320.0f - w*0.5f - minX;
   sF32 y = sinf(ang_y*0.5f) * (480.0f-h)*0.5f + 240.0f - h*0.5f - minY;
   w += minX;
   h += minY;

   sF32 clipW = sinf(ang_w*8.0f) * w*0.5f + w*0.5f;
   sF32 clipH = sinf(ang_h*8.0f) * h*0.5f + h*0.5f;

   sF32 clipLeft  = x + w*0.5f - clipW*0.5f;
   sF32 clipRight = clipLeft + clipW;

   sF32 clipTop    = y + h*0.5f - clipH*0.5f;
   sF32 clipBottom = clipTop + clipH;

   sdvg_SetFillColor4f(1.0f, 1.0f, 1.0f, fill_alpha*0.25f);
   sdvg_DrawTextUnderlineClipped(s, x, y, clipLeft, clipTop, clipRight, clipBottom);

   sdvg_SetFillColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
   sdvg_DrawTextClipped(s, x, y, clipLeft, clipTop, clipRight, clipBottom);

   sdvg_UnbindFont();
}

// ---------------------------------------------------------------------------- TestText_6_Accel (58)
static void TestText_6_Accel(void) {
   sdvg_BindFont(&font, YAC_FALSE/*bFilter*/);
   sdvg_EnableBlending();

   const char *s = "hell\ao, wo\arld.\n\amulti\nlin\ae\nte\axt.";

   sF32 minX, maxX, minY, maxY;
   sdvg_TextBBox(&font, s, &minX, &maxX, &minY, &maxY);
   sF32 w = (maxX - minX);
   sF32 h = (maxY - minY);

   sF32 x = sinf(ang_x*0.5f) * (640.0f-w)*0.5f + 320.0f - w*0.5f;
   sF32 y = sinf(ang_y*0.5f) * (480.0f-h)*0.5f + 240.0f - h*0.5f;

   x -= minX;
   y -= minY;

   sdvg_SetFillColor4f(1.0f, 1.0f, 1.0f, fill_alpha*0.5f);
   sdvg_DrawTextAccel(s, x, y);

   sdvg_SetFillColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
   sdvg_DrawText(s, x, y);

   sdvg_UnbindFont();
}

// ---------------------------------------------------------------------------- TestText_7_Accel_Clip (59)
static void TestText_7_Accel_Clip(void) {
   sdvg_BindFont(&font, YAC_FALSE/*bFilter*/);
   sdvg_EnableBlending();

   const char *s = "############\n\atext*t\aext*te\axt*tex\at\n\aclip*c\alip*cl\aip*cli\ap*\n\atest*t\aest*te\ast*tes\at.\n############";

   sF32 minX, maxX, minY, maxY;
   sdvg_TextBBox(&font, s, &minX, &maxX, &minY, &maxY);
   sF32 w = (maxX - minX);
   sF32 h = (maxY - minY);

   sF32 x = sinf(ang_x*0.5f) * (640.0f-w)*0.5f + 320.0f - w*0.5f - minX;
   sF32 y = sinf(ang_y*0.5f) * (480.0f-h)*0.5f + 240.0f - h*0.5f - minY;
   w += minX;
   h += minY;

   sF32 clipW = sinf(ang_w*8.0f) * w*0.5f + w*0.5f;
   sF32 clipH = sinf(ang_h*8.0f) * h*0.5f + h*0.5f;

   sF32 clipLeft  = x + w*0.5f - clipW*0.5f;
   sF32 clipRight = clipLeft + clipW;

   sF32 clipTop    = y + h*0.5f - clipH*0.5f;
   sF32 clipBottom = clipTop + clipH;

   sdvg_SetFillColor4f(1.0f, 1.0f, 1.0f, fill_alpha*0.5f);
   sdvg_DrawTextAccelClipped(s, x, y, clipLeft, clipTop, clipRight, clipBottom);

   sdvg_SetFillColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
   sdvg_DrawTextClipped(s, x, y, clipLeft, clipTop, clipRight, clipBottom);

   sdvg_UnbindFont();
}

// ---------------------------------------------------------------------------- TestText_8_Zoom (60+61)
static void TestText_8_Zoom(sBool _bSDF) {
   sdvg_font_t *f = _bSDF ? &font_zoom_sdf : &font_zoom;
   sdvg_BindFont(f, YAC_TRUE/*bFilter*/);
   sdvg_EnableBlending();
   sdvg_SetFillColor4f(1.0f, 1.0f, 1.0f, fill_alpha);

   const char *s = "Hello, world.\nmulti-line\ntext-test.";

   sF32 minX, maxX, minY, maxY;
   sdvg_TextBBox(f, s, &minX, &maxX, &minY, &maxY);
   sF32 w = (maxX - minX);
   sF32 h = (maxY - minY);

   sF32 x = w * -0.5f;
   sF32 y = h * -0.5f;

   sF32 zoomRel = sinf(ang_x*0.5f) * 0.5f + 0.5f;
   sF32 zoom = (1.0f + zoomRel * 8.0f);

   if(_bSDF)
   {
      sdvg_SetAlphaSDFRange( sLERP(0.83f, 0.90f, 1.0f - zoomRel),
                             sLERP(0.99f, 0.98f, 1.0f - zoomRel)
                             );
      sdvg_SetAlphaSDFExp( sLERP(0.7f, 0.5f, 1.0f - zoomRel) );
   }

   sF32 shift = sinf(ang_y)*200.0f + 200.0f;

   sF32 g = 20.0f*8.0f;
   sF32 aspect = ((sF32)(VP_W)) / VP_H;
   Matrix4f mProj;
   minnie_matrix4f_initOrtho(&mProj,
                             -g * zoom * aspect, g * zoom * aspect,
                             g * zoom/*bottom*/,  -g * zoom/*top*/,
                             0.0f/*znear*/,  10.0f/*zfar*/
                             );
   minnie_matrix4f_rotatef(&mProj, 0.0f, 0.0f, sinf(ang_h*4.0f)*(sM_PIf*0.25f));
   minnie_matrix4f_translatef(&mProj, shift, shift, 0.0f);
   sdvg_SetTransform(&mProj);

   sdvg_DrawText(s, x - minX, y - minY);

   sdvg_UnbindFont();
}

// ---------------------------------------------------------------------------- TestGradientToTexture (62)
static void TestGradientToTexture(void) {

   sF32 start1 = sinf(ang_x) * 200.0f + 220.0f;
   sF32 len1   = sinf(ang_y) * 500.0f + 520.0f;
   sF32 len2   = sinf(ang_w) * 300.0f + 320.0f;
   sF32 len3   = sinf(ang_h) * 400.0f + 420.0f;

   gradient_starts[1] = (sSI)(start1);
   gradient_starts[2] = (sSI)(start1 + len1);
   gradient_starts[3] = (sSI)(start1 + len1 + len2);
   gradient_starts[4] = (sSI)(start1 + len1 + len2 + len3);

   sdvg_BindTexture2D(tex_gradient_id, YAC_FALSE/*bRepeat*/, YAC_TRUE/*bFilter*/);
   sdvg_GradientToTexture(tex_gradient, 256u,
                          gradient_colors, 5u,
                          gradient_starts, 5u,
                          YAC_TRUE/*bSmoothStep*/
                          );
   sdvg_UpdateTexture2D(SDVG_TEXFMT_ARGB32, 256u, 1u,
                        tex_gradient, 256u*sizeof(sU32)
                        );

   sdvg_SetFillColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
   sF32 w = 240.0f;
   sF32 h = 180.0f;
   sF32 x = (640.0f-w)*0.5f;
   sF32 y = (480.0f-h)*0.5f;
   sdvg_BindShader(0u);  // use built-in shader
   if(sdvg_BeginTexturedTriangles(2u*3u))
   {
      // 1
      sdvg_TexCoord2f(0.0f, 0.0f);
      sdvg_Vertex2f(x, y);

      sdvg_TexCoord2f(1.0f, 0.0f);
      sdvg_Vertex2f(x+w, y);

      sdvg_TexCoord2f(1.0f, 1.0f);
      sdvg_Vertex2f(x+w, y+h);

      // 2
      sdvg_TexCoord2f(0.0f, 0.0f);
      sdvg_Vertex2f(x, y);

      sdvg_TexCoord2f(1.0f, 1.0f);
      sdvg_Vertex2f(x+w, y+h);

      sdvg_TexCoord2f(0.0f, 1.0f);
      sdvg_Vertex2f(x, y+h);

      sdvg_End();
   }
   sdvg_UnbindTexture2D();
}

// ---------------------------------------------------------------------------- SetupPaint*
void SetupPaintLinear(void) {
   sF32 pdx = VP_W;
   sF32 pdy = VP_H;
   sF32 a = ang_w * 0.5f;
   sF32 sa = sinf(a);
   sF32 ca = cosf(a);
   sF32 rx = pdx * ca - pdy * sa;
   sF32 ry = pdx * sa + pdy * ca;

   a = ang_c * 0.5f;
   sa = sinf(a);
   ca = cosf(a);
   pdx = VP_W*0.5f;
   pdy = VP_H*0.5f;
   sF32 cx = pdx * ca - pdy * sa;
   sF32 cy = pdx * sa + pdy * ca;

   // sdvg_PaintLinear(VP_W*0.5f, VP_H*0.5f, rx, ry);
   sdvg_PaintLinear(cx, cy, rx, ry);
   sdvg_BindTexture2D(tex_gradient_id, YAC_TRUE/*bRepeat*/, YAC_TRUE/*bFilter*/);
}

void SetupPaintRadial(void) {

   sF32 cx = sinf(ang_w*2.0f)*(VP_W*0.5f) + (VP_W*0.5f);
   sF32 cy = sinf(ang_h*2.0f)*(VP_H*0.5f) + (VP_H*0.5f);

   sF32 rx = sinf(ang_x*0.5f)*(VP_W*0.35f) + (VP_W*0.65f);
   sF32 ry = sinf(ang_c*4.0f)*(VP_H*0.35f) + (VP_H*0.65f);

#if 0
   cx = VP_W*0.5f;
   cy = VP_H*0.5f;

   rx = VP_W*0.5f;
   ry = VP_H*0.2f;
#endif

   sdvg_PaintRadial(cx, cy, rx, ry);
   sdvg_BindTexture2D(tex_gradient_id, YAC_TRUE/*bRepeat*/, YAC_TRUE/*bFilter*/);
}

void SetupPaintRadialCenter(void) {
   // tests 202+203
   sF32 cx = sinf(ang_w*2.0f)*(VP_W*0.01f);
   sF32 cy = sinf(ang_h*2.0f)*(VP_H*0.01f);

   sdvg_PaintRadial(cx, cy, VP_W*0.6f, VP_H*0.7f);
   sdvg_BindTexture2D(tex_gradient_id, YAC_TRUE/*bRepeat*/, YAC_TRUE/*bFilter*/);
}

void SetupPaintConic(void) {

   sF32 cx = sinf(ang_w*2.0f)*(VP_W*0.5f) + (VP_W*0.5f);
   sF32 cy = sinf(ang_h*2.0f)*(VP_H*0.5f) + (VP_H*0.5f);

   sF32 rx = sinf(ang_x*0.5f)*(VP_W*0.35f) + (VP_W*0.65f);
   sF32 ry = sinf(ang_c*4.0f)*(VP_H*0.35f) + (VP_H*0.65f);

   sF32 ang = sWRAP((ang_c * 8.0f) / sM_2PIf, 0.0f, 1.0f);

#if 0
   cx = VP_W*0.5f;
   cy = VP_H*0.5f;

   rx = VP_W*0.5f;
   ry = VP_H*0.2f;

   ang = 0.0f;
#endif

   sdvg_PaintConic(cx, cy, rx, ry, ang);
   sdvg_BindTexture2D(tex_gradient_id, YAC_TRUE/*bRepeat*/, YAC_TRUE/*bFilter*/);
}

void SetupPaintPattern(void) {

   sF32 cx = sinf(ang_w)*VP_W*0.5f + VP_W*0.5f;
   sF32 cy = cosf(ang_w)*VP_H*0.5f + VP_H*0.5f;

   sF32 dx = sinf(ang_x*0.5f) * 100.0f;
   sF32 dy = cosf(ang_x*0.5f) * 100.0f;

   sF32 sx = (sinf(ang_y*0.5f) * 7.0f + 8.0f) * 256.0f;
   sF32 sy = (sinf(ang_y*0.5f) * 7.0f + 8.0f) * 256.0f;

#if 0
   // cx = VP_W*0.5f;
   // cy = VP_H*0.5f;

   cx = 0.0f;
   cy = 0.0f;

   dx = 1.0f;
   dy = 0.0f;

   // sx = 256.0f;
   // sy = 256.0f;

   sx = 640.0f;
   sy = 480.0f;
#endif

   sdvg_PaintPattern(cx, cy, dx, dy, sx, sy);
   sdvg_BindTexture2D(tex_id, YAC_TRUE/*bRepeat*/, YAC_TRUE/*bFilter*/);
}

void SetupPaintPatternAlpha(void) {

   sF32 cx = sinf(ang_w)*VP_W*0.5f + VP_W*0.5f;
   sF32 cy = cosf(ang_w)*VP_H*0.5f + VP_H*0.5f;

   sF32 dx = sinf(ang_x*0.5f) * 100.0f;
   sF32 dy = cosf(ang_x*0.5f) * 100.0f;

   sF32 sx = (sinf(ang_y*0.5f) * 7.0f + 8.0f) * 256.0f;
   sF32 sy = (sinf(ang_y*0.5f) * 7.0f + 8.0f) * 256.0f;

#if 0
   // cx = VP_W*0.5f;
   // cy = VP_H*0.5f;

   cx = 0.0f;
   cy = 0.0f;

   dx = 1.0f;
   dy = 0.0f;

   // sx = 256.0f;
   // sy = 256.0f;

   sx = 640.0f;
   sy = 480.0f;
#endif

   sdvg_PaintPatternAlpha(cx, cy, dx, dy, sx, sy);
   sdvg_BindTexture2D(tex_pattern_1_alpha_id, YAC_TRUE/*bRepeat*/, YAC_TRUE/*bFilter*/);
}

void SetupPaintPatternDecal(void) {

   sF32 cx = sinf(ang_w)*VP_W*0.5f + VP_W*0.5f;
   sF32 cy = cosf(ang_w)*VP_H*0.5f + VP_H*0.5f;

   sF32 dx = sinf(ang_x*0.5f) * 100.0f;
   sF32 dy = cosf(ang_x*0.5f) * 100.0f;

   sF32 sx = (sinf(ang_y*0.5f) * 7.0f + 8.0f) * 256.0f;
   sF32 sy = (sinf(ang_y*0.5f) * 7.0f + 8.0f) * 256.0f;

#if 0
   // cx = VP_W*0.5f;
   // cy = VP_H*0.5f;

   cx = 0.0f;
   cy = 0.0f;

   dx = 1.0f;
   dy = 0.0f;

   // sx = 256.0f;
   // sy = 256.0f;

   sx = 640.0f;
   sy = 480.0f;
#endif

   sdvg_PaintPatternDecal(cx, cy, dx, dy, sx, sy);
   sdvg_BindTexture2D(tex_id, YAC_TRUE/*bRepeat*/, YAC_TRUE/*bFilter*/);
   sdvg_SetDecalAlpha(decal_alpha);
}

void SetupPaintPatternDecalAlpha(void) {

   sF32 cx = sinf(ang_w)*VP_W*0.5f + VP_W*0.5f;
   sF32 cy = cosf(ang_w)*VP_H*0.5f + VP_H*0.5f;

   sF32 dx = sinf(ang_x*0.5f) * 100.0f;
   sF32 dy = cosf(ang_x*0.5f) * 100.0f;

   sF32 sx = (sinf(ang_y*0.5f) * 7.0f + 8.0f) * 256.0f;
   sF32 sy = (sinf(ang_y*0.5f) * 7.0f + 8.0f) * 256.0f;

#if 0
   // cx = VP_W*0.5f;
   // cy = VP_H*0.5f;

   cx = 0.0f;
   cy = 0.0f;

   dx = 1.0f;
   dy = 0.0f;

   // sx = 256.0f;
   // sy = 256.0f;

   sx = 640.0f;
   sy = 480.0f;
#endif

   sdvg_PaintPatternDecalAlpha(cx, cy, dx, dy, sx, sy);
   sdvg_BindTexture2D(tex_pattern_1_alpha_id, YAC_TRUE/*bRepeat*/, YAC_TRUE/*bFilter*/);
   sdvg_SetDecalAlpha(decal_alpha);
}

void SetupPaintPatternGradientStatic(void) {
   sF32 dx = 1.0f;
   sF32 dy = 0.0f;

   sF32 x = 0.0f;
   sF32 y = 0.0f;

   sdvg_PaintPattern(x, y, dx, dy, VP_W, VP_H);
   sdvg_BindTexture2D(tex_gradient_id, YAC_FALSE/*bRepeat*/, YAC_TRUE/*bFilter*/);
}

void SetupPaintPatternStatic(void) {
   sdvg_PaintPattern(0.0f, 0.0f, 1.0f, 0.0f, VP_W, VP_H);
   sdvg_BindTexture2D(tex_id, YAC_FALSE/*bRepeat*/, YAC_TRUE/*bFilter*/);
}

void SetupPaintPatternGradientStaticDiagonal(void) {
   sdvg_PaintPattern(0.0f, 0.0f, 1.0f, 1.0f, VP_W, VP_H);
   sdvg_BindTexture2D(tex_gradient_id, YAC_FALSE/*bRepeat*/, YAC_TRUE/*bFilter*/);
}

// ---------------------------------------------------------------------------- DrawPaintBackground
void DrawPaintBackground(void) {
   if(sdvg_BeginFilledTriangles(2u*3u))
   {
      // 1
      sdvg_Vertex2f(0.0f, 0.0f);
      sdvg_Vertex2f(VP_W, 0.0f);
      sdvg_Vertex2f(VP_W, VP_H);

      // 2
      sdvg_Vertex2f(0.0f, 0.0f);
      sdvg_Vertex2f(VP_W, VP_H);
      sdvg_Vertex2f(0.0f, VP_H);

      sdvg_End();
   }
}

// ---------------------------------------------------------------------------- TestTrianglesGradientLinear (63)
static void TestTrianglesGradientLinear(void) {

   SetupPaintLinear();
   sdvg_BindShader(0u);  // use built-in shader
   sdvg_SetFillColor4f(0.5f, 0.5f, 0.5f, 1.0f);
   DrawPaintBackground();

   sF32 w = 400.0f;
   sF32 h = 300.0f;
   sF32 x = sinf(ang_x * 0.5f) * 200.0f + (VP_W*0.5f) - w*0.5f;
   sF32 y = cosf(ang_y * 0.5f) * 200.0f + (VP_H*0.5f) - h*0.5f;

   sdvg_BindShader(0u);  // use built-in shader

   sdvg_SetFillColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
   if(sdvg_BeginFilledTriangles(2u*3u))
   {
      // 1
      sdvg_Vertex2f(x, y);
      sdvg_Vertex2f(x+w, y);
      sdvg_Vertex2f(x+w, y+h);

      // 2
      sdvg_Vertex2f(x, y);
      sdvg_Vertex2f(x+w, y+h);
      sdvg_Vertex2f(x, y+h);

      sdvg_End();
   }
}

// ---------------------------------------------------------------------------- TestTrianglesGradientRadial (64)
static void TestTrianglesGradientRadial(void) {

   SetupPaintRadial();
   sdvg_BindShader(0u);  // use built-in shader
   sdvg_SetFillColor4f(0.5f, 0.5f, 0.5f, 1.0f);
   DrawPaintBackground();

   sF32 w = 400.0f;
   sF32 h = 300.0f;
   sF32 x = sinf(ang_x * 0.5f) * 200.0f + (VP_W*0.5f) - w*0.5f;
   sF32 y = cosf(ang_y * 0.5f) * 200.0f + (VP_H*0.5f) - h*0.5f;

   sdvg_BindShader(0u);  // use built-in shader

   sdvg_SetFillColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
   if(sdvg_BeginFilledTriangles(2u*3u))
   {
      // 1
      sdvg_Vertex2f(x, y);
      sdvg_Vertex2f(x+w, y);
      sdvg_Vertex2f(x+w, y+h);

      // 2
      sdvg_Vertex2f(x, y);
      sdvg_Vertex2f(x+w, y+h);
      sdvg_Vertex2f(x, y+h);

      sdvg_End();
   }
}

// ---------------------------------------------------------------------------- TestTrianglesGradientConic (65)
static void TestTrianglesGradientConic(void) {

   SetupPaintConic();
   sdvg_BindShader(0u);  // use built-in shader
   sdvg_SetFillColor4f(0.5f, 0.5f, 0.5f, 1.0f);
   DrawPaintBackground();

   sF32 w = 400.0f;
   sF32 h = 300.0f;
   sF32 x = sinf(ang_x * 0.5f) * 200.0f + (VP_W*0.5f) - w*0.5f;
   sF32 y = cosf(ang_y * 0.5f) * 200.0f + (VP_H*0.5f) - h*0.5f;

   sdvg_BindShader(0u);  // use built-in shader

   sdvg_SetFillColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
   if(sdvg_BeginFilledTriangles(2u*3u))
   {
      // 1
      sdvg_Vertex2f(x, y);
      sdvg_Vertex2f(x+w, y);
      sdvg_Vertex2f(x+w, y+h);

      // 2
      sdvg_Vertex2f(x, y);
      sdvg_Vertex2f(x+w, y+h);
      sdvg_Vertex2f(x, y+h);

      sdvg_End();
   }
}

// ---------------------------------------------------------------------------- SetupRotateMVP
static void SetupRotateMVP(void) {
   Matrix4f *m = sdvg_GetTransformRef();
   minnie_matrix4f_translatef(m, VP_W*0.5f, VP_H*0.5f, 0.0f);
   minnie_matrix4f_rotatef(m, 0.0f, 0.0f, ang_w);
   minnie_matrix4f_translatef(m, -VP_W*0.5f, -VP_H*0.5f, 0.0f);
   sdvg_TransformChanged();
}

// ---------------------------------------------------------------------------- TestPolygon_VBO (66)
static sUI polygon_vbo_id = 0u;
static void TestPolygon_VBO(sBool _bAA) {
   if(0u == polygon_vbo_id)
   {
      // Create + initialize VBO
      polygon_vbo_id = sdvg_CreateVBO((8u+1u)*2u*sizeof(sF32));
      sdvg_MapVBO(polygon_vbo_id);
      if(sdvg_BeginVBO32(8u+1u, 2u*sizeof(sF32)))
      {
         sdvg_Vertex2f( 30.0f,  90.0f);
         sdvg_Vertex2f(320.0f,  20.0f);
         sdvg_Vertex2f(640.0f,  80.0f);
         sdvg_Vertex2f(600.0f, 200.0f);
         sdvg_Vertex2f(300.0f, 220.0f);
         sdvg_Vertex2f(500.0f, 360.0f);
         sdvg_Vertex2f(300.0f, 470.0f);
         sdvg_Vertex2f(120.0f, 300.0f);
         sdvg_Vertex2f( 30.0f,  90.0f);  // closed polyline, AA only

         sdvg_End();
      }
      sdvg_UnmapVBO();
   }
   if(polygon_vbo_id >= 1u)
   {
      sdvg_EnableBlending();

      sdvg_SetFillColor4f(0.1f, 0.7f, _bAA ? 0.7f : 0.6f, fill_alpha);

      // Draw pre-initialized VBO
      sdvg_DrawPolygonFillFlatUniformVBO32(polygon_vbo_id, 0u/*byteOffset*/, 8u/*numVerts*/);
      sdvg_BindVBO(0);

      if(_bAA)
      {
         // Draw AA outline
         sdvg_SetStrokeWidth(1.0f);
         if(sdvg_GetEnableDebug())
            sdvg_SetStrokeColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
         else
            sdvg_SetStrokeColor4f(0.1f, 0.7f, 0.7f, fill_alpha);
         sdvg_DrawLineStripFlatAAVBO32(polygon_vbo_id, 0/*byteOffset*/, 8+1/*numVerts*/);
      }
   }
}

// ---------------------------------------------------------------------------- TestBeginFilledPolygon (68+69+70+71+72+73+74+75+77+78+79+80+81+82+83+84)
static void TestBeginFilledPolygon(sBool _bAA) {
   if(_bAA
      ? sdvg_BeginFilledPolygonAA(8u)
      : sdvg_BeginFilledPolygon(8u)
      )
   {
      sdvg_Vertex2f( 30.0f,  90.0f);
      sdvg_Vertex2f(320.0f,  20.0f);
      sdvg_Vertex2f(640.0f,  80.0f);
      sdvg_Vertex2f(600.0f, 200.0f);
      sdvg_Vertex2f(300.0f, 220.0f);
      sdvg_Vertex2f(500.0f, 360.0f);
      sdvg_Vertex2f(300.0f, 470.0f);
      sdvg_Vertex2f(120.0f, 300.0f);

      sdvg_End();
   }
}

// ---------------------------------------------------------------------------- TestBeginPolygon32 (76)
static void TestBeginPolygon32(sBool _bAA) {
   if(_bAA
      ? sdvg_BeginPolygonAA32(8u/*numVertices*/, 8u/*stride*/)
      : sdvg_BeginPolygon32(8u/*numVertices*/, 8u/*stride*/)
      )
   {
      sdvg_VertexOffset2f();

      sdvg_Vertex2f( 30.0f,  90.0f);
      sdvg_Vertex2f(320.0f,  20.0f);
      sdvg_Vertex2f(640.0f,  80.0f);
      sdvg_Vertex2f(600.0f, 200.0f);
      sdvg_Vertex2f(300.0f, 220.0f);
      sdvg_Vertex2f(500.0f, 360.0f);
      sdvg_Vertex2f(300.0f, 470.0f);
      sdvg_Vertex2f(120.0f, 300.0f);

      sdvg_End();
   }
}

// ---------------------------------------------------------------------------- TestBeginLineStripPattern (148+149)
static void TestBeginLineStripPattern(sBool _bAA) {
   sdvg_BindTexture2D(tex_line_pattern_alpha_id, YAC_TRUE/*bRepeat*/, _bAA/*bFilter*/);
   sdvg_SetLinePatternScale(1.0f / 112.0f);
   sdvg_SetLinePatternOffset(ang_w * (4.0f / sM_2PIf));
   sUI numSeg = 64u;
   sUI numPoints = numSeg + 1u;
   sF32 w = (sM_2PIf / numSeg);
   sF32 a = ang_x;
   sF32 x = 100.0f;
   sF32 xStep = 440.0f / numSeg;
   if(_bAA
      ? sdvg_BeginLineStripPatternAA(numPoints)
      : sdvg_BeginLineStripPattern(numPoints)
      )
   {
      for(sUI pointIdx = 0u; pointIdx < numPoints; pointIdx++)
      {
         sF32 y = sinf(a) * 120.0f + 240.0f;
         sdvg_Vertex2f(x, y);
         a += w;
         x += xStep;
      }
      sdvg_End();
   }
}

// ---------------------------------------------------------------------------- TestBeginLineStripPatternBevel (150+151)
static void TestBeginLineStripPatternBevel(sBool _bAA) {
   sdvg_BindTexture2D(tex_line_pattern_alpha_id, YAC_TRUE/*bRepeat*/, _bAA/*bFilter*/);
   sdvg_SetLinePatternScale(0.5f / 112.0f);
   sdvg_SetLinePatternOffset(ang_w * (4.0f / sM_2PIf));
   sdvg_SetStrokeWidth(stroke_w * 4.0f);
   sUI numSeg = 64u;
   sUI numPoints = numSeg + 2u;
   sF32 w = (sM_2PIf / numSeg);
   sF32 a = ang_x;
   sF32 x = 100.0f;
   sF32 xStep = 440.0f / numSeg;
   if(_bAA
      ? sdvg_BeginLineStripPatternBevelAA(numPoints)
      : sdvg_BeginLineStripPatternBevel(numPoints)
      )
   {
      for(sUI pointIdx = 0u; pointIdx < numPoints; pointIdx++)
      {
         sF32 y = sinf(a) * 120.0f + 240.0f;
         sdvg_Vertex2f(x, y);
         a += w;
         x += xStep;
      }
      sdvg_End();
   }
}

// ---------------------------------------------------------------------------- TestBeginLineStripPatternDecal(152+153)
static void TestBeginLineStripPatternDecal(sBool _bAA) {
   sdvg_BindTexture2D(tex_line_pattern_alpha_id, YAC_TRUE/*bRepeat*/, _bAA/*bFilter*/);
   sdvg_SetLinePatternScale(0.5f / 112.0f);
   sdvg_SetLinePatternOffset(ang_w * (4.0f / sM_2PIf));
   sdvg_SetFillColor4f(0.4f, 0.4f, 0.4f, 0.5f*fill_alpha);
   sUI numSeg = 64u;
   sUI numPoints = numSeg + 1u;
   sF32 w = (sM_2PIf / numSeg);
   sF32 a = ang_x;
   sF32 x = 100.0f;
   sF32 xStep = 440.0f / numSeg;
   if(_bAA
      ? sdvg_BeginLineStripPatternDecalAA(numPoints)
      : sdvg_BeginLineStripPatternDecal(numPoints)
      )
   {
      for(sUI pointIdx = 0u; pointIdx < numPoints; pointIdx++)
      {
         sF32 y = sinf(a) * 120.0f + 240.0f;
         sdvg_Vertex2f(x, y);
         a += w;
         x += xStep;
      }
      sdvg_End();
   }
}

// ---------------------------------------------------------------------------- TestBeginLineStripPatternDecalBevel (154+155)
static void TestBeginLineStripPatternDecalBevel(sBool _bAA) {
   sdvg_BindTexture2D(tex_line_pattern_alpha_id, YAC_TRUE/*bRepeat*/, _bAA/*bFilter*/);
   sdvg_SetLinePatternScale(0.5f / 112.0f);
   sdvg_SetLinePatternOffset(ang_w * (4.0f / sM_2PIf));
   sdvg_SetStrokeWidth(stroke_w * 4.0f);
   sdvg_SetFillColor4f(0.9f, 0.6f, 0.2f, fill_alpha);
   sUI numSeg = 64u;
   sUI numPoints = numSeg + 2u;
   sF32 w = (sM_2PIf / numSeg);
   sF32 a = ang_x;
   sF32 x = 100.0f;
   sF32 xStep = 440.0f / numSeg;
   if(_bAA
      ? sdvg_BeginLineStripPatternDecalBevelAA(numPoints)
      : sdvg_BeginLineStripPatternDecalBevel(numPoints)
      )
   {
      for(sUI pointIdx = 0u; pointIdx < numPoints; pointIdx++)
      {
         sF32 y = sinf(a) * 120.0f + 240.0f;
         sdvg_Vertex2f(x, y);
         a += w;
         x += xStep;
      }
      sdvg_End();
   }
}

// ---------------------------------------------------------------------------- TestBeginLineStripPatternDiagonal (156+157)
static void TestBeginLineStripPatternDiagonal(sBool _bAA) {
   sdvg_BindTexture2D(tex_diagonal_line_pattern_alpha_id, YAC_TRUE/*bRepeat*/, _bAA/*bFilter*/);
   sdvg_SetLinePatternScale(1.0f / (16.0f * diagonal_line_patterns[diagonal_line_pattern_idx*3+1]));
   sdvg_SetLinePatternOffset(ang_w * (16.0f / sM_2PIf));
   sdvg_SetStrokeWidth(stroke_w * 2.0f);
   sdvg_SetFillColor4f(0.4f, 0.4f, 0.4f, 0.5f*fill_alpha);
   sUI numSeg = 64u;
   sUI numPoints = numSeg + 1u;
   sF32 w = (sM_2PIf / numSeg);
   sF32 a = ang_x;
   sF32 x = 100.0f;
   sF32 xStep = 440.0f / numSeg;
   if(_bAA
      ? sdvg_BeginLineStripPatternAA(numPoints)
      : sdvg_BeginLineStripPattern(numPoints)
      )
   {
      for(sUI pointIdx = 0u; pointIdx < numPoints; pointIdx++)
      {
         sF32 y = sinf(a) * 120.0f + 240.0f;
         sdvg_Vertex2f(x, y);
         a += w;
         x += xStep;
      }
      sdvg_End();
   }
}

// ---------------------------------------------------------------------------- TestBeginLineStripPatternBevelDiagonal (158+159)
static void TestBeginLineStripPatternBevelDiagonal(sBool _bAA) {
   sdvg_BindTexture2D(tex_diagonal_line_pattern_alpha_id, YAC_TRUE/*bRepeat*/, _bAA/*bFilter*/);
   sdvg_SetLinePatternScale(1.0f / (16.0f * diagonal_line_patterns[diagonal_line_pattern_idx*3+1]));
   sdvg_SetLinePatternOffset(ang_w * (16.0f / sM_2PIf));
   sdvg_SetStrokeWidth(stroke_w * 4.0f);
   sdvg_SetFillColor4f(0.4f, 0.4f, 0.4f, 0.5f*fill_alpha);
   sUI numSeg = 64u;
   sUI numPoints = numSeg + 2u;
   sF32 w = (sM_2PIf / numSeg);
   sF32 a = ang_x;
   sF32 x = 100.0f;
   sF32 xStep = 440.0f / numSeg;
   if(_bAA
      ? sdvg_BeginLineStripPatternBevelAA(numPoints)
      : sdvg_BeginLineStripPatternBevel(numPoints)
      )
   {
      for(sUI pointIdx = 0u; pointIdx < numPoints; pointIdx++)
      {
         sF32 y = sinf(a) * 120.0f + 240.0f;
         sdvg_Vertex2f(x, y);
         a += w;
         x += xStep;
      }
      sdvg_End();
   }
}

// ---------------------------------------------------------------------------- TestBeginLineStripPatternDecalDiagonal(160+161)
static void TestBeginLineStripPatternDecalDiagonal(sBool _bAA) {
   sdvg_BindTexture2D(tex_diagonal_line_pattern_alpha_id, YAC_TRUE/*bRepeat*/, _bAA/*bFilter*/);
   sdvg_SetLinePatternScale(1.0f / (16.0f * diagonal_line_patterns[diagonal_line_pattern_idx*3+1]));
   sdvg_SetLinePatternOffset(ang_w * (16.0f / sM_2PIf));
   sdvg_SetStrokeWidth(stroke_w);
   sdvg_SetFillColor4f(0.4f, 0.4f, 0.4f, 0.5f*fill_alpha);
   sUI numSeg = 64u;
   sUI numPoints = numSeg + 1u;
   sF32 w = (sM_2PIf / numSeg);
   sF32 a = ang_x;
   sF32 x = 100.0f;
   sF32 xStep = 440.0f / numSeg;
   if(_bAA
      ? sdvg_BeginLineStripPatternDecalAA(numPoints)
      : sdvg_BeginLineStripPatternDecal(numPoints)
      )
   {
      for(sUI pointIdx = 0u; pointIdx < numPoints; pointIdx++)
      {
         sF32 y = sinf(a) * 120.0f + 240.0f;
         sdvg_Vertex2f(x, y);
         a += w;
         x += xStep;
      }
      sdvg_End();
   }
}

// ---------------------------------------------------------------------------- TestBeginLineStripPatternDecalBevelDiagonal (162+163)
static void TestBeginLineStripPatternDecalBevelDiagonal(sBool _bAA) {
   sdvg_BindTexture2D(tex_diagonal_line_pattern_alpha_id, YAC_TRUE/*bRepeat*/, _bAA/*bFilter*/);
   sdvg_SetLinePatternScale(0.5f / (16.0f * diagonal_line_patterns[diagonal_line_pattern_idx*3+1]));
   sdvg_SetLinePatternOffset(ang_w * (16.0f / sM_2PIf));
   sdvg_SetStrokeWidth(stroke_w * 4.0f);
   sdvg_SetFillColorARGB(sdvg_RGBAlpha(0xa6d475u, (sU8)(fill_alpha*255)));
   sUI numSeg = 192u;
   sUI numPoints = numSeg + 2u;
   sF32 w = (sM_2PIf / numSeg);
   sF32 a = ang_x * 0.5f;
   sF32 wd = ((3.0f*sM_2PIf) / numSeg);
   sF32 ad = ang_y;
   sF32 ctrX = VP_W*0.5f;
   sF32 ctrY = VP_H*0.5f;
   if(_bAA
      ? sdvg_BeginLineStripPatternDecalBevelAAClosed(numPoints)
      : sdvg_BeginLineStripPatternDecalBevelClosed(numPoints)
      )
   {
      for(sUI pointIdx = 0u; pointIdx < numPoints; pointIdx++)
      {
         sF32 dist = sinf(ad) * sinf(a*4.0f) * 75.0f + 150.0f;
         sF32 x = cosf(a) * dist + ctrX;
         sF32 y = sinf(a) * dist + ctrY;
         sdvg_Vertex2f(x, y);
         a += w;
         ad += wd;
      }
      sdvg_End();
   }
}

// ---------------------------------------------------------------------------- TestBeginLinesGouraud (164+165)
static void TestBeginLinesGouraud(sBool _bAA) {
   sF32 y = 30.0f;
   sF32 gb = 1.0f;

   if(_bAA
      ? sdvg_BeginLinesGouraudAA(4u*2u)
      : sdvg_BeginLinesGouraud(4u*2u)
      )
   {
      for(sUI lineIdx = 0u; lineIdx < 4u; lineIdx++)
      {
         sdvg_ColorARGB(sdvg_ARGBf(1.0f,1.0f,gb,gb));
         sdvg_Vertex2f(10.0f, y);

         sdvg_ColorARGB(sdvg_ARGBf(1.0f,1.0f-gb,1.0f,gb));
         sdvg_Vertex2f(630.0f, y+330.0f);

         y += 30.0f;
         gb -= 0.25f;
      }
      sdvg_End();
   }

}

// ---------------------------------------------------------------------------- TestBeginPointsSquareGouraud (166+167)
static void TestBeginPointsSquareGouraud(sBool _bAA) {
   sdvg_SetPointRadius(stroke_w * 2.0f);
   sUI numPoints = 32u;
   sF32 w = (sM_2PIf / numPoints);
   sF32 a = ang_x * 0.5f;
   sF32 as = ang_w * 0.5f;
   sF32 aa = ang_h * 12.0f;
   if(_bAA
      ? sdvg_BeginPointsSquareGouraudAA(numPoints)
      : sdvg_BeginPointsSquareGouraud(numPoints)
      )
   {
      for(sUI pointIdx = 0u; pointIdx < numPoints; pointIdx++)
      {
         sF32 x = sinf(a) * 200.0f + (VP_W*0.5f);
         sF32 y = cosf(a) * 200.0f + (VP_H*0.5f);
         sF32 s = sinf(as) * 0.5f + 0.5f;
         sF32 a8 = sinf(aa);
         a8 *= a8;
         a8 *= a8;
         a8 = a8 * 127.0f + 128.0f;
         sUI c32 = sdvg_HSVAToARGB(a*(360.0f/sM_2PIf), s, 1.0f/*v*/, (sU8)a8);
         sdvg_ColorARGB(c32);
         sdvg_Vertex2f(x, y);

         a  += w;
         as += w;
         aa += w * 3.0f;
      }
      sdvg_End();
   }
}

// ---------------------------------------------------------------------------- TestBeginPointsRoundGouraud (168+169)
static void TestBeginPointsRoundGouraud(sBool _bAA) {
   sdvg_SetPointRadius(stroke_w * 2.0f);
   sUI numPoints = 32u;
   sF32 w = (sM_2PIf / numPoints);
   sF32 a = ang_x * 0.5f;
   sF32 as = ang_w * 0.5f;
   sF32 aa = ang_h * 12.0f;
   if(_bAA
      ? sdvg_BeginPointsRoundGouraudAA(numPoints)
      : sdvg_BeginPointsRoundGouraud(numPoints)
      )
   {
      for(sUI pointIdx = 0u; pointIdx < numPoints; pointIdx++)
      {
         sF32 x = sinf(a) * 200.0f + (VP_W*0.5f);
         sF32 y = cosf(a) * 200.0f + (VP_H*0.5f);
         sF32 s = sinf(as) * 0.5f + 0.5f;
         sF32 a8 = sinf(aa);
         a8 *= a8;
         a8 *= a8;
         a8 = a8 * 127.0f + 128.0f;
         sUI c32 = sdvg_HSVAToARGB(a*(360.0f/sM_2PIf), s, 1.0f/*v*/, (sU8)a8);
         sdvg_ColorARGB(c32);
         sdvg_Vertex2f(x, y);

         a  += w;
         as += w;
         aa += w * 3.0f;
      }
      sdvg_End();
   }
}

// ---------------------------------------------------------------------------- TestBeginLinesPattern (170+171)
static void TestBeginLinesPattern(sBool _bAA) {
   sdvg_BindTexture2D(tex_diagonal_line_pattern_alpha_id, YAC_TRUE/*bRepeat*/, _bAA/*bFilter*/);
   sdvg_SetLinePatternScale(1.0f / (16.0f * diagonal_line_patterns[diagonal_line_pattern_idx*3+1]));
   sdvg_SetLinePatternOffset(ang_w * (16.0f / sM_2PIf));
   sdvg_SetStrokeWidth(stroke_w*1.5f);
   sUI numSeg = 32u;
   sF32 w = (sM_2PIf / numSeg);
   sF32 a = ang_x * 0.25f;
   sF32 x1, y1;
   sF32 x2, y2;
   if(1)
   {
      sUI maxPoints = 4096u;
      sUI pointIdx = 0u;
      if(_bAA
         ? sdvg_BeginLinesPatternAA(maxPoints)
         : sdvg_BeginLinesPattern(maxPoints)
         )
      {
         for(sUI segIdx = 0u; segIdx < numSeg; segIdx++)
         {
            if(pointIdx == maxPoints)
            {
               sdvg_End();

               if(_bAA)
                  sdvg_BeginLinesPatternAA(maxPoints);
               else
                  sdvg_BeginLinesPattern(maxPoints);
               pointIdx = 0u;
            }

            x1 = sinf(a) * 200.0f + (VP_W*0.5f);
            y1 = cosf(a) * 200.0f + (VP_H*0.5f);
            sdvg_Vertex2f(x1, y1);

            x2 = sinf(a) * 40.0f + (VP_W*0.5f);
            y2 = cosf(a) * 40.0f + (VP_H*0.5f);
            sdvg_Vertex2f(x2, y2);

            a += w;
            pointIdx += 2u;
         }
         sdvg_End();
      }
   }
}

// ---------------------------------------------------------------------------- TestBeginLineStripFlatMiter (172+173)
static void TestBeginLineStripFlatMiter(sBool _bAA) {
   sdvg_SetStrokeWidth(stroke_w * 4);
   sdvg_SetLineMiterLimit(1 ? 10.0f : 32.0f);
   sUI numSeg = 3u;
   sUI numPoints = numSeg + 2u;
   sF32 w = (sM_2PIf / numSeg);
   sF32 a = ang_x;
   sF32 h = sinf(ang_h) * 220.0f;
   sF32 x = 100.0f;
   sF32 xStep = 440.0f / numSeg;
   sF32 y;
   if(_bAA
      ? sdvg_BeginLineStripMiterAA(numPoints)
      : sdvg_BeginLineStripMiter(numPoints)
      )
   {
      for(sUI pointIdx = 0u; pointIdx < numPoints; pointIdx++)
      {
         y = sinf(a) * h + 240.0f;
         sdvg_Vertex2f(x, y);
         a += w;
         x += xStep;
      }
      sdvg_End();
   }
}

// ---------------------------------------------------------------------------- TestBeginLineStripFlatMiterClosed (175+176)
static void TestBeginLineStripFlatMiterClosed(sBool _bAA) {
   sdvg_SetStrokeWidth(stroke_w * 4);
   sdvg_SetLineMiterLimit(12.0f);
   sUI numSeg = 17u;
   sUI numPoints = numSeg + 2u;
   sF32 w = (sM_2PIf / numSeg);
   sF32 a = ang_x * 0.5f;
   sF32 wd = ((3.0f * sM_2PIf) / numSeg);
   sF32 ad = ang_y * 0.5f;
   if(_bAA
      ? sdvg_BeginLineStripMiterAAClosed(numPoints)
      : sdvg_BeginLineStripMiterClosed(numPoints)
      )
   {
      for(sUI pointIdx = 0u; pointIdx < numPoints; pointIdx++)
      {
         sF32 d = sinf(ad) * 100.0f + 120.0f;
         sF32 x = sinf(a) * d  + VP_W*0.5f;
         sF32 y = cosf(a) * d  + VP_H*0.5f;
         sdvg_Vertex2f(x, y);
         a += w;
         ad += wd;
      }
      sdvg_End();
   }
}

// ---------------------------------------------------------------------------- TestLinesRand (174)
#ifdef SHADERVG_GL_VERTEX_ID
static void TestLinesRandAAVBO(void) {
   // (note) same coordinates+colors as test264_line_benchmark
   const sUI numLines = 1000u;
   if(0u == buf_vbo.io_offset || b_rand_anim)
   {
      if(b_rand_anim)
      {
         loc_rand_seed(0xCD000000u | (loc_randu_sys()&0xFFFFFFu));
      }
      else
      {
         loc_rand_seed(0x9C82F83Bu);
      }
      yacmemptr d; d.u8 = buf_vbo.buffer;

      for(sUI i = 0u; i < numLines; i++)
      {
         for(sUI j = 0u; j < 2u; j++)
         {
            sS16 x = (sS16)(4.0f * ((loc_randf(2.0f) - 1.0f) * (VP_W* 0.5f) + (VP_W*0.5f)));
            sS16 y = (sS16)(4.0f * ((loc_randf(2.0f) - 1.0f) * (VP_H*-0.5f) + (VP_H*0.5f)));
            *d.u8++ = loc_randu() & 255u;          // r
            *d.u8++ = loc_randu() & 255u;          // g
            *d.u8++ = loc_randu() & 255u;          // b
            *d.u8++ = (loc_randu() & 127u) + 128u; // a
            *d.s16++ = x;
            *d.s16++ = y;
         }
      }
      buf_vbo.io_offset = (8u * numLines * 2u);
      /* Dprintf("xxx updatevbo buf_vbo.io_offset=%u\n", buf_vbo.io_offset); */
      sdvg_UpdateVBO(buf_vbo_id, 0u/*offset*/, buf_vbo.io_offset/*size*/, &buf_vbo);
   }
   sdvg_SetStrokeWidth(1.0f);
   sdvg_DrawLinesGouraudAAVBO14_2(buf_vbo_id, 0u/*offset*/, numLines << 1);
}
#else
static void TestLinesRandAAVBO_GLES2(void) {
   // (note) same coordinates+colors as test264_line_benchmark
   // (note) use sdvg_BeginLinesGouraud*() to avoid special case handling for GLES2
   const sUI numLines = 1000u;
   if(0u == buf_vbo.io_offset || b_rand_anim)
   {
      if(b_rand_anim)
      {
         loc_rand_seed(0xCD000000u | (loc_randu_sys()&0xFFFFFFu));
      }
      else
      {
         loc_rand_seed(0x9C82F83Bu);
      }
      yacmemptr d; d.u8 = buf_vbo.buffer;

      for(sUI i = 0u; i < numLines; i++)
      {
         for(sUI j = 0u; j < 2u; j++)
         {
            sS16 x = (sS16)(4.0f * ((loc_randf(2.0f) - 1.0f) * (VP_W* 0.5f) + (VP_W*0.5f)));
            sS16 y = (sS16)(4.0f * ((loc_randf(2.0f) - 1.0f) * (VP_H*-0.5f) + (VP_H*0.5f)));
            sU8 r = loc_randu() & 255u;
            sU8 g = loc_randu() & 255u;
            sU8 b = loc_randu() & 255u;
            sU8 a = (loc_randu() & 127u) + 128u;
            for(sU16 idx = 0u; idx < 6u; idx++)
            {
               *d.u16++ = idx;
               *d.u8++  = r;
               *d.u8++  = g;
               *d.u8++  = b;
               *d.u8++  = a;
               *d.s16++ = x;
               *d.s16++ = y;
            }
         }
      }
      buf_vbo.io_offset = (6u * 10u * numLines * 2u);
      /* Dprintf("xxx updatevbo buf_vbo.io_offset=%u\n", buf_vbo.io_offset); */
      sdvg_UpdateVBO(buf_vbo_id, 0u/*offset*/, buf_vbo.io_offset/*size*/, &buf_vbo);
   }
   sdvg_SetStrokeWidth(1.0f);
   sdvg_DrawLinesGouraudAAVBO14_2(buf_vbo_id, 0u/*offset*/, numLines << 1);
}
#endif // SHADERVG_GL_VERTEX_ID

// ---------------------------------------------------------------------------- TestLinesRand2 (177)
#ifdef SHADERVG_GL_VERTEX_ID
static void TestLinesRand2AAVBO(void) {
   sUI numVerts = 1000u + 2u;
   if(0u == buf_vbo.io_offset || b_rand_anim)
   {
      buf_vbo.io_offset = 0;
      if(b_rand_anim)
      {
         loc_rand_seed(0xCD000000u | (loc_randu_sys()&0xFFFFFFu));
      }
      else
      {
         loc_rand_seed(0x9C82F83B);
      }
      sSI x = (int)loc_randf(VP_W);
      sSI y = (int)loc_randf(VP_H);

      yacmemptr d; d.u8 = buf_vbo.buffer;

      *d.s16++ = (sS16)(4 * x);
      *d.s16++ = (sS16)(4 * y);

      sSI i = 1;

      for(sUI vertIdx = 1u; vertIdx < numVerts; vertIdx++)
      {
         x += i % 29;
         y += 23 - i % 23;

         x %= VP_W * 2;
         y %= VP_H * 2;

         sSI xCoord = (x >= VP_W) ? (2 * VP_W - x) : x;
         sSI yCoord = (y >= VP_H) ? (2 * VP_H - y) : y;

         *d.s16++ = (sS16)(4 * xCoord);
         *d.s16++ = (sS16)(4 * yCoord);

         i++;
      }
      buf_vbo.io_offset = (4u * numVerts);
      sdvg_UpdateVBO(buf_vbo_id, 0/*offset*/, buf_vbo.io_offset/*size*/, &buf_vbo);
   }
   sdvg_SetStrokeWidth(3.0f);
   sdvg_SetColorARGB(0xFFffffffu);
#if 0
   sdvg_DrawLineStripFlatAAVBO14_2(buf_vbo_id, 0/*offset*/, numVerts);
#else
   sdvg_DrawLineStripFlatBevelAAVBO14_2(buf_vbo_id, 0/*offset*/, numVerts, YAC_TRUE/*bSkipLastLineJoint*/);
#endif
}

#else
static void TestLinesRand2AAVBO_GLES2(void) {
   // (note) use sdvg_BeginLineStrip*() to avoid special case handling for GLES2
   sUI numVerts = 1000u + 2u;
   if(0u == buf_vbo.io_offset || b_rand_anim)
   {
      buf_vbo.io_offset = 0;
      if(b_rand_anim)
      {
         loc_rand_seed(0xCD000000u | (loc_randu_sys()&0xFFFFFFu));
      }
      else
      {
         loc_rand_seed(0x9C82F83B);
      }
      sSI x = (int)loc_randf(VP_W);
      sSI y = (int)loc_randf(VP_H);

      yacmemptr d; d.u8 = buf_vbo.buffer;

      for(sU16 idx = 0u; idx < 6u; idx++)
      {
         *d.u16++ = idx;
         *d.s16++ = (sS16)(4 * x);
         *d.s16++ = (sS16)(4 * y);
      }

      sSI i = 1;

      for(sUI vertIdx = 1u; vertIdx < numVerts; vertIdx++)
      {
         x += i % 29;
         y += 23 - i % 23;

         x %= VP_W * 2;
         y %= VP_H * 2;

         sSI xCoord = (x >= VP_W) ? (2 * VP_W - x) : x;
         sSI yCoord = (y >= VP_H) ? (2 * VP_H - y) : y;

         for(sU16 idx = 0u; idx < 6u; idx++)
         {
            *d.u16++ = idx;
            *d.s16++ = (sS16)(4 * xCoord);
            *d.s16++ = (sS16)(4 * yCoord);
         }

         i++;
      }
      buf_vbo.io_offset = (6u * 6u * numVerts);
      sdvg_UpdateVBO(buf_vbo_id, 0/*offset*/, buf_vbo.io_offset/*size*/, &buf_vbo);
   }
   sdvg_SetStrokeWidth(3.0f);
   sdvg_SetColorARGB(0xFFffffffu);
#if 0
   sdvg_DrawLineStripFlatAAVBO14_2(buf_vbo_id, 0/*offset*/, numVerts);
#else
   sdvg_DrawLineStripFlatBevelAAVBO14_2(buf_vbo_id, 0/*offset*/, numVerts, YAC_TRUE/*bSkipLastLineJoint*/);
#endif
}
#endif // SHADERVG_GL_VERTEX_ID

// ---------------------------------------------------------------------------- TestBeginLinesRandAAVBO (174 alt)
static void TestBeginLinesRandAAVBO(void) {
   // (note) same coordinates+colors as test264_line_benchmark
   // (note) same performance as TestLinesRandAAVBO()
   const sUI numLines = 1000u;
   sdvg_SetStrokeWidth(1.0f);
   if(sdvg_BeginLinesGouraudAA(numLines*2u))
   {
      if(b_rand_anim)
      {
         loc_rand_seed(0xCD000000u | (loc_randu_sys()&0xFFFFFFu));
      }
      else
      {
         loc_rand_seed(0x9C82F83Bu);
      }
      for(sUI lineIdx = 0u; lineIdx < numLines; lineIdx++)
      {
         for(sUI i = 0u; i < 2u; i++)
         {
            sF32 x = (loc_randf(2.0f) - 1.0f) * (VP_W* 0.5f) + (VP_W*0.5f);
            sF32 y = (loc_randf(2.0f) - 1.0f) * (VP_H* 0.5f) + (VP_H*0.5f);
            sdvg_ColorARGB(sdvg_ARGB((loc_randu() & 127u) + 128u,
                                     loc_randu() & 255u,
                                     loc_randu() & 255u,
                                     loc_randu() & 255u
                                     )
                           );
            sdvg_Vertex2f(x, y);
         }
      }
      sdvg_End();
   }
}

// ---------------------------------------------------------------------------- TestLineStripFlatBevel32 (178+179)
#ifdef SHADERVG_GL_VERTEX_ID
static void TestLineStripFlatBevel32(sBool _bAA) {
   sUI numSeg = 64u;
   sUI numPoints = numSeg + 1u;
   sF32 w = (sM_2PIf / numSeg);
   sF32 a = ang_x;
   sF32 x = 100.0f;
   sF32 xStep = 440.0f / numSeg;
   buf_vbo.io_offset = 0u;
   for(sUI i = 0u; i < numPoints; i++)
   {
      sF32 y = sinf(a) * 120.0f + 240.0f;
      yac_buffer_write_2f(&buf_vbo, x, y);
      a += w;
      x += xStep;
   }
   sdvg_UpdateVBO(buf_vbo_id, 0u/*offset*/, buf_vbo.io_offset/*size*/, &buf_vbo);
   sdvg_SetStrokeWidth(stroke_w * 4);
   if(_bAA)
      sdvg_DrawLineStripFlatBevelAAVBO32(buf_vbo_id, 0u, numPoints, YAC_TRUE/*bSkipLastLineJoint*/);
   else
      sdvg_DrawLineStripFlatBevelVBO32(buf_vbo_id, 0u, numPoints, YAC_TRUE/*bSkipLastLineJoint*/);
}
#else
static void TestLineStripFlatBevel32_GLES2(sBool _bAA) {
   // (note) use sdvg_BeginLineStrip*() to avoid special case handling for GLES2
   sS16 idx;
   sUI numSeg = 64u;
   sUI numPoints = numSeg + 1u;
   sF32 w = (sM_2PIf / numSeg);
   sF32 a = ang_x;
   sF32 x = 100.0f;
   sF32 xStep = 440.0f / numSeg;
   buf_vbo.io_offset = 0u;
   for(sUI i = 0u; i < numPoints; i++)
   {
      sF32 y = sinf(a) * 120.0f + 240.0f;
      for(idx = 0; idx < 6; idx++)
      {
         yac_buffer_write_s16(&buf_vbo, idx);
         yac_buffer_write_2f(&buf_vbo, x, y);
      }
      a += w;
      x += xStep;
   }
   sdvg_UpdateVBO(buf_vbo_id, 0u/*offset*/, buf_vbo.io_offset/*size*/, &buf_vbo);
   sdvg_SetStrokeWidth(stroke_w * 4);
   if(_bAA)
      sdvg_DrawLineStripFlatBevelAAVBO32(buf_vbo_id, 0u, numPoints, YAC_TRUE/*bSkipLastLineJoint*/);
   else
      sdvg_DrawLineStripFlatBevelVBO32(buf_vbo_id, 0u, numPoints, YAC_TRUE/*bSkipLastLineJoint*/);
}
#endif // SHADERVG_GL_VERTEX_ID

// ---------------------------------------------------------------------------- TestBeginLineStripBevelClosed (184+185)
static void TestBeginLineStripBevelClosed(sBool _bAA) {
   sUI numSeg = 192u;
   sUI numPoints = numSeg + 2u;
   sF32 w = (sM_2PIf / numSeg);
   sF32 a = ang_x * 0.5f;
   sF32 wd = ((3.0f*sM_2PIf) / numSeg);
   sF32 ad = ang_y;
   sF32 ctrX = VP_W*0.5f;
   sF32 ctrY = VP_H*0.5f;
   if(_bAA
      ? sdvg_BeginLineStripBevelAAClosed(numPoints)
      : sdvg_BeginLineStripBevelClosed(numPoints)
      )
   {
      for(sUI pointIdx = 0u; pointIdx < numPoints; pointIdx++)
      {
         sF32 dist = sinf(ad) * sinf(a*4.0f) * 75.0f + 150.0f;
         sF32 x = cosf(a) * dist + ctrX;
         sF32 y = sinf(a) * dist + ctrY;
         sdvg_Vertex2f(x, y);
         a += w;
         ad += wd;
      }
      sdvg_End();
   }
}

// ---------------------------------------------------------------------------- TestBeginPolygonComplex (200+201+202+203)
static void TestBeginPolygonComplex(sBool _bNonZero) {
   if(_bNonZero)
      sdvg_SetFillRuleNonZero();
   else
      sdvg_SetFillRuleEvenOdd();

   sdvg_ProjInit2D(VP_W, VP_H);
   sdvg_ModelTranslate2f(VP_W*0.5f, VP_H*0.5f);

   sdvg_SetColorARGB(0xFFAFAF1Fu);

   const sUI num = 16u;
   if(sdvg_BeginFilledPolygonAA(num + 2u/*numVertices*/))
   {
      const sF32 r = sMIN(VP_W, VP_H) * 0.375f;
      const sF32 w = sM_PIf*(((sF32)(num-2u))/((sF32)(num-1u)));
      const sF32 aStart = ang_w * 0.5f;
      sF32 a = aStart;
      for(sUI idx = 0u; idx < num; idx++)
      {
         const sF32 x = cosf(a) * r;
         const sF32 y = sinf(a) * r;
         sdvg_Vertex2f(x, y);
         a += w;
      }
      sdvg_Vertex2f(cosf(aStart  )*r, sinf(aStart  )*r);
      sdvg_Vertex2f(cosf(aStart+w)*r, sinf(aStart+w)*r);

      sdvg_End();
   }
}

// ---------------------------------------------------------------------------- TestBeginPointsRoundSpiral (204..210)
static void TestBeginPointsRoundSpiral(sBool _bAA) {
   sdvg_SetPointRadius(stroke_w * 2.0f);
   sUI numPoints = 128u;
   sF32 w = ((sM_2PIf * (3.0f + (2.0f * sinf(ang_y*0.0625f) + 2.0f))) / numPoints);
   sF32 a = ang_x * 0.5f;
   if(_bAA
      ? sdvg_BeginPointsRoundAA(numPoints)
      : sdvg_BeginPointsRound(numPoints)
      )
   {
      sF32 d = 30.0f;
      sF32 dw = 170.0f / numPoints;
      for(sUI i = 0u; i < numPoints; i++)
      {
         sF32 x = sinf(a) * d + (VP_W * 0.5f);
         sF32 y = cosf(a) * d + (VP_H * 0.5f);
         sdvg_Vertex2f(x, y);

         a += w;
         d += dw;
      }
      sdvg_End();
   }
}

// ---------------------------------------------------------------------------- TestBeginLineStripPatternMiter (211+212)
static void TestBeginLineStripPatternMiter(sBool _bAA) {
   sdvg_BindTexture2D(tex_line_pattern_alpha_id, YAC_TRUE/*bRepeat*/, _bAA/*bFilter*/);
   sdvg_SetLinePatternScale(0.5f / 112.0f);
   sdvg_SetLinePatternOffset(ang_w * (4.0f / sM_2PIf));
   sdvg_SetStrokeWidth(stroke_w * 4.0f);
   sUI numSeg = 64u;
   sUI numPoints = numSeg + 2u;
   sF32 w = (sM_2PIf / numSeg);
   sF32 a = ang_x;
   sF32 x = 100.0f;
   sF32 xStep = 440.0f / numSeg;
   if(_bAA
      ? sdvg_BeginLineStripPatternMiterAA(numPoints)
      : sdvg_BeginLineStripPatternMiter(numPoints)
      )
   {
      for(sUI pointIdx = 0u; pointIdx < numPoints; pointIdx++)
      {
         sF32 y = sinf(a) * 120.0f + 240.0f;
         sdvg_Vertex2f(x, y);
         a += w;
         x += xStep;
      }
      sdvg_End();
   }
}

// ---------------------------------------------------------------------------- TestBeginLineStripPatternDecalMiter (213+214)
static void TestBeginLineStripPatternDecalMiter(sBool _bAA) {
   sdvg_BindTexture2D(tex_line_pattern_alpha_id, YAC_TRUE/*bRepeat*/, _bAA/*bFilter*/);
   sdvg_SetLinePatternScale(0.5f / 112.0f);
   sdvg_SetLinePatternOffset(ang_w * (4.0f / sM_2PIf));
   sdvg_SetStrokeWidth(stroke_w * 4.0f);
   sdvg_SetFillColor4f(0.9f, 0.6f, 0.2f, fill_alpha);
   sUI numSeg = 64u;
   sUI numPoints = numSeg + 2u;
   sF32 w = (sM_2PIf / numSeg);
   sF32 a = ang_x;
   sF32 x = 100.0f;
   sF32 xStep = 440.0f / numSeg;
   if(_bAA
      ? sdvg_BeginLineStripPatternDecalMiterAA(numPoints)
      : sdvg_BeginLineStripPatternDecalMiter(numPoints)
      )
   {
      for(sUI pointIdx = 0u; pointIdx < numPoints; pointIdx++)
      {
         sF32 y = sinf(a) * 120.0f + 240.0f;
         sdvg_Vertex2f(x, y);
         a += w;
         x += xStep;
      }
      sdvg_End();
   }
}

// ---------------------------------------------------------------------------- TestBeginLineStripPatternMiterDiagonal (215+216)
static void TestBeginLineStripPatternMiterDiagonal(sBool _bAA) {
   sdvg_BindTexture2D(tex_diagonal_line_pattern_alpha_id, YAC_TRUE/*bRepeat*/, _bAA/*bFilter*/);
   sdvg_SetLinePatternScale(1.0f / (16.0f * diagonal_line_patterns[diagonal_line_pattern_idx*3+1]));
   sdvg_SetLinePatternOffset(ang_w * (16.0f / sM_2PIf));
   sdvg_SetStrokeWidth(stroke_w * 4.0f);
   sdvg_SetFillColor4f(0.4f, 0.4f, 0.4f, 0.5f*fill_alpha);
   sUI numSeg = 64u;
   sUI numPoints = numSeg + 2u;
   sF32 w = (sM_2PIf / numSeg);
   sF32 a = ang_x;
   sF32 x = 100.0f;
   sF32 xStep = 440.0f / numSeg;
   if(_bAA
      ? sdvg_BeginLineStripPatternMiterAA(numPoints)
      : sdvg_BeginLineStripPatternMiter(numPoints)
      )
   {
      for(sUI pointIdx = 0u; pointIdx < numPoints; pointIdx++)
      {
         sF32 y = sinf(a) * 120.0f + 240.0f;
         sdvg_Vertex2f(x, y);
         a += w;
         x += xStep;
      }
      sdvg_End();
   }
}

// ---------------------------------------------------------------------------- TestBeginLineStripPatternDecalMiterDiagonal (217+218)
static void TestBeginLineStripPatternDecalMiterDiagonal(sBool _bAA) {
   sdvg_BindTexture2D(tex_diagonal_line_pattern_alpha_id, YAC_TRUE/*bRepeat*/, _bAA/*bFilter*/);
   sdvg_SetLinePatternScale(0.5f / (16.0f * diagonal_line_patterns[diagonal_line_pattern_idx*3+1]));
   sdvg_SetLinePatternOffset(ang_w * (16.0f / sM_2PIf));
   sdvg_SetStrokeWidth(stroke_w * 4.0f);
   sdvg_SetFillColorARGB(sdvg_RGBAlpha(0xa6d475u, (sU8)(fill_alpha*255)));
   sUI numSeg = 192u;
   sUI numPoints = numSeg + 2u;
   sF32 w = (sM_2PIf / numSeg);
   sF32 a = ang_x * 0.5f;
   sF32 wd = ((3.0f*sM_2PIf) / numSeg);
   sF32 ad = ang_y;
   sF32 ctrX = VP_W * 0.5f;
   sF32 ctrY = VP_H * 0.5f;
   if(_bAA
      ? sdvg_BeginLineStripPatternDecalMiterAAClosed(numPoints)
      : sdvg_BeginLineStripPatternDecalMiterClosed(numPoints)
      )
   {
      for(sUI pointIdx = 0u; pointIdx < numPoints; pointIdx++)
      {
         sF32 dist = sinf(ad) * sinf(a*4.0f) * 75.0f + 150.0f;
         sF32 x = cosf(a) * dist + ctrX;
         sF32 y = sinf(a) * dist + ctrY;
         sdvg_Vertex2f(x, y);
         a += w;
         ad += wd;
      }
      sdvg_End();
   }
}

// ---------------------------------------------------------------------------- TestBeginLineStripPatternBevelVBO (237)
static sUI tc237_vbo_id = 0u;
static void TestBeginLineStripPatternBevelVBO() {
   //
   // Demonstrates how to setup a VBO using an sdvg_Begin*() function, then render it afterwards.
   //
   // The sdvg_Begin*() functions do not render anything when the currently bound VBO
   //  - is not the (internal) scratch buffer, i.e. a custom VBO (sdvg_CreateVBO())
   //  - is mapped

   sdvg_BindTexture2D(tex_line_pattern_alpha_id, YAC_TRUE/*bRepeat*/, YAC_TRUE/*bFilter*/);
   sdvg_SetLinePatternScale(0.5f / 112.0f);
   sdvg_SetLinePatternOffset(ang_w * (4.0f / sM_2PIf));
   sdvg_SetStrokeWidth(stroke_w * 4.0f);

   sUI numSeg = 64u;
   sUI numPoints = numSeg + 2u;

   if(0u == tc237_vbo_id)
   {
      // Create VBO and add vertex attribute data
      //   - do not render anything, yet (while VBO is mapped)
      tc237_vbo_id = sdvg_CreateVBO(12*numPoints);
      sdvg_MapVBO(tc237_vbo_id);

      sF32 w = (sM_2PIf / numSeg);
      sF32 a = ang_x;
      sF32 x = -220.0f;
      sF32 xStep = 440.0f / numSeg;
      if(sdvg_BeginLineStripPatternBevelAA(numPoints))
      {
         for(sUI pointIdx = 0u; pointIdx < numPoints; pointIdx++)
         {
            sF32 y = sinf(a) * VP_H*0.25f;
            sdvg_Vertex2f(x, y);
            a += w;
            x += xStep;
         }
         sdvg_End();
      }

      sdvg_UnmapVBO();
   }

   // Bind pre-initialized lines VBO and render it 17 times using different transforms
   {
      sdvg_ProjInitOrtho(VP_W*0.5, VP_H*0.5);
      sdvg_BindVBO(tc237_vbo_id);
      const sUI num = 17u;
      const sF32 aStep = (sM_2PIf / num) * sinf(ang_w) * 0.5f;
      for(sUI i = num; i > 0u; i--)
      {
         const sF32 lum = powf(0.94f, (sF32)i);
         const sF32 lum2 = lum*lum;
         sdvg_SetStrokeColor4f(lum2*lum, lum2, lum, fill_alpha);
         if(sdvg_BeginLineStripPatternBevelAA(numPoints))
            sdvg_End();
         sdvg_ModelRotatef(aStep);
      }
      sdvg_UnbindVBO();
   }
}

// ---------------------------------------------------------------------------- SelectRenderMode
static void SelectRenderMode(sSI _mode) {
   render_mode = _mode;
   if(render_mode >= 0)
   {
      char buf[256];
      snprintf(buf,256,"%d:%s",render_mode,mode_names[render_mode]);
      buf_vbo.io_offset = 0;
      hal_window_set_title(buf);
      Dprintf("[...] SelectRenderMode: %s\n", buf);
      total_num_iterations = 0u;
   }
}

// ---------------------------------------------------------------------------- loc_load_aspect_ratio_transform
static Matrix4f *loc_load_aspect_ratio_transform(void) {
   Matrix4f *mProj = sdvg_GetTransformRef();
   sF32 extraX = 0.0f;
   sF32 extraY = 0.0f;
#if 1
   // correct aspect ratio (4:3)
   sF32 aspect = (((sF32)(display_width)) / display_height) / 1.333f;
   if(aspect >= 1.0f)
   {
      extraX = ((VP_W*aspect) - VP_W) * 0.5f;
   }
   else
   {
      aspect = 1.333f / (((sF32)(display_width)) / display_height);
      extraY = ((VP_H*aspect) - VP_H) * 0.5f;
   }
#else
   // fit to window (ignore aspect)
   extraX = 0.0f;
   extraY = 0.0f;
#endif
   minnie_matrix4f_initOrtho(mProj,
                             0.0f-extraX/*left*/, VP_W+extraX/*right*/,
                             VP_H+extraY/*bottom*/,  0.0f-extraY/*top*/,
                             0.0f/*znear*/,  10.0f/*zfar*/
                             );
   sdvg_TransformChanged();
   sdvg_SetPixelScaling((VP_W+extraX*2.0f) / display_width);
   return mProj;
}

// ---------------------------------------------------------------------------- DrawTest
static void DrawTest(void) {

   if(b_rand_anim)
   {
      RandAngles();
   }

   Matrix4f *mProj = loc_load_aspect_ratio_transform();

   sF32 centerX = VP_W * 0.5f;
   sF32 centerY = VP_H * 0.5f;

   sF32 sizeX = VP_W*0.25f + 70.0f*sinf(ang_w);
   sF32 sizeY = VP_H*0.25f + 70.0f*sinf(ang_h);

   sF32 cornerX = 80.0f + sinf(ang_x)*79.0f;
   sF32 cornerY = 80.0f + sinf(ang_y)*79.0f;

   if(b_sym_radius)
   {
      cornerX = sMIN(cornerX, cornerY);
      cornerY = cornerX;
   }

   if(b_sym_size)
   {
      sizeX = sMAX(sizeX, sizeY);
      sizeY = sizeX;
   }

   switch(render_mode)
   {
      default:
         break;

      case RENDER_RECT_FILL_AA: // 0
         sdvg_DrawRectFillAA(centerX, centerY,
                             sizeX * size_sclx, sizeY * size_scly
                             );
         break;

      case RENDER_RECT_FILL_STROKE_AA: // 1
         sdvg_DrawRectFillStrokeAA(centerX, centerY,
                                   sizeX * size_sclx, sizeY * size_scly
                                   );
         break;

      case RENDER_RECT_STROKE_AA: // 2
         sdvg_DrawRectStrokeAA(centerX, centerY,
                               sizeX * size_sclx, sizeY * size_scly
                               );
         break;

      case RENDER_ELLIPSE_FILL_AA: // 3
         sdvg_DrawEllipseFillAA(centerX, centerY,
                                sizeX * size_sclx, sizeY * size_scly
                                );
         break;

      case RENDER_ELLIPSE_FILL_STROKE_AA: // 4
         sdvg_DrawEllipseFillStrokeAA(centerX, centerY,
                                      sizeX * size_sclx, sizeY * size_scly
                                      );
         break;

      case RENDER_ELLIPSE_STROKE_AA: // 5
         sdvg_DrawEllipseStrokeAA(centerX, centerY,
                                  sizeX * size_sclx, sizeY * size_scly
                                  );
         break;

      case RENDER_ROUNDRECT_FILL_AA: // 6
         sdvg_DrawRoundRectFillAA(centerX, centerY,
                                  sizeX * size_sclx, sizeY * size_scly,
                                  cornerX * radius_sclx, cornerY * radius_scly
                                  );
         break;

      case RENDER_ROUNDRECT_FILL_STROKE_AA: // 7
         sdvg_DrawRoundRectFillStrokeAA(centerX, centerY,
                                        sizeX * size_sclx, sizeY * size_scly,
                                        cornerX * radius_sclx, cornerY * radius_scly
                                        );
         break;

      case RENDER_ROUNDRECT_STROKE_AA: // 8
         sdvg_DrawRoundRectStrokeAA(centerX, centerY,
                                    sizeX * size_sclx, sizeY * size_scly,
                                    cornerX * radius_sclx, cornerY * radius_scly
                                    );
         break;

      case RENDER_TRIANGLES_TEX_UV_FLAT: // 9
         buf_vbo.io_offset = 0u;
         sdvg_BufferRectTexUVFlat32(&buf_vbo,
                                    centerX - sizeX * size_sclx, centerY - sizeY * size_scly,
                                    sizeX * size_sclx * 2.0f,    sizeY * size_scly * 2.0f,
                                    0.0f, 0.0f,
                                    1.0f, 1.0f
                                    );
         sdvg_UpdateVBO(buf_vbo_id, 0u/*offset*/, buf_vbo.io_offset/*size*/, &buf_vbo);
         sdvg_BindTexture2D(tex_id, YAC_FALSE/*bRepeat*/, YAC_TRUE/*bFilter*/);
         sdvg_SetFillColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
         sdvg_DrawTrianglesTexUVFlatVBO32(buf_vbo_id, 0u, 2u*3u);
         sdvg_UnbindTexture2D();
         break;

      case RENDER_TRIANGLES_TEX_UV_GOURAUD: // 10
         buf_vbo.io_offset = 0u;
         sdvg_BufferRectTexUVGouraud32(&buf_vbo,
                                       centerX - sizeX * size_sclx, centerY - sizeY * size_scly,
                                       sizeX * size_sclx * 2.0f,    sizeY * size_scly * 2.0f,
                                       0.0f, 0.0f,
                                       1.0f, 1.0f,
                                       0xffffffffu, 0xFfff0000u,
                                       0x3f00ff00u, 0x3f0000ffu
                                       );
         sdvg_UpdateVBO(buf_vbo_id, 0u/*offset*/, 0u/*numBytes=buf_vbo.size*/, &buf_vbo);
         sdvg_BindTexture2D(tex_id, YAC_FALSE/*bRepeat*/, YAC_TRUE/*bFilter*/);
         sdvg_SetFillColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
         sdvg_DrawTrianglesTexUVGouraudVBO32(buf_vbo_id, 0u, 2u*3u);
         sdvg_UnbindTexture2D();
         break;

      case RENDER_TRIANGLES_TEX_UV_FLAT_DECAL: // 1
         buf_vbo.io_offset = 0u;
         sdvg_BufferRectTexUVFlat32(&buf_vbo,
                                    centerX - sizeX * size_sclx, centerY - sizeY * size_scly,
                                    sizeX * size_sclx * 2.0f,    sizeY * size_scly * 2.0f,
                                    0.0f, 0.0f,
                                    1.0f, 1.0f
                                    );
         sdvg_UpdateVBO(buf_vbo_id, 0u/*offset*/, 0u/*numBytes=buf_vbo.size*/, &buf_vbo);
         sdvg_BindTexture2D(tex_id, YAC_FALSE/*bRepeat*/, YAC_TRUE/*bFilter*/);
         sdvg_SetDecalAlpha(decal_alpha);
         sdvg_DrawTrianglesTexUVFlatDecalVBO32(buf_vbo_id, 0u, 2u*3u);
         sdvg_UnbindTexture2D();
         break;

      case RENDER_TRIANGLES_TEX_UV_GOURAUD_DECAL: // 12
         buf_vbo.io_offset = 0u;
         sdvg_BufferRectTexUVGouraud32(&buf_vbo,
                                       centerX - sizeX * size_sclx, centerY - sizeY * size_scly,
                                       sizeX * size_sclx * 2.0f,    sizeY * size_scly * 2.0f,
                                       0.0f, 0.0f,
                                       1.0f, 1.0f,
                                       0xffffffffu, 0xFfff0000u,
                                       0x3f00ff00u, 0x3f0000ffu
                                       );
         sdvg_UpdateVBO(buf_vbo_id, 0u/*offset*/, 0u/*numBytes=buf_vbo.size*/, &buf_vbo);
         sdvg_BindTexture2D(tex_id, YAC_FALSE/*bRepeat*/, YAC_TRUE/*bFilter*/);
         sdvg_SetDecalAlpha(decal_alpha);
         sdvg_DrawTrianglesTexUVGouraudDecalVBO32(buf_vbo_id, 0u, 2u*3u);
         sdvg_UnbindTexture2D();
         break;

      case RENDER_LINE_STRIP_FLAT_1: // 13
#ifdef SHADERVG_GL_VERTEX_ID
         TestLineStripFlat_1(YAC_FALSE/*bAA*/);
#else
         TestLineStripFlat_1_GLES2(YAC_FALSE/*bAA*/);
#endif // SHADERVG_GL_VERTEX_ID
         break;

      case RENDER_LINE_STRIP_FLAT_2: // 14
#ifdef SHADERVG_GL_VERTEX_ID
         TestLineStripFlat_2(YAC_FALSE/*bAA*/);
#else
         TestLineStripFlat_2_GLES2(YAC_FALSE/*bAA*/);
#endif // SHADERVG_GL_VERTEX_ID
         break;

      case RENDER_LINE_STRIP_FLAT_AA_1: // 15
#ifdef SHADERVG_GL_VERTEX_ID
         TestLineStripFlat_1(YAC_TRUE/*bAA*/);
#else
         TestLineStripFlat_1_GLES2(YAC_TRUE/*bAA*/);
#endif // SHADERVG_GL_VERTEX_ID
         break;

      case RENDER_LINE_STRIP_FLAT_AA_2: // 16
#ifdef SHADERVG_GL_VERTEX_ID
         TestLineStripFlat_2(YAC_TRUE/*bAA*/);
#else
         TestLineStripFlat_2_GLES2(YAC_TRUE/*bAA*/);
#endif // SHADERVG_GL_VERTEX_ID
         break;

      case RENDER_LINE_STRIP_FLAT_BEVEL: // 17
#ifdef SHADERVG_GL_VERTEX_ID
         TestLineStripFlatBevel14_2(YAC_FALSE/*bAA*/);
#else
         TestLineStripFlatBevel14_2_GLES2(YAC_FALSE/*bAA*/);
#endif // SHADERVG_GL_VERTEX_ID
         break;

      case RENDER_LINE_STRIP_FLAT_BEVEL_AA: // 18
#ifdef SHADERVG_GL_VERTEX_ID
         TestLineStripFlatBevel14_2(YAC_TRUE/*bAA*/);
#else
         TestLineStripFlatBevel14_2_GLES2(YAC_TRUE/*bAA*/);
#endif // SHADERVG_GL_VERTEX_ID
         break;

      case RENDER_CUSTOM_SHADER_1: // 19
         TestCustomShader_1(sizeX, sizeY);
         break;

      case RENDER_CUSTOM_SHADER_2: // 20
         TestCustomShader_2(sizeX, sizeY);
         break;

      case RENDER_CUSTOM_SHADER_3_VBO: // 21
         TestCustomShader_3_VBO(mProj, sizeX, sizeY);
         break;

      case RENDER_LINES: // 22
#ifdef SHADERVG_GL_VERTEX_ID
         TestLinesFlat(YAC_FALSE/*bAA*/);
#else
         TestLinesFlat_GLES2(YAC_FALSE/*bAA*/);
#endif // SHADERVG_GL_VERTEX_ID
         break;

      case RENDER_LINES_AA: // 23
#ifdef SHADERVG_GL_VERTEX_ID
         TestLinesFlat(YAC_TRUE/*bAA*/);
#else
         TestLinesFlat_GLES2(YAC_TRUE/*bAA*/);
#endif // SHADERVG_GL_VERTEX_ID
         break;

      case RENDER_BEGIN_LINE_STRIP: // 24
         TestBeginLineStripFlat(YAC_FALSE/*bAA*/);
         break;

      case RENDER_BEGIN_LINE_STRIP_AA: // 25
         TestBeginLineStripFlat(YAC_TRUE/*bAA*/);
         break;

      case RENDER_BEGIN_LINE_STRIP_BEVEL: // 26
         TestBeginLineStripFlatBevel(YAC_FALSE/*bAA*/);
         break;

      case RENDER_BEGIN_LINE_STRIP_BEVEL_AA: // 27
         TestBeginLineStripFlatBevel(YAC_TRUE/*bAA*/);
         break;

      case RENDER_BEGIN_LINES: // 28
         TestBeginLinesFlat(YAC_FALSE/*bAA*/);
         break;

      case RENDER_BEGIN_LINES_AA: // 29
         TestBeginLinesFlat(YAC_TRUE/*bAA*/);
         break;

      case RENDER_FILLED_RECTANGLE: // 30
         sdvg_SetFillColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
         sdvg_DrawFilledRectangle(centerX - sizeX * size_sclx,  // top/left
                                  centerY - sizeY * size_scly,
                                  sizeX * size_sclx * 2.0f,     // note: same size as RENDER_RECT_FILL_AA(0)
                                  sizeY * size_scly * 2.0f
                                  );
         break;

      case RENDER_BEGIN_POINTS_SQUARE: // 31
         TestBeginPointsSquare(YAC_FALSE/*bAA*/);
         break;

      case RENDER_BEGIN_POINTS_SQUARE_AA: // 32
         TestBeginPointsSquare(YAC_TRUE/*bAA*/);
         break;

      case RENDER_BEGIN_POINTS_ROUND: // 33
         TestBeginPointsRound(YAC_FALSE/*bAA*/);
         break;

      case RENDER_BEGIN_POINTS_ROUND_AA: // 34
         TestBeginPointsRound(YAC_TRUE/*bAA*/);
         break;

      case RENDER_BEGIN_FILLED_TRIANGLES: // 35
         TestBeginFilledTriangles();
         break;

      case RENDER_BEGIN_FILLED_TRIANGLE_FAN: // 36
         TestBeginFilledTriangleFan();
         break;

      case RENDER_BEGIN_FILLED_TRIANGLE_STRIP: // 37
         TestBeginFilledTriangleStrip();
         break;

      case RENDER_BEGIN_FILLED_GOURAUD_MODULATE_TRIANGLES: // 38
         TestBeginFilledGouraudModulateTriangles();
         break;

      case RENDER_BEGIN_FILLED_GOURAUD_MODULATE_TRIANGLE_FAN: // 39
         TestBeginFilledGouraudModulateTriangleFan();
         break;

      case RENDER_BEGIN_FILLED_GOURAUD_MODULATE_TRIANGLE_STRIP: // 40
         TestBeginFilledGouraudModulateTriangleStrip();
         break;

      case RENDER_BEGIN_TEXTURED_TRIANGLES: // 41
         TestBeginTexturedTriangles(YAC_FALSE/*bAlpha*/);
         break;

      case RENDER_BEGIN_TEXTURED_TRIANGLES_ALPHA: // 42
         TestBeginTexturedTriangles(YAC_TRUE/*bAlpha*/);
         break;

      case RENDER_BEGIN_TEXTURED_TRIANGLE_FAN: // 43
         TestBeginTexturedTriangleFan(YAC_FALSE/*bAlpha*/);
         break;

      case RENDER_BEGIN_TEXTURED_TRIANGLE_FAN_ALPHA: // 44
         TestBeginTexturedTriangleFan(YAC_TRUE/*bAlpha*/);
         break;

      case RENDER_BEGIN_TEXTURED_TRIANGLE_STRIP: // 45
         TestBeginTexturedTriangleStrip(YAC_FALSE/*bAlpha*/);
         break;
      case RENDER_BEGIN_TEXTURED_TRIANGLE_STRIP_ALPHA: // 46
         TestBeginTexturedTriangleStrip(YAC_TRUE/*bAlpha*/);
         break;

      case RENDER_BEGIN_TEXTURED_GOURAUD_TRIANGLES: // 47
         TestBeginTexturedGouraudTriangles(YAC_FALSE/*bAlpha*/);
         break;

      case RENDER_BEGIN_TEXTURED_GOURAUD_TRIANGLES_ALPHA: // 48
         TestBeginTexturedGouraudTriangles(YAC_TRUE/*bAlpha*/);
         break;

      case RENDER_BEGIN_TEXTURED_GOURAUD_TRIANGLE_FAN: // 49
         TestBeginTexturedGouraudTriangleFan(YAC_FALSE/*bAlpha*/);
         break;

      case RENDER_BEGIN_TEXTURED_GOURAUD_TRIANGLE_FAN_ALPHA: // 50
         TestBeginTexturedGouraudTriangleFan(YAC_TRUE/*bAlpha*/);
         break;

      case RENDER_BEGIN_TEXTURED_GOURAUD_TRIANGLE_STRIP: // 51
         TestBeginTexturedGouraudTriangleStrip(YAC_FALSE/*bAlpha*/);
         break;

      case RENDER_BEGIN_TEXTURED_GOURAUD_TRIANGLE_STRIP_ALPHA: // 52
         TestBeginTexturedGouraudTriangleStrip(YAC_TRUE/*bAlpha*/);
         break;

      case RENDER_TEXT_1: // 53
         TestText_1();
         break;

      case RENDER_TEXT_2_CLIP: // 54
         TestText_2_Clip();
         break;

      case RENDER_TEXT_3_SWIRL: // 55
         TestText_3_Swirl();
         break;

      case RENDER_TEXT_4_UL: // 56
         TestText_4_Ul();
         break;

      case RENDER_TEXT_5_UL_CLIP: // 57
         TestText_5_Ul_Clip();
         break;

      case RENDER_TEXT_6_ACCEL: // 58
         TestText_6_Accel();
         break;

      case RENDER_TEXT_7_ACCEL_CLIP: // 59
         TestText_7_Accel_Clip();
         break;

      case RENDER_TEXT_8_ZOOM: // 60
         TestText_8_Zoom(YAC_FALSE/*bSDF*/);
         break;

      case RENDER_TEXT_9_ZOOM_SDF: // 61
         TestText_8_Zoom(YAC_TRUE/*bSDF*/);
         break;

      case RENDER_GRADIENT_TO_TEXTURE: // 62
         TestGradientToTexture();
         break;

      case RENDER_TRIANGLES_GRADIENT_LINEAR: // 63
         TestTrianglesGradientLinear();
         break;

      case RENDER_TRIANGLES_GRADIENT_RADIAL: // 64
         TestTrianglesGradientRadial();
         break;

      case RENDER_TRIANGLES_GRADIENT_CONIC: // 65
         TestTrianglesGradientConic();
         break;

      case RENDER_POLYGON_VBO: // 66
         sdvg_BindShader(0u);  // use built-in shader
         sdvg_EnableBlending();
         sdvg_PaintSolid();
         SetupRotateMVP();
         TestPolygon_VBO(YAC_FALSE/*bAA*/);
         break;

      case RENDER_POLYGON_AA_VBO: // 67
         sdvg_BindShader(0u);  // use built-in shader
         sdvg_EnableBlending();
         SetupRotateMVP();
         TestPolygon_VBO(YAC_TRUE/*bAA*/);
         break;

      case RENDER_BEGIN_POLYGON: // 68
         SetupRotateMVP();
         sdvg_BindShader(0u);  // use built-in shader
         sdvg_EnableBlending();
         sdvg_SetColor4f(0.1f, 0.7f, 0.6f, fill_alpha);
         TestBeginFilledPolygon(YAC_FALSE/*bAA*/);
         break;

      case RENDER_BEGIN_POLYGON_AA: // 69
         sdvg_BindShader(0u);  // use built-in shader
         sdvg_EnableBlending();
         SetupRotateMVP();
         sdvg_SetColor4f(0.1f, 0.7f, 0.7f, fill_alpha);
         TestBeginFilledPolygon(YAC_TRUE/*bAA*/);
         break;

      case RENDER_BEGIN_POLYGON_GRADIENT_LINEAR: // 70
         sdvg_BindShader(0u);  // use built-in shader
         sdvg_EnableBlending();
         SetupPaintLinear();
         sdvg_SetFillColor4f(0.5f, 0.5f, 0.5f, 1.0f);
         DrawPaintBackground();
         SetupRotateMVP();
         sdvg_SetColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
         TestBeginFilledPolygon(YAC_FALSE/*bAA*/);
         break;

      case RENDER_BEGIN_POLYGON_GRADIENT_LINEAR_AA: // 71
         sdvg_BindShader(0u);  // use built-in shader
         sdvg_EnableBlending();
         SetupPaintLinear();
         sdvg_SetFillColor4f(0.5f, 0.5f, 0.5f, 1.0f);
         DrawPaintBackground();
         SetupRotateMVP();
         sdvg_SetColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
         TestBeginFilledPolygon(YAC_TRUE/*bAA*/);
         break;

      case RENDER_BEGIN_POLYGON_GRADIENT_RADIAL: // 72
         sdvg_BindShader(0u);  // use built-in shader
         sdvg_EnableBlending();
         SetupPaintRadial();
         sdvg_SetFillColor4f(0.5f, 0.5f, 0.5f, 1.0f);
         DrawPaintBackground();
         SetupRotateMVP();
         sdvg_SetColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
         TestBeginFilledPolygon(YAC_FALSE/*bAA*/);
         break;

      case RENDER_BEGIN_POLYGON_GRADIENT_RADIAL_AA: // 73
         sdvg_BindShader(0u);  // use built-in shader
         sdvg_EnableBlending();
         SetupPaintRadial();
         sdvg_SetFillColor4f(0.5f, 0.5f, 0.5f, 1.0f);
         DrawPaintBackground();
         SetupRotateMVP();
         sdvg_SetColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
         TestBeginFilledPolygon(YAC_TRUE/*bAA*/);
         break;

      case RENDER_BEGIN_POLYGON_GRADIENT_CONIC: // 74
         sdvg_BindShader(0u);  // use built-in shader
         sdvg_EnableBlending();
         SetupPaintConic();
         sdvg_SetFillColor4f(0.5f, 0.5f, 0.5f, 1.0f);
         DrawPaintBackground();
         SetupRotateMVP();
         sdvg_SetColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
         TestBeginFilledPolygon(YAC_FALSE/*bAA*/);
         break;

      case RENDER_BEGIN_POLYGON_GRADIENT_CONIC_AA: // 75
         sdvg_BindShader(0u);  // use built-in shader
         sdvg_EnableBlending();
         SetupPaintConic();
         sdvg_SetFillColor4f(0.5f, 0.5f, 0.5f, 1.0f);
         DrawPaintBackground();
         SetupRotateMVP();
         sdvg_SetColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
         TestBeginFilledPolygon(YAC_TRUE/*bAA*/);
         break;

      case RENDER_BEGIN_POLYGON_CUSTOM_SHADER: // 76
         LazyCreateCustomShader_1();
         if(BindCustomShader_1())
         {
            sdvg_EnableBlending();
            SetupRotateMVP();
            sdvg_SetColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
            TestBeginPolygon32(YAC_FALSE/*bAA*/);
         }
         break;

      case RENDER_BEGIN_POLYGON_PATTERN: // 77
         sdvg_BindShader(0u);  // use built-in shader
         sdvg_EnableBlending();
         SetupPaintPattern();
         sdvg_SetFillColor4f(0.5f, 0.5f, 0.5f, 1.0f);
         DrawPaintBackground();
         SetupRotateMVP();
         sdvg_SetFillColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
         TestBeginFilledPolygon(YAC_FALSE/*bAA*/);
         break;

      case RENDER_BEGIN_POLYGON_PATTERN_AA: // 78
         sdvg_BindShader(0u);  // use built-in shader
         sdvg_EnableBlending();
         SetupPaintPattern();
         sdvg_SetFillColor4f(0.5f, 0.5f, 0.5f, 1.0f);
         DrawPaintBackground();
         SetupRotateMVP();
         sdvg_SetFillColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
         TestBeginFilledPolygon(YAC_TRUE/*bAA*/);
         break;

      case RENDER_BEGIN_POLYGON_PATTERN_ALPHA: // 79
         sdvg_BindShader(0u);  // use built-in shader
         sdvg_EnableBlending();
         SetupPaintPatternAlpha();
         sdvg_SetFillColor4f(0.5f, 0.5f, 0.5f, 1.0f);
         DrawPaintBackground();
         SetupRotateMVP();
         sdvg_SetFillColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
         TestBeginFilledPolygon(YAC_FALSE/*bAA*/);
         break;

      case RENDER_BEGIN_POLYGON_PATTERN_ALPHA_AA: // 80
         sdvg_BindShader(0u);  // use built-in shader
         sdvg_EnableBlending();
         SetupPaintPatternAlpha();
         sdvg_SetFillColor4f(0.5f, 0.5f, 0.5f, 1.0f);
         DrawPaintBackground();
         SetupRotateMVP();
         sdvg_SetFillColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
         TestBeginFilledPolygon(YAC_TRUE/*bAA*/);
         break;

      case RENDER_BEGIN_POLYGON_PATTERN_DECAL: // 81
         sdvg_BindShader(0u);  // use built-in shader
         sdvg_EnableBlending();
         SetupPaintPatternDecal();
         sdvg_SetFillColor4f(0.5f, 0.5f, 0.5f, 1.0f);
         sdvg_SetStrokeColor4f(0.75f, 0.75f, 0.75f, 1.0f);
         DrawPaintBackground();
         SetupRotateMVP();
         sdvg_SetColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
         TestBeginFilledPolygon(YAC_FALSE/*bAA*/);
         break;

      case RENDER_BEGIN_POLYGON_PATTERN_DECAL_AA: // 82
         sdvg_BindShader(0u);  // use built-in shader
         sdvg_EnableBlending();
         SetupPaintPatternDecal();
         sdvg_SetFillColor4f(0.5f, 0.5f, 0.5f, 1.0f);
         sdvg_SetStrokeColor4f(0.75f, 0.75f, 0.75f, 1.0f);
         DrawPaintBackground();
         SetupRotateMVP();
         sdvg_SetColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
         TestBeginFilledPolygon(YAC_TRUE/*bAA*/);
         break;

      case RENDER_BEGIN_POLYGON_PATTERN_DECAL_ALPHA: // 83
         sdvg_BindShader(0u);  // use built-in shader
         sdvg_EnableBlending();
         SetupPaintPatternDecalAlpha();
         sdvg_SetFillColor4f(0.25f, 0.25f, 0.25f, 0.2f);
         sdvg_SetStrokeColor4f(0.5f, 0.5f, 0.5f, 1.0f);
         DrawPaintBackground();
         sdvg_SetFillColorARGB(0x1c3976u | (((sUI)(fill_alpha*255))<<24));
         sdvg_SetStrokeColorARGB(0xffffffu | (((sUI)(fill_alpha*255))<<24));
         SetupRotateMVP();
         TestBeginFilledPolygon(YAC_FALSE/*bAA*/);
         break;

      case RENDER_BEGIN_POLYGON_PATTERN_DECAL_ALPHA_AA: // 84
         sdvg_BindShader(0u);  // use built-in shader
         sdvg_EnableBlending();
         SetupPaintPatternDecalAlpha();
         sdvg_SetFillColor4f(0.25f, 0.25f, 0.25f, 0.2f);
         sdvg_SetStrokeColor4f(0.5f, 0.5f, 0.5f, 1.0f);
         DrawPaintBackground();
         sdvg_SetFillColorARGB(0x1c3976u | (((sUI)(fill_alpha*255))<<24));
         sdvg_SetStrokeColorARGB(0xffffffu | (((sUI)(fill_alpha*255))<<24));
         SetupRotateMVP();
         TestBeginFilledPolygon(YAC_TRUE/*bAA*/);
         break;

      case RENDER_ELLIPSE_FILL_AA_LINEAR: // 85
         sdvg_BindShader(0u);  // use built-in shader
         sdvg_EnableBlending();
         SetupPaintLinear();
         sdvg_SetFillColor4f(0.5f, 0.5f, 0.5f, 1.0f);
         DrawPaintBackground();
         SetupRotateMVP();
         sdvg_SetColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
         sdvg_DrawEllipseFillAA(centerX, centerY,
                                sizeX * size_sclx, sizeY * size_scly
                                );
         break;

      case RENDER_ELLIPSE_FILL_STROKE_AA_LINEAR: // 86
         sdvg_BindShader(0u);  // use built-in shader
         sdvg_EnableBlending();
         SetupPaintLinear();
         sdvg_SetFillColor4f(0.5f, 0.5f, 0.5f, 1.0f);
         DrawPaintBackground();
         SetupRotateMVP();
         sdvg_SetColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
         sdvg_DrawEllipseFillAA(centerX, centerY,
                                sizeX * size_sclx, sizeY * size_scly
                                );
         sdvg_PaintSolid();
         sdvg_DrawEllipseStrokeAA(centerX, centerY,
                                  sizeX * size_sclx, sizeY * size_scly
                                  );
         break;

      case RENDER_ELLIPSE_FILL_AA_RADIAL: // 87
         sdvg_BindShader(0u);  // use built-in shader
         sdvg_EnableBlending();
         SetupPaintRadial();
         sdvg_SetFillColor4f(0.5f, 0.5f, 0.5f, 1.0f);
         DrawPaintBackground();
         SetupRotateMVP();
         sdvg_SetColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
         sdvg_DrawEllipseFillAA(centerX, centerY,
                                sizeX * size_sclx, sizeY * size_scly
                                );
         break;

      case RENDER_ELLIPSE_FILL_STROKE_AA_RADIAL: // 88
         sdvg_BindShader(0u);  // use built-in shader
         sdvg_EnableBlending();
         SetupPaintRadial();
         sdvg_SetFillColor4f(0.5f, 0.5f, 0.5f, 1.0f);
         DrawPaintBackground();
         SetupRotateMVP();
         sdvg_SetColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
         sdvg_DrawEllipseFillAA(centerX, centerY,
                                sizeX * size_sclx, sizeY * size_scly
                                );
         sdvg_PaintSolid();
         sdvg_DrawEllipseStrokeAA(centerX, centerY,
                                  sizeX * size_sclx, sizeY * size_scly
                                  );
         break;

      case RENDER_ELLIPSE_FILL_AA_CONIC: // 89
         sdvg_BindShader(0u);  // use built-in shader
         sdvg_EnableBlending();
         SetupPaintConic();
         sdvg_SetFillColor4f(0.5f, 0.5f, 0.5f, 1.0f);
         DrawPaintBackground();
         SetupRotateMVP();
         sdvg_SetColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
         sdvg_DrawEllipseFillAA(centerX, centerY,
                                sizeX * size_sclx, sizeY * size_scly
                                );
         break;

      case RENDER_ELLIPSE_FILL_STROKE_AA_CONIC: // 90
         sdvg_BindShader(0u);  // use built-in shader
         sdvg_EnableBlending();
         SetupPaintConic();
         sdvg_SetFillColor4f(0.5f, 0.5f, 0.5f, 1.0f);
         DrawPaintBackground();
         SetupRotateMVP();
         sdvg_SetColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
         sdvg_DrawEllipseFillAA(centerX, centerY,
                                sizeX * size_sclx, sizeY * size_scly
                                );
         sdvg_PaintSolid();
         sdvg_DrawEllipseStrokeAA(centerX, centerY,
                                  sizeX * size_sclx, sizeY * size_scly
                                  );
         break;

      case RENDER_ELLIPSE_FILL_AA_PATTERN: // 91
         sdvg_BindShader(0u);  // use built-in shader
         sdvg_EnableBlending();
         SetupPaintPattern();
         sdvg_SetFillColor4f(0.5f, 0.5f, 0.5f, 1.0f);
         DrawPaintBackground();
         SetupRotateMVP();
         sdvg_SetColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
         sdvg_DrawEllipseFillAA(centerX, centerY,
                                sizeX * size_sclx, sizeY * size_scly
                                );
         break;

      case RENDER_ELLIPSE_FILL_STROKE_AA_PATTERN: // 92
         sdvg_BindShader(0u);  // use built-in shader
         sdvg_EnableBlending();
         SetupPaintPattern();
         sdvg_SetFillColor4f(0.5f, 0.5f, 0.5f, 1.0f);
         DrawPaintBackground();
         SetupRotateMVP();
         sdvg_SetColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
         sdvg_DrawEllipseFillAA(centerX, centerY,
                                sizeX * size_sclx, sizeY * size_scly
                                );
         sdvg_PaintSolid();
         sdvg_DrawEllipseStrokeAA(centerX, centerY,
                                  sizeX * size_sclx, sizeY * size_scly
                                  );
         break;

      case RENDER_ELLIPSE_FILL_AA_PATTERN_ALPHA: // 93
         sdvg_BindShader(0u);  // use built-in shader
         sdvg_EnableBlending();
         SetupPaintPatternAlpha();
         sdvg_SetColor4f(1.0f, 1.0f, 1.0f, 0.2f);
         DrawPaintBackground();
         SetupRotateMVP();
         sdvg_SetColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
         sdvg_DrawEllipseFillAA(centerX, centerY,
                                sizeX * size_sclx, sizeY * size_scly
                                );
         break;

      case RENDER_ELLIPSE_FILL_STROKE_AA_PATTERN_ALPHA: // 94
         sdvg_BindShader(0u);  // use built-in shader
         sdvg_EnableBlending();
         SetupPaintPatternAlpha();
         sdvg_SetColor4f(1.0f, 1.0f, 1.0f, 0.2f);
         DrawPaintBackground();
         SetupRotateMVP();
         sdvg_SetColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
         sdvg_DrawEllipseFillAA(centerX, centerY,
                                sizeX * size_sclx, sizeY * size_scly
                                );
         sdvg_PaintSolid();
         sdvg_DrawEllipseStrokeAA(centerX, centerY,
                                  sizeX * size_sclx, sizeY * size_scly
                                  );
         break;

      case RENDER_ELLIPSE_FILL_AA_PATTERN_DECAL: // 95
         sdvg_BindShader(0u);  // use built-in shader
         sdvg_EnableBlending();
         SetupPaintPatternDecal();
         sdvg_SetColor4f(1.0f, 1.0f, 1.0f, 1.0f);
         DrawPaintBackground();
         SetupRotateMVP();
         sdvg_SetFillColor4f(0.2f, 0.2f, 0.5f, fill_alpha);
         sdvg_SetStrokeColor4f(0.5f, 0.5f, 0.5f, 1.0f);
         sdvg_DrawEllipseFillAA(centerX, centerY,
                                sizeX * size_sclx, sizeY * size_scly
                                );
         break;

      case RENDER_ELLIPSE_FILL_STROKE_AA_PATTERN_DECAL: // 96
         sdvg_BindShader(0u);  // use built-in shader
         sdvg_EnableBlending();
         SetupPaintPatternDecal();
         sdvg_SetColor4f(1.0f, 1.0f, 1.0f, 1.0f);
         DrawPaintBackground();
         SetupRotateMVP();
         sdvg_SetFillColor4f(0.2f, 0.2f, 0.5f, fill_alpha);
         sdvg_SetStrokeColor4f(0.5f, 0.5f, 0.5f, 1.0f);
         sdvg_DrawEllipseFillAA(centerX, centerY,
                                sizeX * size_sclx, sizeY * size_scly
                                );
         sdvg_SetColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
         sdvg_PaintSolid();
         sdvg_DrawEllipseStrokeAA(centerX, centerY,
                                  sizeX * size_sclx, sizeY * size_scly
                                  );
         break;

      case RENDER_ELLIPSE_FILL_AA_PATTERN_DECAL_ALPHA: // 97
         sdvg_BindShader(0u);  // use built-in shader
         sdvg_EnableBlending();
         SetupPaintPatternDecalAlpha();
         sdvg_SetFillColor4f(0.2f, 0.25f, 0.5f, 0.1f);
         sdvg_SetStrokeColor4f(0.5f, 0.55f, 0.75f, 1.0f);
         DrawPaintBackground();
         SetupRotateMVP();
         sdvg_SetFillColor4f(0.2f, 0.2f, 0.5f, fill_alpha);
         sdvg_SetStrokeColor4f(1.0f, 1.0f, 1.0f, 1.0f);
         sdvg_DrawEllipseFillAA(centerX, centerY,
                                sizeX * size_sclx, sizeY * size_scly
                                );
         break;

      case RENDER_ELLIPSE_FILL_STROKE_AA_PATTERN_DECAL_ALPHA: // 98
         sdvg_BindShader(0u);  // use built-in shader
         sdvg_EnableBlending();
         SetupPaintPatternDecalAlpha();
         sdvg_SetFillColor4f(0.2f, 0.25f, 0.5f, 0.1f);
         sdvg_SetStrokeColor4f(0.5f, 0.55f, 0.75f, 1.0f);
         DrawPaintBackground();
         SetupRotateMVP();
         sdvg_SetFillColor4f(0.2f, 0.2f, 0.5f, fill_alpha);
         sdvg_SetStrokeColor4f(1.0f, 1.0f, 1.0f, 1.0f);
         sdvg_DrawEllipseFillAA(centerX, centerY,
                                sizeX * size_sclx, sizeY * size_scly
                                );
         sdvg_SetColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
         sdvg_PaintSolid();
         sdvg_DrawEllipseStrokeAA(centerX, centerY,
                                  sizeX * size_sclx, sizeY * size_scly
                                  );
         break;

      case RENDER_ROUNDRECT_FILL_AA_LINEAR: // 99
         sdvg_BindShader(0u);  // use built-in shader
         sdvg_EnableBlending();
         SetupPaintLinear();
         sdvg_SetFillColor4f(0.5f, 0.5f, 0.5f, 1.0f);
         DrawPaintBackground();
         SetupRotateMVP();
         sdvg_SetColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
         sdvg_DrawRoundRectFillAA(centerX, centerY,
                                  sizeX * size_sclx, sizeY * size_scly,
                                  cornerX * radius_sclx, cornerY * radius_scly
                                  );
         break;

      case RENDER_ROUNDRECT_FILL_STROKE_AA_LINEAR: // 100
         sdvg_BindShader(0u);  // use built-in shader
         sdvg_EnableBlending();
         SetupPaintLinear();
         sdvg_SetFillColor4f(0.5f, 0.5f, 0.5f, 1.0f);
         DrawPaintBackground();
         SetupRotateMVP();
         sdvg_SetColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
         sdvg_DrawRoundRectFillAA(centerX, centerY,
                                  sizeX * size_sclx, sizeY * size_scly,
                                  cornerX * radius_sclx, cornerY * radius_scly
                                  );
         sdvg_PaintSolid();
         sdvg_DrawRoundRectStrokeAA(centerX, centerY,
                                    sizeX * size_sclx, sizeY * size_scly,
                                    cornerX * radius_sclx, cornerY * radius_scly
                                    );
         break;

      case RENDER_ROUNDRECT_FILL_AA_RADIAL: // 101
         sdvg_BindShader(0u);  // use built-in shader
         sdvg_EnableBlending();
         SetupPaintRadial();
         sdvg_SetFillColor4f(0.5f, 0.5f, 0.5f, 1.0f);
         DrawPaintBackground();
         SetupRotateMVP();
         sdvg_SetColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
         sdvg_DrawRoundRectFillAA(centerX, centerY,
                                  sizeX * size_sclx, sizeY * size_scly,
                                  cornerX * radius_sclx, cornerY * radius_scly
                                  );
         break;

      case RENDER_ROUNDRECT_FILL_STROKE_AA_RADIAL: // 102
         sdvg_BindShader(0u);  // use built-in shader
         sdvg_EnableBlending();
         SetupPaintRadial();
         sdvg_SetFillColor4f(0.5f, 0.5f, 0.5f, 1.0f);
         DrawPaintBackground();
         SetupRotateMVP();
         sdvg_SetColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
         sdvg_DrawRoundRectFillAA(centerX, centerY,
                                  sizeX * size_sclx, sizeY * size_scly,
                                  cornerX * radius_sclx, cornerY * radius_scly
                                  );
         sdvg_PaintSolid();
         sdvg_DrawRoundRectStrokeAA(centerX, centerY,
                                    sizeX * size_sclx, sizeY * size_scly,
                                    cornerX * radius_sclx, cornerY * radius_scly
                                    );
         break;

      case RENDER_ROUNDRECT_FILL_AA_CONIC: // 103
         sdvg_BindShader(0u);  // use built-in shader
         sdvg_EnableBlending();
         SetupPaintConic();
         sdvg_SetFillColor4f(0.5f, 0.5f, 0.5f, 1.0f);
         DrawPaintBackground();
         SetupRotateMVP();
         sdvg_SetColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
         sdvg_DrawRoundRectFillAA(centerX, centerY,
                                  sizeX * size_sclx, sizeY * size_scly,
                                  cornerX * radius_sclx, cornerY * radius_scly
                                  );
         break;

      case RENDER_ROUNDRECT_FILL_STROKE_AA_CONIC: // 104
         sdvg_BindShader(0u);  // use built-in shader
         sdvg_EnableBlending();
         SetupPaintConic();
         sdvg_SetFillColor4f(0.5f, 0.5f, 0.5f, 1.0f);
         DrawPaintBackground();
         SetupRotateMVP();
         sdvg_SetColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
         sdvg_DrawRoundRectFillAA(centerX, centerY,
                                  sizeX * size_sclx, sizeY * size_scly,
                                  cornerX * radius_sclx, cornerY * radius_scly
                                  );
         sdvg_PaintSolid();
         sdvg_DrawRoundRectStrokeAA(centerX, centerY,
                                    sizeX * size_sclx, sizeY * size_scly,
                                    cornerX * radius_sclx, cornerY * radius_scly
                                    );
         break;

      case RENDER_ROUNDRECT_FILL_AA_PATTERN: // 105
         sdvg_BindShader(0u);  // use built-in shader
         sdvg_EnableBlending();
         SetupPaintPattern();
         sdvg_SetFillColor4f(0.5f, 0.5f, 0.5f, 1.0f);
         DrawPaintBackground();
         SetupRotateMVP();
         sdvg_SetColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
         sdvg_DrawRoundRectFillAA(centerX, centerY,
                                  sizeX * size_sclx, sizeY * size_scly,
                                  cornerX * radius_sclx, cornerY * radius_scly
                                  );
         break;

      case RENDER_ROUNDRECT_FILL_STROKE_AA_PATTERN: // 106
         sdvg_BindShader(0u);  // use built-in shader
         sdvg_EnableBlending();
         SetupPaintPattern();
         sdvg_SetFillColor4f(0.5f, 0.5f, 0.5f, 1.0f);
         DrawPaintBackground();
         SetupRotateMVP();
         sdvg_SetColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
         sdvg_DrawRoundRectFillAA(centerX, centerY,
                                  sizeX * size_sclx, sizeY * size_scly,
                                  cornerX * radius_sclx, cornerY * radius_scly
                                  );
         sdvg_PaintSolid();
         sdvg_DrawRoundRectStrokeAA(centerX, centerY,
                                    sizeX * size_sclx, sizeY * size_scly,
                                    cornerX * radius_sclx, cornerY * radius_scly
                                    );
         break;

      case RENDER_ROUNDRECT_FILL_AA_PATTERN_ALPHA: // 107
         sdvg_BindShader(0u);  // use built-in shader
         sdvg_EnableBlending();
         SetupPaintPatternAlpha();
         sdvg_SetColor4f(1.0f, 1.0f, 1.0f, 0.1f);
         DrawPaintBackground();
         SetupRotateMVP();
         sdvg_SetColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
         sdvg_DrawRoundRectFillAA(centerX, centerY,
                                  sizeX * size_sclx, sizeY * size_scly,
                                  cornerX * radius_sclx, cornerY * radius_scly
                                  );
         break;

      case RENDER_ROUNDRECT_FILL_STROKE_AA_PATTERN_ALPHA: // 108
         sdvg_BindShader(0u);  // use built-in shader
         sdvg_EnableBlending();
         SetupPaintPatternAlpha();
         sdvg_SetColor4f(1.0f, 1.0f, 1.0f, 0.1f);
         DrawPaintBackground();
         SetupRotateMVP();
         sdvg_SetColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
         sdvg_DrawRoundRectFillAA(centerX, centerY,
                                  sizeX * size_sclx, sizeY * size_scly,
                                  cornerX * radius_sclx, cornerY * radius_scly
                                  );
         sdvg_PaintSolid();
         sdvg_DrawRoundRectStrokeAA(centerX, centerY,
                                    sizeX * size_sclx, sizeY * size_scly,
                                    cornerX * radius_sclx, cornerY * radius_scly
                                    );
         break;

      case RENDER_ROUNDRECT_FILL_AA_PATTERN_DECAL: // 109
         sdvg_BindShader(0u);  // use built-in shader
         sdvg_EnableBlending();
         SetupPaintPatternDecal();
         sdvg_SetColor4f(1.0f, 1.0f, 1.0f, 1.0f);
         DrawPaintBackground();
         SetupRotateMVP();
         sdvg_SetFillColor4f(0.2f, 0.2f, 0.5f, fill_alpha);
         sdvg_SetStrokeColor4f(0.5f, 0.5f, 0.5f, 1.0f);
         sdvg_DrawRoundRectFillAA(centerX, centerY,
                                  sizeX * size_sclx, sizeY * size_scly,
                                  cornerX * radius_sclx, cornerY * radius_scly
                                  );
         break;

      case RENDER_ROUNDRECT_FILL_STROKE_AA_PATTERN_DECAL: // 110
         sdvg_BindShader(0u);  // use built-in shader
         sdvg_EnableBlending();
         SetupPaintPatternDecal();
         sdvg_SetColor4f(1.0f, 1.0f, 1.0f, 1.0f);
         DrawPaintBackground();
         SetupRotateMVP();
         sdvg_SetFillColor4f(0.2f, 0.2f, 0.5f, fill_alpha);
         sdvg_SetStrokeColor4f(0.5f, 0.5f, 0.5f, 1.0f);
         sdvg_DrawRoundRectFillAA(centerX, centerY,
                                  sizeX * size_sclx, sizeY * size_scly,
                                  cornerX * radius_sclx, cornerY * radius_scly
                                  );
         sdvg_SetColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
         sdvg_PaintSolid();
         sdvg_DrawRoundRectStrokeAA(centerX, centerY,
                                    sizeX * size_sclx, sizeY * size_scly,
                                    cornerX * radius_sclx, cornerY * radius_scly
                                    );
         break;

      case RENDER_ROUNDRECT_FILL_AA_PATTERN_DECAL_ALPHA: // 111
         sdvg_BindShader(0u);  // use built-in shader
         sdvg_EnableBlending();
         SetupPaintPatternDecalAlpha();
         sdvg_SetFillColor4f(0.2f, 0.25f, 0.5f, 0.1f);
         sdvg_SetStrokeColor4f(0.5f, 0.55f, 0.75f, 1.0f);
         DrawPaintBackground();
         SetupRotateMVP();
         sdvg_SetFillColor4f(0.2f, 0.2f, 0.5f, fill_alpha);
         sdvg_SetStrokeColor4f(1.0f, 1.0f, 1.0f, 1.0f);
         sdvg_DrawRoundRectFillAA(centerX, centerY,
                                  sizeX * size_sclx, sizeY * size_scly,
                                  cornerX * radius_sclx, cornerY * radius_scly
                                  );
         break;

      case RENDER_ROUNDRECT_FILL_STROKE_AA_PATTERN_DECAL_ALPHA: // 112
         sdvg_BindShader(0u);  // use built-in shader
         sdvg_EnableBlending();
         SetupPaintPatternDecalAlpha();
         sdvg_SetFillColor4f(0.2f, 0.25f, 0.5f, 0.1f);
         sdvg_SetStrokeColor4f(0.5f, 0.55f, 0.75f, 1.0f);
         DrawPaintBackground();
         SetupRotateMVP();
         sdvg_SetFillColor4f(0.2f, 0.2f, 0.5f, fill_alpha);
         sdvg_SetStrokeColor4f(1.0f, 1.0f, 1.0f, 1.0f);
         sdvg_DrawRoundRectFillAA(centerX, centerY,
                                  sizeX * size_sclx, sizeY * size_scly,
                                  cornerX * radius_sclx, cornerY * radius_scly
                                  );
         sdvg_SetColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
         sdvg_PaintSolid();
         sdvg_DrawRoundRectStrokeAA(centerX, centerY,
                                    sizeX * size_sclx, sizeY * size_scly,
                                    cornerX * radius_sclx, cornerY * radius_scly
                                    );
         break;

      case RENDER_RECT_FILL_AA_LINEAR: // 113
         sdvg_BindShader(0u);  // use built-in shader
         sdvg_EnableBlending();
         SetupPaintLinear();
         sdvg_SetFillColor4f(0.5f, 0.5f, 0.5f, 1.0f);
         DrawPaintBackground();
         SetupRotateMVP();
         sdvg_SetColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
         sdvg_DrawRectFillAA(centerX, centerY,
                             sizeX * size_sclx, sizeY * size_scly
                             );
         break;

      case RENDER_RECT_FILL_STROKE_AA_LINEAR: // 114
         sdvg_BindShader(0u);  // use built-in shader
         sdvg_EnableBlending();
         SetupPaintLinear();
         sdvg_SetFillColor4f(0.5f, 0.5f, 0.5f, 1.0f);
         DrawPaintBackground();
         SetupRotateMVP();
         sdvg_SetColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
         sdvg_DrawRectFillAA(centerX, centerY,
                             sizeX * size_sclx, sizeY * size_scly
                             );
         sdvg_PaintSolid();
         sdvg_DrawRectStrokeAA(centerX, centerY,
                               sizeX * size_sclx, sizeY * size_scly
                               );
         break;

      case RENDER_RECT_FILL_AA_RADIAL: // 115
         sdvg_BindShader(0u);  // use built-in shader
         sdvg_EnableBlending();
         SetupPaintRadial();
         sdvg_SetFillColor4f(0.5f, 0.5f, 0.5f, 1.0f);
         DrawPaintBackground();
         SetupRotateMVP();
         sdvg_SetColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
         sdvg_DrawRectFillAA(centerX, centerY,
                             sizeX * size_sclx, sizeY * size_scly
                             );
         break;

      case RENDER_RECT_FILL_STROKE_AA_RADIAL: // 116
         sdvg_BindShader(0u);  // use built-in shader
         sdvg_EnableBlending();
         SetupPaintRadial();
         sdvg_SetFillColor4f(0.5f, 0.5f, 0.5f, 1.0f);
         DrawPaintBackground();
         SetupRotateMVP();
         sdvg_SetColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
         sdvg_DrawRectFillAA(centerX, centerY,
                             sizeX * size_sclx, sizeY * size_scly
                             );
         sdvg_PaintSolid();
         sdvg_DrawRectStrokeAA(centerX, centerY,
                               sizeX * size_sclx, sizeY * size_scly
                               );
         break;

      case RENDER_RECT_FILL_AA_CONIC: // 117
         sdvg_BindShader(0u);  // use built-in shader
         sdvg_EnableBlending();
         SetupPaintConic();
         sdvg_SetFillColor4f(0.5f, 0.5f, 0.5f, 1.0f);
         DrawPaintBackground();
         SetupRotateMVP();
         sdvg_SetColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
         sdvg_DrawRectFillAA(centerX, centerY,
                             sizeX * size_sclx, sizeY * size_scly
                             );
         break;

      case RENDER_RECT_FILL_STROKE_AA_CONIC: // 118
         sdvg_BindShader(0u);  // use built-in shader
         sdvg_EnableBlending();
         SetupPaintConic();
         sdvg_SetFillColor4f(0.5f, 0.5f, 0.5f, 1.0f);
         DrawPaintBackground();
         SetupRotateMVP();
         sdvg_SetColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
         sdvg_DrawRectFillAA(centerX, centerY,
                             sizeX * size_sclx, sizeY * size_scly
                             );
         sdvg_PaintSolid();
         sdvg_DrawRectStrokeAA(centerX, centerY,
                               sizeX * size_sclx, sizeY * size_scly
                               );
         break;

      case RENDER_RECT_FILL_AA_PATTERN: // 119
         sdvg_BindShader(0u);  // use built-in shader
         sdvg_EnableBlending();
         SetupPaintPattern();
         sdvg_SetFillColor4f(0.5f, 0.5f, 0.5f, 1.0f);
         DrawPaintBackground();
         SetupRotateMVP();
         sdvg_SetColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
         sdvg_DrawRectFillAA(centerX, centerY,
                             sizeX * size_sclx, sizeY * size_scly
                             );
         break;

      case RENDER_RECT_FILL_STROKE_AA_PATTERN: // 120
         sdvg_BindShader(0u);  // use built-in shader
         sdvg_EnableBlending();
         SetupPaintPattern();
         sdvg_SetFillColor4f(0.5f, 0.5f, 0.5f, 1.0f);
         DrawPaintBackground();
         SetupRotateMVP();
         sdvg_SetColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
         sdvg_DrawRectFillAA(centerX, centerY,
                             sizeX * size_sclx, sizeY * size_scly
                             );
         sdvg_PaintSolid();
         sdvg_DrawRectStrokeAA(centerX, centerY,
                               sizeX * size_sclx, sizeY * size_scly
                               );
         break;

      case RENDER_RECT_FILL_AA_PATTERN_ALPHA: // 121
         sdvg_BindShader(0u);  // use built-in shader
         sdvg_EnableBlending();
         SetupPaintPatternAlpha();
         sdvg_SetColor4f(0.7f, 0.7f, 0.7f, 0.2f);
         DrawPaintBackground();
         SetupRotateMVP();
         sdvg_SetColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
         sdvg_DrawRectFillAA(centerX, centerY,
                             sizeX * size_sclx, sizeY * size_scly
                             );
         break;

      case RENDER_RECT_FILL_STROKE_AA_PATTERN_ALPHA: // 122
         sdvg_BindShader(0u);  // use built-in shader
         sdvg_EnableBlending();
         SetupPaintPatternAlpha();
         sdvg_SetColor4f(0.5f, 0.5f, 0.5f, 0.2f);
         DrawPaintBackground();
         SetupRotateMVP();
         sdvg_SetColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
         sdvg_DrawRectFillAA(centerX, centerY,
                             sizeX * size_sclx, sizeY * size_scly
                             );
         sdvg_PaintSolid();
         sdvg_DrawRectStrokeAA(centerX, centerY,
                               sizeX * size_sclx, sizeY * size_scly
                               );
         break;

      case RENDER_RECT_FILL_AA_PATTERN_DECAL: // 123
         sdvg_BindShader(0u);  // use built-in shader
         sdvg_EnableBlending();
         SetupPaintPatternDecal();
         sdvg_SetColor4f(1.0f, 1.0f, 1.0f, 1.0f);
         DrawPaintBackground();
         SetupRotateMVP();
         sdvg_SetFillColor4f(0.2f, 0.2f, 0.5f, fill_alpha);
         sdvg_SetStrokeColor4f(0.5f, 0.5f, 0.5f, 1.0f);
         sdvg_DrawRectFillAA(centerX, centerY,
                             sizeX * size_sclx, sizeY * size_scly
                             );
         break;

      case RENDER_RECT_FILL_STROKE_AA_PATTERN_DECAL: // 124
         sdvg_BindShader(0u);  // use built-in shader
         sdvg_EnableBlending();
         SetupPaintPatternDecal();
         sdvg_SetColor4f(1.0f, 1.0f, 1.0f, 1.0f);
         DrawPaintBackground();
         SetupRotateMVP();
         sdvg_SetFillColor4f(0.2f, 0.2f, 0.5f, fill_alpha);
         sdvg_SetStrokeColor4f(0.5f, 0.5f, 0.5f, 1.0f);
         sdvg_DrawRectFillAA(centerX, centerY,
                             sizeX * size_sclx, sizeY * size_scly
                             );
         sdvg_SetColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
         sdvg_PaintSolid();
         sdvg_DrawRectStrokeAA(centerX, centerY,
                               sizeX * size_sclx, sizeY * size_scly
                               );
         break;

      case RENDER_RECT_FILL_AA_PATTERN_DECAL_ALPHA: // 125
         sdvg_BindShader(0u);  // use built-in shader
         sdvg_EnableBlending();
         SetupPaintPatternDecalAlpha();
         sdvg_SetFillColor4f(0.2f, 0.25f, 0.5f, 0.2f);
         sdvg_SetStrokeColor4f(0.5f, 0.55f, 0.75f, 1.0f);
         DrawPaintBackground();
         SetupRotateMVP();
         sdvg_SetFillColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
         sdvg_SetStrokeColor4f(0.2f, 0.2f, 0.5f, 1.0f);
         sdvg_DrawRectFillAA(centerX, centerY,
                             sizeX * size_sclx, sizeY * size_scly
                             );
         break;

      case RENDER_RECT_FILL_STROKE_AA_PATTERN_DECAL_ALPHA: // 126
         sdvg_BindShader(0u);  // use built-in shader
         sdvg_EnableBlending();
         SetupPaintPatternDecalAlpha();
         sdvg_SetFillColor4f(0.2f, 0.25f, 0.5f, 0.2f);
         sdvg_SetStrokeColor4f(0.5f, 0.55f, 0.75f, 1.0f);
         DrawPaintBackground();
         SetupRotateMVP();
         sdvg_SetFillColor4f(0.8f, 0.8f, 0.8f, fill_alpha);
         sdvg_SetStrokeColor4f(0.2f, 0.2f, 0.5f, 1.0f);
         sdvg_DrawRectFillAA(centerX, centerY,
                             sizeX * size_sclx, sizeY * size_scly
                             );
         sdvg_SetColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
         sdvg_PaintSolid();
         sdvg_DrawRectStrokeAA(centerX, centerY,
                               sizeX * size_sclx, sizeY * size_scly
                               );
         break;

      case RENDER_RECT_STROKE_AA_LINEAR: // 127
         sdvg_BindShader(0u);  // use built-in shader
         sdvg_EnableBlending();
         SetupPaintLinear();
         sdvg_SetFillColor4f(0.5f, 0.5f, 0.5f, 1.0f);
         DrawPaintBackground();
         SetupRotateMVP();
         sdvg_SetColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
         sdvg_SetStrokeWidth(stroke_w * 4.0f);
         sdvg_DrawRectStrokeAA(centerX, centerY,
                               sizeX * size_sclx, sizeY * size_scly
                               );
         break;

      case RENDER_RECT_STROKE_AA_RADIAL: // 128
         sdvg_BindShader(0u);  // use built-in shader
         sdvg_EnableBlending();
         SetupPaintRadial();
         sdvg_SetFillColor4f(0.5f, 0.5f, 0.5f, 1.0f);
         DrawPaintBackground();
         SetupRotateMVP();
         sdvg_SetColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
         sdvg_SetStrokeWidth(stroke_w * 4.0f);
         sdvg_DrawRectStrokeAA(centerX, centerY,
                               sizeX * size_sclx, sizeY * size_scly
                               );
         break;

      case RENDER_RECT_STROKE_AA_CONIC: // 129
         sdvg_BindShader(0u);  // use built-in shader
         sdvg_EnableBlending();
         SetupPaintConic();
         sdvg_SetFillColor4f(0.5f, 0.5f, 0.5f, 1.0f);
         DrawPaintBackground();
         SetupRotateMVP();
         sdvg_SetColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
         sdvg_SetStrokeWidth(stroke_w * 4.0f);
         sdvg_DrawRectStrokeAA(centerX, centerY,
                               sizeX * size_sclx, sizeY * size_scly
                               );
         break;

      case RENDER_RECT_STROKE_AA_PATTERN: // 130
         sdvg_BindShader(0u);  // use built-in shader
         sdvg_EnableBlending();
         SetupPaintPattern();
         sdvg_SetFillColor4f(0.5f, 0.5f, 0.5f, 1.0f);
         DrawPaintBackground();
         SetupRotateMVP();
         sdvg_SetColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
         sdvg_SetStrokeWidth(stroke_w * 4.0f);
         sdvg_DrawRectStrokeAA(centerX, centerY,
                               sizeX * size_sclx, sizeY * size_scly
                               );
         break;

      case RENDER_RECT_STROKE_AA_PATTERN_ALPHA: // 131
         sdvg_BindShader(0u);  // use built-in shader
         sdvg_EnableBlending();
         SetupPaintPatternAlpha();
         sdvg_SetColor4f(1.0f, 1.0f, 1.0f, 0.1f);
         DrawPaintBackground();
         SetupRotateMVP();
         sdvg_SetColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
         sdvg_SetStrokeWidth(stroke_w * 4.0f);
         sdvg_DrawRectStrokeAA(centerX, centerY,
                               sizeX * size_sclx, sizeY * size_scly
                               );
         break;

      case RENDER_RECT_STROKE_AA_PATTERN_DECAL: // 132
         sdvg_BindShader(0u);  // use built-in shader
         sdvg_EnableBlending();
         SetupPaintPatternDecal();
         sdvg_SetColor4f(1.0f, 1.0f, 1.0f, 1.0f);
         DrawPaintBackground();
         SetupRotateMVP();
         sdvg_SetFillColor4f(0.2f, 0.2f, 0.5f, fill_alpha);
         sdvg_SetStrokeColor4f(0.5f, 0.5f, 0.5f, 1.0f);
         sdvg_SetStrokeWidth(stroke_w * 4.0f);
         sdvg_DrawRectStrokeAA(centerX, centerY,
                               sizeX * size_sclx, sizeY * size_scly
                               );
         break;

      case RENDER_RECT_STROKE_AA_PATTERN_DECAL_ALPHA: // 133
         sdvg_BindShader(0u);  // use built-in shader
         sdvg_EnableBlending();
         SetupPaintPatternDecalAlpha();
         sdvg_SetFillColor4f(0.2f, 0.25f, 0.5f, 0.1f);
         sdvg_SetStrokeColor4f(0.5f, 0.55f, 0.75f, 1.0f);
         DrawPaintBackground();
         SetupRotateMVP();
         sdvg_SetFillColor4f(0.8f, 0.85f, 0.95f, fill_alpha);
         sdvg_SetStrokeColor4f(0.2f, 0.25f, 0.5f, 1.0f);
         sdvg_SetStrokeWidth(stroke_w * 4.0f);
         sdvg_DrawRectStrokeAA(centerX, centerY,
                               sizeX * size_sclx, sizeY * size_scly
                               );
         break;

      case RENDER_ELLIPSE_STROKE_AA_LINEAR: // 134
         sdvg_BindShader(0u);  // use built-in shader
         sdvg_EnableBlending();
         SetupPaintLinear();
         sdvg_SetFillColor4f(0.5f, 0.5f, 0.5f, 1.0f);
         DrawPaintBackground();
         SetupRotateMVP();
         sdvg_SetColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
         sdvg_SetStrokeWidth(stroke_w * 4.0f);
         sdvg_DrawEllipseStrokeAA(centerX, centerY,
                                  sizeX * size_sclx, sizeY * size_scly
                                  );
         break;

      case RENDER_ELLIPSE_STROKE_AA_RADIAL: // 135
         sdvg_BindShader(0u);  // use built-in shader
         sdvg_EnableBlending();
         SetupPaintRadial();
         sdvg_SetFillColor4f(0.5f, 0.5f, 0.5f, 1.0f);
         DrawPaintBackground();
         SetupRotateMVP();
         sdvg_SetColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
         sdvg_SetStrokeWidth(stroke_w * 4.0f);
         sdvg_DrawEllipseStrokeAA(centerX, centerY,
                                  sizeX * size_sclx, sizeY * size_scly
                                  );
         break;

      case RENDER_ELLIPSE_STROKE_AA_CONIC: // 136
         sdvg_BindShader(0u);  // use built-in shader
         sdvg_EnableBlending();
         SetupPaintConic();
         sdvg_SetFillColor4f(0.5f, 0.5f, 0.5f, 1.0f);
         DrawPaintBackground();
         SetupRotateMVP();
         sdvg_SetColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
         sdvg_SetStrokeWidth(stroke_w * 4.0f);
         sdvg_DrawEllipseStrokeAA(centerX, centerY,
                                  sizeX * size_sclx, sizeY * size_scly
                                  );
         break;

      case RENDER_ELLIPSE_STROKE_AA_PATTERN: // 137
         sdvg_BindShader(0u);  // use built-in shader
         sdvg_EnableBlending();
         SetupPaintPattern();
         sdvg_SetFillColor4f(0.5f, 0.5f, 0.5f, 1.0f);
         DrawPaintBackground();
         SetupRotateMVP();
         sdvg_SetColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
         sdvg_SetStrokeWidth(stroke_w * 4.0f);
         sdvg_DrawEllipseStrokeAA(centerX, centerY,
                                  sizeX * size_sclx, sizeY * size_scly
                                  );
         break;

      case RENDER_ELLIPSE_STROKE_AA_PATTERN_ALPHA: // 138
         sdvg_BindShader(0u);  // use built-in shader
         sdvg_EnableBlending();
         SetupPaintPatternAlpha();
         sdvg_SetColor4f(1.0f, 1.0f, 1.0f, 0.1f);
         DrawPaintBackground();
         SetupRotateMVP();
         sdvg_SetColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
         sdvg_SetStrokeWidth(stroke_w * 4.0f);
         sdvg_DrawEllipseStrokeAA(centerX, centerY,
                                  sizeX * size_sclx, sizeY * size_scly
                                  );
         break;

      case RENDER_ELLIPSE_STROKE_AA_PATTERN_DECAL: // 139
         sdvg_BindShader(0u);  // use built-in shader
         sdvg_EnableBlending();
         SetupPaintPatternDecal();
         sdvg_SetColor4f(1.0f, 1.0f, 1.0f, 1.0f);
         DrawPaintBackground();
         SetupRotateMVP();
         sdvg_SetFillColor4f(0.2f, 0.2f, 0.5f, fill_alpha);
         sdvg_SetStrokeColor4f(0.5f, 0.5f, 0.5f, 1.0f);
         sdvg_SetStrokeWidth(stroke_w * 4.0f);
         sdvg_DrawEllipseStrokeAA(centerX, centerY,
                                  sizeX * size_sclx, sizeY * size_scly
                                  );
         break;

      case RENDER_ELLIPSE_STROKE_AA_PATTERN_DECAL_ALPHA: // 140
         sdvg_BindShader(0u);  // use built-in shader
         sdvg_EnableBlending();
         SetupPaintPatternDecalAlpha();
         sdvg_SetFillColor4f(0.2f, 0.25f, 0.5f, 0.1f);
         sdvg_SetStrokeColor4f(0.5f, 0.55f, 0.75f, 1.0f);
         DrawPaintBackground();
         SetupRotateMVP();
         sdvg_SetFillColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
         sdvg_SetStrokeColor4f(0.2f, 0.25f, 0.5f, 1.0f);
         sdvg_SetStrokeWidth(stroke_w * 4.0f);
         sdvg_DrawEllipseStrokeAA(centerX, centerY,
                                  sizeX * size_sclx, sizeY * size_scly
                                  );
         break;

      case RENDER_ROUNDRECT_STROKE_AA_LINEAR: // 141
         sdvg_BindShader(0u);  // use built-in shader
         sdvg_EnableBlending();
         SetupPaintLinear();
         sdvg_SetFillColor4f(0.5f, 0.5f, 0.5f, 1.0f);
         DrawPaintBackground();
         SetupRotateMVP();
         sdvg_SetColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
         sdvg_SetStrokeWidth(stroke_w * 4.0f);
         sdvg_DrawRoundRectStrokeAA(centerX, centerY,
                                    sizeX * size_sclx, sizeY * size_scly,
                                    cornerX * radius_sclx, cornerY * radius_scly
                                    );
         break;

      case RENDER_ROUNDRECT_STROKE_AA_RADIAL: // 142
         sdvg_BindShader(0u);  // use built-in shader
         sdvg_EnableBlending();
         SetupPaintRadial();
         sdvg_SetFillColor4f(0.5f, 0.5f, 0.5f, 1.0f);
         DrawPaintBackground();
         SetupRotateMVP();
         sdvg_SetColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
         sdvg_SetStrokeWidth(stroke_w * 4.0f);
         sdvg_DrawRoundRectStrokeAA(centerX, centerY,
                                    sizeX * size_sclx, sizeY * size_scly,
                                    cornerX * radius_sclx, cornerY * radius_scly
                                    );
         break;

      case RENDER_ROUNDRECT_STROKE_AA_CONIC: // 143
         sdvg_BindShader(0u);  // use built-in shader
         sdvg_EnableBlending();
         SetupPaintConic();
         sdvg_SetFillColor4f(0.5f, 0.5f, 0.5f, 1.0f);
         DrawPaintBackground();
         SetupRotateMVP();
         sdvg_SetColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
         sdvg_SetStrokeWidth(stroke_w * 4.0f);
         sdvg_DrawRoundRectStrokeAA(centerX, centerY,
                                    sizeX * size_sclx, sizeY * size_scly,
                                    cornerX * radius_sclx, cornerY * radius_scly
                                    );
         break;

      case RENDER_ROUNDRECT_STROKE_AA_PATTERN: // 144
         sdvg_BindShader(0u);  // use built-in shader
         sdvg_EnableBlending();
         SetupPaintPattern();
         sdvg_SetFillColor4f(0.5f, 0.5f, 0.5f, 1.0f);
         DrawPaintBackground();
         SetupRotateMVP();
         sdvg_SetColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
         sdvg_SetStrokeWidth(stroke_w * 4.0f);
         sdvg_DrawRoundRectStrokeAA(centerX, centerY,
                                    sizeX * size_sclx, sizeY * size_scly,
                                    cornerX * radius_sclx, cornerY * radius_scly
                                    );
         break;

      case RENDER_ROUNDRECT_STROKE_AA_PATTERN_ALPHA: // 145
         sdvg_BindShader(0u);  // use built-in shader
         sdvg_EnableBlending();
         SetupPaintPatternAlpha();
         sdvg_SetColor4f(1.0f, 1.0f, 1.0f, 0.1f);
         DrawPaintBackground();
         SetupRotateMVP();
         sdvg_SetColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
         sdvg_SetStrokeWidth(stroke_w * 4.0f);
         sdvg_DrawRoundRectStrokeAA(centerX, centerY,
                                    sizeX * size_sclx, sizeY * size_scly,
                                    cornerX * radius_sclx, cornerY * radius_scly
                                    );
         break;

      case RENDER_ROUNDRECT_STROKE_AA_PATTERN_DECAL: // 146
         sdvg_BindShader(0u);  // use built-in shader
         sdvg_EnableBlending();
         SetupPaintPatternDecal();
         sdvg_SetColor4f(1.0f, 1.0f, 1.0f, 1.0f);
         DrawPaintBackground();
         SetupRotateMVP();
         sdvg_SetFillColor4f(0.2f, 0.2f, 0.5f, fill_alpha);
         sdvg_SetStrokeColor4f(0.5f, 0.5f, 0.5f, 1.0f);
         sdvg_SetStrokeWidth(stroke_w * 4.0f);
         sdvg_DrawRoundRectStrokeAA(centerX, centerY,
                                    sizeX * size_sclx, sizeY * size_scly,
                                    cornerX * radius_sclx, cornerY * radius_scly
                                    );
         break;

      case RENDER_ROUNDRECT_STROKE_AA_PATTERN_DECAL_ALPHA: // 147
         sdvg_BindShader(0u);  // use built-in shader
         sdvg_EnableBlending();
         SetupPaintPatternDecalAlpha();
         sdvg_SetFillColor4f(0.2f, 0.25f, 0.5f, 0.3f);
         sdvg_SetStrokeColor4f(0.5f, 0.55f, 0.75f, 1.0f);
         DrawPaintBackground();
         SetupRotateMVP();
         sdvg_SetFillColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
         sdvg_SetStrokeColor4f(0.2f, 0.25f, 0.5f, 1.0f);
         sdvg_SetStrokeWidth(stroke_w * 4.0f);
         sdvg_DrawRoundRectStrokeAA(centerX, centerY,
                                    sizeX * size_sclx, sizeY * size_scly,
                                    cornerX * radius_sclx, cornerY * radius_scly
                                    );
         break;

      case RENDER_BEGIN_LINE_STRIP_PATTERN: // 148
         TestBeginLineStripPattern(YAC_FALSE/*bAA*/);
         break;

      case RENDER_BEGIN_LINE_STRIP_PATTERN_AA: // 149
         TestBeginLineStripPattern(YAC_TRUE/*bAA*/);
         break;

      case RENDER_BEGIN_LINE_STRIP_PATTERN_BEVEL: // 150
         TestBeginLineStripPatternBevel(YAC_FALSE/*bAA*/);
         break;

      case RENDER_BEGIN_LINE_STRIP_PATTERN_BEVEL_AA: // 151
         TestBeginLineStripPatternBevel(YAC_TRUE/*bAA*/);
         break;

      case RENDER_BEGIN_LINE_STRIP_PATTERN_DECAL: // 152
         TestBeginLineStripPatternDecal(YAC_FALSE/*bAA*/);
         break;

      case RENDER_BEGIN_LINE_STRIP_PATTERN_DECAL_AA: // 153
         TestBeginLineStripPatternDecal(YAC_TRUE/*bAA*/);
         break;

      case RENDER_BEGIN_LINE_STRIP_PATTERN_DECAL_BEVEL: // 154
         TestBeginLineStripPatternDecalBevel(YAC_FALSE/*bAA*/);
         break;

      case RENDER_BEGIN_LINE_STRIP_PATTERN_DECAL_BEVEL_AA: // 155
         TestBeginLineStripPatternDecalBevel(YAC_TRUE/*bAA*/);
         break;

      case RENDER_BEGIN_LINE_STRIP_PATTERN_DIAGONAL: // 156
         TestBeginLineStripPatternDiagonal(YAC_FALSE/*bAA*/);
         break;

      case RENDER_BEGIN_LINE_STRIP_PATTERN_DIAGONAL_AA: // 157
         TestBeginLineStripPatternDiagonal(YAC_TRUE/*bAA*/);
         break;

      case RENDER_BEGIN_LINE_STRIP_PATTERN_BEVEL_DIAGONAL: // 158
         TestBeginLineStripPatternBevelDiagonal(YAC_FALSE/*bAA*/);
         break;

      case RENDER_BEGIN_LINE_STRIP_PATTERN_BEVEL_DIAGONAL_AA: // 159
         TestBeginLineStripPatternBevelDiagonal(YAC_TRUE/*bAA*/);
         break;

      case RENDER_BEGIN_LINE_STRIP_PATTERN_DECAL_DIAGONAL: // 160
         TestBeginLineStripPatternDecalDiagonal(YAC_FALSE/*bAA*/);
         break;

      case RENDER_BEGIN_LINE_STRIP_PATTERN_DECAL_DIAGONAL_AA: // 161
         TestBeginLineStripPatternDecalDiagonal(YAC_TRUE/*bAA*/);
         break;

      case RENDER_BEGIN_LINE_STRIP_PATTERN_DECAL_BEVEL_DIAGONAL: // 162
         TestBeginLineStripPatternDecalBevelDiagonal(YAC_FALSE/*bAA*/);
         break;

      case RENDER_BEGIN_LINE_STRIP_PATTERN_DECAL_BEVEL_DIAGONAL_AA: // 163
         TestBeginLineStripPatternDecalBevelDiagonal(YAC_TRUE/*bAA*/);
         break;

      case RENDER_BEGIN_LINES_GOURAUD: // 164
         TestBeginLinesGouraud(YAC_FALSE/*bAA*/);
         break;

      case RENDER_BEGIN_LINES_GOURAUD_AA: // 165
         TestBeginLinesGouraud(YAC_TRUE/*bAA*/);
         break;

      case RENDER_BEGIN_POINTS_SQUARE_GOURAUD: // 166
         TestBeginPointsSquareGouraud(YAC_FALSE/*bAA*/);
         break;

      case RENDER_BEGIN_POINTS_SQUARE_GOURAUD_AA: // 167
         TestBeginPointsSquareGouraud(YAC_TRUE/*bAA*/);
         break;

      case RENDER_BEGIN_POINTS_ROUND_GOURAUD: // 168
         TestBeginPointsRoundGouraud(YAC_FALSE/*bAA*/);
         break;

      case RENDER_BEGIN_POINTS_ROUND_GOURAUD_AA: // 169
         TestBeginPointsRoundGouraud(YAC_TRUE/*bAA*/);
         break;

      case RENDER_BEGIN_LINES_PATTERN: // 170
         TestBeginLinesPattern(YAC_FALSE/*bAA*/);
         break;

      case RENDER_BEGIN_LINES_PATTERN_AA: // 171
         TestBeginLinesPattern(YAC_TRUE/*bAA*/);
         break;

      case RENDER_BEGIN_LINE_STRIP_MITER: // 172
         TestBeginLineStripFlatMiter(YAC_FALSE/*bAA*/);
         break;

      case RENDER_BEGIN_LINE_STRIP_MITER_AA: // 173
         TestBeginLineStripFlatMiter(YAC_TRUE/*bAA*/);
         break;

      case RENDER_LINES_RAND_AA_VBO: // 174
#ifdef SHADERVG_GL_VERTEX_ID
         if(1)
            TestLinesRandAAVBO();
         else
            TestBeginLinesRandAAVBO();
#else
         if(1)
            TestLinesRandAAVBO_GLES2();
         else
            TestBeginLinesRandAAVBO();
#endif // SHADERVG_GL_VERTEX_ID
         break;

      case RENDER_BEGIN_LINE_STRIP_MITER_CLOSED: // 175
         TestBeginLineStripFlatMiterClosed(YAC_FALSE/*bAA*/);
         break;

      case RENDER_BEGIN_LINE_STRIP_MITER_AA_CLOSED: // 176
         TestBeginLineStripFlatMiterClosed(YAC_TRUE/*bAA*/);
         break;

      case RENDER_LINES_RAND2_AA_VBO: // 177
#ifdef SHADERVG_GL_VERTEX_ID
         TestLinesRand2AAVBO();
#else
         TestLinesRand2AAVBO_GLES2();
#endif // SHADERVG_GL_VERTEX_ID
         break;

      case RENDER_LINE_STRIP_FLAT_BEVEL_32_PATTERN: // 178
         SetupPaintPatternGradientStatic();
         sdvg_SetStrokeWidth(stroke_w * 4.0f);
#ifdef SHADERVG_GL_VERTEX_ID
         TestLineStripFlatBevel32(YAC_FALSE/*bAA*/);
#else
         TestLineStripFlatBevel32_GLES2(YAC_FALSE/*bAA*/);
#endif // SHADERVG_GL_VERTEX_ID
         break;

      case RENDER_LINE_STRIP_FLAT_BEVEL_AA_32_PATTERN: // 179
         SetupPaintPatternGradientStatic();
         sdvg_SetStrokeWidth(stroke_w * 4.0f);
#ifdef SHADERVG_GL_VERTEX_ID
         TestLineStripFlatBevel32(YAC_TRUE/*bAA*/);
#else
         TestLineStripFlatBevel32_GLES2(YAC_TRUE/*bAA*/);
#endif // SHADERVG_GL_VERTEX_ID
         break;

      case RENDER_LINE_STRIP_FLAT_BEVEL_14_2_PATTERN: // 180
         SetupPaintPatternGradientStatic();
         sdvg_SetStrokeWidth(stroke_w * 4.0f);
#ifdef SHADERVG_GL_VERTEX_ID
         TestLineStripFlatBevel14_2(YAC_FALSE/*bAA*/);
#else
         TestLineStripFlatBevel14_2_GLES2(YAC_FALSE/*bAA*/);
#endif // SHADERVG_GL_VERTEX_ID
         break;

      case RENDER_LINE_STRIP_FLAT_BEVEL_AA_14_2_PATTERN: // 181
         SetupPaintPatternGradientStatic();
         sdvg_SetStrokeWidth(stroke_w * 4.0f);
#ifdef SHADERVG_GL_VERTEX_ID
         TestLineStripFlatBevel14_2(YAC_TRUE/*bAA*/);
#else
         TestLineStripFlatBevel14_2_GLES2(YAC_TRUE/*bAA*/);
#endif // SHADERVG_GL_VERTEX_ID
         break;

      case RENDER_BEGIN_LINE_STRIP_BEVEL_PATTERN: // 182
         SetupPaintPatternGradientStatic();
         sdvg_SetStrokeWidth(stroke_w * 4.0f);
         TestBeginLineStripFlatBevel(YAC_FALSE/*bAA*/);
         break;

      case RENDER_BEGIN_LINE_STRIP_BEVEL_AA_PATTERN: // 183
         SetupPaintPatternGradientStatic();
         sdvg_SetStrokeWidth(stroke_w * 4.0f);
         TestBeginLineStripFlatBevel(YAC_TRUE/*bAA*/);
         break;

      case RENDER_BEGIN_LINE_STRIP_BEVEL_PATTERN_CLOSED: // 184
         SetupPaintPatternGradientStaticDiagonal();
         sdvg_SetStrokeWidth(stroke_w * 8.0f);
         TestBeginLineStripBevelClosed(YAC_FALSE/*bAA*/);
         break;

      case RENDER_BEGIN_LINE_STRIP_BEVEL_AA_PATTERN_CLOSED: // 185
#if 0
         SetupPaintPatternStatic();
#else
         SetupPaintPatternGradientStaticDiagonal();
#endif
         sdvg_SetStrokeWidth(stroke_w * 8.0f);
         TestBeginLineStripBevelClosed(YAC_TRUE/*bAA*/);
         break;

      case RENDER_BEGIN_LINE_STRIP_BEVEL_PATTERN_ALPHA: // 186
         SetupPaintPatternAlpha();
         sdvg_SetStrokeWidth(stroke_w * 8.0f);
         sdvg_EnableStencilMask();
         TestBeginLineStripFlatBevel(YAC_FALSE/*bAA*/);
         sdvg_DisableStencilMask();
         break;

      case RENDER_BEGIN_LINE_STRIP_BEVEL_AA_PATTERN_ALPHA: // 187
         SetupPaintPatternAlpha();
         sdvg_SetStrokeWidth(stroke_w * 8.0f);
         sdvg_EnableStencilMask();
         TestBeginLineStripFlatBevel(YAC_TRUE/*bAA*/);
         sdvg_DisableStencilMask();
         break;

      case RENDER_BEGIN_LINE_STRIP_BEVEL_PATTERN_ALPHA_CLOSED: // 188
         SetupPaintPatternAlpha();
         sdvg_SetStrokeWidth(stroke_w * 16.0f);
         sdvg_EnableStencilMask();
         TestBeginLineStripBevelClosed(YAC_FALSE/*bAA*/);
         sdvg_DisableStencilMask();
         break;

      case RENDER_BEGIN_LINE_STRIP_BEVEL_AA_PATTERN_ALPHA_CLOSED: // 189
         SetupPaintPatternAlpha();
         sdvg_SetStrokeWidth(stroke_w * 16.0f);
         sdvg_EnableStencilMask();
         TestBeginLineStripBevelClosed(YAC_TRUE/*bAA*/);
         sdvg_DisableStencilMask();
         break;

      case RENDER_BEGIN_LINE_STRIP_BEVEL_PATTERN_DECAL: // 190
         SetupPaintPatternDecal();
         sdvg_SetStrokeWidth(stroke_w * 12.0f);
         sdvg_SetFillColor4f(0.2f, 0.2f, 0.5f, fill_alpha);
         sdvg_SetStrokeColor4f(0.75f, 1.0f, 1.0f, 1.0f);
         TestBeginLineStripFlatBevel(YAC_FALSE/*bAA*/);
         break;

      case RENDER_BEGIN_LINE_STRIP_BEVEL_AA_PATTERN_DECAL: // 191
         SetupPaintPatternDecal();
         sdvg_SetStrokeWidth(stroke_w * 12.0f);
         sdvg_SetFillColor4f(0.2f, 0.2f, 0.5f, fill_alpha);
         sdvg_SetStrokeColor4f(0.75f, 1.0f, 1.0f, 1.0f);
         TestBeginLineStripFlatBevel(YAC_TRUE/*bAA*/);
         break;

      case RENDER_BEGIN_LINE_STRIP_BEVEL_PATTERN_DECAL_CLOSED: // 192
         SetupPaintPatternDecal();
         sdvg_SetStrokeWidth(stroke_w * 16.0f);
         sdvg_SetFillColor4f(0.2f, 0.2f, 0.5f, fill_alpha);
         sdvg_SetStrokeColor4f(0.75f, 1.0f, 1.0f, 1.0f);
         TestBeginLineStripBevelClosed(YAC_FALSE/*bAA*/);
         break;

      case RENDER_BEGIN_LINE_STRIP_BEVEL_AA_PATTERN_DECAL_CLOSED: // 193
         SetupPaintPatternDecal();
         sdvg_SetStrokeWidth(stroke_w * 16.0f);
         sdvg_SetFillColor4f(0.2f, 0.2f, 0.5f, fill_alpha);
         sdvg_SetStrokeColor4f(0.75f, 1.0f, 1.0f, 1.0f);
         TestBeginLineStripBevelClosed(YAC_TRUE/*bAA*/);
         break;

      case RENDER_BEGIN_LINE_STRIP_BEVEL_LINEAR: // 194
         SetupPaintLinear();
         sdvg_SetStrokeWidth(stroke_w * 8.0f);
         TestBeginLineStripFlatBevel(YAC_FALSE/*bAA*/);
         break;

      case RENDER_BEGIN_LINE_STRIP_BEVEL_AA_LINEAR: // 195
         SetupPaintLinear();
         sdvg_SetStrokeWidth(stroke_w * 8.0f);
         TestBeginLineStripFlatBevel(YAC_TRUE/*bAA*/);
         break;

      case RENDER_BEGIN_LINE_STRIP_BEVEL_RADIAL: // 196
         SetupPaintRadial();
         sdvg_SetStrokeWidth(stroke_w * 8.0f);
         TestBeginLineStripFlatBevel(YAC_FALSE/*bAA*/);
         break;

      case RENDER_BEGIN_LINE_STRIP_BEVEL_AA_RADIAL: // 197
         SetupPaintRadial();
         sdvg_SetStrokeWidth(stroke_w * 8.0f);
         TestBeginLineStripFlatBevel(YAC_TRUE/*bAA*/);
         break;

      case RENDER_BEGIN_LINE_STRIP_BEVEL_CONIC_CLOSED: // 198
         SetupPaintConic();
         sdvg_SetStrokeWidth(stroke_w * 16.0f);
         TestBeginLineStripBevelClosed(YAC_FALSE/*bAA*/);
         break;

      case RENDER_BEGIN_LINE_STRIP_BEVEL_AA_CONIC_CLOSED: // 199
         SetupPaintConic();
         sdvg_SetStrokeWidth(stroke_w * 16.0f);
         TestBeginLineStripBevelClosed(YAC_TRUE/*bAA*/);
         break;

      case RENDER_BEGIN_POLYGON_EVENODD: // 200
         TestBeginPolygonComplex(YAC_FALSE/*bNonZero*/);
         break;

      case RENDER_BEGIN_POLYGON_NONZERO: // 201
         TestBeginPolygonComplex(YAC_TRUE/*bNonZero*/);
         break;

      case RENDER_BEGIN_POLYGON_EVENODD_RADIAL: // 202
         SetupPaintRadialCenter();
         TestBeginPolygonComplex(YAC_FALSE/*bNonZero*/);
         break;

      case RENDER_BEGIN_POLYGON_NONZERO_RADIAL: // 203
         SetupPaintRadialCenter();
         TestBeginPolygonComplex(YAC_TRUE/*bNonZero*/);
         break;

      case RENDER_BEGIN_POINTS_ROUND_AA_LINEAR: // 204
         SetupPaintLinear();
         TestBeginPointsRoundSpiral(YAC_TRUE/*bAA*/);
         break;

      case RENDER_BEGIN_POINTS_ROUND_AA_RADIAL: // 205
         SetupPaintRadial();
         TestBeginPointsRoundSpiral(YAC_TRUE/*bAA*/);
         break;

      case RENDER_BEGIN_POINTS_ROUND_AA_CONIC: // 206
         SetupPaintConic();
         TestBeginPointsRoundSpiral(YAC_TRUE/*bAA*/);
         break;

      case RENDER_BEGIN_POINTS_ROUND_AA_PATTERN: // 207
         SetupPaintPattern();
         TestBeginPointsRoundSpiral(YAC_TRUE/*bAA*/);
         break;

      case RENDER_BEGIN_POINTS_ROUND_AA_PATTERN_ALPHA: // 208
         SetupPaintPatternAlpha();
         TestBeginPointsRoundSpiral(YAC_TRUE/*bAA*/);
         break;

      case RENDER_BEGIN_POINTS_ROUND_AA_PATTERN_DECAL: // 209
         SetupPaintPatternDecal();
         sdvg_SetColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
         TestBeginPointsRoundSpiral(YAC_TRUE/*bAA*/);
         break;

      case RENDER_BEGIN_POINTS_ROUND_AA_PATTERN_DECAL_ALPHA: // 210
         SetupPaintPatternDecalAlpha();
         sdvg_SetFillColorARGB(0x1c3976u | (((sUI)(fill_alpha*255))<<24));
         sdvg_SetStrokeColorARGB(0xffffffu | (((sUI)(fill_alpha*255))<<24));
         TestBeginPointsRoundSpiral(YAC_TRUE/*bAA*/);
         break;

      case RENDER_BEGIN_LINE_STRIP_PATTERN_MITER: // 211
         TestBeginLineStripPatternMiter(YAC_FALSE/*bAA*/);
         break;

      case RENDER_BEGIN_LINE_STRIP_PATTERN_MITER_AA: // 212
         TestBeginLineStripPatternMiter(YAC_TRUE/*bAA*/);
         break;

      case RENDER_BEGIN_LINE_STRIP_PATTERN_DECAL_MITER: // 213
         TestBeginLineStripPatternDecalMiter(YAC_FALSE/*bAA*/);
         break;

      case RENDER_BEGIN_LINE_STRIP_PATTERN_DECAL_MITER_AA: // 214
         TestBeginLineStripPatternDecalMiter(YAC_TRUE/*bAA*/);
         break;

      case RENDER_BEGIN_LINE_STRIP_PATTERN_MITER_DIAGONAL: // 215
         TestBeginLineStripPatternMiterDiagonal(YAC_FALSE/*bAA*/);
         break;

      case RENDER_BEGIN_LINE_STRIP_PATTERN_MITER_DIAGONAL_AA: // 216
         TestBeginLineStripPatternMiterDiagonal(YAC_TRUE/*bAA*/);
         break;

      case RENDER_BEGIN_LINE_STRIP_PATTERN_DECAL_MITER_DIAGONAL: // 217
         TestBeginLineStripPatternDecalMiterDiagonal(YAC_FALSE/*bAA*/);
         break;

      case RENDER_BEGIN_LINE_STRIP_PATTERN_DECAL_MITER_DIAGONAL_AA: // 218
         TestBeginLineStripPatternDecalMiterDiagonal(YAC_TRUE/*bAA*/);
         break;

      case RENDER_BEGIN_LINE_STRIP_MITER_PATTERN: // 219
         SetupPaintPatternGradientStatic();
         sdvg_SetStrokeWidth(stroke_w * 4.0f);
         TestBeginLineStripFlatMiter(YAC_FALSE/*bAA*/);
         break;

      case RENDER_BEGIN_LINE_STRIP_MITER_AA_PATTERN: // 220
         SetupPaintPatternGradientStatic();
         sdvg_SetStrokeWidth(stroke_w * 4.0f);
         TestBeginLineStripFlatMiter(YAC_TRUE/*bAA*/);
         break;

      case RENDER_BEGIN_LINE_STRIP_MITER_PATTERN_CLOSED: // 221
         SetupPaintPatternGradientStaticDiagonal();
         sdvg_SetStrokeWidth(stroke_w * 8.0f);
         TestBeginLineStripFlatMiterClosed(YAC_FALSE/*bAA*/);
         break;

      case RENDER_BEGIN_LINE_STRIP_MITER_AA_PATTERN_CLOSED: // 222
#if 0
         SetupPaintPatternStatic();
#else
         SetupPaintPatternGradientStaticDiagonal();
#endif
         sdvg_SetStrokeWidth(stroke_w * 8.0f);
         TestBeginLineStripFlatMiterClosed(YAC_TRUE/*bAA*/);
         break;

      case RENDER_BEGIN_LINE_STRIP_MITER_PATTERN_ALPHA: // 223
         SetupPaintPatternAlpha();
         sdvg_SetStrokeWidth(stroke_w * 8.0f);
         sdvg_EnableStencilMask();
         TestBeginLineStripFlatMiter(YAC_FALSE/*bAA*/);
         sdvg_DisableStencilMask();
         break;

      case RENDER_BEGIN_LINE_STRIP_MITER_AA_PATTERN_ALPHA: // 224
         SetupPaintPatternAlpha();
         sdvg_SetStrokeWidth(stroke_w * 8.0f);
         sdvg_EnableStencilMask();
         TestBeginLineStripFlatMiter(YAC_TRUE/*bAA*/);
         sdvg_DisableStencilMask();
         break;

      case RENDER_BEGIN_LINE_STRIP_MITER_PATTERN_ALPHA_CLOSED: // 225
         SetupPaintPatternAlpha();
         sdvg_SetStrokeWidth(stroke_w * 16.0f);
         sdvg_EnableStencilMask();
         TestBeginLineStripFlatMiterClosed(YAC_FALSE/*bAA*/);
         sdvg_DisableStencilMask();
         break;

      case RENDER_BEGIN_LINE_STRIP_MITER_AA_PATTERN_ALPHA_CLOSED: // 226
         SetupPaintPatternAlpha();
         sdvg_SetStrokeWidth(stroke_w * 16.0f);
         sdvg_EnableStencilMask();
         TestBeginLineStripFlatMiterClosed(YAC_TRUE/*bAA*/);
         sdvg_DisableStencilMask();
         break;

      case RENDER_BEGIN_LINE_STRIP_MITER_PATTERN_DECAL: // 227
         SetupPaintPatternDecal();
         sdvg_SetStrokeWidth(stroke_w * 12.0f);
         sdvg_SetFillColor4f(0.2f, 0.2f, 0.5f, fill_alpha);
         sdvg_SetStrokeColor4f(0.75f, 1.0f, 1.0f, 1.0f);
         TestBeginLineStripFlatMiter(YAC_FALSE/*bAA*/);
         break;

      case RENDER_BEGIN_LINE_STRIP_MITER_AA_PATTERN_DECAL: // 228
         SetupPaintPatternDecal();
         sdvg_SetStrokeWidth(stroke_w * 12.0f);
         sdvg_SetFillColor4f(0.2f, 0.2f, 0.5f, fill_alpha);
         sdvg_SetStrokeColor4f(0.75f, 1.0f, 1.0f, 1.0f);
         TestBeginLineStripFlatMiter(YAC_TRUE/*bAA*/);
         break;

      case RENDER_BEGIN_LINE_STRIP_MITER_PATTERN_DECAL_CLOSED: // 229
         SetupPaintPatternDecal();
         sdvg_SetStrokeWidth(stroke_w * 16.0f);
         sdvg_SetFillColor4f(0.2f, 0.2f, 0.5f, fill_alpha);
         sdvg_SetStrokeColor4f(0.75f, 1.0f, 1.0f, 1.0f);
         TestBeginLineStripFlatMiterClosed(YAC_FALSE/*bAA*/);
         break;

      case RENDER_BEGIN_LINE_STRIP_MITER_AA_PATTERN_DECAL_CLOSED: // 230
         SetupPaintPatternDecal();
         sdvg_SetStrokeWidth(stroke_w * 16.0f);
         sdvg_SetFillColor4f(0.2f, 0.2f, 0.5f, fill_alpha);
         sdvg_SetStrokeColor4f(0.75f, 1.0f, 1.0f, 1.0f);
         TestBeginLineStripFlatMiterClosed(YAC_TRUE/*bAA*/);
         break;

      case RENDER_BEGIN_LINE_STRIP_MITER_LINEAR: // 231
         SetupPaintLinear();
         sdvg_SetStrokeWidth(stroke_w * 8.0f);
         TestBeginLineStripFlatMiter(YAC_FALSE/*bAA*/);
         break;

      case RENDER_BEGIN_LINE_STRIP_MITER_AA_LINEAR: // 232
         SetupPaintLinear();
         sdvg_SetStrokeWidth(stroke_w * 8.0f);
         TestBeginLineStripFlatMiter(YAC_TRUE/*bAA*/);
         break;

      case RENDER_BEGIN_LINE_STRIP_MITER_RADIAL: // 233
         SetupPaintRadial();
         sdvg_SetStrokeWidth(stroke_w * 8.0f);
         TestBeginLineStripFlatMiter(YAC_FALSE/*bAA*/);
         break;

      case RENDER_BEGIN_LINE_STRIP_MITER_AA_RADIAL: // 234
         SetupPaintRadial();
         sdvg_SetStrokeWidth(stroke_w * 8.0f);
         TestBeginLineStripFlatMiter(YAC_TRUE/*bAA*/);
         break;

      case RENDER_BEGIN_LINE_STRIP_MITER_CONIC_CLOSED: // 235
         SetupPaintConic();
         sdvg_SetStrokeWidth(stroke_w * 16.0f);
         TestBeginLineStripFlatMiterClosed(YAC_FALSE/*bAA*/);
         break;

      case RENDER_BEGIN_LINE_STRIP_MITER_AA_CONIC_CLOSED: // 236
         SetupPaintConic();
         sdvg_SetStrokeWidth(stroke_w * 16.0f);
         TestBeginLineStripFlatMiterClosed(YAC_TRUE/*bAA*/);
         break;

      case RENDER_BEGIN_LINE_STRIP_PATTERN_BEVEL_VBO: // 237
         TestBeginLineStripPatternBevelVBO();
         break;
   }
}

// ---------------------------------------------------------------------------- hal_on_draw
void hal_on_draw(void) {

   sU32 ticks = hal_get_ticks();
   // Dprintf("xxx ticks=%u last_ticks=%u\n", ticks, last_ticks);
   sF32 dt;
   if(0u != last_ticks)
      dt = (ticks - last_ticks) / (1000.0f / 60.0f);
   else
      dt = 1.0f;
   last_ticks = ticks;
   // Dprintf("xxx hal_on_draw dt=%f\n", dt);

   sUI numIter = 1u;

   if(b_benchmark)
   {
      if(BENCHMARK_NUM_FRAMES_BASELINE == benchmark_frames_left)
      {
         benchmark_ms_start = (float)hal_get_ticks();
      }

      if(0.0f == benchmark_ms_avg_baseline)
      {
         render_mode = -1;
      }
      else
      {
         numIter = BENCHMARK_NUM_ITERATIONS_PER_FRAME;
      }
   }
   else if(auto_exit_frames > 0)
   {
      numIter = auto_exit_num_iter;
   }

   // Dprintf("[trc] b_benchmark=%d auto_exit_frames=%u numIter=%u\n", b_benchmark, auto_exit_frames, numIter);

   const sBool bBenchmark = (b_benchmark || auto_exit_frames > 0u);
   numIter = (0u == total_num_iterations && bBenchmark) ? (numIter + 1u) : numIter;

   for(sUI iter = 0u; iter < numIter; iter++)
   {
      // Dprintf("xxx sdvg_SetFramebufferSize: (%u,%u)\n", display_width, display_height);
      sdvg_SetFramebufferSize(display_width, display_height);
      sdvg_BeginFrame();

      sdvg_SetEnableAA(b_aa);
      sdvg_SetAARange(b_aa ? aa_range : 0.01f);
      sdvg_SetAAExp(aa_exp);
      sdvg_SetStrokeWidth(stroke_w);
      sdvg_SetFillColor4f(0.1f, 0.4f, 0.25f, fill_alpha);
      sdvg_SetStrokeColor4f(1.0f, 1.0f, 1.0f, fill_alpha);
      sdvg_SetGlobalAlpha(1.0f);
      sdvg_SetDecalAlpha(1.0f);
      sdvg_PaintSolid();

      if(0u == iter)
      {
         sdvg_Clear4f(0.1f, 0.15f, 0.3f, 1.0f);
         // sdvg_ClearARGB(0xff000064u);
      }
      sdvg_ClearDepth(1.0f);
      sdvg_ClearStencil(0);

      DrawTest();

      sdvg_EndFrame();

      if(render_mode >= 0)
      {
         if(0u == total_num_iterations++ && bBenchmark)
         {
            ticks_start = hal_get_ticks();
            benchmark_ms_start = (float)ticks_start;
         }
      }
   } // loop numIter

   if(0)
   {
      sUI t = hal_get_ticks();
      for(;;)
      {
         if((hal_get_ticks() - t) >= 900)
            break;
      }
   }

   sF32 spd = b_anim ? b_slomo ? 0.1f : 1.0f : 0.0f;
   if(b_benchmark)
      spd = 0.0f;

   if(b_anim_xy)
   {
      ang_x += dt * spd * 0.03f;
      ang_y += dt * spd * 0.02634f;
      if(ang_x >= 16*sM_2PIf)
         ang_x -= 16*sM_2PIf;
      if(ang_y >= 16*sM_2PIf)
         ang_y -= 16*sM_2PIf;
   }

   if(b_anim_whc)
   {
      ang_w += dt * spd * 0.0054112634f;
      ang_h += dt * spd * 0.0031312634f;
      ang_c += dt * spd * 0.0014132354f;
      if(ang_w >= 2*sM_2PIf)
         ang_w -= 2*sM_2PIf;
      if(ang_h >= 2*sM_2PIf)
         ang_h -= 2*sM_2PIf;
      if(ang_c >= sM_2PIf)
         ang_c -= sM_2PIf;
   }

   if(b_benchmark)
   {
      // Dprintf("xxx benchmark_frames_left=%u render_mode=%d\n", benchmark_frames_left, render_mode);
      if(0 == --benchmark_frames_left)
      {
         glFinish();
         sF32 deltaMS;
         if(0.0f == benchmark_ms_avg_baseline)
         {
            deltaMS = (hal_get_ticks() - benchmark_ms_start);
            benchmark_ms_avg = deltaMS / ((sF32)BENCHMARK_NUM_FRAMES_BASELINE * numIter);
            benchmark_ms_avg_baseline = benchmark_ms_avg;
            SelectRenderMode(benchmark_start_render_mode);
            Dprintf("[...] benchmark: deltaMS=%f benchmark_ms_avg_baseline=%f (%d fps)\n", deltaMS, benchmark_ms_avg_baseline, (sSI)(1000.0/benchmark_ms_avg_baseline));
         }
         else
         {
            deltaMS = (hal_get_ticks() - benchmark_ms_start);
            benchmark_ms_avg = deltaMS / ((sF32)(total_num_iterations - 1u));
            // benchmark_ms_avg -= benchmark_ms_avg_baseline;
            Dprintf("[...] benchmark: render mode %d \"%s\" deltaMS=%f ms_avg=%f (%d fps)\n", render_mode, mode_names[render_mode], deltaMS, (((sSI)(100*benchmark_ms_avg))*0.01f), (sSI)(1000.0f/benchmark_ms_avg));
            SelectRenderMode(render_mode + 1);
            if(render_mode >= NUM_RENDER_MODES)
               hal_window_quit();
         }
         benchmark_ms_start = (sF32)hal_get_ticks();
         benchmark_frames_left = BENCHMARK_NUM_FRAMES;
      }
   }

   if(0u == auto_exit_frames)
   {
#ifdef SHADERVG_NO_DISPLAY
      glFlush();
#else
      hal_window_swap();
#endif // SHADERVG_NO_DISPLAY
   }
   else if(0 == num_frames_rendered)
   {
      hal_window_swap();
   }

   num_frames_rendered++;
   total_num_frames_rendered++;

   if(!b_benchmark && 0u == (total_num_frames_rendered & 127u))
   {
      sUI tDelta = hal_get_ticks() - ticks_start;
      if(tDelta > 0u)
      {
         sF32 fps = (sF32)((1000.0 * (total_num_iterations - 1u)) / tDelta);
         Dprintf("[...] FPS=%f\n", fps);
      }
   }

   if(auto_exit_frames > 0u && auto_exit_frames == num_frames_rendered)
   {
      glFinish();
      sU32 tDelta = hal_get_ticks() - ticks_start;
      sF32 fps = (sF32)((1000.0 * (total_num_iterations - 1u)) / tDelta);
      Dprintf("[...] auto_exit after %u frames (%u iteration(s)) / %u millisec => %3.2f fps\n", num_frames_rendered, total_num_iterations - 1u, tDelta, ((sSI)(fps*100))/100.0f);
      hal_window_quit();
   }

   if(auto_cycle_num_frames > 0u)
   {
      if(0u == (num_frames_rendered % auto_cycle_num_frames))
      {
         SelectRenderMode(sWRAP(render_mode + 1, 0, NUM_RENDER_MODES));
      }
   }

}

// ---------------------------------------------------------------------------- CalcLinePatternTex
static void CalcLinePatternTex(sU8 *_tex, sUI _patLen, sUI _pattern) {
   for(sUI x = 0u; x < 112u; x++)
      _tex[x] = (_pattern & (1u << (x % _patLen))) ? 255u : 0u;
}

// ---------------------------------------------------------------------------- UpdateLinePatternTex
static void UpdateLinePatternTex(void) {
   CalcLinePatternTex(tex_line_pattern_alpha_data,
                      line_patterns[(sUI)(line_pattern_idx*2+0)],
                      line_patterns[(sUI)(line_pattern_idx*2+1)]
                      );
   sdvg_BindTexture2D(tex_line_pattern_alpha_id, YAC_FALSE/*bRepeat*/, YAC_TRUE/*bFilter*/);
   sdvg_UpdateTexture2D(SDVG_TEXFMT_ALPHA8, 112u, 1u, tex_line_pattern_alpha_data, 112u);
   sdvg_UnbindTexture2D();
}

// ---------------------------------------------------------------------------- CalcDiagonalLinePatternTex
static void CalcDiagonalLinePatternTex(sU8 *_tex, sUI _patLen, sUI _pattern) {
   sUI k = 0u;
   for(sUI y = 0u; y < 16u; y++)
   {
      for(sUI x = 0u; x < 16u; x++)
      {
         sUI patBit = (x + y) & 15u;
         _tex[k++] = (_pattern & (1u << patBit)) ? 255u : 0u;
      }
   }
}

// ---------------------------------------------------------------------------- UpdateDiagonalLinePatternTex
static void UpdateDiagonalLinePatternTex(void) {
   CalcDiagonalLinePatternTex(tex_diagonal_line_pattern_alpha_data,
                              diagonal_line_patterns[(sUI)(diagonal_line_pattern_idx*3+0)],
                              diagonal_line_patterns[(sUI)(diagonal_line_pattern_idx*3+2)]
                              );
   sdvg_BindTexture2D(tex_diagonal_line_pattern_alpha_id, YAC_FALSE/*bRepeat*/, YAC_TRUE/*bFilter*/);
   sdvg_UpdateTexture2D(SDVG_TEXFMT_ALPHA8, 16u, 16u, tex_diagonal_line_pattern_alpha_data, 256u);
   sdvg_UnbindTexture2D();
}

// ---------------------------------------------------------------------------- ResetParams
static void ResetParams(void) {
   aa_range    = 1.5f;
   aa_exp      = 1.0f;
   stroke_w    = 4.0f;
   fill_alpha  = 1.0f;
   decal_alpha = 1.0f;
   radius_sclx = 1.0f;
   radius_scly = 1.0f;
   ang_x       = 0.0f;
   ang_y       = 0.0f;
   ang_w       = 0.0f;
   ang_h       = 0.0f;
   ang_c       = 0.0f;
   Dprintf("[...] reset\n");

   line_pattern_idx = 0;
   UpdateLinePatternTex();

   diagonal_line_pattern_idx = 0;
   UpdateDiagonalLinePatternTex();
}

// ---------------------------------------------------------------------------- RandAngles
void RandAngles(void) {
   radius_sclx = loc_randf_sys(0.75f) + 0.25f;
   radius_scly = loc_randf_sys(0.75f) + 0.25f;
   ang_x       = loc_randf_sys(16.0f * sM_2PIf);
   ang_y       = loc_randf_sys(16.0f * sM_2PIf);
   ang_w       = loc_randf_sys(2.0f * sM_2PIf);
   ang_h       = loc_randf_sys(2.0f * sM_2PIf);
   ang_c       = loc_randf_sys(sM_2PIf);
   Dprintfvv("[...] RandAngles: render_mode=%u/%u  benchmark_frames_left=%u\nradius_sclx = %f;\nradius_scly = %f;\nang_x = %f;\nang_y = %f;\nang_w = %f;\nang_h = %f;\nang_c = %f;\n\n\n", render_mode, NUM_RENDER_MODES-1, benchmark_frames_left, radius_sclx, radius_scly, ang_x, ang_y, ang_w, ang_h, ang_c);
}

// ---------------------------------------------------------------------------- hal_on_key_down
void hal_on_key_down(sU32 _code, sU32 _mod) {
   if('v' != _code)
      auto_cycle_num_frames = 0u;

   // Dprintf("xxx hal_on_key_down: code=0x%08x  mod=0x%08x\n", _code, _mod);
   switch(_code)
   {
      case VKEY_ESCAPE:
         Dprintf("[dbg] ESCAPE, exiting..\n");
         hal_window_quit();
         break;

      case VKEY_SPACE:
         if(_mod)
         {
            b_slomo = !b_slomo;
            Dprintf("[...] b_slomo is %d\n", b_slomo);
         }
         else
         {
            b_anim = !b_anim;
            Dprintf("[...] b_anim is %d\n", b_anim);
         }
         break;

      case VKEY_RETURN:
         ResetParams();
         break;

      case VKEY_TAB:
         if(_mod)
         {
            b_anim_whc = !b_anim_whc;
            Dprintf("[...] b_anim_whc is %d\n", b_anim_whc);
         }
         else
         {
            b_anim_xy = !b_anim_xy;
            Dprintf("[...] b_anim_xy is %d\n", b_anim_xy);
         }
         break;

      case VKEY_UP:
         SelectRenderMode(sWRAP(render_mode + 1, 0, NUM_RENDER_MODES));
         num_frames_rendered = 0u;
         total_num_frames_rendered = 0u;
         ticks_start = hal_get_ticks();
         break;

      case VKEY_DOWN:
         SelectRenderMode(sWRAP(render_mode - 1, 0, NUM_RENDER_MODES));
         num_frames_rendered = 0u;
         total_num_frames_rendered = 0u;
         ticks_start = hal_get_ticks();
         break;

      case VKEY_RIGHT:
         stroke_w = sMIN(stroke_w + 0.125f, 16.0f);
         Dprintf("[...] stroke_w is %f\n", stroke_w);
         break;

      case VKEY_LEFT:
         stroke_w = sMAX(stroke_w - 0.125f, 0.125f);
         Dprintf("[...] stroke_w is %f\n", stroke_w);
         break;

      case '5':
         sdvg_SetEnableDrawInner(!sdvg_GetEnableDrawInner());
         Dprintf("[...] enableDrawInner is %d\n", sdvg_GetEnableDrawInner());
         break;

      case '6':
         sdvg_SetEnableDrawBorder(!sdvg_GetEnableDrawBorder());
         Dprintf("[...] enableDrawBorder is %d\n", sdvg_GetEnableDrawBorder());
         break;

      case 'a':
         b_aa = !b_aa;
         Dprintf("[...] b_aa is %d\n", b_aa);
         break;

      case 'd':
         sdvg_SetEnableDebug(!sdvg_GetEnableDebug());
         Dprintf("[...] sdvg_SetEnableDebug(%d)\n", sdvg_GetEnableDebug());
         break;

      case 'l':
         if(_mod)
         {
            b_sym_size = !b_sym_size;
            Dprintf("[...] b_sym_size is %d\n", b_sym_size);
         }
         else
         {
            b_sym_radius = !b_sym_radius;
            Dprintf("[...] b_sym_radius is %d\n", b_sym_radius);
         }
         break;

      case 'r':
         if(_mod)
         {
            decal_alpha = sMAX(decal_alpha - 0.0625f, 0.0f);
            Dprintf("[...] decal_alpha is %f\n", decal_alpha);
         }
         else
         {
            fill_alpha = sMAX(fill_alpha - 0.0625f, 0.0f);
            Dprintf("[...] fill_alpha is %f\n", fill_alpha);
         }
         break;

      case 's':
         if(_mod)
         {
            diagonal_line_pattern_idx--;
            if(diagonal_line_pattern_idx < 0)
               diagonal_line_pattern_idx += sizeof(diagonal_line_patterns) / (sizeof(sUI) * 3u);
         }
         else
         {
            diagonal_line_pattern_idx++;
            if(diagonal_line_pattern_idx >= sizeof(diagonal_line_patterns) / (sizeof(sUI) * 3u))
               diagonal_line_pattern_idx = 0u;
         }
         UpdateDiagonalLinePatternTex();
         Dprintf("[...] diagonal_line_pattern_idx is %u\n", diagonal_line_pattern_idx);
         break;

      case 't':
         if(_mod)
         {
            decal_alpha = sMIN(decal_alpha + 0.0625f, 1.0f);
            Dprintf("[...] decal_alpha is %f\n", decal_alpha);
         }
         else
         {
            fill_alpha = sMIN(fill_alpha + 0.0625f, 1.0f);
            Dprintf("[...] fill_alpha is %f\n", fill_alpha);
         }
         break;

      case 'u':
         if(_mod)
         {
            line_pattern_idx--;
            if(line_pattern_idx < 0)
               line_pattern_idx += sizeof(line_patterns) / (sizeof(sUI) * 2u);
         }
         else
         {
            line_pattern_idx++;
            if(line_pattern_idx >= sizeof(line_patterns) / (sizeof(sUI) * 2u))
               line_pattern_idx = 0u;
         }
         UpdateLinePatternTex();
         Dprintf("[...] line_pattern_idx is %u\n", line_pattern_idx);
         break;

      case 'v':
         b_vsync = !b_vsync;
         Dprintf("[...] b_vsync is %d\n", b_vsync);
         hal_set_swap_interval(b_vsync);
         break;
   }
}

// ---------------------------------------------------------------------------- loc_parse_rt_option_bool
#ifndef BAGL_FREERTOS
static void loc_parse_rt_option_bool(const char *_name, sBool *_ret) {
   char *envStr = getenv(_name);
   if(NULL != envStr)
   {
      switch(envStr[0]) {
         default:
            break;

         case 'n':
         case 'N':
         case '0':
            *_ret = 0;
            break;

         case 'y':
         case 'Y':
         case '1':
            *_ret = 1;
            break;
      }
      Dprintf("main: %s=%d\n", _name, *_ret);
   }
}

// ---------------------------------------------------------------------------- loc_parse_rt_options
static void loc_parse_rt_options(void) {
   loc_parse_rt_option_bool("SDVG_RAND_ANIM", &b_rand_anim);
}
#endif // BAGL_FREERTOS

// ---------------------------------------------------------------------------- main
int main(int argc, char**argv) {
   Dprintf("main: ENTER\n");

#ifndef BAGL_FREERTOS
   loc_parse_rt_options();
#endif // BAGL_FREERTOS

   if(argc >= 2)
   {
      int argIdx = 1;
      render_mode = atoi(argv[argIdx]);
      if(render_mode >= NUM_RENDER_MODES)
      {
         render_mode = 0;
      }
      else if(render_mode < 0)
      {
         b_benchmark = YAC_TRUE;
         b_vsync = YAC_FALSE;
         auto_cycle_num_frames = 0u;
      }

      if(++argIdx < argc)
      {
         if(!strcmp(argv[argIdx], "-"))
         {
            // benchmark mode with configurable start test nr
            //  e.g. $ test_shadervg 170 -
            b_benchmark = YAC_TRUE;
            b_vsync = YAC_FALSE;
            auto_cycle_num_frames = 0u;
            benchmark_start_render_mode = render_mode;
         }
         else
         {
            argIdx--;
         }

         if(++argIdx < argc)
         {
            auto_exit_frames = (sUI)atoi(argv[argIdx]);
            if(auto_exit_frames > 0u)
            {
               b_vsync = YAC_FALSE;
               auto_cycle_num_frames = 0u;
            }

            if(++argIdx < argc)
            {
               auto_exit_num_iter = (sUI)atoi(argv[argIdx]);
            }
         }
      }
   }

   if(hal_window_init(DISPLAY_WIDTH, DISPLAY_HEIGHT))
   {
      (void)hal_window_get_size(&display_width, &display_height);

      // Update window title
      SelectRenderMode(render_mode);

#ifdef USE_MINNIE_MIB_SETUP
      minnie_impl_init();
#endif // USE_MINNIE_MIB_SETUP

      b_glvertexid = sdvg_HaveGLVertexID();
      if(b_glvertexid)
      {
         // sdvg_SetScratchBufferSize(64*1024);  // TC183: 60253 fps
         sdvg_SetScratchBufferSize(256*1024);  // TC183: 73655 fps
         // sdvg_SetScratchBufferSize(4096*1024);  // TC183: 94132 fps
      }
      else
      {
         sdvg_SetScratchBufferSize(6*256*1024);
      }
#if 0
      sdvg_SetGLSLVersion(1/*b_glcore*//*bV3*/, YAC_FALSE/*bGLES*/, NULL/*sVersionStringOrNull*/);
#endif // 0
      if(!sdvg_Init(b_glcore))
      {
         Dprintf("[---] sdvg_Init() failed, exiting..\n");
         exit(20);
      }
      b_glcore = sdvg_GetEnableGLCore();
      sdvg_SetStrokeRadiusAAOffset(1.5f);

      Dprintf("[...] init OK, initializing textures..\n");

      sdvg_InitFont(&font,
                    mem_base_font_default_30, mem_size_font_default_30,
                    mem_base_font_default_30_tex, 1024, 101
                    );
      sdvg_InitFont(&font_zoom,
                    mem_base_font_default_256, mem_size_font_default_256,
                    mem_base_font_default_256_tex, 512, 584
                    );
      sdvg_InitFont(&font_zoom_sdf,
                    mem_base_font_default_256_sdf, mem_size_font_default_256_sdf,
                    mem_base_font_default_256_sdf_tex, 1024, 292
                    );

      Dprintf("[...] initializing shaders, textures and VBOs..\n");
      {
         sUI t = hal_get_ticks();
         if(!sdvg_OnOpen())
         {
            Dprintf("[---] sdvg_OnOpen() failed, exiting..\n");
            exit(20);
         }
         t = hal_get_ticks() - t;
         Dprintf("[...] sdvg_onOpen took %u ms\n", t);
      }

#ifdef SHADERVG_GL_VERTEX_ID
      if(!yac_buffer_alloc(&buf_vbo, 16384u))
#else
      if(!yac_buffer_alloc(&buf_vbo, 6u * 131072u))
#endif // SHADERVG_GL_VERTEX_ID
      {
         Dprintf("[---] failed to alloc buf_fbo (16384 bytes)\n");
         return 10;
      }
      buf_vbo_id = sdvg_CreateVBO(buf_vbo.size);

      tex_id = sdvg_CreateTexture2D(SDVG_TEXFMT_ARGB32, TEX_SX, TEX_SY,
                                    (const void*)mem_base_tex_escher_argb32,
                                    mem_size_tex_escher_argb32
                                    );

      tex_alpha_id = sdvg_CreateTexture2D(SDVG_TEXFMT_ALPHA8, TEX_SX, TEX_SY,
                                          (const void*)mem_base_tex_escher_alpha,
                                          mem_size_tex_escher_alpha
                                          );

      tex_pattern_1_alpha_id = sdvg_CreateTexture2D(SDVG_TEXFMT_ALPHA8, 256u, 256u,
                                                    (const void*)mem_base_tex_pattern_1_alpha,
                                                    mem_size_tex_pattern_1_alpha
                                                    );

      sdvg_GradientToTexture(tex_gradient, 256u,
                             gradient_colors, 5u,
                             gradient_starts, 5u,
                             YAC_TRUE/*bSmoothStep*/
                             );
      tex_gradient_id = sdvg_CreateTexture2D(SDVG_TEXFMT_ARGB32, 256u, 1u, (const void*)tex_gradient, 256*sizeof(sU32));

      CalcLinePatternTex(tex_line_pattern_alpha_data,
                         line_patterns[(sUI)(line_pattern_idx*2+0)],
                         line_patterns[(sUI)(line_pattern_idx*2+1)]
                         );
      tex_line_pattern_alpha_id =
         sdvg_CreateTexture2D(SDVG_TEXFMT_ALPHA8, 112u, 1u,
                              tex_line_pattern_alpha_data, 112u
                              );

      CalcDiagonalLinePatternTex(tex_diagonal_line_pattern_alpha_data,
                                 diagonal_line_patterns[(sUI)(diagonal_line_pattern_idx*3+0)],
                                 diagonal_line_patterns[(sUI)(diagonal_line_pattern_idx*3+2)]
                                 );
      tex_diagonal_line_pattern_alpha_id =
         sdvg_CreateTexture2D(SDVG_TEXFMT_ALPHA8, 16u, 16u,
                              tex_diagonal_line_pattern_alpha_data, 256u
                              );

      sdvg_FontOnOpen(&font);
      sdvg_FontOnOpen(&font_zoom);
      sdvg_FontOnOpen(&font_zoom_sdf);

      custom_shader_idx_1 = 0u;
      custom_shader_idx_2 = 0u;
      custom_shader_idx_3 = 0u;
      test_text_3_shader_idx = 0u;
      custom_vbo_id_3 = 0u;
      polygon_vbo_id = 0u;
      tc237_vbo_id = 0u;

      if(auto_exit_frames > 0u)
      {
         hal_set_swap_interval(0);
         b_anim = YAC_FALSE;
      }
      else
      {
         hal_set_swap_interval(b_benchmark ? 0 : b_vsync ? 1 : 0);
      }

      Dprintf("[...] entering event loop (b_vsync=%d b_benchmark=%d)\n", b_vsync, b_benchmark);

      ticks_start = hal_get_ticks();
      hal_window_loop();

#ifdef USE_MINNIE_MIB_SETUP
      minnie_impl_exit();
#endif // USE_MINNIE_MIB_SETUP

      hal_window_exit();

      yac_buffer_free(&buf_vbo);
   }

   Dprintf("main: LEAVE\n");

   return 0;
}
