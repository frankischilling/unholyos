#include "KernelB.hpp"
#ifdef UNHOLYOS_BOOT_TESTS
#include "../Linux/BootProbe.hpp"
#endif

extern "C" [[noreturn]] void SysHlt();
bool StartOS();

static bool SysGlblsInit()
{
  constexpr auto sema_bytes=SEMA_SEMAS_NUM*sizeof(CSema);
  sys_semas=reinterpret_cast<CSema *>(
      MAllocAligned(sema_bytes,sizeof(CSema),adam_task->code_heap));
  if (!sys_semas)
    return false;
  MemSet(sys_semas,0,sema_bytes);

  CRAXRBCRCXRDX ee;
  CPUId(1,&ee);
  sys_cache_line_width=((ee.rbx>>8)&255)*8;
  sys_focus_task = adam_task;
  DbgModeCpp(true);
  QueInit(sys_macro_head.next, sys_macro_head.last);
  scrncast.snd_head.next = scrncast.snd_head.last = &scrncast.snd_head;

  auto *hc = adam_task->data_heap;
  rev_bits_table = MAlloc(256, hc);
  set_bits_table = MAlloc(256, hc);
  if (!rev_bits_table || !set_bits_table)
    return false;
  for (unsigned i = 0; i < 256; i++) {
    unsigned rev = 0, count = 0;
    for (unsigned j = 0; j < 8; j++) {
      rev |= ((i >> (7 - j)) & 1) << j;
      count += (i >> j) & 1;
    }
    rev_bits_table[i] = rev;
    set_bits_table[i] = count;
  }

  ext = reinterpret_cast<CExt *>(CAlloc(EXT_EXTS_NUM * sizeof(*ext), hc));
  if (!ext)
    return false;
  fp_getstr2 = reinterpret_cast<uintptr_t>(SysGetStr2HC);

  constexpr int limit = 308, bias = limit + 1;
  pow10_I64 = reinterpret_cast<uint64_t *>(
      MAlloc((2 * limit + 2) * sizeof(*pow10_I64), hc));
  if (!pow10_I64)
    return false;
  pow10_I64[0] = 0;
  for (int i = -limit; i <= limit; i++)
    pow10_I64[i + bias] = Pow10Bits(i);

  QueInit(dev.pci_head.next, dev.pci_head.last);
  dev.mem64_ptr = MEM_MAPPED_SPACE;
  dbg.fun_seg_cache=reinterpret_cast<CFunSegCache *>(
      CAlloc(FUN_SEG_CACHE_SIZE*sizeof(CFunSegCache),hc));
  return dbg.fun_seg_cache;
}

static bool SysGrInit()
{
  text.font=sys_font_std;
  text.aux_font=sys_font_cyrillic;
  text.vga_alias=reinterpret_cast<uint8_t *>(dev.uncached_alias+0xA0000);
  text.vga_text_alias=reinterpret_cast<uint8_t *>(dev.uncached_alias+0xB8000);
  text.cols=TEXT_COLS;
  if (!(SYS_RUN_LEVEL & RLF_VGA)) {
    text.rows=25;
    MemSet(text.vga_text_alias,0,text.rows*text.cols*2);
    const uint8_t border[]{0xC4,0xCD,0xB3,0xBA,0xDA,0xC9,0xBF,0xBB,
                           0xC0,0xC8,0xD9,0xBC};
    MemCpy(text.border_chars+2,border,sizeof(border));
  } else {
    text.rows=TEXT_ROWS;
    OutU8(0x3C4,2);
    OutU8(0x3C5,0x0F);
    MemSet(text.vga_alias,0,GR_WIDTH*GR_HEIGHT/8);
    text.raw_scrn_image=CAlloc(GR_WIDTH*GR_HEIGHT/8,adam_task->data_heap);
    if (!text.raw_scrn_image)
      return false;
    for (unsigned i=2;i<14;i++)
      text.border_chars[i]=i;
  }
  return true;
}

static void TimersInit()
{
  OutU8(0x43, 0x34);
  OutU8(0x40, SYS_TIMER0_PERIOD & 255);
  OutU8(0x40, SYS_TIMER0_PERIOD >> 8);

  if (PCIReadU16(0, 31, 0, 0) == 0x8086) {
    uintptr_t rcba = PCIReadU32(0, 31, 0, 0xF0) & ~0x3FFFU;
    auto *hpet_config = reinterpret_cast<volatile uint32_t *>(rcba + 0x3404);
    *hpet_config = (*hpet_config & 3) | 0x80;
  }

  uintptr_t alias = dev.uncached_alias;
  uint64_t capabilities =
      *reinterpret_cast<volatile uint64_t *>(alias + HPET_GCAP_ID);
  uint64_t period = capabilities >> 32;
  if (period > 100000 && period < 1000000000) {
    cnts.HPET_freq = 1000000000000000ULL / period;
    cnts.HPET_kHz_freq = 1000000000000ULL / period;
    auto *config = reinterpret_cast<volatile uint64_t *>(alias + HPET_GEN_CONF);
    *config = *config | 1;
    cnts.HPET_initial = HPET();
  } else {
    cnts.HPET_freq = 0;
    cnts.HPET_kHz_freq = 0;
    cnts.HPET_initial = 0;
  }
}

extern "C" [[noreturn]] void RebootCpp()
{
  asm volatile("cli" : : : "memory");
  if (__atomic_load_n(&mp_cnt, __ATOMIC_ACQUIRE)>1)
    MPHalt();
  asm volatile("movw $0,0x472" : : : "memory");
  OutU8(0x70, 0x8F);
  OutU8(0x71, 0);
  OutU8(0x70, 0);
  OutU8(0x92, InU8(0x92) | 1);
  SysHlt();
}

