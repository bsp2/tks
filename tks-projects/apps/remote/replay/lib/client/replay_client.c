// ----
// ---- file   : replay_client.c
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
// ---- info   : "Remote Control" standalone replay wrapper (editor client version)
// ----
// ---- created: 05Sep2026
// ---- changed: 
// ----
// ----
// ----

#include <stdio.h>

// libtks function prototypes
#include <tks-source/inc_lib.h>

#include "../replay_lib.h"

#define Dprintf         if(!1);else printf
#define Dprintferror    if(!1);else Dprintf
#define Dprintfsuccess  if(!1);else Dprintf
#define Dprintfdebug    if(!1);else Dprintf
#define Dprintfdebugv   if(!1);else Dprintf
#define Dprintfdebugvv  if(!1);else Dprintf


// Temp module used for redirecting init/process/get*/exit function to Replay singleton
static const char *loc_mod_src =
   "Replay replay; \n"
   "function Init()                       { return replay.init(\"%s\"); } \n"
   "function Process(float _dt)           { replay.process(_dt); } \n"
   "function GetFloatParam(int _paramIdx) { return replay.getFloatParam(_paramIdx); } \n"
   "function GetIntParam(int _paramIdx)   { return replay.getIntParam(_paramIdx); } \n"
   "function Exit()                       { replay.exit(); } \n"
   ;

static tks_lib_module_t loc_mod;

static tks_lib_function_t loc_fxn_process;
static tks_lib_function_t loc_fxn_get_float_param;
static tks_lib_function_t loc_fxn_get_int_param;


int replay_init(const char *_exportPath) {
   char *argv[] = { "tks" };
   tks_lib_init(1, argv);
   loc_mod = NULL;
   Dprintfdebugv("[dbg] replay_init: ENTER\n");
   if(tks_lib_run("lib:replay_client.tsl"))
   {
      Dprintfdebugv("[trc] replay_init: tks_lib_run() succeeded\n");
      // Create and initialize 'Replay' instance
      char modSrc[4*1024];
      snprintf(modSrc, 4*1024, loc_mod_src, _exportPath);
      Dprintfdebugvv("[trc] replay_init: modSrc=<<%s>>\n", modSrc);
      loc_mod = tks_lib_compile_module(modSrc);
      if(NULL != loc_mod)
      {
         Dprintfdebugv("[trc] tks_lib_compile_module() succeeded\n");

         // Run Init function
         tks_lib_function_t fxnInit = tks_lib_find_module_function(loc_mod, "Init");
         if(NULL != fxnInit)
         {
            int r = tks_lib_eval_int_function(NULL/*context*/, fxnInit, 0/*numArgs*/, NULL/*args*/);
            if(r)
            {
               // Resolve Process,GetFloatParam,GetInitParam functions
               loc_fxn_process         = tks_lib_find_module_function(loc_mod, "Process");
               loc_fxn_get_float_param = tks_lib_find_module_function(loc_mod, "GetFloatParam");
               loc_fxn_get_int_param   = tks_lib_find_module_function(loc_mod, "GetIntParam");
               if(NULL != loc_fxn_process         &&
                  NULL != loc_fxn_get_float_param &&
                  NULL != loc_fxn_get_int_param
                  )
               {
                  Dprintfsuccess("[+++] replay_init() succeeded\n");
                  return 1;
               }
               else
               {
                  Dprintferror("[---] replay_init: failed to resolve process/get fxns\n");
               }
            }
            else
            {
               Dprintferror("[---] replay_init: failed to eval Init() fxn\n");
            }
         }
         else
         {
            Dprintferror("[---] replay_init: failed to resolve Init() fxn\n");
         }
      }
      else
      {
         Dprintferror("[---] replay_init: failed to compile temp module\n");
      }
   }
   else
   {
      Dprintferror("[---] replay_init: tks_lib_run() failed\n");
   }
   Dprintfdebugv("[dbg] replay_init: LEAVE\n");
   return 0;
}

void replay_process(float _dt) {
   if(NULL != loc_fxn_process)
   {
      tks_lib_value_t args[1];
      tks_lib_value_init_float(&args[0], _dt);
      tks_lib_eval_void_function(NULL/*context*/, loc_fxn_process, 1/*numArgs*/, args);
   }
}

float replay_get_float_param(unsigned int _paramId) {
   if(NULL != loc_fxn_get_float_param)
   {
      tks_lib_value_t args[1];
      tks_lib_value_init_int(&args[0], (int)_paramId);
      // Dprintf("xxx eval get_float_param fxn (paramId=%u)\n", _paramId);
      return tks_lib_eval_float_function(NULL/*context*/, loc_fxn_get_float_param, 1/*numArgs*/, args);
   }
   return 0.0f;
}

int replay_get_int_param(unsigned int _paramId) {
   if(NULL != loc_fxn_get_int_param)
   {
      tks_lib_value_t args[1];
      tks_lib_value_init_int(&args[0], (int)_paramId);
      return tks_lib_eval_int_function(NULL/*context*/, loc_fxn_get_int_param, 1/*numArgs*/, args);
   }
   return 0;
}

void replay_exit(void) {
   if(NULL != loc_mod)
   {
      tks_lib_function_t fxnExit = tks_lib_find_module_function(loc_mod, "Exit");
      if(NULL != fxnExit)
         tks_lib_eval_void_function(NULL/*context*/, fxnExit, 0/*numArgs*/, NULL/*args*/);
      tks_lib_delete_module(loc_mod);
      loc_mod = NULL;
   }
   tks_lib_stop();
   tks_lib_exit();
}
