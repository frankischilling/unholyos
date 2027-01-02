#pragma once

#include "../Adam/Opt/Boot/DskISORedSea.UHPP"
#include "../Adam/Opt/Boot/BootDVD.UHPP"

void ChangeDVD(CMonitor &vm,const fs::path &media)
{
  vm.Command(R"({"execute":"blockdev-open-tray","arguments":{"device":"ide1-cd0","force":true}})");
  vm.Command(R"({"execute":"blockdev-change-medium","arguments":{"device":"ide1-cd0","filename":")"+
             fs::absolute(media).string()+R"(","format":"raw"}})");
}

Bytes SupplementaryDVD(bool scan)
{
  constexpr uint32_t volume_sectors=32, physical_sectors=48;
  constexpr uint32_t primary_root=21, supplementary_root=22, file_sector=23;
  Bytes disc(physical_sectors*DVD_BLK_SIZE);
  auto number=[&](size_t pos,uint32_t value,unsigned width) {
    WriteLE(disc,pos,value,width);
    for (unsigned i=0;i<width;++i)
      disc[pos+width+i]=value>>((width-1-i)*8);
  };
  auto descriptor=[&](unsigned sector,uint8_t type) {
    const size_t pos=sector*DVD_BLK_SIZE;
    disc[pos]=type;
    std::copy_n("CD001",5,disc.begin()+pos+1);
    disc[pos+6]=1;
    return pos;
  };
  auto record=[&](size_t pos,uint32_t sector,uint32_t size,bool dir,
                  std::span<const uint8_t> name) {
    disc[pos]=33+name.size()+!(name.size()&1);
    number(pos+2,sector,4);
    number(pos+10,size,4);
    disc[pos+18]=126;
    disc[pos+19]=12;
    disc[pos+20]=8;
    disc[pos+25]=dir ? 2 : 0;
    number(pos+28,1,2);
    disc[pos+32]=name.size();
    std::copy(name.begin(),name.end(),disc.begin()+pos+33);
  };
  constexpr uint8_t current[]{0},parent[]{1};
  for (auto type:{ISOT_PRI_VOL_DESC,ISOT_SUPPLEMENTARY_DESC}) {
    const bool supplementary=type==ISOT_SUPPLEMENTARY_DESC;
    const auto pos=descriptor(supplementary ? 17 : 16,type);
    const auto root=supplementary ? supplementary_root : primary_root;
    const auto directory=root*DVD_BLK_SIZE;
    number(pos+80,volume_sectors,4);
    number(pos+120,1,2);
    number(pos+124,1,2);
    number(pos+128,DVD_BLK_SIZE,2);
    if (supplementary)
      std::copy_n("%/E",3,disc.begin()+pos+88);
    record(pos+152,root,DVD_BLK_SIZE,true,current);
    disc[pos+881]=1;
    record(directory,root,DVD_BLK_SIZE,true,current);
    record(directory+34,root,DVD_BLK_SIZE,true,parent);
    constexpr uint8_t primary_name[]{'R','E','A','D','.', 'T','X','T',';','1'};
    constexpr uint8_t joliet_name[]{0,'R',0,'E',0,'A',0,'D',0,'.',0,'T',0,'X',0,'T',0,';',0,'1'};
    record(directory+68,file_sector,5,false,supplementary ?
           std::span<const uint8_t>(joliet_name) : std::span<const uint8_t>(primary_name));
    if (supplementary) {
      // The high bytes and the incomplete final pair do not enter the name.
      constexpr uint8_t pairs[]{1,'P',2,'A',3,'I',4,'R',5,'.',6,'H',7,'C',8};
      const size_t pos=directory+68+disc[directory+68];
      record(pos,file_sector,5,false,pairs);
      disc[pos+24]=67;
      if (scan) {
        auto entry=[&](size_t p,std::string_view name,uint32_t sector=23,
                       uint32_t size=5,bool dir=false) {
          Bytes id;
          for (char ch:name) {
            id.push_back(0);
            id.push_back(ch);
          }
          record(p,sector,size,dir,id);
          return p+disc[p];
        };
        // A directory without "." gets one sector. Another has a partial
        // second sector. Both have records after runs of zero bytes.
        auto next=entry(pos+disc[pos],"Single",24,DVD_BLK_SIZE,true);
        next=entry(next,"Long",25,DVD_BLK_SIZE+123,true);
        next=entry(next,"Bad/Name");
        next=entry(next,"Empty.TXT",28,0);
        next=entry(next,"Across.BIN.C;1",29,DVD_BLK_SIZE+1);
        next=entry(next,"Exact.HC.Z",31,BLK_SIZE);
        next=entry(next,"Plain.C");
        next=entry(next,"Plain.Z");
        entry(next,"Stream.BIN",19,DVD_BLK_SIZE+17);
        for (size_t i=0;i<8;i++)
          std::fill_n(disc.begin()+19*DVD_BLK_SIZE+i*BLK_SIZE,BLK_SIZE,0x40+i);
        for (size_t i=0;i<2*DVD_BLK_SIZE;i++)
          disc[29*DVD_BLK_SIZE+i]=uint8_t(i*31+7);
        std::fill_n(disc.begin()+31*DVD_BLK_SIZE,BLK_SIZE,0xB7);
        next=entry(24*DVD_BLK_SIZE,"First.TXT");
        entry(next+17,"Gap.TXT");
        record(25*DVD_BLK_SIZE,25,DVD_BLK_SIZE+123,true,current);
        record(25*DVD_BLK_SIZE+34,root,DVD_BLK_SIZE,true,parent);
        entry(25*DVD_BLK_SIZE+69,"Middle.TXT");
        entry(26*DVD_BLK_SIZE+41,"Last.TXT");
        entry(27*DVD_BLK_SIZE,"Outside.TXT");
      }
    }
  }
  if (scan) {
    // The supplemental scanner reads these sectors independently of
    // the stock descriptor sequence at sector 16.
    WriteLE(disc,4*DVD_BLK_SIZE,5,2); // Partition starting at sector 6
    WriteLE(disc,4*DVD_BLK_SIZE+188,6,4);
    WriteLE(disc,5*DVD_BLK_SIZE,8,2);
    WriteLE(disc,6*DVD_BLK_SIZE,256,2);
    WriteLE(disc,7*DVD_BLK_SIZE,261,2);
    WriteLE(disc,8*DVD_BLK_SIZE,266,2);
    WriteLE(disc,9*DVD_BLK_SIZE,257,2);
    WriteLE(disc,11*DVD_BLK_SIZE,2,2);
    WriteLE(disc,12*DVD_BLK_SIZE,8,2);
    WriteLE(disc,13*DVD_BLK_SIZE,258,2);
    const auto pos=descriptor(15,ISOT_SUPPLEMENTARY_DESC);
    number(pos+80,volume_sectors,4);
    record(pos+156,supplementary_root,DVD_BLK_SIZE,true,current);
  }
  descriptor(18,ISOT_TERMINATOR);
  std::copy_n("HELLO",5,disc.begin()+file_sector*DVD_BLK_SIZE);
  return disc;
}

