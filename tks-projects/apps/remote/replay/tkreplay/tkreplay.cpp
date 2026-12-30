// ----
// ---- file   : tkreplay.cpp
// ---- author : (c) 2026 Bastian Spiegel <bs@tkscript.de>
// ---- legal  : Distributed under terms of the MIT license (https://opensource.org/licenses/MIT)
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
// ---- info   : "remote replay" script interface
// ----
// ---- created: 30Aug2026
// ---- changed: 31Aug2026, 01Sep2026
// ----
// ----
// ----

#include <stdio.h>
#include <stdarg.h>
#include <math.h>

#define YAC_BIGSTRING
#define YAC_PRINTF
#include <yac.h>
YAC_Host *yac_host;

#define RR_SKIP_BASIC_TYPES  defined
#include "../replay.h"

#include "tkreplay.h"

#include "ying_replay.h"
#include "ying_replay_RR_Project.cpp"
#include "ying_replay_RR_Replay.cpp"
#include "ying_replay.cpp"

extern sUI clid_RR_Project;
extern sUI clid_RR_Replay;

// Implement standard exception ID variables (see yac.h)
Dyac_std_exid_impl;


// ---------------------------------------------------------------------------- RR_Project
RR_Project::RR_Project(void) {
   project = NULL;
}

RR_Project::~RR_Project() {
   exit();
}

sBool RR_Project::init(YAC_Buffer *_exportData) {
   if(YAC_Is_Buffer(_exportData))
   {
      YAC_CAST_ARG(YAC_Buffer,exportData,_exportData);

      exit();

      project = rr_new_project_from_data(exportData->buffer, exportData->size);
      return (NULL != project);
   }
   return YAC_FALSE;
}

void RR_Project::exit(void) {
   if(NULL != project)
   {
      rr_delete_project(project);
      project = NULL;
   }
}


// ---------------------------------------------------------------------------- RR_Replay
RR_Replay::RR_Replay(void) {
   replay = NULL;
}

RR_Replay::~RR_Replay() {
   exit();
}

sBool RR_Replay::init(YAC_Object *_project) {
   if(YAC_CHK(_project, clid_RR_Project))
   {
      YAC_CAST_ARG(RR_Project,project,_project);

      exit();

      replay = rr_new_replay_from_project(project->project);
      // Dyac_host_printf("xxx rr_new_replay_from_project() returned replay=%p\n", replay);
      return (NULL != replay);
   }
   return YAC_FALSE;
}

void RR_Replay::process(sF32 _deltaTimeMilliseconds) {
   rr_process(replay, _deltaTimeMilliseconds);
}

sF32 RR_Replay::getFloatParam(sUI _paramIdx) {
   return rr_get_float_param(replay, _paramIdx);
}

sSI RR_Replay::getIntParam(sUI _paramIdx) {
   // Dyac_host_printf("xxx RR_Replay::getIntParam(replay=%p paramIdx=%u)\n", replay, _paramIdx);
   return rr_get_int_param(replay, _paramIdx);
}

void RR_Replay::reset(void) {
   rr_reset(replay);
}

void RR_Replay::exit(void) {
   if(NULL != replay)
   {
      rr_delete_replay(replay);
      replay = NULL;
   }
}


// ---------------------------------------------------------------------------- YAC_Init
void YAC_CALL YAC_Init(YAC_Host *_host) {
	yac_host = _host;

   // Resolve "standard" exception IDs
   Dyac_std_exid_resolve;

   YAC_Init_replay(_host);

	if(yac_host->yacGetDebugLevel() > 1)
		yac_host->yacPrint("[dbg] tkreplay::YAC_Init() finished.\n");
}

void YAC_CALL YAC_Exit(YAC_Host *_host) {

   YAC_Exit_replay(_host);

	if(yac_host->yacGetDebugLevel() > 1)
		yac_host->yacPrint("[dbg] tkreplay::YAC_Exit() finished.\n");
}


#include <yac_host.cpp>
