// ----
// ---- file   : replay.h
// ---- author : (c) 2026 Bastian Spiegel <bs@tkscript.de>
// ---- legal  : Distributed under terms of the MIT LICENSE (MIT).
// ----
// ----    Permission is hereby granted, free of charge, to any person obtaining a copy
// ----    of this software and associated documentation files (the "Software"), to deal
// ----    in the Software without restriction, including without limitation the rights
// ----    to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// ----    copies of the Software, and to permit persons to whom the Software is
// ----    furnished to do so, subject to the following conditions:
// ----
// ----    The above copyright notice and this permission notice shall be included in
// ----    all copies or substantial portions of the Software.
// ----
// ----    THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// ----    IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// ----    FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// ----    AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// ----    LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// ----    OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
// ----    THE SOFTWARE.
// ----
// ---- info   : "Remote Control" standalone replay
// ----
// ---- created: 20Aug2026
// ---- changed: 21Aug2026, 23Aug2026, 27Aug2026, 28Aug2026
// ----
// ----
// ----

#ifndef REMOTE_REPLAY_H__
#define REMOTE_REPLAY_H__

#ifdef __cplusplus
extern "C" {
#endif

// Opaque timeline project handle
typedef void *rr_project_handle_t;

// Opaque timeline replay instance handle
typedef void *rr_replay_handle_t;

#ifndef RR_SKIP_BASIC_TYPES
typedef int            sBool;
typedef char           sS8;
typedef unsigned char  sU8;
typedef short          sS16;
typedef unsigned short sU16;
typedef int            sS32;
typedef unsigned int   sU32;
typedef int            sSI;
typedef unsigned int   sUI;
typedef float          sF32;
typedef double         sF64;

#define sABS(x)  (((x)>0)?(x):-(x))
#define sMIN(a,b)  (((a)>(b))?(b):(a))
#define sMAX(a,b)  (((a)>(b))?(a):(b))
#define sRANGE(a,b,c)  (((a)<(b))?(b):(((a)>(c))?(c):(a)))

#define sM_PIf  3.14159265358f
#define sM_TAUf 6.28318530718f

#endif // RR_SKIP_BASIC_TYPES

typedef union {
   sU8  u8;
   sS8  s8;
   sU16 u16;
   sS16 s16;
   sU32 u32;
   sS32 s32;
   sF32 f32;
} rr_mem32_u;

#ifndef RR_MALLOC_FXN
#define RR_MALLOC_FXN  malloc
#define RR_FREE_FXN  free
#endif // RR_MALLOC_FXN

#define RR_FALSE  0
#define RR_TRUE   1


/* Initialize "Remote Control" replay module
 */
sBool rr_init (void);


/* Shutdown "Remote Control" replay module
 */
void rr_exit (void);


/* Allocate and initialize timeline project from exported "Remote Control" project data
 */
rr_project_handle_t rr_new_project_from_data (const void *_exportData, const sUI _exportDataSz);


/* Free timeline project instance
 */
void rr_delete_project (rr_project_handle_t _project);


/* Allocate and initialize timeline replay instance
 */
rr_replay_handle_t rr_new_replay_from_project (rr_project_handle_t _project);


/* Free timeline replay instance
 */
void rr_delete_replay (rr_replay_handle_t _replay);


/* Process replay animation / timeline

 Must be called at start of video frame.
 */
void rr_process (rr_replay_handle_t _replay, sF32 _deltaTimeMilliseconds);


/* Query current float parameter value
 */
sF32 rr_get_float_param (rr_replay_handle_t _replay, sUI _paramId);


/* Query current integer parameter value
 */
sSI rr_get_int_param (rr_replay_handle_t _replay, sUI _paramId);


/* Restart replay
 */
void rr_reset (rr_replay_handle_t _replay);


#ifdef __cplusplus
}
#endif

#endif // REMOTE_REPLAY_H__