void WriteDVDImage(const fs::path &image,const Bytes &disc)
{
  std::ofstream out(image,std::ios::binary);
  out.write(reinterpret_cast<const char *>(disc.data()),disc.size());
  out.close();
  Check(bool(out),"Could not save the supplementary descriptor fixture");
}

static int TestDVDLoaderBoundary(char **argv)
{
  const auto *qemu=argv[2];
  const auto tool=fs::absolute(argv[3]),loader=fs::absolute(argv[4]),
             source=fs::absolute(argv[5]),dir=fs::absolute(argv[6]);
  constexpr auto capacity=BOOT_RAM_FILE_LIMIT-BOOT_RAM_BASE;
  constexpr auto sectors=(capacity+DVD_BLK_SIZE-1)/DVD_BLK_SIZE;
  constexpr auto first_high=BOOT_DVD_HIGH_OFFSET/DVD_BLK_SIZE+1;
  constexpr auto last_high=(BOOT_DVD_HIGH_LIMIT+DVD_BLK_SIZE-1)/DVD_BLK_SIZE;
  static_assert(sectors==286 && BOOT_DVD_RELOC_BASE==0x96600 &&
                BOOT_RAM_LIMIT-BOOT_STK_SIZE==0x96E00);
  static_assert(DvdExtentFits({1,sectors,0}) && DvdExtentFits({1,sectors,1}) &&
                DvdExtentFits({1,sectors,2}) && DvdExtentFits({1,sectors,3}) &&
                !DvdExtentFits({1,sectors+1,0}) && !DvdExtentFits({1,sectors,4}) &&
                !DvdExtentFits({1,0,0}) && !DvdExtentFits({UINT32_MAX,sectors,0}) &&
                DvdExtentFits({1,first_high,0}) && DvdExtentFits({1,last_high,0}) &&
                !DvdExtentFits({1,first_high,1}) && !DvdExtentFits({1,last_high+1,0}) &&
                !DvdExtentFits({UINT32_MAX-last_high+2,last_high,0}));
  try {
    fs::create_directories(dir);
    auto build=[&](const fs::path &kernel,const fs::path &iso,unsigned dirs,
                   const fs::path &legacy={}) {
      const auto &stage1=legacy.empty()?loader:legacy;
      std::vector<std::string> args{tool.string(),stage1.string(),kernel.string(),iso.string()};
      for (unsigned i=0;i<dirs;i++) {
        args.emplace_back("--dir");
        args.push_back("Dir"+std::to_string(i));
      }
      std::vector<char *> raw;
      for (auto &arg:args) raw.push_back(arg.data());
      raw.push_back(nullptr);
      auto child=fork();
      Check(child>=0,"Could not launch MakeISO");
      if (!child) {
        execv(raw[0],raw.data());
        _exit(127);
      }
      int status=0;
      pid_t waited;
      do waited=waitpid(child,&status,0); while (waited<0 && errno==EINTR);
      Check(waited==child && WIFEXITED(status),"MakeISO did not exit normally");
      return WEXITSTATUS(status);
    };

    auto kernel=FileRead(source);
    Check(kernel.size()<=capacity && kernel.size()>=sizeof(CBinFile),"Invalid boundary test kernel");
    // An ordinary image has the original loader and zero sector padding.
    auto regular=dir/"regular.iso";
    auto small=dir/"regular.BIN.C";
    auto low=kernel;
    low.resize(BLK_SIZE);
    WriteLE(low,offsetof(CBinFile,patch_table_offset),low.size()-8,8);
    WriteLE(low,offsetof(CBinFile,file_size),low.size(),8);
    WriteDVDImage(small,low);
    Check(!build(small,regular,29),"Could not build a single-block DVD image");
    auto regular_disc=FileRead(regular);
    constexpr size_t origin=ISO_LOADER_LBA*DVD_BLK_SIZE;
    Check(regular_disc.size()>=origin+DVD_BLK_SIZE,"Missing ordinary DVD boot sector");
    auto *start_loader=regular_disc.data()+origin;
    const auto standard=BootDVDPatch(start_loader);
    Check(standard.original && standard.extent==136 &&
          ReadLE(regular_disc,origin+CBootDVDPatch::jump,2)==CBootDVDPatch::main &&
          std::all_of(start_loader+CBootDVDPatch::end,start_loader+DVD_BLK_SIZE,
                      [](uint8_t b){return !b;}),"Unexpected extended loader on a small image");
    std::fill_n(start_loader+standard.extent,8,0);
    uint64_t hash=0xCBF29CE484222325ULL;
    for (unsigned i=0;i<CBootDVDPatch::end;i++)
      hash=(hash^start_loader[i])*0x100000001B3ULL;
    Check(hash==0x79BBF9A7F5655109ULL,"Ordinary DVD loader differs from BootDVD.HC");

    // Before the fixed BootDVD.HC layout, the marker began at byte 172.
    const auto previous=dir/"marker-loader.bin",previous_iso=dir/"marker.iso";
    Bytes marked(DVD_BLK_SIZE,0);
    std::copy_n("UNHOLYOS-CD-LBA!",16,marked.begin()+172);
    WriteDVDImage(previous,marked);
    Check(!build(small,previous_iso,29,previous),"Could not patch a marker-based loader");
    const auto marked_disc=FileRead(previous_iso);
    Check(marked_disc.size()>=origin+DVD_BLK_SIZE,"Missing marker-based loader");
    const auto previous_layout=BootDVDPatch(marked_disc.data()+origin);
    Check(!previous_layout.original && previous_layout.extent==188 &&
          previous_layout.high==204 && ReadLE(marked_disc,origin+188,4)>ISO_LOADER_LBA &&
          ReadLE(marked_disc,origin+192,2)==1 && !ReadLE(marked_disc,origin+194,2),
          "Incorrect extent in a marker-based loader");
    const auto original_size=kernel.size();
    kernel.resize(capacity,0);
    WriteLE(kernel,offsetof(CBinFile,file_size),kernel.size(),8);
    for (size_t i=original_size;i<capacity;i++)
      kernel[i]=uint8_t(i^(i>>8));
    const auto padded=dir/"padded.BIN.C";
    WriteDVDImage(padded,kernel);
    auto patch_offset=[&](const Bytes &disc) {
      const size_t begin=ISO_LOADER_LBA*DVD_BLK_SIZE,end=begin+DVD_BLK_SIZE;
      Check(disc.size()>=end,"Missing boundary DVD loader");
      const auto layout=BootDVDPatch(disc.data()+begin);
      Check(layout.extent==136,"Wrong BDVD_BLK_LO offset");
      return begin+layout.extent;
    };
    // Vary the root directory allocation to exercise every RedSea shift.
    constexpr unsigned dirs[]{29,0,13,21};
    for (unsigned shift=0;shift<4;shift++) {
      const auto capture=dir/("shift-"+std::to_string(shift));
      fs::create_directories(capture);
      const auto iso=capture/"boundary.iso";
      Check(!build(padded,iso,dirs[shift]),"MakeISO rejected a bounded kernel");
      const auto disc=FileRead(iso);
      const auto patch=patch_offset(disc),lba=ReadLE(disc,patch,4);
      Check(ReadLE(disc,origin+CBootDVDPatch::jump,2)==CBootDVDPatch::large,
            "Boundary DVD did not select the extended read loop");
      const auto start=lba*DVD_BLK_SIZE+shift*BLK_SIZE;
      Check(ReadLE(disc,patch+4,2)==sectors && ReadLE(disc,patch+6,2)==shift &&
            start<=disc.size() && kernel.size()<=disc.size()-start &&
            std::equal(kernel.begin(),kernel.end(),disc.begin()+start),
            "Boundary DVD extent differs from the packed kernel");
      CMonitor vm(qemu,iso,capture,"pc","512",false);
      vm.Connect();
      vm.ResetDeadline(90s);
      vm.WaitSerial(capture/"serial.log",COMPILER_FAILURE_MARKER);
      Check(ReadPhysical<1>(vm,BOOT_RAM_BASE+offsetof(CKernel,boot_src),'w')[0]==(4|(shift<<16)) &&
            ReadPhysical<1>(vm,BOOT_RAM_BASE+offsetof(CKernel,boot_blk),'w')[0]==lba,
            "DVD loader altered the handoff");
      const auto tail=capture/"kernel-tail.bin";
      vm.Command(R"({"execute":"pmemsave","arguments":{"val":)"+
                 std::to_string(BOOT_RAM_FILE_LIMIT-DVD_BLK_SIZE)+R"(,"size":2048,"filename":")"+
                 tail.string()+R"("}})");
      const auto bytes=FileRead(tail);
      Check(std::equal(bytes.begin(),bytes.end(),kernel.end()-DVD_BLK_SIZE,kernel.end()),
            "DVD loader altered the last 2048 kernel bytes");
      vm.Quit();
      std::cout<<"DVD boundary: "<<kernel.size()<<" bytes, "<<sectors
               <<" sectors, shift "<<shift<<" booted\n";
    }

    // The host writer must reject a read extending into the live loader.
    const auto oversized=dir/"oversized.BIN.C",rejected=dir/"rejected.iso";
    for (size_t size:{capacity+16,sectors*DVD_BLK_SIZE+16}) {
      kernel.resize(size,0);
      WriteLE(kernel,offsetof(CBinFile,file_size),kernel.size(),8);
      WriteDVDImage(oversized,kernel);
      fs::remove(rejected);
      Check(build(oversized,rejected,29)==1 && !fs::exists(rejected),
            "MakeISO accepted an overlapping DVD extent");
    }

    // A long file needs matching HDV1 markers on the loader and kernel.
    const auto valid=FileRead(dir/"shift-0"/"boundary.iso");
    const auto patch=patch_offset(valid);
    const auto start=ReadLE(valid,patch,4)*DVD_BLK_SIZE;
    auto old=FileRead(loader);
    const auto mark=BootDVDPatch(old.data()).high;
    Check(ReadLE(old,mark,4)==BOOT_DVD_HIGH_MARK,"Missing high DVD capability");
    auto damaged=old;
    WriteLE(damaged,mark+4,0,2);
    const auto bad_loop=dir/"missing-loop.bin";
    WriteDVDImage(bad_loop,damaged);
    Check(build(padded,rejected,29,bad_loop)==1 && !fs::exists(rejected),
          "Accepted missing extended read loop");
    WriteLE(old,mark,0,4);
    const auto legacy=dir/"legacy-loader.bin";
    WriteDVDImage(legacy,old);
    Check(!build(padded,dir/"legacy.iso",29,legacy),"Legacy loader rejected low kernel");
    kernel.resize(BOOT_DVD_HIGH_OFFSET+16);
    WriteLE(kernel,offsetof(CBinFile,file_size),kernel.size(),8);
    WriteLE(kernel,offsetof(CBinFile,patch_table_offset),kernel.size()-8,8);
    WriteDVDImage(oversized,kernel);
    Check(build(oversized,rejected,29)==1 && !fs::exists(rejected),
          "Unmarked high DVD kernel passed");
    WriteLE(kernel,offsetof(CKernel,boot_patch_table_base),BOOT_DVD_HIGH_MARK,4);
    WriteDVDImage(oversized,kernel);
    Check(build(oversized,rejected,29,legacy)==1 && !fs::exists(rejected),
          "Legacy loader accepted high kernel");
    for (std::string_view invalid:{"bad-count","bad-shift","bad-marker","high-shift",
                                  "bad-high-org","short-high"}) {
      auto disc=valid;
      constexpr uint64_t sentinel=0x123456789ABCDEF0ULL;
      WriteLE(disc,(ISO_LOADER_LBA+1)*DVD_BLK_SIZE-8,sentinel,8);
      if (invalid=="bad-count") WriteLE(disc,patch+4,sectors+1,2);
      else if (invalid=="bad-shift") WriteLE(disc,patch+6,4,2);
      else {
        WriteLE(disc,patch+4,first_high,2);
        std::copy_n(kernel.begin(),BLK_SIZE,disc.begin()+start);
        if (invalid=="bad-marker") WriteLE(disc,start+offsetof(CKernel,boot_patch_table_base),0,4);
        if (invalid=="high-shift") WriteLE(disc,patch+6,1,2);
        if (invalid=="bad-high-org") WriteLE(disc,start+offsetof(CBinFile,org),0,8);
      }
      const auto capture=dir/invalid;
      fs::create_directories(capture);
      const auto iso=capture/"boundary.iso";
      WriteDVDImage(iso,disc);
      CMonitor vm(qemu,iso,capture,"pc","512",false);
      vm.Connect();
      vm.ResetDeadline(30s);
      const auto end=Clock::now()+10s;
      bool halted=false;
      do {
        const auto registers=vm.Hmp("info registers");
        halted=registers.find("CS =9660")!=registers.npos &&
               registers.find("HLT=1")!=registers.npos;
        if (!halted) std::this_thread::sleep_for(50ms);
      } while (!halted && Clock::now()<end);
      Check(halted && ReadText(capture/"serial.log").empty(),
            "Malformed DVD extent did not halt in the relocated loader");
      Check(ReadPhysical<1>(vm,BOOT_DVD_RELOC_BASE+DVD_BLK_SIZE-8)[0]==sentinel,
            "DVD loader did not relocate the full boot sector");
      vm.Quit();
    }
    std::cout<<"DVD boundary: rejected invalid extents, markers, shifts and truncated high data\n";
    return 0;
  } catch (const std::exception &error) {
    std::cerr<<error.what()<<"\nEvidence "<<dir<<'\n';
    return 1;
  }
}

