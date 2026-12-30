/* ----
 * ---- file   : replay.c
 * ---- author : (c) 2026 Bastian Spiegel <bs@tkscript.de>
 * ---- legal  : Distributed under terms of the MIT LICENSE (MIT).
 * ----
 * ----    Permission is hereby granted, free of charge, to any person obtaining a copy
 * ----    of this software and associated documentation files (the "Software"), to deal
 * ----    in the Software without restriction, including without limitation the rights
 * ----    to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * ----    copies of the Software, and to permit persons to whom the Software is
 * ----    furnished to do so, subject to the following conditions:
 * ----
 * ----    The above copyright notice and this permission notice shall be included in
 * ----    all copies or substantial portions of the Software.
 * ----
 * ----    THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * ----    IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * ----    FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * ----    AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * ----    LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * ----    OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
 * ----    THE SOFTWARE.
 * ----
 * ---- info   : "Remote Control" standalone replay
 * ----
 * ---- created: 20Aug2026
 * ---- changed: 21Aug2026, 23Aug2026, 24Aug2026, 27Aug2026, 28Aug2026, 30Aug2026, 31Aug2026
 * ----          01Sep2026, 04Sep2026, 06Sep2026, 27Sep2026
 * ----
 * ----
 * ----
 */

#include <stdio.h>   // printf
#include <stdlib.h>  // malloc,free
#include <math.h>    // exp,pow,sin


// Maximum number of tracks per replay instance
#define RR_MAX_TRACKS  16

// Units per quarter note
#define RR_UNITS_PER_QUARTER  1024  // PPQ   (1024=1 quarter)

// Units per beat (must be aligned with editor)
#define RR_DEFAULT_NUM_UNITS_PER_BEAT  1024


#ifdef RR_DEBUG
#define Dprintf          if(!1);else printf
#else
#define Dprintf          if( 1);else printf
#endif // RR_DEBUG
#define Dprintfv         if(!1);else Dprintf
#define Dprintfvv        if( 1);else Dprintf
#define Dprintfvvv       if( 1);else Dprintf
#define Dprintferror     if(!1);else Dprintf
#define Dprintfsuccess   if(!1);else Dprintf
#define Dprintfread      if(!1);else Dprintf
#define Dprintfreadv     if( 1);else Dprintf
#define Dprintfreadvv    if( 1);else Dprintf
#define Dprintfreadvvv   if( 1);else Dprintf
#define Dprintfreplay    if( 1);else Dprintf
#define Dprintfreplayv   if( 1);else Dprintf
#define Dprintfreplayvv  if( 1);else Dprintf
#define Dprintfreplayvvv if( 1);else Dprintf

#include "replay.h"

// Project header flags
#define RR_PROJ_VERSION      (1u << 0)
#define RR_PROJ_RESVD1       (1u << 1)  // (todo) BIGENDIAN?
#define RR_PROJ_RESVD2       (1u << 2)  // (todo) FIXPOINT?
#define RR_PROJ_TINY         (1u << 3)
#define RR_PROJ_BPM          (1u << 4)
#define RR_PROJ_NUMPARAMS    (1u << 5)
#define RR_PROJ_8BITINDICES  (1u << 6)
#define RR_PROJ_FP16         (1u << 7)

// Interpolation modes
#define RR_INTERPOL_NONE          0
#define RR_INTERPOL_STEP          1  // arg: threshold 0..1
#define RR_INTERPOL_LINEAR        2  // arg: -1..1 => t/8 .. t .. t*8
#define RR_INTERPOL_SMOOTHSTEP    3  // arg: ^^
#define RR_INTERPOL_SMOOTHSTEP_2  4  // arg: ^^
#define RR_INTERPOL_SMOOTHSTEP_3  5  // arg: ^^
#define RR_INTERPOL_SMOOTHSTEP_4  6  // arg: ^^
#define RR_INTERPOL_SMOOTHSTEP_5  7  // arg: ^^
#define RR_INTERPOL_SINE          8  // arg: ^^
#define RR_INTERPOL_LOGLINEXP     9  // arg: -1..1 => 'c' -8..8

// Curve modes ('t' phase distort)
#define RR_CURVE_NONE        0
#define RR_CURVE_CLIP        1
#define RR_CURVE_FADE_IN     2
#define RR_CURVE_FADE_OUT    3
#define RR_CURVE_FADE_INOUT  4

// Curve table precision
#define RR_CURVE_SZ  1024

// Snapshot flags
#define RR_SNAPSHOT_ENABLE_END    (1 << 0)
#define RR_SNAPSHOT_CURVE         (1 << 1)
#define RR_SNAPSHOT_CURVE_POST    (1 << 2)
#define RR_SNAPSHOT_PARAM_CURVE   (1 << 3)
#define RR_SNAPSHOT_PARAM_VALUES  (1 << 4)
#define RR_SNAPSHOT_PARAM_MASK    (1 << 5)   // 0=store numparamvalues(u12)  1=dword mask(s)

// Clip flags
#define RR_CLIP_SNAPSHOT_TYPE_MASK (3 << 0)
#define RR_CLIP_SNAPSHOT_TYPE_ABS     0
#define RR_CLIP_SNAPSHOT_TYPE_INC     1
#define RR_CLIP_SNAPSHOT_TYPE_DELTA4  2
#define RR_CLIP_SNAPSHOT_TYPE_RESVD1  3
#define RR_CLIP_POS_END            (1 << 2)
#define RR_CLIP_LEN_REPEAT         (1 << 3)
#define RR_CLIP_FADE_IN            (1 << 4)
#define RR_CLIP_FADE_OUT           (1 << 5)
#define RR_CLIP_START_QUARTER8     (1 << 6)  // in 'tiny' mode
#define RR_CLIP_END_QUARTER8       (1 << 7)  // in 'tiny' mode

// Parameter types
typedef enum {
   RR_TYPE_FLOAT         = 0,
   RR_TYPE_FLOAT_ANG_DEG = 1,
   RR_TYPE_FLOAT_ANG_RAD = 2,
   RR_TYPE_FLOAT_COORD   = 3,
   RR_TYPE_INT           = 4,
   RR_TYPE_INT_COLOR     = 5,
   RR_TYPE_INT_BITMASK   = 6,
   RR_TYPE_INT_ENUM      = 7,
   RR_TYPE_NONE          = 255
} rr_param_type_t;

#define RR_IS_FLOAT(t) ((t) <= RR_TYPE_FLOAT_COORD)


// ---------------------------------------------------------------------------- rr_buffer_t
typedef struct rr_buffer_s {
   // (note) little endian input
   const sU8 *data;
   sUI size;
   sUI io_offset;
   sU8 bit_avail;
   sU8 bit_buffer;
} rr_buffer_t;

static void loc_rr_buffer_init(rr_buffer_t *_buf, const void *_data, sUI _size) {
   _buf->data       = (const sU8*)_data;
   _buf->size       = _size;
   _buf->io_offset  = 0u;
   _buf->bit_avail  = 0u;
   _buf->bit_buffer = 0u;
}

static sU8 loc_rr_buffer_raw_u8(rr_buffer_t *_buf) {
   if(_buf->io_offset < _buf->size)
   {
      return _buf->data[_buf->io_offset++];
   }
   else
   {
      Dprintferror("[---] rr_buffer_raw_u8: read out-of-bounds (offset=%u)\n", _buf->io_offset);
   }
   return 0u;
}

static sU8 loc_rr_buffer_u4(rr_buffer_t *_buf) {
   sU8 r;
   if(_buf->bit_avail > 0u)
   {
      r = (_buf->bit_buffer >> 4) & 15u;
      _buf->bit_avail = 0u;
   }
   else
   {
      _buf->bit_buffer = loc_rr_buffer_raw_u8(_buf);
      r = _buf->bit_buffer & 15u;
      _buf->bit_avail = 4u;
   }
   return r;
}

static sS8 loc_rr_buffer_s4(rr_buffer_t *_buf) {
   rr_mem32_u r;
   r.u8 = loc_rr_buffer_u4(_buf);
   if(r.u8 & 8u)
      r.u8 |= 0xF0u;
   return r.s8;
}

static sU8 loc_rr_buffer_u8(rr_buffer_t *_buf) {
   sU8 r = loc_rr_buffer_u4(_buf);
   r |= loc_rr_buffer_u4(_buf) << 4;
   return r;
}

static sS8 loc_rr_buffer_s8(rr_buffer_t *_buf) {
   rr_mem32_u r;
   r.u8 = loc_rr_buffer_u4(_buf);
   r.u8 |= loc_rr_buffer_u4(_buf) << 4;
   return r.s8;
}

static sU16 loc_rr_buffer_u12(rr_buffer_t *_buf) {
   sU16 r = loc_rr_buffer_u4(_buf);
   r |= loc_rr_buffer_u4(_buf) << 4;
   r |= loc_rr_buffer_u4(_buf) << 8;
   return r;
}

#if 0
static sS16 loc_rr_buffer_s12(rr_buffer_t *_buf) {
   rr_mem32_u r;
   r.u16  = loc_rr_buffer_u4(_buf);
   r.u16 |= loc_rr_buffer_u4(_buf) << 4;
   r.u16 |= loc_rr_buffer_u4(_buf) << 8;
   if(r.u16 & (1u << 11))
      r.u16 |= 0xF000u;
   return r.s16;
}
#endif

static sU16 loc_rr_buffer_u16(rr_buffer_t *_buf) {
   sU16 r = loc_rr_buffer_u8(_buf);
   r |= loc_rr_buffer_u8(_buf) << 8;
   return r;
}

static sS16 loc_rr_buffer_s16(rr_buffer_t *_buf) {
   rr_mem32_u r;
   r.u16 = loc_rr_buffer_u16(_buf);
   return r.s16;
}

#if 0
static sU32 loc_rr_buffer_u24(rr_buffer_t *_buf) {
   sU32 r = loc_rr_buffer_u8(_buf);
   r |= loc_rr_buffer_u8(_buf) << 8;
   r |= loc_rr_buffer_u8(_buf) << 16;
   return r;
}
#endif

static sU32 loc_rr_buffer_u32(rr_buffer_t *_buf) {
   sU32 r = loc_rr_buffer_u8(_buf);
   r |= loc_rr_buffer_u8(_buf) << 8;
   r |= loc_rr_buffer_u8(_buf) << 16;
   r |= loc_rr_buffer_u8(_buf) << 24;
   return r;
}

static sF32 loc_rr_buffer_f32_from_f16(rr_buffer_t *_buf) {
   sS16 v = loc_rr_buffer_s16(_buf);
   rr_mem32_u r;
   r.u32 = (0 != v) ? (((sU32)( ( (((sS8)(v >> 10)) & 31) -  15) + 127 ) << 23)) : 0;
   r.u32 |= (v & 1023) << (23 - 10);
   r.u32 |= (v >> 15) << 31;
   return r.f32;
}

