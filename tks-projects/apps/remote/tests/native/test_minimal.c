// 05Sep2026

#include <stdio.h>

#include "../../replay/lib/replay_lib.h"

#define PROJECT_PATH  "../../remote_data/projects/test_5/"
#include              "../../remote_data/projects/test_5/export.h"

#define Dprintf  if(!1);else printf


int main(int argc, char**argv) {

   (void)argc;
   (void)argv;

   if(replay_init(PROJECT_PATH))
   {
      // for(;;)
      for(unsigned int i = 0u; i < (1u * 60u); i++)
      {
         replay_process(1.0f/*dt*/);

         {
            float f = replay_get_float_param(RC_TEST_5_PARAM_COMPOSITE1_RECT1_ELLIPSE1_X);
            Dprintf("tick[%u]: composite1.rect1.ellipse1.x = %f\n", i, f);
         }
      }

      replay_exit();
   }
   else
   {
      Dprintf("[---] replay_init(PROJECT_PATH=\"" PROJECT_PATH "\") failed\n");
   }

   Dprintf("exiting..\n");

   return 0;
}