// Load the original scanner before exchanging the boot DVD for the fixture.
static void LoadISO3(CCharacterGraphicsTest &test,bool reference)
{
  test.setup_ram_disk("iso3_bd",'B',511);
  const auto path=test.dir/"ISO3Setup.HC";
  std::ofstream out(path,std::ios::binary);
  if (reference) {
    test.upload_file("Home/Supplemental/Sup1CodeScraps/FileSysISO3.HC","B:/ISO3.HC.Z");
    out<<"#define ISO3_SOURCE \"B:/ISO3.HC.Z\"\n";
  } else
    out<<"#define ISO1_NATIVE 1\n";
  out<<ReadText("Linux/Fixtures/ISO1FindRef.HC")<<'\n'
     <<ReadText("Linux/Fixtures/ISO3Ref.HC")<<'\n';
  if (reference)
    out<<ReadText("Home/Snippets/LoadISO3.HC")<<'\n';
  else
    out<<"ExeFile2(\"::/Home/Snippets/LoadISO3.HC\");\n";
  out<<ReadText("Linux/Fixtures/ISO3Loaded.HC");
  out.close();
  Check(bool(out),"Could not prepare the supplemental scanner");
  test.upload(path,true);
  test.wait_text("ISO3 names FF FF F DONE");
  std::cout<<"The ISO3 scanner restored all eight task names after loading and throwing\n";
}