static sF32 loc_rr_buffer_f32(rr_buffer_t *_buf) {
   rr_mem32_u r;
   r.u32 = loc_rr_buffer_u32(_buf);
   return r.f32;
}


// ---------------------------------------------------------------------------- rr_interpolation_t
typedef struct rr_interpolation_s {
   sUI  mode;  // RR_INTERPOL_xxx
   sF32 arg;   // -1..1
   sF32 spring_spd;  // ref: 60fps
   sF32 spring_dcy;  // ref: 60fps
} rr_interpolation_t;


// ---------------------------------------------------------------------------- rr_curve_t
typedef struct rr_curve_s {
   sUI   num_seg;
   sF32  out_exp;
   sF32 *segments;  // px,py,c1x,c1y,c2x,c2y  (6 values per segments). x-range is 0..1, y-range is -2..2
   sF32  env[RR_CURVE_SZ];
} rr_curve_t;


// ---------------------------------------------------------------------------- rr_param_t
typedef struct rr_param_s {
   rr_param_type_t type;
   rr_mem32_u      value;
} rr_param_t;


// ---------------------------------------------------------------------------- rr_replay_param_t
typedef struct rr_replay_param_s {
   rr_param_type_t type;
   rr_mem32_u      value;
   float           spring_dst;
   float           spring_spd;
   float           spring_dcy;
   float           cur_spd;
} rr_replay_param_t;


// ---------------------------------------------------------------------------- rr_snapshot_t
typedef struct rr_snapshot_s rr_snapshot_t;
struct rr_snapshot_s {

   sUI base_param_idx;
   sUI num_param_values;

   sUI   curve_mode;
   sBool b_curve_post;

   rr_snapshot_t      *snapshot_end;  // or NULL (!b_enable_snapshot_end)
   rr_interpolation_t *interpolation;
   rr_curve_t         *curve;         // or NULL (!b_enable_curve)
   rr_curve_t         *param_curve;   // or NULL (!b_enable_param_curve)
   rr_param_t         *params;
};


// ---------------------------------------------------------------------------- rr_clip_t
typedef struct rr_clip_s {
   sUI  start;
   sUI  end;
   sF32 fade_in_beats;
   sF32 fade_out_beats;
   const rr_snapshot_t *snapshot;
} rr_clip_t;


// ---------------------------------------------------------------------------- rr_track_t
typedef struct rr_track_s {
   sUI num_clips;
   rr_clip_t *clips;
} rr_track_t;


// ---------------------------------------------------------------------------- rr_project_t
typedef struct rr_project_s {
   sF32 bpm;
   sUI  loop_start;  // (todo) [31Aug2026] remove (always 0)
   sUI  loop_end;

   rr_interpolation_t *interpolations;
   rr_curve_t         *curves;
   rr_param_t         *params;
   rr_snapshot_t      *snapshots;
   rr_track_t         *tracks;

   sUI num_interpolations;
   sUI num_snapshots;
   sUI num_curves;
   sUI num_params;
   sUI num_tracks;
} rr_project_t;


// ---------------------------------------------------------------------------- rr_replay_track_t
typedef struct rr_replay_track_s {
   sSI  clip_idx_hint;
   sUI  fade_in_start_units;
   sUI  fade_in_end_units;
   sUI  fade_out_start_units;
   sUI  fade_out_end_units;
   sF32 fade_t_in;   // 0..1
   sF32 fade_t_out;  // 0..1
} rr_replay_track_t;


// ---------------------------------------------------------------------------- rr_replay_t
#define Drr_replay_tracks(r) ((rr_replay_track_t*)((r) + 1))
#define Drr_replay_params(r) ((rr_replay_param_t*) ( ((sU8*)((r) + 1)) + (sizeof(rr_replay_track_t) * ((r)->project->num_tracks) ) ))
typedef struct rr_replay_s {
   const rr_project_t *project;
   sF32 num_tick_ms_left;
   sUI  pos;
   // rr_replay_track_t[<project->num_tracks>] follows
   // rr_replay_param_t[<project->num_params>] follows
} rr_replay_t;


// ---------------------------------------------------------------------------- loc_rr_track_find_clip_in_range
static const rr_clip_t *loc_rr_track_find_clip_in_range(const rr_track_t *_track, sUI _start, sUI _end) {
   rr_clip_t *clip = _track->clips;
   rr_clip_t *clipEnd = &_track->clips[_track->num_clips];
   while(clip < clipEnd)
   {
      if( (clip->start <= _start && _start < clip->end) ||
          (clip->start <= _end   && _end   < clip->end) ||
          (_start <= clip->start && _end  >= clip->end)
          )
         return clip;
      clip++;
   }
   return NULL;
}

// ---------------------------------------------------------------------------- loc_rr_calc_fading
static sUI loc_rr_calc_fading(rr_replay_track_t *_replayTrack, sUI _playPos) {
   // return: 0=no fading  1=fade in  2=fade out  3=fade in+out
   sUI ret = 0u;
   _replayTrack->fade_t_out = 0.0f;
   _replayTrack->fade_t_in  = 1.0f;

   // Fade In
   if(_replayTrack->fade_in_end_units > _replayTrack->fade_in_start_units)
   {
      if(_playPos >= _replayTrack->fade_in_start_units  &&
         _playPos <  _replayTrack->fade_in_end_units
         )
      {
         _replayTrack->fade_t_in =
            ((sF32)(_playPos - _replayTrack->fade_in_start_units)) /
            (_replayTrack->fade_in_end_units - _replayTrack->fade_in_start_units)
            ;
         ret |= 1u;
      }
   }

   // Fade Out
   if(_replayTrack->fade_out_end_units > _replayTrack->fade_out_start_units)
   {
      if(_playPos >= _replayTrack->fade_out_start_units  &&
         _playPos <  _replayTrack->fade_out_end_units
         )
      {
         _replayTrack->fade_t_out =
            ((sF32)(_playPos - _replayTrack->fade_out_start_units)) /
            (_replayTrack->fade_out_end_units - _replayTrack->fade_out_start_units)
            ;
         ret |= 2u;
      }
   }

   // Dprintf("xxx calc_fading: fade_t_in=%f  fade_t_out=%f\n", _replayTrack->fade_t_in, _replayTrack->fade_t_out);

   return ret;
}

// ---------------------------------------------------------------------------- loc_rr_powf
static sF32 loc_rr_powf(sF32 _x, sF32 _y) {
   sF32 r;
   if(0.0f != _y)
   {
      if(_x < 0.0f)
         r = (sF32)(-exp(_y*log(-_x)));
      else if(_x > 0.0f)
         r = (sF32)(exp(_y*log(_x)));
      else
         r = 0.0f;
   }
   else
   {
      r = 1.0f;
   }
   return (r + 10.0f) - 10.0f;
}

// ---------------------------------------------------------------------------- loc_rr_bipolar_to_scalef
static sF32 loc_rr_bipolar_to_scalef(sF32 _t, sF32 _div, sF32 _mul) {
   sF32 s;
   if(_t < 0.0f)
   {
      s = 1.0f + ((1.0f / _div) - 1.0f) * -_t;
      if(s < 0.0f)
         s = 0.0f;
   }
   else
   {
      s = 1.0f + (_mul - 1.0f) * _t;
   }
   return s;
}

// ---------------------------------------------------------------------------- loc_rr_lerpf
static sF32 loc_rr_lerpf(sF32 _a, sF32 _b, sF32 _t) {
   return _a + (_b - _a) * _t;
}

// ---------------------------------------------------------------------------- loc_rr_lerp_cyclic_f
static sF32 loc_rr_lerp_cyclic_f(sF32 _x, sF32 _y, sF32 _c, sF32 _t) {
   if(_c > 0.0f)
   {
#define Dfltmod(a,b) ((a) - (b) * floorf((a) / (b)))
      _x = Dfltmod(_x, _c);
      _y = Dfltmod(_y, _c);
      if(_y > _x)
      {
         sF32 d = (_y - _x);
         sF32 ymc = (_y - _c);
         sF32 dc = (ymc - _x);
         if(sABS(dc) < sABS(d))
         {
            sF32 r = (_x + (ymc - _x) * _t);
            if(r < 0.0f)
               r += _c;
            return r;
         }
         else
         {
            sF32 r = _x + (_y - _x) * _t;
            return r;
         }
      }
      else
      {
         sF32 d = (_y - _x);
         sF32 xmc = (_x - _c);
         sF32 dc = (_y - xmc);
         if(sABS(dc) < sABS(d))
         {
            sF32 r = (xmc + (_y - xmc) * _t);
            if(r < 0.0f)
               r += _c;
            return r;
         }
         else
         {
            sF32 r = _x + (_y - _x) * _t;
            return r;
         }
      }
   }
   // invalid cycle interval, fall back to linear interpolation
   return loc_rr_lerpf(_x, _y, _t);
}

// ---------------------------------------------------------------------------- loc_rr_lerp_argb32
static sU32 loc_rr_lerp_argb32(sU32 _x, sU32 _y, sU16 _t) {
   // (todo) optimize ag / rb

   const sSI ax = (sSI)((_x >> 24) & 255u);
   const sSI rx = (sSI)((_x >> 16) & 255u);
   const sSI gx = (sSI)((_x >>  8) & 255u);
   const sSI bx = (sSI)((_x      ) & 255u);

   const sSI ay = (sSI)((_y >> 24) & 255u);
   const sSI ry = (sSI)((_y >> 16) & 255u);
   const sSI gy = (sSI)((_y >>  8) & 255u);
   const sSI by = (sSI)((_y      ) & 255u);

   const sUI a = (sUI)(ax + ((((sS16)(ay - ax)) * _t) >> 8));
   const sUI r = (sUI)(rx + ((((sS16)(ry - rx)) * _t) >> 8));
   const sUI g = (sUI)(gx + ((((sS16)(gy - gx)) * _t) >> 8));
   const sUI b = (sUI)(bx + ((((sS16)(by - bx)) * _t) >> 8));

   return (a << 24) | (r << 16) | (g << 8) | b;
}

// ---------------------------------------------------------------------------- loc_rr_smoothstepf
static sF32 loc_rr_smoothstepf(sF32 _s) {
   return _s * _s * (3.0f - 2.0f * _s);
}

