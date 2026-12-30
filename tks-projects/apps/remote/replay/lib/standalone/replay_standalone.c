// ----
// ---- file   : replay_standalone.c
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
// ---- info   : "Remote Control" standalone replay wrapper (standalone 'export.dat' version)
// ----
// ---- created: 05Sep2026
// ---- changed:
// ----
// ----
// ----

#include <stdio.h>
#include <stdlib.h>

#include "../replay_lib.h"

#include "../../replay.h"


#define Dprintf  if(!1);else printf


static rr_project_handle_t loc_project = NULL;
static rr_replay_handle_t  loc_replay = NULL;


int replay_init(const char *_exportPath) {
   int ret = 0;

   char pathName[4*1024];
   snprintf(pathName, 4*1024, "%s/export.dat", _exportPath);

   FILE *fh = fopen(pathName, "rb");
   if(NULL != fh)
   {
      sUI sz;
      void *buf;

      fseek(fh, 0, SEEK_END);
      sz = (sUI)(size_t)ftell(fh);
      fseek(fh, 0, SEEK_SET);

      Dprintf("[dbg] replay_init: project file size is %u bytes\n", sz);

      buf = malloc(sz);
      if(NULL != buf)
      {
         (void)fread(buf, sz, 1/*nmemb*/, fh);

         rr_init();

         loc_project = rr_new_project_from_data(buf, sz);
         if(NULL != loc_project)
         {
            loc_replay = rr_new_replay_from_project(loc_project);
            Dprintf("[+++] replay_init: OK\n");
            ret = (NULL != loc_replay);
         }

         free(buf);
      }
      else
      {
         Dprintf("[---] replay_init: failed to allocate sz=%u bytes\n", sz);
      }
      fclose(fh);
   }
   else
   {
      Dprintf("[---] replay_init: failed to open \"%s\" for reading\n", pathName);
   }

   return ret;
}

void replay_process(float _dt) {
   rr_process(loc_replay, (1000.0f/60.0f) * _dt);
}

float replay_get_float_param(unsigned int _paramId) {
   return rr_get_float_param(loc_replay, _paramId);
}

int replay_get_int_param(unsigned int _paramId) {
   return rr_get_int_param(loc_replay, _paramId);
}

void replay_exit(void) {
   Dprintf("[dbg] replay_exit: project=%p replay=%p\n", loc_project, loc_replay);
   rr_delete_replay(loc_replay);
   rr_delete_project(loc_project);
   rr_exit();
}
