#pragma once

#include "../Adam/Opt/Boot/BootDVD.UHPP"

struct CAuthoredISOEntry
{
  uint32_t lba,size;
};

struct CAuthoredISOTree
{
  std::map<std::string,CAuthoredISOEntry> files;
  std::vector<CAuthoredISOEntry> directories;
  std::map<uint32_t,std::string> paths;
};

static uint32_t AuthoredISOBig(const Bytes &disc,size_t pos,unsigned bytes)
{
  uint32_t value=0;
  for (unsigned i=0;i<bytes;i++)
    value=(value<<8)|disc.at(pos+i);
  return value;
}

static uint32_t AuthoredISOBoth(const Bytes &disc,size_t pos,unsigned bytes)
{
  const auto value=ReadLE(disc,pos,bytes);
  Check(value==AuthoredISOBig(disc,pos+bytes,bytes),"ISO endian copies disagree");
  return value;
}

static std::string AuthoredISOName(const Bytes &disc,size_t pos,size_t len,bool wide)
{
  Check(pos+len<=disc.size() && (!wide || len%2==0),"Bad ISO identifier");
  std::string name;
  for (size_t i=0;i<len;) {
    if (wide)
      Check(!disc[pos+i++],"Unexpected high byte in Joliet identifier");
    name+=char(disc[pos+i++]);
  }
  return name;
}

static void AuthoredISODirectory(const Bytes &disc,CAuthoredISOTree &tree,
                                 CAuthoredISOEntry dir,uint32_t parent,
                                 const std::string &prefix,bool wide)
{
  auto pos=size_t(dir.lba)*DVD_BLK_SIZE;
  const auto end=pos+dir.size;
  Check(end<=disc.size() && dir.size && !(dir.size%DVD_BLK_SIZE),
        "Invalid authored directory extent");
  Check(tree.paths.emplace(dir.lba,prefix).second,"Duplicate directory extent");
  tree.directories.push_back(dir);
  unsigned index=0;
  while (pos<end) {
    auto len=disc[pos];
    const auto remaining=DVD_BLK_SIZE-pos%DVD_BLK_SIZE;
    if (!len) {
      Check(std::all_of(disc.begin()+pos,disc.begin()+pos+remaining,
                        [](uint8_t c){return c==0;}),"Directory sector padding");
      pos+=remaining;
      continue;
    }
    Check(len>=34 && len<remaining,"Directory record reaches the next sector");
    auto names=disc[pos+32];
    Check(len==33+names,"Directory record length differs from DVDFileCreate2");
    const CAuthoredISOEntry entry{AuthoredISOBoth(disc,pos+2,4),
                                  AuthoredISOBoth(disc,pos+10,4)};
    const bool directory=disc[pos+25]&2;
    Check(AuthoredISOBoth(disc,pos+28,2)==1 &&
          size_t(entry.lba)*DVD_BLK_SIZE+entry.size<=disc.size(),
          "Invalid authored file extent or volume number");
    if (index<2) {
      Check(names==1 && disc[pos+33]==index && directory &&
            entry.lba==(index?parent:dir.lba) && (!index?entry.size==dir.size:true),
            "Wrong self or parent directory record");
    } else {
      auto path=prefix+AuthoredISOName(disc,pos+33,names,wide);
      if (directory)
        AuthoredISODirectory(disc,tree,entry,dir.lba,path+'/',wide);
      else
        Check(tree.files.emplace(path,entry).second,"Duplicate ISO filename");
    }
    index++;
    pos+=len;
  }
  Check(index>=2,"Missing self and parent directory records");
}