// ---------------------------------------------------------------------------- loc_rr_smoothstepnf
static sF32 loc_rr_smoothstepnf(sF32 _s, sSI _n) {
   sF32 t;
   switch(_n & 7)
   {
      default:
      case 0:
         t = _s;
         break;

      case 1:
         t = _s * _s * (3.0f - 2.0f * _s);
         break;

      case 2:
      {
         sF32 s2 = _s * _s;
         sF32 s3 = s2 * _s;
         t = s3 * (6.0f*s2 - 15.0f*_s + 10.0f);
      }
      break;

      case 3:
      {
         sF32 s2 = _s * _s;
         sF32 s3 = s2 * _s;
         sF32 s4 = s2 * s2;
         t = s4 * (-20.0f*s3 + 70.0f*s2 - 84.0f*_s + 35.0f);
      }
      break;

      case 4:
      {
         sF32 s2 = _s * _s;
         sF32 s3 = s2 * _s;
         sF32 s4 = s2 * s2;
         sF32 s5 = s2 * s3;
         t = s5 * (70.0f*s4 - 315.0f*s3 + 540.0f*s2 - 420.0f*_s + 126.0f);
      }
      break;

      case 5:
      {
         sF32 s2 = _s * _s;
         sF32 s3 = s2 * _s;
         sF32 s4 = s2 * s2;
         sF32 s5 = s2 * s3;
         sF32 s6 = s5 * _s;
         t = s6 * (-252.0f*s5 + 1386.0f*s4 - 3080.0f*s3 + 3465.0f*s2 - 1980.0f*_s + 462.0f);
      }
      break;

      case 6:
      case 7: // (todo)
      {
         sF32 s2 = _s * _s;
         sF32 s3 = s2 * _s;
         sF32 s4 = s2 * s2;
         sF32 s5 = s2 * s3;
         sF32 s6 = s5 * _s;
         sF32 s7 = s4 * s3;
         t = s7 * (924.0f*s6 - 6006.0f*s5 + 16380.0f*s4 - 24024.0f*s3 + 20020.0f*s2 - 9009.0f*_s + 1716.0f);
      }
      break;
   }

   return t;
}

// ---------------------------------------------------------------------------- loc_rr_loglinexpf
static sF32 loc_rr_loglinexpf(sF32 _f, sF32 _c) {
   rr_mem32_u u, uSign;
   uSign.f32 = _f;
   u.f32 = _f;
   u.u32 &= 0x7fffFFFFu;
   u.f32 = powf(u.f32, powf(2.0f, _c));
   u.u32 |= uSign.u32 & 0x80000000u;
   return u.f32;
}

// ---------------------------------------------------------------------------- loc_rr_apply_interpolation
static sF32 loc_rr_apply_interpolation(const rr_interpolation_t *_interpolation, sF32 _t) {

   if(RR_INTERPOL_STEP      != _interpolation->mode &&
      RR_INTERPOL_LOGLINEXP != _interpolation->mode
      )
   {
      Dprintfreplayvvv("[>>>] apply_interpolation: t=%f\n", _t);
      _t = loc_rr_powf(_t, loc_rr_bipolar_to_scalef(_interpolation->arg, 8.0f, 8.0f));
   }

   switch(_interpolation->mode)
   {
      default:
      case RR_INTERPOL_NONE:
         _t = 0.0f;
         break;

      case RR_INTERPOL_STEP:
         _t = (_t >= (_interpolation->arg*0.5f+0.5f)) ? 1.0f : 0.0f;
         break;

      case RR_INTERPOL_LINEAR:
         break;

      case RR_INTERPOL_SMOOTHSTEP:
         _t = loc_rr_smoothstepf(_t);
         break;

      case RR_INTERPOL_SMOOTHSTEP_2:
         _t = loc_rr_smoothstepnf(_t, 2);
         break;

      case RR_INTERPOL_SMOOTHSTEP_3:
         _t = loc_rr_smoothstepnf(_t, 3);
         break;

      case RR_INTERPOL_SMOOTHSTEP_4:
         _t = loc_rr_smoothstepnf(_t, 4);
         break;

      case RR_INTERPOL_SMOOTHSTEP_5:
         _t = loc_rr_smoothstepnf(_t, 5);
         break;

      case RR_INTERPOL_SINE:
         _t = sinf(sM_PIf*0.5f*_t);
         break;

      case RR_INTERPOL_LOGLINEXP:
         _t = loc_rr_loglinexpf(_t, _interpolation->arg * 8.0f);
         break;
   }

   return _t;
}

// ---------------------------------------------------------------------------- loc_rr_curve_calc
void loc_rr_curve_calc(rr_curve_t *_curve) {
   sF32 *d = _curve->env;
   const sF32 *seg = &_curve->segments[6];
   Dprintfv("[trc] curve_calc: first seg.p=(%f; %f)\n", seg[0], seg[1]);

   for(sUI i = 0u; i < RR_CURVE_SZ; i++)
      d[i] = -9999.0f;

   for(sUI segIdx = 1u; segIdx < _curve->num_seg; segIdx++)
   {
      const sF32 *lastSeg = seg - 6;

      const sF32 p1x = lastSeg[0];
      const sF32 p1y = lastSeg[1];
      const sF32 c1x = lastSeg[2];
      const sF32 c1y = lastSeg[3];
      const sF32 c2x = lastSeg[4];
      const sF32 c2y = lastSeg[5];

      const sF32 p2x = seg[0];
      const sF32 p2y = seg[1];

      sF32 t = 0.0f;
      const sUI num = 1u + (sUI)((p2x - p1x) * RR_CURVE_SZ);
      Dprintfvv("[>>>] calc curve segIdx=%u/%u p1x=%f p2x=%f num=%u\n", (segIdx+1u), _curve->num_seg, p1x, p2x, num);
      const sF32 tStep = 1.0f / num;
      for(sUI i = 0u; i < num; i++)
      {
         const sF32 p1c1x = p1x   + (c1x   - p1x)   * t;  // l0 : p1..c1
         const sF32 p1c1y = p1y   + (c1y   - p1y)   * t;  //
         const sF32 c1c2x = c1x   + (c2x   - c1x)   * t;  // l1 : c1..c2
         const sF32 c1c2y = c1y   + (c2y   - c1y)   * t;  //
         const sF32 c2p2x = c2x   + (p2x   - c2x)   * t;  // l2 : c2..p2
         const sF32 c2p2y = c2y   + (p2y   - c2y)   * t;  //
         const sF32 q0x   = p1c1x + (c1c2x - p1c1x) * t;  // q0 : l0..l1
         const sF32 q0y   = p1c1y + (c1c2y - p1c1y) * t;  //
         const sF32 q1x   = c1c2x + (c2p2x - c1c2x) * t;  // q1 : l1..l2
         const sF32 q1y   = c1c2y + (c2p2y - c1c2y) * t;  //
         const sF32 cx    = q0x   + (q1x   - q0x)   * t;  //  p : q0..q1
         const sF32 cy    = q0y   + (q1y   - q0y)   * t;  //

         sSI idx = (sSI)(cx * RR_CURVE_SZ);
         idx = sRANGE(idx, 0, (RR_CURVE_SZ-1));
         d[idx] = cy;

         t += tStep;
      }

      // Next segment
      seg += 6;
   }

   // Fill in (potential) gaps
   {
      sF32 l = 0.0f;
      for(sUI i = 0u; i < RR_CURVE_SZ; i++)
      {
         if(d[i] <= -9998.0f)
            d[i] = l;
         else
            l = d[i];
      }
   }
}

// ---------------------------------------------------------------------------- loc_rr_curve_get
sF32 loc_rr_curve_get(const rr_curve_t *_curve, const sF32 _t) {
   // (note) 't': 0..1
   const sF32 idxF = _t * RR_CURVE_SZ;
   sUI idxA = (sUI)idxF;
   sUI idxB = idxA + 1u;
   const sF32 a = idxF - idxA;
   idxA = sRANGE(idxA, 0, (RR_CURVE_SZ-1));
   idxB = sRANGE(idxB, 0, (RR_CURVE_SZ-1));
   Dprintfreplayvvv("[>>>] curve_get: t=%f => idxF=%f idxA=%u idxB=%u a=%f envA=%f envB=%f\n", _t, idxF, idxA, idxB, a, _curve->env[idxA], _curve->env[idxB]);
   return loc_rr_lerpf(_curve->env[idxA],
                       _curve->env[idxB],
                       a
                       );
}

// ---------------------------------------------------------------------------- loc_rr_snapshot_apply_curve
sF32 loc_rr_snapshot_apply_curve(const rr_snapshot_t *_snapshot, sF32 _t) {
   sF32 r;
   if(RR_CURVE_NONE != _snapshot->curve_mode)
   {
      r = loc_rr_curve_get(_snapshot->curve, _t);
      Dprintfreplayvvv("[>>>] apply_curve: t=%f => r=%f\n", _t, r);
      r = sRANGE(r, 0.0f, 1.0f);
      r = loc_rr_powf(r, _snapshot->curve->out_exp);
   }
   else
   {
      r = _t;
   }
   return r;
}

// ---------------------------------------------------------------------------- loc_rr_apply_param_curve
sF32 loc_rr_apply_param_curve(const rr_curve_t *_curve, const sF32 _t, const sF32 _enumNorm) {
   sF32 a = loc_rr_curve_get(_curve, _enumNorm);
   a = sRANGE(a, -1.0f, 1.0f);
   a = loc_rr_powf(a, _curve->out_exp);
   a = loc_rr_bipolar_to_scalef(-a, 8.0f, 8.0f);
   return loc_rr_powf(_t, a);
}

// ---------------------------------------------------------------------------- loc_rr_mem_clear
static void loc_rr_mem_clear(void *_addr, sUI _sz) {
   sU8 *d = (sU8*)_addr;
   for(sUI i = 0u; i < _sz; i++)
      d[i] = 0u;
}

// ---------------------------------------------------------------------------- loc_rr_mem_copy
#if 0
static void loc_rr_mem_copy(void *_dst, const void *_src, sUI _sz) {
   sU8 *d = (sU8*)_dst;
   const sU8 *s = (const sU8*)_src;
   for(sUI i = 0u; i < _sz; i++)
      d[i] = s[i];
}
#endif

// ---------------------------------------------------------------------------- loc_rr_set_parameter_float
static void loc_rr_set_parameter_float(rr_replay_param_t *_param,
                                       sF32 _value,
                                       sF32 _springSpd,
                                       sF32 _springDcy
                                       ) {
   Dprintfreplayvvv("[>>>] loc_rr_set_parameter_float: value=%f spd=%f dcy=%f\n", _value, _springSpd, _springDcy);
   _param->spring_spd = _springSpd;
   _param->spring_dcy = _springDcy;
   _param->spring_dst = _value;
   if(_springSpd <= 0.0f)
   {
      _param->cur_spd = 0.0f;
      _param->value.f32 = _value;
   }
}

// ---------------------------------------------------------------------------- loc_rr_set_parameter_int
static void loc_rr_set_parameter_int(rr_replay_param_t *_param,
                                     sUI _value
                                     ) {
   _param->value.u32 = _value;
   Dprintfreplayvvv("[>>>] loc_rr_set_parameter_int: value=%u\n", _value);
}