static void VerifyISO1Find(CCharacterGraphicsTest &test,bool reference)
{
  // The V5.03 kernel omits FileSysISO.HC. Compile the original lookup
  // with the ISO sector mapping from DskCluster.HC::RClustersBlks.
  const auto path=test.dir/"ISO1Find.HC";
  std::ofstream out(path,std::ios::binary);
  if (reference)
    out<<ReadText("Linux/Fixtures/DocLinkSources/Kernel/BlkDev/FileSysISO.HC")<<'\n';
  out<<ReadText("Linux/Fixtures/ISO1FindProbe.HC");
  if (reference) {
    // The stock boot project omits DskISO9660.HC. Load the original
    // directory and path routines up to the volume descriptor writer.
    const auto src=ReadText("Linux/Fixtures/DocLinkSources/Adam/Opt/Boot/DskISO9660.HC");
    const auto record=src.find("class CCDVDUserData"),end=src.find("I64 DVDFileCreate2(");
    const auto begin=src.find("I64 DVDTableLen("),writer=src.find("public I64 ISO9660ISO(");
    Check(record<end && end<begin && begin<writer && writer!=src.npos,
          "Cannot locate the original ISO path routines");
    out<<"\nclass CISO1PathEntry {U8 name_len,ext_attr_len; U32 blk; "
          "U16 parent_entry_num; U8 name,pad;};\n"
       <<src.substr(record,writer-record);
  }
  out<<'\n'<<ReadText("Linux/Fixtures/ISOPathTableProbe.HC");
  out<<'\n'<<ReadText("Linux/Fixtures/ISOFileCreateProbe.HC");
  out<<'\n'<<ReadText("Linux/Fixtures/ISO3Probe.HC");
  if (reference)
    out<<'\n'<<ReadText("Linux/Fixtures/ISO1StreamRef.HC")<<'\n'
       <<ReadText("Linux/Fixtures/DocLinkSources/Kernel/BlkDev/DskCFile.HC");
  out<<'\n'<<ReadText("Linux/Fixtures/ISO1StreamProbe.HC");
  out.close();
  Check(bool(out),"Could not prepare ISO1FileFind");
  test.upload(path,true);
  test.wait_text("ISO entry FF DONE");
  test.wait_text("ISO read 1FF DONE");
  if (!reference)
    test.wait_text("ISO tree F DONE");
  test.wait_text("ISO tables FFFF DONE");
  test.wait_text("ISO create 1FFFF DONE");
  test.wait_text("ISO3 scan FF DONE");
  test.wait_text("ISO stream 3FF DONE");
  if (!reference) {
    test.wait_text("ERROR: File System");
    test.wait_text("ISO copy 1F DONE");
  }
  test.cmd("ISOFileBoundary(Let2Drv('C'));");
  test.wait_text("ISO boundary FF DONE");
  test.cmd("ISO3Partition(Let2Drv('T'));");
  test.wait_text("ISO3 partition FF DONE");
}

