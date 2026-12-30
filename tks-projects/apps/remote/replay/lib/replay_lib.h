// ----
// ---- file   : replay_lib.h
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
// ---- info   : "Remote Control" standalone replay wrapper (client or standalone)
// ----
// ---- note   : this is a simplified version of "replay.h" that hides the implementation details
// ----          and supports both client (editor-connected), or standalone (export.dat) replay.
// ----
// ----          this interface is meant for prototyping single effects / scenes.
// ----
// ----          for final version builds, and multiple timeline replay support,
// ----          please refer to the "replay.h" interface.
// ----
// ----          moving from the "replay_lib.h" to the "replay.h" interface is mostly a matter of
// ----          replacing e.g.
// ----          "replay_get_float_param(PARAM_IDX)" by
// ----          "rr_get_float_param(myreplayhandle, PARAM_IDX)".
// ----
// ---- created: 05Sep2026
// ---- changed:
// ----
// ----

#ifndef REMOTE_LIB_H__
#define REMOTE_LIB_H__

#ifdef __cplusplus
extern "C" {
#endif


// Returns 1(true) on success, 0(false) on failure
int replay_init (const char *_exportPath);

// Must be called at start of frame
//  'dt' is the deltatime precision (e.g. 1.0 = 60 fps, 0.5 = 120 fps, 2.0 = 30 fps)
void replay_process (float _dt);

// Query current float parameter value
float replay_get_float_param (unsigned int _paramId);

// Query current integer parameter value
int replay_get_int_param (unsigned int _paramId);

// Shutdown replay and disconnect
void replay_exit (void);


#ifdef __cplusplus
}
#endif

#endif // REPLAY_LIB_H__