// ---------------------------------------------------------------------------- loc_rr_set_parameter_values
static void loc_rr_set_parameter_values(rr_replay_t         *_replay,
                                        const rr_snapshot_t *_snapshot
                                        ) {
   rr_replay_param_t *param = Drr_replay_params(_replay) + _snapshot->base_param_idx;
   const rr_param_t *srcParam = _snapshot->params;
   // Dprintf("xxx loc_rr_set_parameter_values: baseParamIdx=%u numParamValues=%u\n", _snapshot->base_param_idx, _snapshot->num_param_values);
   const sF32 springSpd = _snapshot->interpolation->spring_spd;
   const sF32 springDcy = _snapshot->interpolation->spring_dcy;

   for(sUI paramIdx = 0u; paramIdx < _snapshot->num_param_values; paramIdx++)
   {
      // Dprintf("xxx loc_rr_set_parameter_values: baseParamIdx=%u paramIdx=%u effParamIdx=%u srcParam->type=%u param->type=%u\n", _snapshot->base_param_idx, paramIdx, (_snapshot->base_param_idx + paramIdx), srcParam->type, param->type);
      if(RR_IS_FLOAT(srcParam->type))
      {
         loc_rr_set_parameter_float(param,
                                    srcParam->value.f32,
                                    springSpd,
                                    springDcy
                                    );
      }
      else if(RR_TYPE_NONE != srcParam->type)
      {
         loc_rr_set_parameter_int(param, srcParam->value.u32);
      }

      // Next param
      param++;
      srcParam++;
   }
}

// ---------------------------------------------------------------------------- loc_rr_interpolate_parameter_values
static void loc_rr_interpolate_parameter_values(rr_replay_t         *_replay,
                                                const rr_snapshot_t *_snapshotA,
                                                const rr_snapshot_t *_snapshotB,
                                                sF32                 _t
                                                ) {
   // return;//xxxxxxxx
   sUI paramIdx = sMAX(_snapshotA->base_param_idx, _snapshotB->base_param_idx);
   const sUI endParamIdxA = _snapshotA->base_param_idx + _snapshotA->num_param_values;
   const sUI endParamIdxB = _snapshotB->base_param_idx + _snapshotB->num_param_values;
   const sUI endParamIdx = sMIN(endParamIdxA, endParamIdxB);
   sSI paramIdxRelA = ((sSI)paramIdx) - _snapshotA->base_param_idx;
   sSI paramIdxRelB = ((sSI)paramIdx) - _snapshotB->base_param_idx;
   rr_replay_param_t *param = Drr_replay_params(_replay) + paramIdx;
   while(paramIdx < endParamIdx)
   {
      if(paramIdxRelA >= 0 && paramIdxRelB >= 0)
      {
         const rr_param_t *srcParamA = _snapshotA->params + paramIdxRelA;
         const rr_param_t *srcParamB = _snapshotB->params + paramIdxRelB;

         if(srcParamA->type == srcParamB->type)
         {
            sF32 t;
            sF32 springSpd;
            sF32 springDcy;

            Dprintfreplayvvv("[>>>] lerp2 paramIdx=%u (end=%u) idxRelA=%d/%u idxRelB=%d/%u\n", paramIdx, endParamIdx, paramIdxRelA, _snapshotA->num_param_values, paramIdxRelB, _snapshotB->num_param_values);

            if(NULL != _snapshotA->param_curve)
            {
               const sF32 enumNorm = ((sF32)paramIdxRelA) / _snapshotA->num_param_values;
               t = loc_rr_apply_param_curve(_snapshotA->param_curve, _t, enumNorm);
            }
            else
            {
               t = _t;
            }

            if(0.0f != _snapshotB->interpolation->spring_spd)
               springSpd = loc_rr_lerpf(_snapshotA->interpolation->spring_spd,
                                        _snapshotB->interpolation->spring_spd,
                                        loc_rr_smoothstepf(_t)
                                        );
            else
               springSpd = _snapshotA->interpolation->spring_spd;

            if(0.0f != _snapshotB->interpolation->spring_dcy)
               springDcy = loc_rr_lerpf(_snapshotA->interpolation->spring_dcy,
                                        _snapshotB->interpolation->spring_dcy,
                                        loc_rr_smoothstepf(_t)
                                        );
            else
               springDcy = _snapshotA->interpolation->spring_dcy;

            switch(srcParamA->type)
            {
               default:
                  break;

               case RR_TYPE_FLOAT:
                  Dprintfreplayvvv("[>>>] lerp2:    A.f=%f   B.f=%f\n", srcParamA->value.f32, srcParamB->value.f32);
                  loc_rr_set_parameter_float(param,
                                             loc_rr_lerpf(srcParamA->value.f32,
                                                          srcParamB->value.f32,
                                                          t
                                                          ),
                                             springSpd,
                                             springDcy
                                             );
                  break;

               case RR_TYPE_FLOAT_ANG_DEG:
                  loc_rr_set_parameter_float(param,
                                             loc_rr_lerp_cyclic_f(srcParamA->value.f32,
                                                                  srcParamB->value.f32,
                                                                  360.0f,
                                                                  t
                                                                  ),
                                             springSpd,
                                             springDcy
                                             );
                  break;

               case RR_TYPE_FLOAT_ANG_RAD:
                  loc_rr_set_parameter_float(param,
                                             loc_rr_lerp_cyclic_f(srcParamA->value.f32,
                                                                  srcParamB->value.f32,
                                                                  sM_TAUf,
                                                                  t
                                                                  ),
                                             springSpd,
                                             springDcy
                                             );
                  break;

               case RR_TYPE_FLOAT_COORD:
                  loc_rr_set_parameter_float(param,
                                             loc_rr_lerpf(srcParamA->value.f32,
                                                          srcParamB->value.f32,
                                                          t
                                                          ),
                                             springSpd,
                                             springDcy
                                             );
                  break;

               case RR_TYPE_INT:
                  loc_rr_set_parameter_int(param,
                                           (sUI)roundf(loc_rr_lerpf((sF32)srcParamA->value.s32,
                                                                    (sF32)srcParamB->value.s32,
                                                                    t
                                                                    )
                                                       )
                                           );
                  break;

               case RR_TYPE_INT_COLOR:
                  Dprintfreplayvvv("[>>>] lerp2: INT.color  a=0x%08x b=0x%08x\n", srcParamA->value.u32, srcParamB->value.u32);
                  loc_rr_set_parameter_int(param,
                                           (sUI)loc_rr_lerp_argb32(srcParamA->value.u32,
                                                                   srcParamB->value.u32,
                                                                   (sU16)(t * 256)
                                                                   )
                                           );
                  break;

               case RR_TYPE_INT_BITMASK:
                  loc_rr_set_parameter_int(param,
                                           (t >= 0.5f)
                                           ? srcParamB->value.u32
                                           : srcParamA->value.u32
                                           );
                  break;

               case RR_TYPE_INT_ENUM:
                  break;
            }
         }
      }

      // Next param
      param++;
      paramIdx++;
      paramIdxRelA++;
      paramIdxRelB++;
   }
}

// ---------------------------------------------------------------------------- loc_rr_interpolate_parameter_values_start_end_next
static void loc_rr_interpolate_parameter_values_start_end_next(rr_replay_t         *_replay,
                                                               const rr_snapshot_t *_snapshotA,
                                                               const rr_snapshot_t *_snapshotB/*End*/,
                                                               const rr_snapshot_t *_snapshotC/*NextClip*/,
                                                               sF32                 _tEnd/*B*/,
                                                               sF32                 _tNext/*C*/
                                                               ) {
   // return;//xxxxxx
   Dprintfreplayvv("[>>>] lerp3: snapshotABC=(%p, %p, %p) tEnd=%f tNext=%f\n", _snapshotA, _snapshotB, _snapshotC, _tEnd, _tNext);
   sUI paramIdx = sMAX(sMAX(_snapshotA->base_param_idx,
                            _snapshotB->base_param_idx
                            ),
                       _snapshotC->base_param_idx
                       );
   const sUI endParamIdxA = _snapshotA->base_param_idx + _snapshotA->num_param_values;
   const sUI endParamIdxB = _snapshotB->base_param_idx + _snapshotB->num_param_values;
   const sUI endParamIdxC = _snapshotC->base_param_idx + _snapshotC->num_param_values;
   const sUI endParamIdx = sMIN(sMIN(endParamIdxA, endParamIdxB), endParamIdxC);
   sSI paramIdxRelA = ((sSI)paramIdx) - _snapshotA->base_param_idx;
   sSI paramIdxRelB = ((sSI)paramIdx) - _snapshotB->base_param_idx;
   sSI paramIdxRelC = ((sSI)paramIdx) - _snapshotC->base_param_idx;
   rr_replay_param_t *param = Drr_replay_params(_replay) + paramIdx;
   while(paramIdx < endParamIdx)
   {
      if(paramIdxRelA >= 0 && paramIdxRelB >= 0 && paramIdxRelC >= 0)
      {
         const rr_param_t *srcParamA = _snapshotA->params + paramIdxRelA;
         const rr_param_t *srcParamB = _snapshotB->params + paramIdxRelB;
         const rr_param_t *srcParamC = _snapshotC->params + paramIdxRelC;
         sF32 springSpd;
         sF32 springDcy;

         if(srcParamA->type == srcParamB->type && srcParamA->type == srcParamC->type)
         {
            sF32 tNext, tEnd;
            sF32 f;

            Dprintfreplayvvv("[>>>] lerp3 paramIdx=%u (end=%u) idxRelA=%d/%u idxRelB=%d/%u idxRelC=%d/%u\n", paramIdx, endParamIdx, paramIdxRelA, _snapshotA->num_param_values, paramIdxRelB, _snapshotB->num_param_values, paramIdxRelC, _snapshotC->num_param_values);

            if(NULL != _snapshotA->param_curve)
            {
               const sF32 enumNorm = ((sF32)paramIdxRelA) / _snapshotA->num_param_values;
               tNext = loc_rr_apply_param_curve(_snapshotA->param_curve, _tNext, enumNorm);
               // Dprintf("xxx paramIdx=%u A param_curve enumNorm=%f\n", paramIdx, enumNorm);
            }
            else
            {
               tNext = _tNext;
            }

            if(NULL != _snapshotB->param_curve)
            {
               const sF32 enumNorm = ((sF32)paramIdxRelB) / _snapshotB->num_param_values;
               tEnd = loc_rr_apply_param_curve(_snapshotB->param_curve, _tEnd, enumNorm);
            }
            else
            {
               tEnd = _tEnd;
            }

            if(0.0f != _snapshotB->interpolation->spring_spd)
               springSpd = loc_rr_lerpf(_snapshotA->interpolation->spring_spd,
                                        _snapshotB->interpolation->spring_spd,
                                        loc_rr_smoothstepf(tEnd)
                                        );
            else
               springSpd = _snapshotA->interpolation->spring_spd;

            if(0.0f != _snapshotB->interpolation->spring_dcy)
               springDcy = loc_rr_lerpf(_snapshotA->interpolation->spring_dcy,
                                        _snapshotB->interpolation->spring_dcy,
                                        loc_rr_smoothstepf(tEnd)
                                        );
            else
               springDcy = _snapshotA->interpolation->spring_dcy;

            if(0.0f != _snapshotC->interpolation->spring_spd)
               springSpd = loc_rr_lerpf(springSpd,
                                        _snapshotC->interpolation->spring_spd,
                                        loc_rr_smoothstepf(tNext)
                                        );

            if(0.0f != _snapshotC->interpolation->spring_dcy)
               springDcy = loc_rr_lerpf(springDcy,
                                        _snapshotC->interpolation->spring_dcy,
                                        loc_rr_smoothstepf(tNext)
                                        );

            switch(srcParamA->type)
            {
               default:
                  break;

               case RR_TYPE_FLOAT:
                  f = loc_rr_lerpf(loc_rr_lerpf(srcParamA->value.f32,
                                                srcParamB->value.f32,
                                                tEnd
                                                ),
                                   srcParamC->value.f32,
                                   tNext
                                   );

                  // if(15 == paramIdx)
                  // {
                  //    Dprintf("xxx lerp3: A=%f B=%f C=%f tEnd=%f tNext=%f => %f\n", srcParamA->value.f32, srcParamB->value.f32, srcParamC->value.f32, tEnd, tNext, f);
                  // }
                  loc_rr_set_parameter_float(param,
                                             f,
                                             springSpd,
                                             springDcy
                                             );
                  break;

               case RR_TYPE_FLOAT_ANG_DEG:
                  loc_rr_set_parameter_float(param,
                                             loc_rr_lerp_cyclic_f(loc_rr_lerp_cyclic_f(srcParamA->value.f32,
                                                                                       srcParamB->value.f32,
                                                                                       360.0f,
                                                                                       tEnd
                                                                                       ),
                                                                  srcParamC->value.f32,
                                                                  360.0f,
                                                                  tNext
                                                                  ),
                                             springSpd,
                                             springDcy
                                             );
                  break;

               case RR_TYPE_FLOAT_ANG_RAD:
                  loc_rr_set_parameter_float(param,
                                             loc_rr_lerp_cyclic_f(loc_rr_lerp_cyclic_f(srcParamA->value.f32,
                                                                                       srcParamB->value.f32,
                                                                                       sM_TAUf,
                                                                                       tEnd
                                                                                       ),
                                                                  srcParamC->value.f32,
                                                                  sM_TAUf,
                                                                  tNext
                                                                  ),
                                             springSpd,
                                             springDcy
                                             );
                  break;

               case RR_TYPE_FLOAT_COORD:
                  loc_rr_set_parameter_float(param,
                                             loc_rr_lerpf(loc_rr_lerpf(srcParamA->value.f32,
                                                                       srcParamB->value.f32,
                                                                       tEnd
                                                                       ),
                                                          srcParamC->value.f32,
                                                          tNext
                                                          ),
                                             springSpd,
                                             springDcy
                                             );
                  break;

               case RR_TYPE_INT:
                  loc_rr_set_parameter_int(param,
                                           (sUI)roundf(loc_rr_lerpf(roundf(loc_rr_lerpf((sF32)srcParamA->value.s32,
                                                                                        (sF32)srcParamB->value.s32,
                                                                                        tEnd
                                                                                        )
                                                                           ),
                                                                    (sF32)srcParamC->value.s32,
                                                                    tNext
                                                                    )
                                                       )
                                           );
                  break;

               case RR_TYPE_INT_COLOR:
                  loc_rr_set_parameter_int(param,
                                           loc_rr_lerp_argb32(loc_rr_lerp_argb32(srcParamA->value.u32,
                                                                                 srcParamB->value.u32,
                                                                                 (sU16)(tEnd * 256)
                                                                                 ),
                                                              srcParamC->value.u32,
                                                              (sU16)(tNext * 256)
                                                              )
                                           );
                  break;

               case RR_TYPE_INT_BITMASK:
                  loc_rr_set_parameter_int(param,
                                           (tNext >= 0.5f)
                                           ? srcParamC->value.u32
                                           : ((tEnd >= 0.5f)
                                              ? srcParamB->value.u32
                                              : srcParamA->value.u32
                                              )
                                           );
                  break;

               case RR_TYPE_INT_ENUM:
                  break;
            }
         } // if same type
      } // if valid paramIdxRel*

      // Next param
      param++;
      paramIdx++;
      paramIdxRelA++;
      paramIdxRelB++;
      paramIdxRelC++;
   }
}

