#include "Adam/Ctrls/CtrlsA.hpp"
#include "Adam/DolDoc/DolDoc.hpp"
#include "Adam/God/GodBible.hpp"
#include "Adam/God/GodSong.hpp"
#include "HomeSys.hpp"
#include "Kernel/KernelB.hpp"
#ifdef UNHOLYOS_BOOT_TESTS
#include "Linux/BootProbe.hpp"
#endif

bool StartOS()
{
  if (!GrPaletteInit()) {
    SerialPutS("UnholyOS: Could not register color names\r\n");
    return false;
  }
  if (!MakeDoc()) {
    SerialPutS("UnholyOS: Could not register document definitions\r\n");
    return false;
  }
  GrEnd();
  auto *kernel_symbols = adam_task->hash_table;
  if (!MakeAdam()) {
    BootPutS("Could not load Adam sources");
    SerialPutS("UnholyOS: Could not load Adam sources\r\n");
    return false;
  }
  CtrlsInit();
  if (!ClipBoardInit()) {
    SerialPutS("UnholyOS: Could not create the clipboard document\r\n");
    return false;
  }
  if (!GodExtInit()) {
    SerialPutS("UnholyOS: Could not allocate God input FIFOs\r\n");
    return false;
  }
  if (!InsRegInit()) {
    SerialPutS("UnholyOS: Could not register install form lists\r\n");
    return false;
  }
  if (!BibleInit()) {
    SerialPutS("UnholyOS: Could not register Bible definitions\r\n");
    return false;
  }
  GodInitCpp(GOD_WORD_FILE_MASK, nullptr);
  if (!GodSongInit()) {
    SerialPutS("UnholyOS: Could not register song rhythm list\r\n");
    return false;
  }
#ifdef UNHOLYOS_BOOT_TESTS
  BootKernelCfgReport();
#endif
  if (!GrInit1()) {
    SerialPutS("UnholyOS: Could not load sprite definitions\r\n");
    return false;
  }
  if (!GrInit2()) {
    SerialPutS("UnholyOS: Could not allocate graphics device contexts\r\n");
    return false;
  }
  BootPutS("UnholyOS kernel entered in 64-bit mode");
  if (!WinInit()) {
    SerialPutS("UnholyOS: Could not initialize window services\r\n");
    return false;
  }

  SYS_RUN_LEVEL |= RLF_DOC;
  DocTermNewCpp();
  if (!adam_task->put_doc) {
    SerialPutS("UnholyOS: Could not create Adam's terminal document\r\n");
    return false;
  }
  WinVertCpp(2,10,adam_task);
  if (!WinMgrInit()) {
    SerialPutS("UnholyOS: Could not start the window manager\r\n");
    return false;
  }
  MusicSettingsRstCpp();
#ifdef UNHOLYOS_BOOT_TESTS
  BootProbe();
#endif

  adam_task->win_inhibit=WIG_TASK_DFT-WIF_SELF_BORDER-WIF_SELF_GRAB_SCROLL-
      WIF_SELF_CTRLS;
  adam_task->display_flags|=DISPLAYF_CHILDREN_NOT_ON_TOP|DISPLAYF_SHOW;
  WinZBufUpdateCpp();
  if (RegInit()) {
    SYS_RUN_LEVEL |= RLF_REGISTRY;
    if (!ins_reg.registered)
      InsUnregCpp(0);
  } else
    SerialPutS("UnholyOS: Could not initialize the registry\r\n");
  if (!WallPaperInit())
    SerialPutS("UnholyOS: Could not initialize the wallpaper\r\n");
  if (DrvIsWritableCpp(0, false))
    DirMkCpp("/Tmp", 0);
  AMouseInit();
  DbgModeCpp(false);
  SYS_RUN_LEVEL |= RLF_HOME;
  if (!MakeHome(kernel_symbols))
    SerialPutS("UnholyOS: Could not start the user task\r\n");
  return true;
}
