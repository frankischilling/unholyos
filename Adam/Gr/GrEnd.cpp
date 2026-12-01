#include "../../Kernel/KernelB.hpp"
#include "../DolDoc/DolDoc.hpp"
#include "Gr.hpp"
#include "GrExt.hpp"

#include <bit>

void CtrlAltZ(int64_t sc)
{
  GrScaleZoomCpp(std::bit_cast<uint64_t>(sc & SCF_SHIFT ? 0.5 : 2.0));
}

extern "C" void CtrlAltZHC(),Scrn2ClipHC(),CtrlAltSHC();

extern "C" void CtrlAltZCpp(int64_t sc)
{
  if (sys_winmgr_task)
    CtrlAltZ(sc);
}

extern "C" void Scrn2ClipCpp(int64_t)
{
  auto *clip = sys_clip_doc;
  if (!clip)
    return;
  auto *dc = DCScrnCaptureCpp(true, nullptr);
  if (!dc)
    return;
  auto *elems = DC2SpriteCpp(dc);
  if (elems) {
    CDocLock lock(*clip);
    ClipDelCpp();
    DocSpriteCpp(clip, elems, nullptr);
  }
  Free(elems);
  DCDelCpp(dc);
}

extern "C" void CtrlAltSCpp(int64_t)
{
  SpawnCpp(reinterpret_cast<uintptr_t>(Scrn2ClipHC), nullptr, nullptr, -1,
           nullptr, 0, JOBF_ADD_TO_QUE);
}

void GrEnd()
{
  CtrlAltCBSetCpp('Z', reinterpret_cast<uintptr_t>(CtrlAltZHC),
                  "Cmd /Zoom In", "Cmd /Zoom Out", false);
  CtrlAltCBSetCpp('S', reinterpret_cast<uintptr_t>(CtrlAltSHC),
                  "Cmd /Scrn Shot to Clip", nullptr, false);
}