extern "C" void KMainCpp()
{
  OutU8(0x61, InU8(0x61) & ~3);
  asm volatile("movq %%fs:0,%0" : "=r"(adam_task));
  if (!BlkPoolsInit(adam_task)) {
    SerialPutS("UnholyOS: Could not initialize memory pools\r\n");
    return;
  }
  if (!SysGlblsInit()) {
    SerialPutS("UnholyOS: Could not initialize kernel globals\r\n");
    return;
  }
  if (!KeyDevInit()) {
    SerialPutS("UnholyOS: Could not initialize keyboard output devices\r\n");
    return;
  }
  if (!Mem32DevInit(adam_task->data_heap)) {
    SerialPutS("UnholyOS: Could not initialize device memory ranges\r\n");
    return;
  }
  UncachedAliasAlloc();
  if (!LoadKernel(*adam_task)) {
    SerialPutS("UnholyOS: Could not register kernel symbols\r\n");
    return;
  }
  if (!SysGrInit()) {
    SerialPutS("UnholyOS: Could not initialize text globals\r\n");
    return;
  }
  constexpr char adam_name[]="Adam Task CPU00";
  MemCpy(adam_task->task_name,adam_name,sizeof(adam_name));
  MemCpy(adam_task->task_title,adam_task->task_name,sizeof(adam_name));
  adam_task->title_src=TTS_TASK_NAME;
  adam_task->win_right=text.cols-2;
  adam_task->win_top++;
  TaskDerivedValsUpdateCpp(adam_task,true);

  if (!SysDefinesLoad()) {
    SerialPutS("UnholyOS: Could not register system definitions\r\n");
    return;
  }
  if (!IntInit1()) {
    SerialPutS("UnholyOS: Could not initialize the interrupt table\r\n");
    return;
  }
  TimersInit();
  IntsInit();
  if (!IntInit2()) {
    SerialPutS("UnholyOS: Could not initialize fault handlers\r\n");
    return;
  }
  SYS_RUN_LEVEL |= RLF_INTERRUPTS;
  asm volatile("sti" : : : "memory");
  TimeCal();
  if (!BlkDevGlblsInit()) {
    SerialPutS("UnholyOS: Could not allocate drive tables\r\n");
    return;
  }
  adam_task->cur_dv = BlkDevsInitAll();
  blkdev.ins_base0=kcfg_boot_dvd_base0;
  blkdev.ins_base1=kcfg_boot_dvd_base1;
  blkdev.ins_unit=kcfg_boot_dvd_unit;
  if (blkdev.dvd_boot_is_good && adam_task->cur_dv &&
      adam_task->cur_dv->bd->type==BDT_ATAPI) {
    const auto *bd=adam_task->cur_dv->bd;
    blkdev.ins_base0=bd->base0;
    blkdev.ins_base1=bd->base1;
    blkdev.ins_unit=bd->unit;
  }
  if (!Core0TaskInit()) {
    SerialPutS("UnholyOS: Could not initialize the idle task\r\n");
    return;
  }
  Core0StartMP();
  if (!KbdMsInit()) {
    SerialPutS("UnholyOS: Could not allocate keyboard and mouse FIFOs\r\n");
    return;
  }
  MsInit();
  if (!KbdInit())
    SerialPutS("UnholyOS: Could not initialize the PS/2 keyboard\r\n");
  if (MsHardDrvrInstall())
    KbdMsService();
  else
    SerialPutS("UnholyOS: Could not initialize the PS/2 mouse\r\n");
#ifdef UNHOLYOS_BOOT_TESTS
  BootPreCompilerProbe();
#endif
  BootPutS("Loading Compiler");
  auto *compiler = adam_task->cur_dv
                       ? Load(*adam_task->cur_dv, "/Compiler/Compiler.BIN",
                              *adam_task, LDF_JUST_LOAD | LDF_SILENT)
                       : nullptr;
  if (!compiler) {
    BootPutS("Could not load compiler module");
    SerialPutS("UnholyOS: Could not load compiler module\r\n");
    return;
  }
#ifdef UNHOLYOS_BOOT_TESTS
  BootCompilerImageReport(*compiler);
#endif
  const int64_t *compiler_status = nullptr;
  if (!LoadCompilerImports(*compiler, compiler_status)) {
    BootPutS("Could not bind compiler imports");
    SerialPutS("UnholyOS: Could not bind compiler imports\r\n");
    return;
  }
#ifdef UNHOLYOS_BOOT_TESTS
  BootOpcodeResourceReport(*adam_task->cur_dv);
#endif
  if (!LoadPass2(*compiler) || *compiler_status != 1) {
    BootPutS("Could not initialize compiler module");
    SerialPutS("UnholyOS: Could not initialize compiler module\r\n");
    return;
  }
  SYS_RUN_LEVEL |= RLF_COMPILER;
  cnts.time_stamp_freq_initial = TimeCal();
  if (!(SYS_RUN_LEVEL & RLF_VGA)) {
#ifdef UNHOLYOS_BOOT_TESTS
    BootKernelCfgReport();
#endif
    BootPutS("Text mode: kernel ready; graphical Adam startup disabled");
    SerialPutS("UnholyOS: text mode kernel ready; graphical Adam startup disabled\r\n");
    for (;;)
      asm volatile("cli; hlt" : : : "memory");
  }
  if (!StartOS())
    return;
  SYS_RUN_LEVEL |= RLF_ADAM_SERVER;
  SerialPutS("UnholyOS: kernel entered in 64-bit mode\r\n");
  SrvTaskContCpp();
}