static CAuthoredISOTree AuthoredISODescriptor(const Bytes &disc,size_t lba,bool wide)
{
  const auto desc=lba*DVD_BLK_SIZE;
  Check(disc.at(desc)==(wide?2:1) && disc.at(desc+6)==1 && disc.at(desc+881)==1 &&
        std::equal(disc.begin()+desc+1,disc.begin()+desc+6,"CD001") &&
        (!wide || std::equal(disc.begin()+desc+88,disc.begin()+desc+91,"%/E")) &&
        AuthoredISOBoth(disc,desc+80,4)*DVD_BLK_SIZE==disc.size() &&
        AuthoredISOBoth(disc,desc+120,2)==1 && AuthoredISOBoth(disc,desc+124,2)==1 &&
        AuthoredISOBoth(disc,desc+128,2)==DVD_BLK_SIZE,
        "Invalid authored ISO volume descriptor");
  const auto root=desc+156;
  Check(disc.at(root)==34 && disc.at(root+25)==2 && disc.at(root+32)==1 && disc.at(root+33)==!wide,
        "Invalid root record in the authored descriptor");
  const CAuthoredISOEntry dir{AuthoredISOBoth(disc,root+2,4),AuthoredISOBoth(disc,root+10,4)};
  CAuthoredISOTree tree;
  AuthoredISODirectory(disc,tree,dir,dir.lba,"",wide);

  const auto size=AuthoredISOBoth(disc,desc+132,4);
  const size_t little=ReadLE(disc,desc+140,4)*DVD_BLK_SIZE;
  const size_t big=AuthoredISOBig(disc,desc+148,4)*DVD_BLK_SIZE;
  Check(size && little!=big && little+size<=disc.size() && big+size<=disc.size() &&
        !ReadLE(disc,desc+144,4) && !ReadLE(disc,desc+152,4),
        "Invalid ISO path table locations");
  size_t offset=0;
  std::vector<std::string> paths;
  auto remaining=tree.paths;
  while (offset<size) {
    auto len=disc[little+offset];
    auto bytes=8+len+(len&1);
    Check(len && offset+bytes<=size && len==disc[big+offset],
          "Invalid ISO path table record length");
    auto path_lba=ReadLE(disc,little+offset+2,4);
    auto parent=ReadLE(disc,little+offset+6,2);
    Check(path_lba==AuthoredISOBig(disc,big+offset+2,4) &&
          parent==AuthoredISOBig(disc,big+offset+6,2) && parent &&
          parent<=(offset?paths.size():1) &&
          std::equal(disc.begin()+little+offset+8,disc.begin()+little+offset+bytes,
                     disc.begin()+big+offset+8),
          "Path tables disagree");
    std::string path;
    if (!offset)
      Check(len==2 && !disc[little+8] && !disc[little+9] && path_lba==dir.lba,
            "Wrong root path record");
    else {
      path=paths[parent-1]+AuthoredISOName(disc,little+offset+8,len,wide)+'/';
      Check(!(len&1) || !disc[little+offset+8+len],"Incorrect path name padding");
    }
    const auto found=remaining.find(path_lba);
    Check(found!=remaining.end() && found->second==path,
          "Path table name or parent disagrees with the directory tree");
    remaining.erase(found);
    paths.push_back(path);
    offset+=bytes;
  }
  Check(remaining.empty(),"Path table omitted a directory");
  return tree;
}

static CAuthoredISOTree AuthoredISOTrees(const Bytes &disc,bool boot)
{
  auto primary=AuthoredISODescriptor(disc,16,false);
  const auto joliet=AuthoredISODescriptor(disc,boot?18:17,true);
  Check(primary.files.size()==joliet.files.size(),"Joliet contains different files");
  for (const auto &[name,entry]:primary.files) {
    const auto other=joliet.files.at(name);
    Check(entry.lba==other.lba && entry.size==other.size,"Joliet did not share file extents");
  }
  Check(disc.at((boot?19:18)*DVD_BLK_SIZE)==ISOT_TERMINATOR,"Missing ISO descriptor terminator");
  return primary;
}

static void AuthoredISOFile(const Bytes &disc,CAuthoredISOEntry entry,const Bytes &expected)
{
  const auto pos=size_t(entry.lba)*DVD_BLK_SIZE;
  const auto padded=(entry.size+DVD_BLK_SIZE-1)/DVD_BLK_SIZE*DVD_BLK_SIZE;
  Check(entry.size==expected.size() && pos+padded<=disc.size() &&
        std::equal(expected.begin(),expected.end(),disc.begin()+pos) &&
        std::all_of(disc.begin()+pos+entry.size,disc.begin()+pos+padded,
                    [](uint8_t c){return c==0;}),"Incorrect ISO payload or sector padding");
}