// ---------------------------------------------------------------------------- loc_rr_updateclip_nofadeinout
static void loc_rr_updateclip_nofadeinout(rr_replay_t             *_replay,
                                          const rr_replay_track_t *_replayTrack,
                                          const rr_clip_t         *_clip,
                                          const rr_snapshot_t     *_snapshot
                                          ) {
   // play position is not within fade-in / fade-out region

   sF32 tClip  = ((sF32)(_replay->pos - _clip->start)) / (_clip->end - _clip->start);
   Dprintfreplayvvv("[>>>] NOFADEINOUT: replay->pos=%u clip->start=%u clip->end=%u => tClip=%f\n", _replay->pos, _clip->start, _clip->end, tClip);

   sF32 tEnd;

   const rr_snapshot_t *snapshotEnd = _snapshot->snapshot_end;

   if(NULL != snapshotEnd && RR_INTERPOL_NONE != snapshotEnd->interpolation->mode)
   {
      // Interpolate between start and end snapshots (outside of fade region)
      // trace "xxx start-end  tEnd="+tEnd;
      tEnd =
         (RR_CURVE_CLIP == snapshotEnd->curve_mode) ? tClip
         : (RR_CURVE_FADE_IN == snapshotEnd->curve_mode) ? 1.0f
         : (RR_CURVE_FADE_OUT == snapshotEnd->curve_mode) ? 0.0f
         : (RR_CURVE_FADE_INOUT == snapshotEnd->curve_mode) ? 1.0f
         : 0.0f
         ;
      if(!snapshotEnd->b_curve_post)
         tEnd = loc_rr_snapshot_apply_curve(snapshotEnd, tEnd);
      tEnd = loc_rr_apply_interpolation(snapshotEnd->interpolation, tEnd);
      if(snapshotEnd->b_curve_post)
         tEnd = loc_rr_snapshot_apply_curve(snapshotEnd, tEnd);

      loc_rr_interpolate_parameter_values(_replay,
                                          _snapshot,
                                          snapshotEnd,
                                          tEnd
                                          );
   }
   else
   {
      // Outside of fade region, no next+end clips
      loc_rr_set_parameter_values(_replay, _snapshot);
   }
}

// ---------------------------------------------------------------------------- loc_rr_updateclip_fadein
static void loc_rr_updateclip_fadein(rr_replay_t             *_replay,
                                     const rr_replay_track_t *_replayTrack,
                                     const rr_clip_t         *_clip,
                                     const rr_snapshot_t     *_snapshot,
                                     const rr_snapshot_t     *_snapshotPrevClip
                                     ) {
   // play position is within fade-in region
   // 'snapshotPrevClip' must be != NULL && snapshot->interpolation->mode must be != RR_INTERPOL_NONE

   sF32 tClip = ((sF32)(_replay->pos - _clip->start)) / (_clip->end - _clip->start);
   Dprintfreplayvvv("[>>>] FADEIN: replay->pos=%u clip->start=%u clip->end=%u => tClip=%f\n", _replay->pos, _clip->start, _clip->end, tClip);

   sF32 tEnd, tPrev;

   const rr_snapshot_t *snapshotEnd = _snapshot->snapshot_end;
   const sF32 tFadeIn = _replayTrack->fade_t_in;

   tPrev =
      (RR_CURVE_CLIP == _snapshot->curve_mode) ? tClip
      : (RR_CURVE_FADE_IN  == _snapshot->curve_mode) ? tFadeIn
      : (RR_CURVE_FADE_OUT == _snapshot->curve_mode) ? -1.0f
      : (RR_CURVE_FADE_INOUT == _snapshot->curve_mode) ? tFadeIn
      : 0.0f
      ;
   if(tPrev >= 0.0f)
   {
      if(!_snapshot->b_curve_post)
         tPrev = loc_rr_snapshot_apply_curve(_snapshot, tPrev);
      tPrev = loc_rr_apply_interpolation(_snapshot->interpolation, tPrev);
      if(_snapshot->b_curve_post)
         tPrev = loc_rr_snapshot_apply_curve(_snapshot, tPrev);
   }
   else
   {
      tPrev = loc_rr_apply_interpolation(_snapshot->interpolation, tFadeIn);
   }
   // Dprintf("xxx tPrev=%f\n", tPrev);
   tPrev = 1.0f - tPrev;

   // if(null != snapshotEnd)
   // trace "xxx tFadeOut="+tFadeOut+" tEnd="+tEnd+" fadeType="+fadeType+" snapshotNextClip="+#(_snapshotNextClip)+" snapshot.interpolation_mode="+_snapshot.interpolation_mode;

   if(NULL != snapshotEnd && RR_INTERPOL_NONE != snapshotEnd->interpolation->mode)
   {
      // Interpolate between start-end and next-clip snapshots
      tEnd =
         (RR_CURVE_CLIP == snapshotEnd->curve_mode) ? tClip
         : (RR_CURVE_FADE_IN == snapshotEnd->curve_mode) ? tFadeIn
         : (RR_CURVE_FADE_OUT == snapshotEnd->curve_mode) ? 0.0f
         : (RR_CURVE_FADE_INOUT == snapshotEnd->curve_mode) ? tFadeIn
         : 0.0f
         ;
      if(!snapshotEnd->b_curve_post)
         tEnd = loc_rr_snapshot_apply_curve(snapshotEnd, tEnd);
      // Dprintf("xxx  pre lerp3: snapshotEnd->curve_mode=%u interpolation->mode=%u tEnd=%f\n", snapshotEnd->curve_mode, snapshotEnd->interpolation->mode, tEnd);
      if(snapshotEnd->b_curve_post)
         tEnd = loc_rr_snapshot_apply_curve(snapshotEnd, tEnd);
      tEnd = loc_rr_apply_interpolation(snapshotEnd->interpolation, tEnd);

      loc_rr_interpolate_parameter_values_start_end_next(_replay,
                                                         _snapshot,
                                                         snapshotEnd,
                                                         _snapshotPrevClip,
                                                         tEnd,
                                                         tPrev
                                                         );
   }
   else
   {
      // Interpolate between start and next-clip snapshots (within fade region)
      loc_rr_interpolate_parameter_values(_replay,
                                          _snapshot,
                                          _snapshotPrevClip,
                                          tPrev
                                          );
   }
}

