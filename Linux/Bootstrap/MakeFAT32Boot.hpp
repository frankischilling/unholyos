#pragma once

struct CHDBootEntry
{
  std::string name;
  bool is_dir=true;
  uint32_t clus=0;
  std::vector<uint8_t> data;
  std::map<std::string,CHDBootEntry> children;
};

static char FATUpper(char ch)
{
  return ch>='a' && ch<='z'?ch-('a'-'A'):ch;
}

static CHDBootEntry &BootPath(CHDBootEntry &root,std::string_view path)
{
  if (path.starts_with('/')) path.remove_prefix(1);
  auto *entry=&root;
  while (!path.empty()) {
    size_t slash=path.find('/');
    auto name=path.substr(0,slash);
    if (!entry->is_dir || name.empty() || name.size()>=CDIR_FILENAME_LEN ||
        name.back()=='.' || name.back()==' ' || name.front()==' ' ||
        name.find_first_of("\"*+:<>?\\|")!=std::string_view::npos ||
        std::any_of(name.begin(),name.end(),[](char ch) { return ch<' ' || ch>'~'; }))
      throw std::runtime_error("Invalid FAT32 path component: "+std::string(name));
    std::string key(name);
    std::transform(key.begin(),key.end(),key.begin(),FATUpper);
    entry=&entry->children[key];
    if (!entry->name.empty() && entry->name!=name)
      throw std::runtime_error("Conflicting FAT32 names: "+std::string(name));
    entry->name=name;
    if (slash==std::string_view::npos) break;
    path.remove_prefix(slash+1);
  }
  return *entry;
}

static CHDBootEntry &BootFile(CHDBootEntry &entry,std::vector<uint8_t> data)
{
  if (!entry.is_dir || !entry.children.empty() || entry.name.empty())
    throw std::runtime_error("Conflicting FAT32 file: "+entry.name);
  entry.is_dir=false;
  entry.data=std::move(data);
  return entry;
}

static std::string BootAlias(std::string_view name,std::set<std::string> &used)
{
  std::string alias(11,' ');
  auto fill=[](std::string_view src,std::string::iterator dest,size_t len) {
    for (char ch:src.substr(0,len)) {
      ch=FATUpper(ch);
      *dest++=(ch>='A' && ch<='Z') || (ch>='0' && ch<='9')?ch:'_';
    }
  };
  size_t dot=name.rfind('.');
  fill(name.substr(0,dot),alias.begin(),8);
  if (dot!=std::string_view::npos)
    fill(name.substr(dot+1),alias.begin()+8,3);
  if (used.insert(alias).second) return alias;
  for (unsigned n=1;n<10000000;n++) {
    auto suffix="~"+std::to_string(n);
    alias.replace(8-suffix.size(),suffix.size(),suffix);
    if (used.insert(alias).second) return alias;
  }
  throw std::runtime_error("Cannot assign FAT32 alias: "+std::string(name));
}

static size_t BootDirSize(const CHDBootEntry &entry)
{
  size_t slots=entry.name.empty()?1:2;
  for (const auto &[key,child]:entry.children)
    slots+=1+(child.name.size()+12)/13;
  return (slots+1)*32;
}

static void BootAllocate(CHDBootEntry &entry,std::vector<uint8_t> &fat,uint32_t &next)
{
  size_t size=entry.is_dir?BootDirSize(entry):entry.data.size();
  const uint32_t bytes=spc*sector_size;
  uint32_t count=(size+bytes-1)/bytes;
  if (count>clusters+2-next)
    throw std::runtime_error("FAT32 boot volume is full");
  if (count) {
    entry.clus=next;
    next+=count;
    for (auto c=entry.clus;c<next;c++)
      Put32(fat.data()+4*c,c+1<next?c+1:0x0FFFFFFF);
  }
  for (auto &[key,child]:entry.children)
    BootAllocate(child,fat,next);
}

static void BootWriteFiles(std::ofstream &out,const CHDBootEntry &entry,
                           uint32_t parent)
{
  if (!entry.is_dir) {
    if (entry.clus) Write(out,ClusSector(entry.clus),entry.data);
    return;
  }
  std::vector<uint8_t> data(BootDirSize(entry));
  auto *slot=data.data();
  if (entry.name.empty()) {
    DirEntry(slot,"UNHOLYOS   ",8,0,0);
    slot+=32;
  } else {
    DirEntry(slot,".          ",0x10,entry.clus,0);
    DirEntry(slot+32,"..         ",0x10,parent,0);
    slot+=64;
  }
  std::set<std::string> aliases;
  for (const auto &[key,child]:entry.children) {
    auto alias=BootAlias(child.name,aliases);
    size_t names=(child.name.size()+12)/13;
    for (size_t n=names;n;n--,slot+=32)
      LongEntry(slot,child.name,alias,n,n==names);
    DirEntry(slot,alias,child.is_dir?0x10:0x20,child.clus,child.data.size());
    slot+=32;
    BootWriteFiles(out,child,entry.name.empty()?0:entry.clus);
  }
  Write(out,ClusSector(entry.clus),data);
}

static uint16_t BootOffset(const std::vector<uint8_t> &code,size_t at)
{
  return code[at]|(uint16_t(code[at+1])<<8);
}

static void Put64(uint8_t *p,uint64_t value)
{
  Put32(p,value);
  Put32(p+4,value>>32);
}