static int TestISO9660Writer(const char *qemu,const fs::path &media,const fs::path &dir,
                             const fs::path &disk)
{
  try {
    fs::create_directories(dir);
    CMonitor vm(qemu,media,dir,"pc","512",false,disk);
    vm.Connect();
    const auto log=vm.Boot(dir/"serial.log");
    auto test=OriginalKernelTerminal(vm,dir,log,false);
    test.base=ReadPhysical<1>(vm,ReadBootExport(vm,"gr")+
                                  offsetof(CGrGlbls,text_base))[0];
    test.wait_text("T:/Home>");
    vm.ResetDeadline(150s);
    test.enter_setup("WinMax;AutoComplete(0);");
    test.enter_setup("if(!Let2Drv('C',0))ATAMount('C',BDT_ATA,0x1F0,0x3F4,0);");
    test.enter_setup("Let2BlkDev('C')->flags&=~BDF_READ_ONLY;");
    test.setup_ram_disk("od_bd", 'B', 16383);
    test.enter_setup(R"(ExeFile("T:/ISOMaskProbe.HC");)");
    test.wait_text("ISO masks 7 DONE");
    test.snapshot("iso-masks");
    test.enter_setup(R"(ExeFile("T:/ISO9660WriterProbe.HC");)");
    // The result can appear while DocRecalc is still drawing earlier rows.
    const auto terminal=test.visible(test.wait([&](const auto &cells) {
      return test.cursor_after_prompt(cells,test.visible(cells),"ODDONE 1","T:/Home>");
    },"The ISO writer did not return to the prompt"));
    if (terminal.find("$RED$!!! Boot Stage 2 !!!")!=terminal.npos)
      throw std::runtime_error("The stage-two message contains raw DolDoc color commands\n"+terminal);
    const auto capture=[&](std::string name,std::string marker) {
      const auto [address,size,task]=test.addresses(marker+" ",{1,1,1});
      Check(task && size && test.in_memory(address,size),"Invalid authored ISO capture buffer");
      return CaptureCompilerMemory(vm,dir/name,address,size);
    };
    const auto ordinary=capture("ordinary.iso","ODPLAIN");
    const auto bootable=capture("bootable.iso","ODBOOT");
    const auto kernel=capture("stage2.bin","ODKERNEL");
    test.enter_setup("Free(od_image);Free(od_boot_image);");

    test.enter_setup("CDateStruct od_ds;MemSet(&od_ds,0,sizeof(od_ds));");
    test.enter_setup("od_ds.year=2024;od_ds.mon=2;od_ds.day_of_mon=29;");
    test.enter_setup("od_ds.hour=1;od_ds.min=23;od_ds.sec=45;od_ds.sec100=67;");
    test.enter_setup(R"(DirMk("B:/Stamp");)");
    test.enter_setup(R"(FileWrite("B:/Stamp/Leap.TXT","x",1,Struct2Date(&od_ds));)");
    test.enter_setup(R"(ISO9660ISO("B:/Dates","B:/Stamp/*");)");
    test.enter_setup(R"(od_image=FileRead("B:/Dates.ISO",&od_size);)");
    test.cmd(R"("ODDATE %X %X %X\n",od_image,od_size,Fs;)");
    const auto dates=capture("dates.iso","ODDATE");
    test.enter_setup("Free(od_image);");
    const auto stamps=AuthoredISOTrees(dates,false);
    Check(stamps.files.size()==1 && stamps.files.contains("Leap.TXT"),
          "Missing timestamped file");
    for (unsigned sector:{16,17}) {
      const auto root=ReadLE(dates,sector*DVD_BLK_SIZE+158,4)*DVD_BLK_SIZE;
      // Skip the self and parent records to reach the only file.
      const auto parent=root+dates.at(root);
      const auto file=parent+dates.at(parent);
      constexpr uint8_t stamp[]{124,2,29,1,23,45,67};
      Check(file+25<=dates.size() &&
            std::equal(std::begin(stamp),std::end(stamp),dates.begin()+file+18),
            "Wrong ISO directory timestamp");
    }

    const auto tree=AuthoredISOTrees(ordinary,false);
    Check(tree.files.size()==54 && tree.directories.size()==3 &&
          tree.directories.front().size>DVD_BLK_SIZE,"Truncated authored tree");
    Bytes large(70001);
    for (size_t i=0;i<large.size();i++)
      large[i]=i*13+7;
    AuthoredISOFile(ordinary,tree.files.at("Large.BIN"),large);
    AuthoredISOFile(ordinary,tree.files.at("Nested/Deep/Mixed.TXT"),{'n','e','s','t','e','d'});
    AuthoredISOFile(ordinary,tree.files.at("Nested/Empty.BIN"),{});
    for (auto &[name,entry]:tree.files)
      if (name.starts_with("DirectoryRecord"))
        AuthoredISOFile(ordinary,entry,{'x'});

    const auto boot_tree=AuthoredISOTrees(bootable,true);
    const auto stage=boot_tree.files.at("Native.BIN");
    AuthoredISOFile(bootable,stage,kernel);
    std::ostringstream range;
    range<<"!!! Boot Stage 2 !!! "<<std::hex<<std::uppercase<<stage.lba<<'-'
         <<stage.lba+(stage.size-1)/DVD_BLK_SIZE;
    if (terminal.find(range.str())==terminal.npos)
      throw std::runtime_error("Expected "+range.str()+" in the ISO writer output\n"+terminal);
    const size_t boot_record=17*DVD_BLK_SIZE,catalog=20*DVD_BLK_SIZE,loader=21*DVD_BLK_SIZE;
    uint16_t sum=0;
    for (size_t i=0;i<32;i+=2)
      sum+=ReadLE(bootable,catalog+i,2);
    Check(!bootable.at(boot_record) && ReadLE(bootable,boot_record+71,4)==20 &&
          !sum && ReadLE(bootable,catalog+30,2)==0xAA55 &&
          bootable.at(catalog+32)==0x88 && ReadLE(bootable,catalog+38,2)==4 &&
          ReadLE(bootable,catalog+40,4)==21,"Invalid El Torito catalog");
    Check(bootable.size()>=loader+DVD_BLK_SIZE,"Truncated guest DVD loader");
    const auto load_end=bootable.begin()+loader+DVD_BLK_SIZE;
    const auto layout=BootDVDPatch(bootable.data()+loader);
    Check(layout.extent==136,"Wrong El Torito loader extent offset");
    const auto info=loader+layout.extent;
    Check(info+8<=loader+DVD_BLK_SIZE && ReadLE(bootable,info,4)==stage.lba &&
          ReadLE(bootable,info+4,2)==(stage.size+DVD_BLK_SIZE-1)/DVD_BLK_SIZE &&
          !ReadLE(bootable,info+6,2),"El Torito loader points at the wrong extent");
    const auto original=FileRead(media);
    Check(original.size()>=loader+DVD_BLK_SIZE && BootDVDPatch(original.data()+loader).original,
          "Missing source DVD loader");
    Bytes expected(original.begin()+loader,original.begin()+loader+DVD_BLK_SIZE);
    // DskISORedSea.HC can request an extra sector for a shifted kernel.
    // DskISO9660.HC starts at a sector boundary and may fit BootDVD.HC
    // even when the source required the extended final read.
    const auto sectors=(stage.size+DVD_BLK_SIZE-1)/DVD_BLK_SIZE;
    if (sectors<=(BOOT_DVD_RELOC_BASE-BOOT_RAM_BASE)/DVD_BLK_SIZE) {
      WriteLE(expected,CBootDVDPatch::jump,CBootDVDPatch::main,2);
      std::fill(expected.begin()+CBootDVDPatch::end,expected.end(),0);
    } else
      Check(ReadLE(expected,CBootDVDPatch::jump,2)==CBootDVDPatch::large,
            "Missing extended source DVD loader");
    WriteLE(expected,layout.extent,stage.lba,4);
    WriteLE(expected,layout.extent+4,sectors,2);
    WriteLE(expected,layout.extent+6,0,2);
    Check(std::equal(bootable.begin()+loader,load_end,expected.begin()),
          "Guest DVD loader code or padding differs from its expected extent");

    test.enter_setup(R"(U8 *od_read_src=FileRead("T:/ISO9660ReadProbe.HC");)");
    test.cmd(R"("ODSOURCE %d\n",od_read_src && *od_read_src;)");
    const auto source_status=test.visible(test.wait_text_at_column(" ODSOURCE ",0));
    Check(source_status.find("\n ODSOURCE 1")!=std::string::npos,
          "Could not load the Joliet read probe from the source DVD");
    ChangeDVD(vm,dir/"ordinary.iso");
    test.refresh_disc();
    test.cmd(R"("ODMOUNT %d %d\n",Let2Drv('T')->fs_type,Let2Drv('T')->root_clus;)");
    test.wait_text("ODMOUNT 3 "+std::to_string(ReadLE(ordinary,17*DVD_BLK_SIZE+158,4)));
    test.enter_setup("ExePutS(od_read_src);Free(od_read_src);");
    test.wait_text("ODREAD 1");
    vm.Quit();

    const auto boot_dir=dir/"el-torito";
    fs::create_directories(boot_dir);
    CMonitor boot_vm(qemu,dir/"bootable.iso",boot_dir,"pc","512",false);
    boot_vm.Connect();
    boot_vm.WaitSerial(boot_dir/"serial.log","UnholyOS: Could not load compiler module");
    boot_vm.Quit();
    std::cout<<"HolyC authored ordinary and El Torito ISO images, read Joliet files, "
                "and booted the embedded kernel\n";
    return 0;
  } catch (const std::exception &error) {
    std::cerr<<error.what()<<"\nEvidence "<<dir<<'\n';
    return 1;
  }
}