// ---------------------------------------------------------------------------- loc_rr_updateclip_fadeout
static void loc_rr_updateclip_fadeout(rr_replay_t             *_replay,
                                      const rr_replay_track_t *_replayTrack,
                                      const rr_clip_t         *_clip,
                                      const rr_snapshot_t     *_snapshot,
                                      const rr_snapshot_t     *_snapshotNextClip
                                      ) {
   // play position is within fade-out region
   // 'snapshotNextClip' must be != NULL && snapshot->interpolation->mode must be != RR_INTERPOL_NONE

   sF32 tClip  = ((sF32)(_replay->pos - _clip->start)) / (_clip->end - _clip->start);
   Dprintfreplayvvv("[>>>] FADEOUT: replay->pos=%u clip->start=%u clip->end=%u => tClip=%f\n", _replay->pos, _clip->start, _clip->end, tClip);

   sF32 tEnd, tNext;

   const rr_snapshot_t *snapshotEnd = _snapshot->snapshot_end;
   const sF32 tFadeOut = _replayTrack->fade_t_out;

   tNext =
      (RR_CURVE_CLIP == _snapshot->curve_mode) ? tClip
      : (RR_CURVE_FADE_IN  == _snapshot->curve_mode) ? -1.0f
      : (RR_CURVE_FADE_OUT == _snapshot->curve_mode) ? tFadeOut
      : (RR_CURVE_FADE_INOUT == _snapshot->curve_mode) ? tFadeOut
      : 0.0f
      ;
   if(tNext >= 0.0f)
   {
      if(!_snapshot->b_curve_post)
         tNext = loc_rr_snapshot_apply_curve(_snapshot, tNext);
      tNext = loc_rr_apply_interpolation(_snapshot->interpolation, tNext);
      if(_snapshot->b_curve_post)
         tNext = loc_rr_snapshot_apply_curve(_snapshot, tNext);
   }
   else
   {
      tNext = loc_rr_apply_interpolation(_snapshot->interpolation, tFadeOut);
   }

   // if(null != snapshotEnd)
   // trace "xxx tFadeOut="+tFadeOut+" tEnd="+tEnd+" fadeType="+fadeType+" snapshotNextClip="+#(_snapshotNextClip)+" snapshot.interpolation_mode="+_snapshot.interpolation_mode;

   if(NULL != snapshotEnd && RR_INTERPOL_NONE != snapshotEnd->interpolation->mode)
   {
      // Interpolate between start-end and next-clip snapshots
      tEnd =
         (RR_CURVE_CLIP == snapshotEnd->curve_mode) ? tClip
         : (RR_CURVE_FADE_IN == snapshotEnd->curve_mode) ? 1.0f
         : (RR_CURVE_FADE_OUT == snapshotEnd->curve_mode) ? tFadeOut
         : (RR_CURVE_FADE_INOUT == snapshotEnd->curve_mode) ? tFadeOut
         : 0.0f
         ;
      if(!snapshotEnd->b_curve_post)
         tEnd = loc_rr_snapshot_apply_curve(snapshotEnd, tEnd);
      // Dprintf("xxx  pre lerp3: snapshotEnd->curve_mode=%u interpolation->mode=%u tEnd=%f\n", snapshotEnd->curve_mode, snapshotEnd->interpolation->mode, tEnd);
      if(snapshotEnd->b_curve_post)
         tEnd = loc_rr_snapshot_apply_curve(snapshotEnd, tEnd);
      tEnd = loc_rr_apply_interpolation(snapshotEnd->interpolation, tEnd);

      loc_rr_interpolate_parameter_values_start_end_next(_replay,
                                                         _snapshot,
                                                         snapshotEnd,
                                                         _snapshotNextClip,
                                                         tEnd,
                                                         tNext
                                                         );
   }
   else
   {
      // Interpolate between start and next-clip snapshots (within fade region)
      loc_rr_interpolate_parameter_values(_replay,
                                          _snapshot,
                                          _snapshotNextClip,
                                          tNext
                                          );
   }
}

// ---------------------------------------------------------------------------- loc_rr_process_springs
static void loc_rr_process_springs(rr_replay_t *_replay, sF32 _dt) {
   const rr_project_t *proj = _replay->project;
   rr_replay_param_t *param = Drr_replay_params(_replay);
   const sUI numParams = proj->num_params;

   Dprintfreplayv("[>>>] loc_rr_process_springs: dt=%f numParams=%u\n", _dt, numParams);

   for(sUI paramIdx = 0u; paramIdx < numParams; paramIdx++) {

      if(RR_IS_FLOAT(param->type))
      {
         // Dprintf("xxx loc_rr_process_springs: [%u] dst=%f cur=%f\n", paramIdx, param->spring_dst, param->value.f32);

         if(param->spring_dst != param->value.f32)
         {
            if(param->spring_spd > 0.0f)
            {
               param->cur_spd += (param->spring_dst - param->value.f32) * param->spring_spd * _dt;
               param->value.f32 += param->cur_spd * _dt;
               param->cur_spd *= powf(param->spring_dcy, _dt);
               // param->cur_spd *= param->spring_dcy;
            }
            else
            {
               param->value.f32 = param->spring_dst;
            }
         }
      }

      // Next param
      param++;
   }
}

// ---------------------------------------------------------------------------- rr_init
sBool rr_init(void) {
   // (todo) sine table ?
   return RR_TRUE;
}

// ---------------------------------------------------------------------------- rr_exit
void rr_exit(void) {
}

