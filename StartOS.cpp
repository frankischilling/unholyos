#ifdef UNHOLYOS_ORIGINAL_STARTUP
#include "Adam/DolDoc/DolDoc.hpp"
#include "Adam/Gr/GrGlbls.hpp"
#include "Compiler/CompilerA.hpp"
#include "Kernel/KernelB.hpp"

bool StartOS()
{
  auto *task=CurrentTask();
  auto *table=HashTableNew(1024,task->data_heap);
  if (!table)
    return false;
  table->next=task->hash_table;
  task->hash_table=table;
  DbgModeCpp(false);

  // The compiler module has resolved its native DocTop import. Let the
  // original DolDoc sources supply their own public definition.
  if (auto *doc_top=HashSingleTableFind("DocTop",table->next,HTT_EXPORT_SYS_SYM)) {
    HashRemove(doc_top,table->next);
    HashDel(doc_top);
  }

  // DocInit.HC supplies the command flags used by LexIncludeFile when
  // it loads embedded binaries. GrGlbls.HC shares gr with the VGA code.
  const CExeGlblAlias docs{"doldoc", reinterpret_cast<uint8_t *>(&doldoc),
                           sizeof(doldoc)};
  const CExeGlblAlias graphics{"gr", reinterpret_cast<uint8_t *>(&gr),
                               sizeof(gr), &docs};
  const auto result = ExeFile("::/StartOS.HC", 0, &graphics);
  if (!result.okay) {
    SerialPutS("UnholyOS: Original StartOS.HC failed ");
    SerialPutHex(result.exception);
    SerialPutS("\r\n");
    return false;
  }
  SerialPutS("UnholyOS: Original StartOS.HC returned\r\n");
  return true;
}
#else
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
  if (!MakeDoc()) {
    SerialPutS("UnholyOS: Could not register document definitions\r\n");
    return false;
  }
  auto *kernel_symbols = adam_task->hash_table;
  const auto old_palette = fp_set_std_palette;
  if (!MakeAdam()) {
    BootPutS("Could not load Adam sources");
    SerialPutS("UnholyOS: Could not load Adam sources\r\n");
    return false;
  }
  GrEnd();
  MusicSettingsRstCpp();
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
    GrInitAbort(old_palette);
    SerialPutS("UnholyOS: Could not start the window manager\r\n");
    return false;
  }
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
#endif