static void BootExtent(std::vector<uint8_t> &code,size_t size,size_t start,
                       const CHDBootEntry &file,size_t max_sectors)
{
  if (code.size()!=size+4)
    throw std::runtime_error("Invalid hard-drive boot loader size");
  auto count=BootOffset(code,size), lba=BootOffset(code,size+2);
  size_t blocks=(file.data.size()+sector_size-1)/sector_size;
  if (count<start || lba<start || size_t(count)+2>size || size_t(lba)+8>size ||
      file.clus<2 || !blocks || blocks>max_sectors)
    throw std::runtime_error("Invalid hard-drive boot extent: "+file.name);
  Put16(code.data()+count,blocks);
  Put64(code.data()+lba,ClusSector(file.clus));
}

static void WriteBootDisk(const char *disk,std::string_view letter,const char *mbr_path,
                          const char *menu_path,const char *pbr_path,const char *kernel_path,
                          int argc,char **argv)
{
  if (letter.size()!=1 || letter[0]<'C' || letter[0]>'L')
    throw std::runtime_error("Invalid FAT32 boot letter");
  CHDBootEntry root;
  Sector mbr=PartitionTable(), boot=VolumeBootRecord(false,"UNHOLYOS   ");
  auto &old=BootFile(BootPath(root,"0000Boot/OldMBR.BIN.C"),{mbr.begin(),mbr.end()});
  auto menu=ReadFile(menu_path);
  constexpr size_t menu_size=2*sector_size, menu_text_size=256, menu_lbas=8*8;
  if (menu.size()!=menu_size+6)
    throw std::runtime_error("Invalid master boot menu size");
  auto message=BootOffset(menu,menu_size), choices=BootOffset(menu,menu_size+2);
  auto end=BootOffset(menu,menu_size+4);
  if (!end || end>menu_size || message+menu_text_size>end || choices+menu_lbas>end)
    throw std::runtime_error("Invalid master boot menu offsets");
  menu.resize(end);
  auto &stage=BootFile(BootPath(root,"0000Boot/BootMHD2.BIN.C"),std::move(menu));
  auto &kernel=BootFile(BootPath(root,"Kernel.BIN.C"),ReadFile(kernel_path));
  for (int i=0;i<argc;) {
    std::string_view option=argv[i++];
    if (option=="--dir" && i<argc && BootPath(root,argv[i++]).is_dir)
      continue;
    if ((option=="--file-list" || option=="--compress-list") && i<argc) {
      const bool compress=option=="--compress-list";
      MediaFileList(argv[i++],compress,[&](const std::string &name,const std::string &source) {
        BootFile(BootPath(root,name),compress ? CompressFile(source.c_str(),true)
                                              : ReadFile(source.c_str(),true));
      });
      continue;
    }
    if ((option=="--file-at" || option=="--compress-at") && i+1<argc) {
      auto &entry=BootPath(root,argv[i++]);
      const char *source=argv[i++];
      BootFile(entry,option=="--compress-at"?CompressFile(source,true):ReadFile(source,true));
      continue;
    }
    throw std::runtime_error("Invalid FAT32 boot volume option: "+std::string(option));
  }

  std::vector<uint8_t> fat(fat_sects*sector_size);
  Put32(fat.data(),0x0FFFFFF8);
  Put32(fat.data()+4,0x0FFFFFFF);
  uint32_t next=2;
  BootAllocate(root,fat,next);
  std::string text="\n\r\n\rTempleOS Boot Loader\n\r\n\r0. Old Boot Record\n\r1. Drive ";
  text+=letter;
  text+="\n\r\n\rSelection:";
  std::copy(text.begin(),text.end(),stage.data.begin()+message);
  Put64(stage.data.data()+choices,ClusSector(old.clus));
  Put64(stage.data.data()+choices+8,part);

  auto master=ReadFile(mbr_path), volume=ReadFile(pbr_path);
  constexpr size_t master_code=sizeof(CMasterBoot::code), bpb=offsetof(CFAT32Boot,code);
  BootExtent(master,master_code,0,stage,2);
  if (volume.size()!=sector_size+8)
    throw std::runtime_error("Invalid partition boot loader size");
  const auto code_end=BootOffset(volume,sector_size+6);
  if (code_end>offsetof(CFAT32Boot,signature) || code_end<=bpb ||
      BootOffset(volume,sector_size)+2>code_end || BootOffset(volume,sector_size+2)+8>code_end)
    throw std::runtime_error("Invalid partition boot code extent");
  auto max_sectors=BootOffset(volume,sector_size+4);
  volume.resize(sector_size+4);
  BootExtent(volume,sector_size,bpb,kernel,max_sectors);
  std::copy_n(master.begin(),master_code,mbr.begin());
  Put32(mbr.data()+master_code,0x12345678);
  std::copy_n(volume.begin()+bpb,sector_size-2-bpb,boot.begin()+bpb);

  std::ofstream out(disk,std::ios::binary|std::ios::trunc);
  WriteHeaders(out,mbr,boot,next);
  Write(out,part+reserved,fat);
  Write(out,part+reserved+fat_sects,fat);
  BootWriteFiles(out,root,0);
  out.close();
  if (!out)
    throw std::runtime_error("Cannot close FAT32 boot volume");
}