// ---------------------------------------------------------------------------- rr_new_project_from_data
rr_project_handle_t rr_new_project_from_data(const void *_exportData, const sUI _exportDataSz) {
   rr_project_t *proj = RR_MALLOC_FXN(sizeof(rr_project_t));
   if(NULL != proj)
   {
      sUI i;
      sU8 flags;
      sU8 ver;
      sBool b8BitIndices;
      sBool bFP16;
      rr_buffer_t ifs;

      loc_rr_mem_clear(proj, sizeof(rr_project_t));
      loc_rr_buffer_init(&ifs, _exportData, _exportDataSz);

      flags = loc_rr_buffer_u8(&ifs);

      if(flags & RR_PROJ_VERSION)
         ver = loc_rr_buffer_u8(&ifs);
      else
         ver = 1u;

      if(flags & RR_PROJ_BPM)
         proj->bpm = loc_rr_buffer_u12(&ifs) * (1.0f / 8);
      else
         proj->bpm = 120.0f;

      if(1u != ver)
      {
         Dprintferror("[---] rr_new_from_data: expected ver=1 (have=%u)\n", ver);
         rr_delete_project(proj);
         return NULL;
      }

      // (note) expect TINY flag
      // (todo) add support for 'large' format (16-bit aligned, e.g. Amiga)
      if(RR_PROJ_TINY != (flags & RR_PROJ_TINY))
      {
         Dprintferror("[---] rr_new_from_data: expected RR_PROJ_TINY\n");
         rr_delete_project(proj);
         return NULL;
      }

      b8BitIndices = (0u != (flags & RR_PROJ_8BITINDICES));
      bFP16        = (0u != (flags & RR_PROJ_FP16));

      // Read interpolations
      {
         const sUI numInterpolations = b8BitIndices ? loc_rr_buffer_u8(&ifs) : loc_rr_buffer_u12(&ifs);
         rr_interpolation_t *ipol;
         Dprintfread("[dbg] read numInterpolations=%u\n", numInterpolations);
         ipol = proj->interpolations = RR_MALLOC_FXN(sizeof(rr_interpolation_t) * numInterpolations);
         for(i = 0u; i < numInterpolations; i++)
         {
            ipol->mode = loc_rr_buffer_u4(&ifs);
            ipol->arg  = loc_rr_buffer_s8(&ifs) * (1.0f / 127.0f);
            ipol->spring_spd  = loc_rr_buffer_u8(&ifs) * (1.0f/(4 * 17.7827941004f));
            ipol->spring_spd *= ipol->spring_spd;
            ipol->spring_spd *= ipol->spring_spd;
            ipol->spring_dcy = loc_rr_buffer_u8(&ifs) * (1.0f / 255.0f);
            Dprintfreadv("[trc] read interpol[%u] spring spd=%f dcy=%f\n", i, ipol->spring_spd, ipol->spring_dcy);

            // Next interpolation
            ipol++;
         }
      }

      // Read curves
      {
         const sUI numCurves = b8BitIndices ? loc_rr_buffer_u8(&ifs) : loc_rr_buffer_u12(&ifs);
         rr_curve_t *curve;
         Dprintfread("[dbg] numCurves=%u\n", numCurves);
         curve = proj->curves = RR_MALLOC_FXN(sizeof(rr_curve_t) * numCurves);
         for(i = 0u; i < numCurves; i++)
         {
            sF32 *df;
            // Num seg
            const sUI numSeg = loc_rr_buffer_u8(&ifs);
            curve->num_seg = numSeg;
            // Out exponent  (0..255) => (0..15.9375)
            curve->out_exp = loc_rr_buffer_u8(&ifs) * (16.0f / 255);
            Dprintfvv("[trc] read curve[%u] numSeg=%u out_exp=%f\n", i, numSeg, curve->out_exp);
            // Segments
            df = curve->segments = RR_MALLOC_FXN(numSeg * 6u * sizeof(sF32));
            for(sUI segIdx = 0u; segIdx < numSeg;)
            {
               if(++segIdx > 1u)
               {
                  if(segIdx < numSeg)
                  {
                     // p1x 0..255 => (0..1)
                     *df++ = loc_rr_buffer_u8(&ifs) * (1.0f / 255);
                  }
                  else
                  {
                     *df++ = 1.0f;  // end p1x
                  }
               }
               else
               {
                  *df++ = 0.0f;  // start p1x
               }

               // p1y -128..127 => (-2..1.984375)
               *df++ = loc_rr_buffer_s8(&ifs) * (1.0f / (128.0f/2));

               if(segIdx < numSeg)
               {
                  // c1x 0..255 => (0..1)
                  *df++ = loc_rr_buffer_u8(&ifs) * (1.0f / 255);

                  // c1y -128..127 => (-2..1.984375)
                  *df++ = loc_rr_buffer_s8(&ifs) * (1.0f / (128.0f/2));

                  // c2x 0..255 => (0..1)
                  *df++ = loc_rr_buffer_u8(&ifs) * (1.0f / 255);

                  // c2y -128..127 => (-2..1.984375)
                  *df++ = loc_rr_buffer_s8(&ifs) * (1.0f / (128.0f/2));
               }
            }

            loc_rr_curve_calc(curve);

            // Next curve
            curve++;
         }
      }

      // Read param types
      {
         const sUI numParams = proj->num_params = loc_rr_buffer_u12(&ifs);
         rr_param_t *param;
         Dprintfread("[dbg] numParams=%u\n", numParams);
         param = proj->params = RR_MALLOC_FXN(sizeof(rr_param_t) * numParams);
         for(i = 0u; i < numParams; i++)
         {
            param->type = loc_rr_buffer_u4(&ifs);

            // Next param
            param++;
         }

         // Read param default values
         param = proj->params;
         for(i = 0u; i < numParams; i++)
         {
            if(RR_IS_FLOAT(param->type))
            {
               param->value.f32 =
                  bFP16
                  ? loc_rr_buffer_f32_from_f16(&ifs)
                  : loc_rr_buffer_f32(&ifs)
                  ;
            }
            else
            {
               param->value.u32 = loc_rr_buffer_u32(&ifs);
               Dprintfreadvv("[>>>] read param[%u] default value 0x%08x\n", i, param->value.u32);
            }

            // Next param
            param++;
         }
      }

      // Read snapshots
      {
         const sUI numSnapshots = b8BitIndices ? loc_rr_buffer_u8(&ifs) : loc_rr_buffer_u12(&ifs);
         rr_snapshot_t *snapshot;
         sUI totalNumParamValues = 0u;
         Dprintfread("[trc] numSnapshots=%u\n", numSnapshots);
         snapshot = proj->snapshots = RR_MALLOC_FXN(sizeof(rr_snapshot_t) * numSnapshots);
         loc_rr_mem_clear(proj->snapshots, sizeof(rr_snapshot_t) * numSnapshots);
         for(i = 0u; i < numSnapshots; i++)
         {
            const sU8 flags = loc_rr_buffer_u8(&ifs);  // RR_SNAPSHOT_xxx
            sU8 interpolationIdx;
            sU8 curveIdx;
            sU8 paramCurveIdx;
            sUI numMaskDWords;
            rr_param_t *param;
            sU32 paramMasks[16];
            sUI numParamValuesRead = 0u;

            if(flags & RR_SNAPSHOT_ENABLE_END)
            {
               const sU8 snapshotEndIdx = b8BitIndices ? loc_rr_buffer_u8(&ifs) : loc_rr_buffer_u12(&ifs);
               snapshot->snapshot_end = &proj->snapshots[snapshotEndIdx];
            }

            interpolationIdx = b8BitIndices ? loc_rr_buffer_u8(&ifs) : loc_rr_buffer_u12(&ifs);
            snapshot->interpolation = &proj->interpolations[interpolationIdx];

            snapshot->b_curve_post = (0u != (flags & RR_SNAPSHOT_CURVE_POST));

            if(flags & RR_SNAPSHOT_CURVE)
            {
               snapshot->curve_mode = loc_rr_buffer_u4(&ifs);
               curveIdx = b8BitIndices ? loc_rr_buffer_u8(&ifs) : loc_rr_buffer_u12(&ifs);
               snapshot->curve = &proj->curves[curveIdx];
            }

            if(flags & RR_SNAPSHOT_PARAM_CURVE)
            {
               paramCurveIdx = b8BitIndices ? loc_rr_buffer_u8(&ifs) : loc_rr_buffer_u12(&ifs);
               snapshot->param_curve = &proj->curves[paramCurveIdx];
            }

            // Read param values
            if(flags & RR_SNAPSHOT_PARAM_VALUES)
            {
               const sSI bHaveMask = (0u != (flags & RR_SNAPSHOT_PARAM_MASK));
               const sUI numParamValues = snapshot->num_param_values = loc_rr_buffer_u8(&ifs) + 1u;
               snapshot->base_param_idx = loc_rr_buffer_u12(&ifs);
               Dprintfreadvvv("[>>>] read snapshot baseParamIdx=%u numParamValues=%u\n", snapshot->base_param_idx, numParamValues);

               param = RR_MALLOC_FXN(sizeof(rr_param_t) * numParamValues);
               snapshot->params = param;

               if(bHaveMask)
               {
                  // Read num masks
                  numMaskDWords = 1u + loc_rr_buffer_u4(&ifs);

                  // Read mask(s)
                  for(sUI i = 0u; i < numMaskDWords; i++)
                     paramMasks[i] = loc_rr_buffer_u32(&ifs);
               }
               else
               {
                  numMaskDWords = 16u;
               }

               // Param values
               {
                  const rr_param_t *paramSrc = (proj->params + snapshot->base_param_idx);
                  sUI paramIdxRel = 0u;
                  for(sUI i = 0u; i < numMaskDWords && paramIdxRel < numParamValues; i++)
                  {
                     const sU32 bitMask = bHaveMask ? paramMasks[i] : 0xFFFFFFFFu;
                     Dprintfreadvvv("[>>>] read param bitMask=0x%08x (i=%u) paramIdxRel=%u numParamValues=%u\n", bitMask, i, paramIdxRel, numParamValues);

                     for(sUI bitIdx = 0u; bitIdx < 32u && paramIdxRel < numParamValues; bitIdx++)
                     {
                        if(bitMask & (1u << bitIdx))
                        {
                           param->type = paramSrc->type;
                           if(param->type >= RR_TYPE_INT)
                           {
                              param->value.u32 = loc_rr_buffer_u32(&ifs);
                              Dprintfreadvvv("[>>>] read paramIdxRel=%u(abs=%u) u=0x%08x\n", paramIdxRel, (paramIdxRel + snapshot->base_param_idx), param->value.u32);
                           }
                           else if(bFP16)
                           {
                              param->value.f32 = loc_rr_buffer_f32_from_f16(&ifs);
                              Dprintfreadvvv("[>>>] read paramIdxRel=%u(abs=%u) f=%f\n", paramIdxRel, (paramIdxRel + snapshot->base_param_idx), param->value.f32);
                           }
                           else
                           {
                              param->value.f32 = loc_rr_buffer_f32(&ifs);
                           }
                           numParamValuesRead++;
                        }
                        else
                        {
                           Dprintfreadvvv("[>>>] read RR_TYPE_NONE paramIdxRel=%u\n", paramIdxRel);
                           param->type = RR_TYPE_NONE;
                           param->value.u32 = 0u;
                        }

                        // Next parameter
                        param++;
                        paramSrc++;
                        paramIdxRel++;
                     }
                  }
               }

               totalNumParamValues += numParamValuesRead;

            } // if RR_SNAPSHOT_PARAM_VALUES

            Dprintfreadv("[trc] read snapshot[%u] curve_mode=%u\n", i, snapshot->curve_mode);

            // Next snapshot
            snapshot++;
         }
         Dprintfreadv("[trc] totalNumParamValues=%u\n", totalNumParamValues);
      }

      // Read timeline
      {
         sUI numTracks;
         rr_track_t *track;
         rr_clip_t *clip;
         sUI snapshotIdx;
         sUI totalNumClips = 0u;

         // [31Aug2026] loop_start is now always 0
         // // proj->loop_start = loc_rr_buffer_u12(&ifs) * 256u;
         proj->loop_end   = loc_rr_buffer_u12(&ifs) * 256u;

         numTracks = proj->num_tracks = 1u + loc_rr_buffer_u4(&ifs);  // 1..16 tracks
         track = proj->tracks = RR_MALLOC_FXN(sizeof(rr_track_t) * numTracks);
         loc_rr_mem_clear(proj->tracks, sizeof(rr_track_t) * numTracks);

         for(sUI trackIdx = 0u; trackIdx < numTracks; trackIdx++)
         {
            sSI lastSnapshotIdx = -1;
            sUI lastEnd = 0u;
            sUI lastLen = 0u;
            const sUI numClips = track->num_clips = loc_rr_buffer_u8(&ifs);
            clip = track->clips = RR_MALLOC_FXN(sizeof(rr_clip_t) * numClips);
            loc_rr_mem_clear(track->clips, sizeof(rr_clip_t) * numClips);

            for(sUI clipIdx = 0u; clipIdx < numClips; clipIdx++)
            {
               sUI clipFlags = loc_rr_buffer_u8(&ifs);

               Dprintfreadvvv("[>>>] track[%u].clip[%u] flags=0x%02x\n", trackIdx, clipIdx, clipFlags);

               if(0u != (clipFlags & RR_CLIP_POS_END))
               {
                  clip->start = lastEnd;
               }
               else
               {
                  if(0u != (clipFlags & RR_CLIP_START_QUARTER8))
                     clip->start = loc_rr_buffer_u8(&ifs) * RR_UNITS_PER_QUARTER;
                  else
                     clip->start = loc_rr_buffer_u12(&ifs) * 256u;
               }

               if(0u != (clipFlags & RR_CLIP_LEN_REPEAT))
               {
                  clip->end = clip->start + lastLen;
               }
               else
               {
                  if(0u != (clipFlags & RR_CLIP_END_QUARTER8))
                     clip->end = loc_rr_buffer_u8(&ifs) * RR_UNITS_PER_QUARTER;
                  else
                     clip->end = loc_rr_buffer_u12(&ifs) * 256u;
               }

               switch(clipFlags & RR_CLIP_SNAPSHOT_TYPE_MASK)
               {
                  default:
                  case RR_CLIP_SNAPSHOT_TYPE_ABS:
                     if(b8BitIndices)
                        snapshotIdx = loc_rr_buffer_u8(&ifs);
                     else
                        snapshotIdx = loc_rr_buffer_u12(&ifs);
                     break;

                  case RR_CLIP_SNAPSHOT_TYPE_INC:
                     snapshotIdx = (sUI)(lastSnapshotIdx + 1);
                     break;

                  case RR_CLIP_SNAPSHOT_TYPE_DELTA4:
                     snapshotIdx = (sUI)(lastSnapshotIdx + (sSI)loc_rr_buffer_s4(&ifs));
                     break;
               }

               clip->snapshot = &proj->snapshots[snapshotIdx];

               if(0u != (clipFlags & RR_CLIP_FADE_IN))
                  clip->fade_in_beats = loc_rr_buffer_u8(&ifs) * (1.0f / 4);

               if(0u != (clipFlags & RR_CLIP_FADE_OUT))
                  clip->fade_out_beats = loc_rr_buffer_u8(&ifs) * (1.0f / 4);

               // Next clip
               lastSnapshotIdx = snapshotIdx;
               lastEnd = clip->end;
               lastLen = (clip->end - clip->start);
               clip++;
            }

            totalNumClips += numClips;

            // Next track
            track++;
         }

         Dprintfread("[dbg] totalNumClips=%u\n", totalNumClips);
      }
      Dprintfsuccess("[+++] project loaded (ifs.offset=%u)\n", ifs.io_offset);
   }
   return (rr_project_handle_t)proj;
}

// ---------------------------------------------------------------------------- rr_delete_project
void rr_delete_project(rr_project_handle_t _project) {
   if(NULL != _project)
   {
      rr_project_t *proj = (rr_project_t*)_project;

      // Free interpolations
      RR_FREE_FXN(proj->interpolations);
      proj->interpolations = NULL;

      // Free curves
      for(sUI i = 0u; i < proj->num_curves; i++)
      {
         RR_FREE_FXN(proj->curves[i].segments);
         proj->curves[i].segments = NULL;
      }
      RR_FREE_FXN(proj->curves);
      proj->curves = NULL;

      // Free snapshot params
      for(sUI i = 0u; i < proj->num_snapshots; i++)
      {
         rr_snapshot_t *snapshot = &proj->snapshots[i];
         RR_FREE_FXN(snapshot->params);
         snapshot->params = NULL;
      }

      // Free snapshots
      RR_FREE_FXN(proj->snapshots);
      proj->snapshots = NULL;

      // Free timeline project
      RR_FREE_FXN(proj);
   }
}

