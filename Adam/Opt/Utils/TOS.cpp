#include "../../../Kernel/KernelB.hpp"

extern "C" {
CTaskSettings *TOSSettingsPush(CTask *task,int64_t flags);
void TOSSettingsPop(CTask *task,int64_t flags);
void TOSDocClear(CDoc *doc,uint8_t clear_holds);
void TOSInsRereg(uint8_t drv_let);
int64_t TOSPressAKey();
uint8_t TOSHostChgDsk(const char *iso_filename);
void TOSCopyTree(const char *src,const char *dst,uint8_t no_mask);
void TOSOnce(const char *fmt);
uint8_t TOSYorN();
[[noreturn]] void TOSReboot();
void BootRAMCpp(const char *filename);
}

static void TOSIns(bool staff)
{
  if (!TOSSettingsPush(nullptr,0))
    return;
  AutoCompleteCpp(false);
  WinBorderCpp(false,nullptr);
  WinMaxCpp(nullptr);
  TOSDocClear(nullptr,false);
  PutS(staff?"$PURPLE$$TX+CX,\"Complete TOS install from TOS_Staff.ISO\"$$FG$\n\n\n\n":
             "$PURPLE$$TX+CX,\"Complete TOS install from TOS_Distro.ISO\"$$FG$\n\n\n\n");
  TOSInsRereg(0);

  // The distribution includes the supplemental trees at their installed paths.
  // Keep the original manual installation path for accounts without them.
  const bool sup1=FileFindCpp("~/Sup1/Sup1Bin",nullptr,FUF_JUST_DIRS) && FileFindCpp("~/Sup1/Sup1Blog",nullptr,FUF_JUST_DIRS) &&
      FileFindCpp("~/Sup1/Sup1CodeScraps",nullptr,FUF_JUST_DIRS) && FileFindCpp("~/Sup1/Sup1Distro",nullptr,FUF_JUST_DIRS) &&
      FileFindCpp("~/Sup1/Sup1Games",nullptr,FUF_JUST_DIRS) && FileFindCpp("~/Sup1/Sup1Graphics",nullptr,FUF_JUST_DIRS) &&
      FileFindCpp("~/Sup1/Sup1HDAudio",nullptr,FUF_JUST_DIRS) && FileFindCpp("~/Sup1/Sup1Hymns",nullptr,FUF_JUST_DIRS) &&
      FileFindCpp("~/Sup1/Sup1Snd",nullptr,FUF_JUST_DIRS) && FileFindCpp("~/Sup1/Sup1Utils",nullptr,FUF_JUST_DIRS) &&
      FileFindCpp("~/Sup1/Sup1Videos",nullptr,FUF_JUST_DIRS) && FileFindCpp("~/Sup1/Sup1Words",nullptr,FUF_JUST_DIRS);
  const bool sup2=FileFindCpp("~/Sup2/Sup2Hymns",nullptr,FUF_JUST_DIRS);
  const bool sup3=FileFindCpp("~/Sup3/Sup3Hymns",nullptr,FUF_JUST_DIRS);
  if (sup1 && sup2 && sup3)
    PutS("\nAll three supplemental discs are installed.\n");
  if (!sup1)
    PutS("\nDownload TOS_Supplemental1.ISO.C\tfrom http://www.templeos.org\n");
  if (!sup2)
    PutS("Download TOS_Supplemental2.ISO.C\tfrom http://www.templeos.org\n");
  if (!sup3)
    PutS("Download TOS_Supplemental3.ISO.C\tfrom http://www.templeos.org\n");

  if (TOSPressAKey()!=CH_SHIFT_ESC) {
    if (!staff && FileFindCpp("/Demo/AcctExample",nullptr,0))
      TOSCopyTree("::/Demo/AcctExample","~",true);
    if (!sup1 && TOSHostChgDsk("/home/tad/Downloads/TOS_Supplemental1.ISO.C"))
      TOSCopyTree("T:/","~/Sup1",true);
    if (!sup2 && TOSHostChgDsk("/home/tad/Downloads/TOS_Supplemental2.ISO.C"))
      TOSCopyTree("T:/","~/Sup2",true);
    if (!sup3 && TOSHostChgDsk("/home/tad/Downloads/TOS_Supplemental3.ISO.C"))
      TOSCopyTree("T:/","~/Sup3",true);

    TOSOnce("TOSBootHDIns;");
    PutS("\nDo you wish to run >$FG,2$TOSRegen;$FG$ to generate\n the distro ISO's ");
    if (TOSYorN()) {
      TOSOnce("TOSRegen;");
      BootRAMCpp("C:/Kernel.BIN.C");
    } else {
      PutS("\nReboot ");
      if (TOSYorN())
        TOSReboot();
    }
  }
  TOSSettingsPop(nullptr,0);
}

extern "C" void TOSStaffInsCpp()
{
  TOSIns(true);
}

extern "C" void TOSStdInsCpp()
{
  TOSIns(false);
}
