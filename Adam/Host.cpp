#include "DolDoc/DolDoc.hpp"

extern "C" CTaskSettings *SettingsPushCpp(CTask *task, int64_t flags);
extern "C" void SettingsPopCpp(CTask *task, int64_t flags);
extern "C" void DocClearCpp(CDoc *doc, uint8_t clear_holds);
extern "C" void PrintCpp(const char *fmt, int64_t argc, const uint64_t *argv);
extern "C" int64_t PressAKeyCpp();
extern "C" void HostChgDskBodyHC();

extern "C" bool HostChgDskBodyCpp(const char *iso_filename)
{
  auto *task = CurrentTask();
  AutoCompleteCpp(false);
  WinBorderCpp(false, task);
  WinMaxCpp(task);
  DocClearCpp(nullptr, false);
  const uint64_t arg = reinterpret_cast<uintptr_t>(iso_filename);
  PrintCpp("$PURPLE$$TX+CX,\"Set to %s\"$$FG$\n\n\n\n", 1, &arg);
  switch (ins_reg.host_vm) {
  case VM_VMWARE:
    if (IsDotCCpp(iso_filename))
      PrintCpp("\nClick CDROM Icon in bottom-right border of VMware window.\n\n"
               "Click \"Settings\".\n\n"
               "Set ISO image to \"%s\"$FG$.\n"
               "When browsing, change the file mask from \"*.iso\" to \"All "
               "Files\".\n\n",
               1, &arg);
    else
      PrintCpp("\nClick CDROM Icon in bottom-right border of VMware window.\n\n"
               "Click \"Settings\".\n\n"
               "Set ISO image to \"$FG,2$%s$FG$\"$FG$.\n\n",
               1, &arg);
    break;
  case VM_QEMU:
    PrintCpp("\nChange to QEMU monitor using $FG,2$<CTRL-ALT-2>$FG$\n\n"
             "Get the CDROM designation.\n\n"
             "\t>$FG,2$info block$FG$\n\n"
             "Use the designation.\n\n"
             "\t>$FG,2$eject ide1-cd0$FG$\n\n"
             "Use the designation.\n\n"
             "\t>$FG,2$change ide1-cd0 %s$FG$\n\n"
             "Change back to QEMU using $FG,2$<CTRL-ALT-1>$FG$\n\n",
             1, &arg);
    break;
  default:
    PrintCpp("\nPlace the CDDVD %s in the drive.\n\n", 1, &arg);
  }
  if (PressAKeyCpp() == CH_SHIFT_ESC)
    return false;
  PutS(">$FG,2$DskChg('T');$FG$\n\n");
  DskChgCpp('T');
  return true;
}

extern "C" bool HostChgDskCpp(const char *iso_filename)
{
  auto *task = CurrentTask();
  if (!SettingsPushCpp(task, 0))
    return false;
  uint64_t res;
  bool okay =
      CallHolyC1ResultChecked(reinterpret_cast<uintptr_t>(HostChgDskBodyHC),
                              reinterpret_cast<uintptr_t>(iso_filename), &res);
  if (!okay)
    PutExceptCpp(true);
  SettingsPopCpp(task, 0);
  return okay && uint8_t(res);
}
