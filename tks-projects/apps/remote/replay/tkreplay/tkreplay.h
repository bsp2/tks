// ----
// ---- file   : tkreplay.h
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

#ifndef TKREPLAY_H__
#define TKREPLAY_H__

YG("replay")


YC class RR_Project : public YAC_Object {
  public:
   rr_project_handle_t project;

  public:
   RR_Project(void);
   ~RR_Project();
   YAC(RR_Project);

  public:
   YM sBool init (YAC_Buffer *_exportData);
   YM void exit (void);
};


YC class RR_Replay : public YAC_Object {
  public:
   rr_replay_handle_t replay;

  public:
   RR_Replay(void);
   ~RR_Replay();
   YAC(RR_Replay);

  public:
   YM sBool init (YAC_Object *_project);
   YM void process (sF32 _deltaTimeMilliseconds);
   YM sF32 getFloatParam (sUI _paramIdx);
   YM sSI getIntParam (sUI _paramIdx);
   YM void reset (void);
   YM void exit (void);
};


#endif // TKREPLAY__