static int TestDVDSupplementary(const char *qemu,const fs::path &boot_media,
                               const fs::path &dir,const fs::path &disk,bool reference)
{
  try {
    fs::create_directories(dir);
    const auto disc=SupplementaryDVD(true);
    const auto image=dir/"supplementary.iso";
    WriteDVDImage(image,disc);

    const auto *accel=reference?nullptr:std::getenv("FRAME_ACCEL");
    CMonitor vm(qemu,boot_media,dir,FrameMachine(accel),"512",false,disk,false,true);
    vm.Connect(accel);
    vm.ResetDeadline(90s);
    const auto boot=reference ? "" : vm.Boot(dir/"serial.log");
    auto test=OriginalKernelTerminal(vm,dir,boot,reference);
    // Keep stock key timing on the reference DVD. Wait for the mount
    // result on the rewrite before swapping the boot disc.
    if (reference)
      test.WaitDesktop("T:/Home>");
    else {
      test.base=ReadPhysical<1>(vm,ReadBootExport(vm,"gr")+offsetof(CGrGlbls,text_base))[0];
      test.wait_text("T:/Home>");
      AnswerDistroOnce(test,false,false);
    }
    vm.ResetDeadline(120s);
    test.cmd("WinMax;AutoComplete(0);");
    LoadISO3(test,reference);
    vm.ResetDeadline(120s);
    test.enter_setup("CDrv *jd=Let2Drv('T');");
    test.enter_setup("U8 *jb=CAlloc(65536);");
    test.enter_setup("if(!Let2Drv('C',0))ATAMount('C',BDT_ATA,0x1F0,0x3F4,0);");
    if (!reference) {
      test.enter_setup(R"("JOLMOUNT %d\n",!!Let2Drv('C',0);)");
      test.wait_text("JOLMOUNT 1");
    }
    ChangeDVD(vm,image);
    test.refresh_disc();
    test.cmd(R"("JOL1 %d %d %d\n",jd->fs_type,jd->spc,jd->size;)");
    test.wait_text("JOL1 3 4 128");
    test.cmd(R"("JOL2 %d %d %d\n",jd->root_clus,jd->data_area,jd->drv_offset;)");
    test.wait_text("JOL2 22 0 0");
    test.cmd(R"("JOLINFO %d\n",jd->file_system_info_sect;)");
    test.wait_text("JOLINFO 0");
    vm.ResetDeadline(120s);
    VerifyISO1Find(test,reference);
    test.snapshot("directory-scan");
    if (!reference) {
      test.enter_setup(R"(I64 jfs;U8 *jfile=FileRead("T:/READ.TXT",&jfs);)");
      test.cmd(R"("JOLFILE %d\n",jfile && jfs==5 && !MemCmp(jfile,"HELLO",5);)");
      test.wait_text("JOLFILE 1");
      test.enter_setup("Free(jfile);");
    }
    vm.ResetDeadline(120s);
    test.enter_setup("BlkRead(jd,jb,0,jd->size);");
    test.enter_setup(R"("JOLBUF %X %X %X\n",jb,jd->size,Fs;)");
    const auto [address,blocks,task]=test.addresses("JOLBUF ",{1,1,1});
    Check(task && blocks==128 && test.in_memory(address,blocks*BLK_SIZE),
          "Invalid supplementary volume buffer");
    const auto bytes=CaptureCompilerMemory(vm,dir/"raw-volume.bin",address,blocks*BLK_SIZE);
    Check(std::equal(bytes.begin(),bytes.end(),disc.begin()),
          "Raw ISO9660 sectors differ from the fixture");
    test.enter_setup("Drv('C');");
    // The FAT32 test disk is attached with a disposable QEMU snapshot.
    test.enter_setup("Let2BlkDev('C')->flags&=~BDF_READ_ONLY;");
    test.enter_setup(R"(DVDImageRead('T',"C:/JOLIET");)");
    test.enter_setup("I64 jlen;");
    test.enter_setup(R"(U8 *jc=FileRead("C:/JOLIET.ISO",&jlen);)");
    test.enter_setup(R"("JOLCOPY %X %X %X\n",jc,jlen,Fs;)");
    const auto [copy,copy_size,copy_task]=test.addresses("JOLCOPY ",{1,1,1});
    Check(copy_task && copy_size==bytes.size() && test.in_memory(copy,copy_size),
          "The image copy did not end at the supplementary volume boundary");
    Check(CaptureCompilerMemory(vm,dir/"guest-copy.iso",copy,copy_size)==bytes,
          "DVDImageRead did not reproduce the declared ISO9660 volume");
    test.snapshot("supplementary");

    if (!reference) {
      auto invalid=disc;
      constexpr size_t pos=17*DVD_BLK_SIZE+offsetof(CISOPriDesc,root_dir_record)+
                           offsetof(CISODirEntry,loc);
      WriteLE(invalid,pos,32,4);
      WriteLE(invalid,pos+4,32ULL<<24,4);
      const auto bad_image=dir/"invalid-root.iso";
      WriteDVDImage(bad_image,invalid);
      ChangeDVD(vm,bad_image);
      test.cmd("Bool jbad=FALSE;");
      test.cmd(R"(try{DskChg('T');}catch{jbad=Fs->except_ch=='Drv';Fs->catch_except=TRUE;})");
      test.cmd(R"("JOLBAD %d %d %d\n",jbad,jd->root_clus,jd->size;)");
      test.wait_text("JOLBAD 1 0 0");
    }
    ChangeDVD(vm,boot_media);
    test.refresh_disc();
    test.cmd(R"("JOLSEA %d %d\n",jd->fs_type,Cd("/Home");)");
    test.wait_text("JOLSEA 1 1");
    test.snapshot("redsea-restored");
    vm.Quit();
    std::cout<<(reference ? "TempleOS" : "UnholyOS")
             <<" read and copied 128 ISO9660 blocks and restored RedSea\n";
    return 0;
  } catch (const std::exception &error) {
    std::cerr<<error.what()<<"\nEvidence "<<dir<<'\n';
    return 1;
  }
}

