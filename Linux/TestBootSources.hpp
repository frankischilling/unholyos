#pragma once

#include <optional>

// Pass a different low word in EAX at the last far jump. The BIOS still
// reads the same kernel from the same extent with the original block shift.
static size_t DVDSourceByte(const Bytes &disc)
{
  constexpr auto offset=ISO_LOADER_LBA*DVD_BLK_SIZE;
  Check(disc.size()>=offset+DVD_BLK_SIZE && BootDVDPatch(&disc[offset]).original,
        "Unknown DVD loader");
  const auto jump=ReadLE(disc,offset+CBootDVDPatch::jump,2);
  const auto code=disc.begin()+offset;
  constexpr uint8_t handoff[]{0x66,0xC1,0xE0,16,0xB8,BOOT_SRC_DVD,0,0xEA,0,0,0xC0,7};
  const bool small=jump==CBootDVDPatch::main;
  const auto begin=code+(small ? CBootDVDPatch::end-sizeof(handoff) : CBootDVDPatch::large);
  const auto end=code+(small ? CBootDVDPatch::end : DVD_BLK_SIZE);
  const auto found=std::search(begin,end,std::begin(handoff),std::end(handoff));
  Check(found!=end && std::search(found+1,end,std::begin(handoff),std::end(handoff))==end,
        "Expected a single DVD handoff");
  return found-disc.begin()+5;
}

static void BootSourceCase(const char *qemu,const fs::path &iso,const fs::path &disk,
                           const fs::path &dir,bool reference,unsigned source,bool accept,
                           unsigned shift)
{
  fs::create_directories(dir);
  const auto *accel=reference?nullptr:std::getenv("FRAME_ACCEL");
  CMonitor vm(qemu,iso,dir,FrameMachine(accel),"512",false,disk,false,reference);
  vm.Connect(accel);
  vm.ResetDeadline(120s);
  const auto boot=reference ? "" : vm.Boot(dir/"serial.log");
  auto test=OriginalKernelTerminal(vm,dir,boot,reference);
  std::optional<CCommandInput> input;
  auto answer=[&](const char *key) {
    if (input) input->Tap(key);
    else test.key(key,150ms);
  };
  auto command=[&](std::string_view line) {
    if (input) input->Command(line);
    else test.cmd(line);
  };
  auto wait=[&](const char *name,std::string_view text,std::string_view before={}) {
    const auto screen=dir/name;
    for (unsigned i=0;i<300;i++) {
      vm.Command(R"({"execute":"screendump","arguments":{"filename":")"+
                 screen.string()+R"("}})");
      if (BootScreenHas(screen,text,255,40,before))
        return;
      std::this_thread::sleep_for(200ms);
    }
    throw std::runtime_error("Missing startup text "+std::string(text)+" in "+screen.string());
  };
  if (source==BOOT_SRC_ROM)
    wait("question.ppm","Continue booting hard drive (y or n)?");
  else
    wait("no-question.ppm","T:/Home>",R"(#include "Once")");
  if (!reference) input.emplace(vm);
  if (source==BOOT_SRC_ROM) {
    answer(accept ? "y" : "n");
    if (accept) {
      // STD_DISTRO_DVD_CFG adds only T. Retry Once after mounting C.
      wait("unmounted.ppm","T:/Home>","Except:Drv");
      command("WinMax;DocClear(,1);");
      command(R"(ATAMount('C',BDT_ATA,0x1F0,0x3F4,0);)");
      command(R"(ExeFile("::/Once");)");
      wait("mounted.ppm","Continue booting hard drive (y or n)?");
      answer("y");
      wait("hard-drive.ppm","C Once 42 DONE");
    } else
      wait("declined.ppm","T:/Home>","Continue booting hard drive");
  }
  Check(ReadPhysical<1>(vm,BOOT_RAM_BASE+offsetof(CKernel,boot_src),'w')[0]==(source|(shift<<16)),
        "The kernel changed the boot source or block shift");
  if (!accept)
    command("WinMax;");
  command(R"("Source %d %d DONE\n",sys_boot_src.u16[0],6*7;)");
  wait("terminal.ppm","Source "+std::to_string(source)+" 42 DONE");
  const auto end=dir/"terminal.ppm";
  Check(!BootScreenHas(end,"Install onto hard drive") && !BootScreenHas(end,"Take Tour") &&
        !BootScreenHas(end,"Tip of the Day") && BootScreenHas(end,"C Once 42 DONE")==accept,
        "Once selected the wrong startup path");
  vm.Quit();
  std::cout<<dir.filename()<<" source "<<source<<" shift "<<shift<<" returned 42\n";
}

static int TestBootSources(char **argv,std::string_view mode)
{
  try {
    const bool reference=mode=="--boot-sources-reference";
    const bool all=reference || mode=="--boot-sources";
    const bool yes=all || mode=="--boot-sources-rom-yes";
    const bool no=all || mode=="--boot-sources-rom-no";
    const bool no_source=all || mode=="--boot-sources-null";
    Check(yes || no || no_source,"Unknown boot source test");
    auto disc=FileRead(argv[3]);
    const auto pos=DVDSourceByte(disc);
    constexpr auto start=ISO_LOADER_LBA*DVD_BLK_SIZE;
    const auto extent=start+BootDVDPatch(&disc[start]).extent;
    const auto shift=ReadLE(disc,extent+6,2);
    Check(shift<4,"Invalid DVD block shift");
    const auto root=fs::absolute(argv[5]);
    fs::create_directories(root);
    auto scratch=(root/"boot-XXXXXX").string();
    Check(mkdtemp(scratch.data()),"Could not create the boot source directory");
    const auto iso=fs::path(scratch)/"Source.iso";
    if (yes || no) {
      disc[pos]=BOOT_SRC_ROM;
      WriteDVDImage(iso,disc);
      if (yes) BootSourceCase(argv[2],iso,argv[4],root/"rom-yes",reference,BOOT_SRC_ROM,true,shift);
      if (no) BootSourceCase(argv[2],iso,argv[4],root/"rom-no",reference,BOOT_SRC_ROM,false,shift);
    }
    if (no_source) {
      disc[pos]=BOOT_SRC_NULL;
      WriteDVDImage(iso,disc);
      BootSourceCase(argv[2],iso,argv[4],root/"null",reference,BOOT_SRC_NULL,false,shift);
    }
    fs::remove(iso);
    fs::remove(scratch);
    return 0;
  } catch (const std::exception &e) {
    std::cerr<<e.what()<<'\n';
    return 1;
  }
}