// ---------------------------------------------------------------------------- rr_new_replay_from_project
rr_replay_handle_t rr_new_replay_from_project(rr_project_handle_t _project) {
   rr_replay_t *replay = NULL;
   if(NULL != _project)
   {
      rr_project_t *project = (rr_project_t*)_project;
      const sUI totalSz =
         sizeof(rr_replay_t)
         + sizeof(rr_replay_track_t) * project->num_tracks
         + sizeof(rr_replay_param_t) * project->num_params
         ;
      replay = RR_MALLOC_FXN(totalSz);
      if(NULL != replay)
      {
         loc_rr_mem_clear(replay, totalSz);
         replay->project = project;

         // Invalidate clip index hints
         {
            rr_replay_track_t *replayTracks = Drr_replay_tracks(replay);
            for(sUI trackIdx = 0u; trackIdx < project->num_tracks; trackIdx++)
               replayTracks[trackIdx].clip_idx_hint = -1;
         }

         // Copy param types and default values
         {
            rr_replay_param_t *d = Drr_replay_params(replay);
            const rr_param_t *s = (const rr_param_t*)project->params;
            for(sUI paramIdx = 0u; paramIdx < project->num_params; paramIdx++)
            {
               d->type       = s->type;
               if(!RR_IS_FLOAT(s->type))
               {
                  Dprintfreplayv("[dbg] copy param[%u] INT default val 0x%08x  s->type=%u\n", paramIdx, s->value.u32, s->type);
               }
               d->value.u32  = s->value.u32;
               d->spring_dst = d->value.f32;
               d->spring_spd = 0.0f;
               d->spring_dcy = 0.0f;
               d->cur_spd    = 0.0f;

               // Next param
               d++;
               s++;
            }
         }
      }
   }
   return replay;
}

// ---------------------------------------------------------------------------- rr_delete_replay
void rr_delete_replay(rr_replay_handle_t _replay) {
   rr_replay_t *replay = (rr_replay_t*)_replay;
   if(NULL != replay)
   {
      replay->project = NULL;

      // Free timeline project
      RR_FREE_FXN(replay);
   }
}

// ---------------------------------------------------------------------------- rr_process
void rr_process(rr_replay_handle_t _replay, sF32 _deltaTimeMilliseconds) {
   rr_replay_t *replay = (rr_replay_t*)_replay;
   const rr_project_t *proj = replay->project;

   const sF32 numMSPerUnit = (1000.0f * 60.0f) / (proj->bpm * RR_DEFAULT_NUM_UNITS_PER_BEAT);
   const sF32 dt = _deltaTimeMilliseconds / (1000.0f/60.0f)/*ref fps*/;

   sBool bSeek = RR_FALSE;
   sBool bClipStarted;

   replay->num_tick_ms_left -= _deltaTimeMilliseconds;

   Dprintfreplayv("[trc] process: pos=%u deltaTimeMS=%f dt=%f\n", replay->pos, _deltaTimeMilliseconds, dt);

   while(replay->num_tick_ms_left <= 0.0f)
   {
      const rr_clip_t *clip;
      const rr_clip_t *clipPrev;
      const rr_clip_t *clipNext;
      const rr_snapshot_t *snapshot;
      const rr_snapshot_t *snapshotPrevClip;
      const rr_snapshot_t *snapshotNextClip;
      const rr_track_t *track = proj->tracks;
      rr_replay_track_t *replayTrack, *replayTracks = Drr_replay_tracks(replay);
      replayTrack = replayTracks;

      for(sUI trackIdx = 0u; trackIdx < proj->num_tracks; trackIdx++)
      {
         sSI clipIdx;

         Dprintfvvv("[>>>] process trackIdx=%u num_clips=%u\n", trackIdx, track->num_clips);

         if(bSeek)
            replayTrack->clip_idx_hint = -1;

         clipIdx = sMAX(0, replayTrack->clip_idx_hint);
         bClipStarted = RR_FALSE;

         for(;;)
         {
            if(((sUI)clipIdx) < track->num_clips)
            {
               clip = &track->clips[clipIdx];

               Dprintfvvv("[>>>] clipIdx=%u #clips=%u  clip->start=%u end=%u pos=%u\n",
                          clipIdx, track->num_clips, clip->start, clip->end, replay->pos
                          );

               if(clip->start == replay->pos)
               {
                  // Start clip
                  replayTrack->clip_idx_hint = clipIdx;
                  Dprintfreplay("[>>>] start clip range=(%u,%u) trackIdx=%u pos=%u\n",
                                clip->start, clip->end, trackIdx, replay->pos
                                );

                  replayTrack->fade_in_start_units = clip->start;
                  {
                     const sUI clipFadeEnd = clip->start + ((sUI)(clip->fade_in_beats * RR_DEFAULT_NUM_UNITS_PER_BEAT));
                     replayTrack->fade_in_end_units = sMIN(clip->end, clipFadeEnd);
                  }

                  {
                     const sUI clipFadeEnd = clip->end - ((sUI)(clip->fade_out_beats * RR_DEFAULT_NUM_UNITS_PER_BEAT));
                     replayTrack->fade_out_start_units = sMAX(clip->start, clipFadeEnd);
                     replayTrack->fade_out_end_units  = clip->end;
                  }

                  loc_rr_calc_fading(replayTrack, replay->pos);  // calc replayTrack->fade

                  // done by updateClipFading() (e.g. selects correct initial spring settings)
                  // // snapshot.sendParameterValuesSpring();

                  bClipStarted = RR_TRUE;
               }
               else if(clip->end == (replay->pos + 1u))
               {
                  // Stop clip
                  Dprintfreplay("[>>>] stop clip range=(%u,%u) trackIdx=%u pos=%u\n",
                                clip->start, clip->end, trackIdx, replay->pos
                                );
                  replayTrack->clip_idx_hint++;
               }

               if(-1 != replayTrack->clip_idx_hint)
               {
                  if(replay->pos >= clip->start && replay->pos < clip->end)
                  {
                     snapshot = clip->snapshot;

                     // Previous
                     clipPrev = ((clipIdx - 1u) < track->num_clips) ? &track->clips[clipIdx - 1u] : NULL;
                     if(NULL == clipPrev)
                     {
                        clipPrev = loc_rr_track_find_clip_in_range(track, proj->loop_end - 1u, proj->loop_end);
                     }
                     snapshotPrevClip = (NULL != clipPrev) ? clipPrev->snapshot : NULL;

                     // Next
                     clipNext = ((clipIdx + 1u) < track->num_clips) ? &track->clips[clipIdx + 1u] : NULL;
                     // // if(!(NULL != clipNext && clipNext->start == clip->end))
                     if(NULL == clipNext)
                     {
                        clipNext = loc_rr_track_find_clip_in_range(track, proj->loop_start, proj->loop_start + 1u);
                     }
                     snapshotNextClip = (NULL != clipNext) ? clipNext->snapshot : NULL;

                     // Update clip parameters
                     {
                        const sUI fadeType = loc_rr_calc_fading(replayTrack, replay->pos);  // calc replayTrack->fade_t_in/out

                        if( 1u == fadeType && NULL != snapshotPrevClip && RR_INTERPOL_NONE != snapshot->interpolation->mode )
                        {
                           loc_rr_updateclip_fadein(replay, replayTrack, clip, snapshot, snapshotPrevClip);
                        }
                        else if( 2u == fadeType && NULL != snapshotNextClip && RR_INTERPOL_NONE != snapshot->interpolation->mode )
                        {
                           loc_rr_updateclip_fadeout(replay, replayTrack, clip, snapshot, snapshotNextClip);
                        }
                        else
                        {
                           loc_rr_updateclip_nofadeinout(replay, replayTrack, clip, snapshot);
                        }
                     } // update clip parameters

                     break;
                  }
               } // if -1 != clip_idx_hint

               if(bClipStarted && !bSeek)
                  break;
            }
            else
            {
               break;
            }

            // Next track clip
            clipIdx++;
         } // for;;

         // Next track
         track++;
         replayTrack++;

      } // loop tracks

      if(!bSeek)
      {
         // Next tick
         replay->pos++;
         if(proj->loop_start <= replay->pos && replay->pos <= proj->loop_end)
         {
            if(replay->pos == proj->loop_end)
            {
               Dprintfreplay("[>>>] loop (start=%u end=%u => len=%u)\n",
                             proj->loop_start, proj->loop_end, proj->loop_end-proj->loop_start
                             );
               replay->pos = proj->loop_start;

               // Invalidate clip index hints
               for(sUI i = 0u; i < proj->num_tracks; i++)
                  replayTracks[i].clip_idx_hint = -1;
            }
         }
      }

      replay->num_tick_ms_left += numMSPerUnit;

   } // while num_tick_ms_left

   loc_rr_process_springs(replay, dt);
}

// ---------------------------------------------------------------------------- rr_get_float_param
sF32 rr_get_float_param(rr_replay_handle_t _replay, sUI _paramId) {
   sF32 r = 0;
   // Dprintf("xxx rr_get_float_param: replay=%p paramId=%u \n", _replay, _paramId);
   if(NULL != _replay)
   {
      rr_replay_t *replay = (rr_replay_t*)_replay;
      const rr_project_t *proj = replay->project;

      if(_paramId < proj->num_params)
      {
         const rr_replay_param_t *params = Drr_replay_params(replay);
         r = params[_paramId].value.f32;
      }
   }
   return r;
}

// ---------------------------------------------------------------------------- rr_get_int_param
sSI rr_get_int_param(rr_replay_handle_t _replay, sUI _paramId) {
   sSI r = 0;
   if(NULL != _replay)
   {
      rr_replay_t *replay = (rr_replay_t*)_replay;
      const rr_project_t *proj = replay->project;

      if(_paramId < proj->num_params)
      {
         const rr_replay_param_t *params = Drr_replay_params(replay);
         // Dprintf("xxx rr_get_int_param: replay=%p paramId=%u => %d\n", _replay, _paramId, params[_paramId].value.s32);
         r = params[_paramId].value.s32;
      }
   }
   return r;
}

// ---------------------------------------------------------------------------- rr_reset
void rr_reset(rr_replay_handle_t _replay) {
   rr_replay_t *replay = (rr_replay_t*)_replay;
   if(NULL != replay)
   {
      // Rewind to start
      replay->num_tick_ms_left = 0.0f;
      replay->pos = 0u;

      // Reset tracks
      {
         rr_replay_track_t *replayTracks = Drr_replay_tracks(replay);
         for(sUI trackIdx = 0u; trackIdx < replay->project->num_tracks; trackIdx++)
         {
            rr_replay_track_t *replayTrack = &replayTracks[trackIdx];
            replayTrack->clip_idx_hint = -1;
            replayTrack->fade_in_start_units = 0u;
            replayTrack->fade_in_end_units = 0u;
            replayTrack->fade_out_start_units = 0u;
            replayTrack->fade_out_end_units = 0u;
         }
      }
   }
}