static void VerifyDVDDescriptorRemount(const char *qemu,const fs::path &media,
                                      const fs::path &invalid,const fs::path &dir)
{
  fs::create_directories(dir);
  CMonitor vm(qemu,media,dir,"pc","512",false);
  vm.Connect();
  vm.ResetDeadline(90s);
  const auto boot=vm.Boot(dir/"serial.log");
  auto test=OriginalKernelTerminal(vm,dir,boot,false);
  test.base=ReadPhysical<1>(vm,ReadBootExport(vm,"gr")+
                              offsetof(CGrGlbls,text_base))[0];
  Check(test.in_memory(test.base,sizeof(CCharacterGraphicsTest::Cells)),
        "Invalid DVD remount terminal text buffer");
  test.wait_text("T:/Home>");
  AnswerDistroOnce(test,false,false);
  // Start the media-change interval after the desktop has booted.
  vm.ResetDeadline(30s);
  test.cmd("WinMax;AutoComplete(0);");

  ChangeDVD(vm,invalid);
  test.cmd(R"(Bool de=FALSE;try{DskChg('T');}catch{de=Fs->except_ch=='Drv';Fs->catch_except=TRUE;})");
  test.cmd(R"(CDrv *dd=Let2Drv('T');"DVD reject %d %d %d %d\n",de,dd->fs_type,dd->spc,dd->size|dd->data_area|dd->root_clus|dd->drv_offset;)");
  const auto rejected=test.visible(test.wait_text("DVD reject 1 3 4 0"));
  Check(rejected.find("File System Not Supported")!=std::string::npos,
        "The media change did not report the unsupported descriptor");
  test.snapshot("dvd-rejected");

  vm.ResetDeadline(30s);
  ChangeDVD(vm,media);
  test.cmd(R"(DskChg('T');"DVD restored %d %d\n",dd->fs_type,Cd("/Home");)");
  test.wait_text("DVD restored 1 1");
  test.snapshot("dvd-restored");

  vm.ResetDeadline(60s);
  test.cmd("CBlkDev *db=dd->bd;");
  test.cmd("I64 limit=blkdev.cache_size/BLK_SIZE/4&~3;");
  test.cmd(R"("DVD limits %d %d\n",db->max_reads==MaxI64(128,MinI64(8192,limit)),db->max_writes==0x3FFFC;)");
  test.wait_text("DVD limits 1 1");
  vm.Command(R"({"execute":"eject","arguments":{"device":"ide1-cd0","force":true}})");
  test.cmd(R"(de=FALSE;try{DskChg('T');}catch{de=Fs->except_ch=='Drv';Fs->catch_except=TRUE;})");
  test.cmd(R"("Tray empty %d %d %d %d\n",de,dd->fs_type,dd->size,db->max_blk;)");
  test.cmd(R"("Tray cache %d %d %d\n",dd->root_clus|dd->fat1|dd->fat2,!!dd->cur_fat_blk,db->flags&BDF_INITIALIZED;)");
  test.wait_text("Tray empty 1 3 0 -1");
  test.wait_text("Tray cache 0 0 0");
  test.snapshot("dvd-ejected");
  ChangeDVD(vm,media);
  test.cmd("Bool (*validate)(U8);validate=&RedSeaValidate;");
  test.cmd(R"(DskChg('T');"Tray reload %d %d\n",(*validate)('T'),Cd("/Home");)");
  test.wait_text("Tray reload 1 1");
  test.snapshot("dvd-reloaded");
  vm.Quit();
  std::cout<<"DskChg cleared invalid and ejected media and reloaded the boot DVD\n";
}

