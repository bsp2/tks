// ----
// ---- file   : main.c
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
// ---- info   : "Remote Control" test
// ----
// ---- created: 20Aug2026
// ---- changed: 21Aug2026, 23Aug2026, 27Aug2026, 05Sep2026
// ----
// ----
// ----

#include <stdio.h>   // Dprintf
#include <stdlib.h>  // malloc,free

#include "../replay.h"

#define PROJECT_DIR "../../remote_data/projects/test_5/"
#include            "../../remote_data/projects/test_5/export.h"

#ifdef RR_DEBUG
#define Dprintf        if(!1);else printf
#else
#define Dprintf        if( 1);else printf
#endif // RR_DEBUG
#define Dprintfv       if( 1);else Dprintf
#define Dprintfvv      if( 1);else Dprintf
#define Dprintferror   if( 1);else Dprintf
#define Dprintfsuccess if( 1);else Dprintf
#define Dprintfreplay  if(!1);else Dprintf


int main(int argc, char**argv) {

#if 1
   FILE *fh = fopen(PROJECT_DIR "export.dat", "rb");
   if(NULL != fh)
   {
      sUI sz;
      void *buf;

      fseek(fh, 0, SEEK_END);
      sz = (sUI)(size_t)ftell(fh);
      fseek(fh, 0, SEEK_SET);

      Dprintf("[dbg] main: project file size is %u bytes\n", sz);

      buf = malloc(sz);
      if(NULL != buf)
      {
         (void)fread(buf, sz, 1/*nmemb*/, fh);

#if 1
         {
            rr_project_handle_t project;
            rr_replay_handle_t replay;

            rr_init();
            project = rr_new_project_from_data(buf, sz);
            replay = rr_new_replay_from_project(project);

#if 1
            for(sUI i = 0u; i < (60*10); i++)
            {
               rr_process(replay, (1000.0f/60.0f));
               {
                  sF32 f = rr_get_float_param(replay, RC_TEST_5_PARAM_COMPOSITE1_X);
                  printf("[%u] main: composite1.x = %f\n", i, f);
               }
               {
                  sF32 f = rr_get_float_param(replay, RC_TEST_5_PARAM_COMPOSITE1_RECT1_ELLIPSE1_Y);
                  printf("[%u] main: composite1.rect1.ellipse1.y = %f\n", i, f);
               }
            }
#endif

            rr_delete_replay(replay);
            rr_delete_project(project);
            rr_exit();
         }
#endif
      }
      fclose(fh);
   }
#endif // 1

   Dprintf("main: exiting..\n");

   return 0;
}