static int TestDVDDescriptor(const char *qemu, const fs::path &media,
                             const fs::path &dir, bool reference,
                             std::string_view id)
{
  constexpr size_t first_descriptor=16*DVD_BLK_SIZE;
  try {
    Check(id.size()==5,"DVD descriptor ID must be five characters");
    Check(fs::is_regular_file(media) &&
              fs::file_size(media)>first_descriptor+DVD_BLK_SIZE,
          "Missing DVD volume descriptor");
    fs::create_directories(dir);
    const auto image=dir/"descriptor.iso";
    fs::copy_file(media,image,fs::copy_options::overwrite_existing);
    std::fstream file(image,std::ios::in|std::ios::out|std::ios::binary);
    char primary[6];
    file.seekg(first_descriptor);
    file.read(primary,sizeof(primary));
    Check(file && primary[0]==ISOT_PRI_VOL_DESC &&
              std::string_view(primary+1,5)=="CD001",
          "Expected the primary descriptor at sector 16");
    file.seekp(first_descriptor+1);
    file.write(id.data(),id.size());
    file.close();
    Check(bool(file),"Could not write the DVD descriptor fixture");
    Check(id!="CD001","Expected an unsupported descriptor ID");
    CMonitor vm(qemu,image,dir,"pc","512",false);
    vm.Connect();
    constexpr std::string_view diagnostic="File System Not Supported";
    if (reference) {
      const auto screen=dir/"descriptor-error.ppm";
      const auto deadline=Clock::now()+20s;
      bool found=false;
      do {
        vm.Command(R"({"execute":"screendump","arguments":{"filename":")"+
                   screen.string()+R"("}})");
        found=BootScreenHas(screen,diagnostic,0);
        if (found)
          break;
        std::this_thread::sleep_for(150ms);
      } while (Clock::now()<deadline);
      Check(found,"TempleOS did not report the unsupported volume descriptor");
    } else {
      const auto output=vm.WaitSerial(dir/"serial.log","UnholyOS: Could not load compiler module");
      Check(output.find(diagnostic)!=std::string::npos &&
                output.find(BOOT_MARKER)==std::string::npos,
            "UnholyOS did not report the unsupported volume descriptor");
    }
    vm.Quit();
    std::cout<<(reference ? "TempleOS" : "UnholyOS")<<" rejected "<<id
             <<" with the optical filesystem diagnostic\n";
    if (!reference)
      VerifyDVDDescriptorRemount(qemu,media,image,dir/"remount");
    return 0;
  } catch (const std::exception &error) {
    std::cerr<<error.what()<<'\n'<<"Evidence: "<<dir<<'\n';
    return 1;
  }
}
