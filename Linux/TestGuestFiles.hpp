#pragma once

#include "../Kernel/Compress.UHPP"

static int TestFat32ReadOnly(int argc,char **argv,bool reference)
{
  constexpr CTextProbe probe{"fat32-readonly","/Fat32ReadOnlyProbe.HC","",
      "FAT32 readonly attr ","FAT32 readonly attr ","FAT32 readonly attr 7F\n",{},true};
  char path[]="/tmp/unholyos-fat32-readonly-XXXXXX";
  if (argc==5 && !mkdtemp(path)) return 1;
  fs::path dir=argc==6?fs::absolute(argv[5]):fs::path(path),disk=dir/"owned.img";
  try {
    fs::create_directories(dir);
    auto original=FileRead(argv[4]);
    fs::copy_file(argv[4],disk);
    if (!reference)
      VerifyHostModuleMedia(argv[3],"Linux/Fixtures/Fat32ReadOnlyProbe.HC","Fat32ReadOnlyProbe.HC");
    CMonitor vm(argv[2],argv[3],dir,"pc","512",false,disk,true,reference);
    vm.Connect();
    if (reference)
      DriveCharacterGraphics(vm,dir,"",true,false,false,false,false,false,
                             false,false,false,std::span(&probe,1));
    else
      CheckBootSourceProbe(vm.Boot(dir/"serial.log"),probe,dir);
    vm.Quit();
    auto actual=FileRead(disk);
    constexpr size_t fat1=2080*512,fat2=2593*512,fat_bytes=513*512;
    Check(actual.size()==68699136,"Wrong FAT32 fixture geometry");
    Check(std::equal(actual.begin()+fat1,actual.begin()+fat1+fat_bytes,
                     actual.begin()+fat2),"FAT32 mirrors differ");
    Check(std::equal(actual.begin()+fat1,actual.begin()+fat1+fat_bytes,
                     original.begin()+fat1),"FAT32 attribute operations leaked clusters");
    Check(std::equal(actual.begin(),actual.begin()+2049*512,original.begin()),
          "FAT32 attribute operations changed the MBR or boot sector");
    Check(FileRead(argv[4])==original,"Original FAT32 image was modified");
    if (argc==5) fs::remove_all(dir);
    return 0;
  } catch (const std::exception &error) {
    std::cerr<<error.what()<<'\n'<<"Evidence: "<<dir<<'\n';
    return 1;
  }
}

static int TestFat32StreamReference(int argc,char **argv)
{
  constexpr CTextProbe probe{"fat32-long-stream","/Fat32LongStreamProbe.HC","",
      "FAT32 long stream ","FAT32 long stream ","FAT32 long stream 1\n",{},true};
  char path[]="/tmp/unholyos-fat32-stream-ref-XXXXXX";
  if (argc==5 && !mkdtemp(path)) return 1;
  fs::path dir=argc==6?fs::absolute(argv[5]):fs::path(path),disk=dir/"owned.img";
  try {
    fs::create_directories(dir);
    const auto original=FileRead(argv[4]);
    fs::copy_file(argv[4],disk);
    for (unsigned pass=0;pass<2;pass++) {
      const auto run=dir/(pass?"reboot":"write");
      fs::create_directory(run);
      CMonitor vm(argv[2],argv[3],run,"pc","512",false,disk,true,true);
      vm.Connect();
      DriveCharacterGraphics(vm,run,"",true,false,false,false,false,false,
                             false,false,false,std::span(&probe,1));
      vm.Quit();
      const auto screen=ReadText(run/"fat32-long-stream-reference-screen.txt");
      std::smatch times;
      Check(std::regex_search(screen,times,std::regex("FAT32 read times [0-9]+ [0-9]+ ms")),
            "Missing FAT32 stream timings");
      std::cout<<times.str()<<'\n';
    }
    Check(FileRead(argv[4])==original,"Original FAT32 image was modified");
    if (argc==5) fs::remove_all(dir);
    return 0;
  } catch (const std::exception &error) {
    std::cerr<<error.what()<<'\n'<<"Evidence: "<<dir<<'\n';
    return 1;
  }
}

static std::span<const CTextProbe> Fat32ClusterProbes(std::string_view mode)
{
  if (mode=="--disk-check-source") return std::span(disk_check_probes).first(1);
  constexpr std::string_view suffix="-reference";
  if (mode.ends_with(suffix)) mode.remove_suffix(suffix.size());
  if (mode=="--fat32-cluster") return fat_cluster_probes;
  if (mode=="--fat32-run-retry") return {&fat_retry_probe,1};
  if (mode=="--fat32-long-slot") return {&fat_long_slot_probe,1};
  if (mode=="--fat32-dir-slot") return {&fat_dir_slot_probe,1};
  if (mode=="--fat32-replace") return {&fat_replace_probe,1};
  if (mode=="--fat32-cluster-protect") return fat_cluster_protect_probes;
  if (mode=="--drive-init") return drive_init_probes;
  if (mode=="--vmware-fat") return vmware_fat_probes;
  if (mode=="--fat-sector-cache") return fat_sector_cache_probes;
  if (mode=="--disk-check") return disk_check_probes;
  return {};
}

static bool IsFat32ProbeMode(int argc,std::string_view mode)
{
  return (argc==5 || argc==6) && (mode=="--fat32-readonly" ||
      mode=="--fat32-readonly-reference" || mode=="--fat32-stream-reference");
}

static int TestFat32Probe(int argc,char **argv,std::string_view mode)
{
  return mode=="--fat32-stream-reference"?TestFat32StreamReference(argc,argv):
      TestFat32ReadOnly(argc,argv,mode.ends_with("-reference"));
}

static void VerifyFAT32StreamOutput(std::string_view output,bool reboot)
{
  CheckProgramOutput(output,"/Fat32StreamProbe.HC",
      reboot?"FAT32 persisted streams\nFAT32 stream probe 3F\n":
             "Copying C:/ZIP.BIN.Z to C:/ZIP2.BIN.Z\n"
             "FAT32 stream mutation 3F\nFAT32 stream probe 3F\n",'1');
  const auto actual=ProgramTextOutput(output,"/Fat32LongStreamProbe.HC",'1');
  if (!std::regex_match(actual,std::regex(
      "FAT32 read times [0-9]+ [0-9]+ ms\\nFAT32 long stream 1\\n")))
    throw std::runtime_error("FAT32 long stream data, cache or cursor differed: "+actual);
  std::cout<<actual;
}

static fs::path CaptureGuestFile(CMonitor &vm, const fs::path &image,
                                 uint64_t addr, uint64_t size)
{
  vm.Command(R"({"execute":"pmemsave","arguments":{"val":)" +
             std::to_string(addr) + R"(,"size":)" + std::to_string(size) +
             R"(,"filename":")" + image.string() + R"("}})");
  Check(fs::file_size(image) == size, "QEMU saved an incomplete guest file");
  return image;
}

static fs::path CaptureGuestFile(CMonitor &vm, const fs::path &dir,
                                 const std::string &output, const char *name)
{
  auto prefix = std::string("UnholyOS: guest file /") + name + ", address ";
  size_t address = output.find(prefix);
  Check(address != std::string::npos, "Guest file was not created");
  address += prefix.size();
  size_t size_pos = output.find(", size ", address);
  Check(size_pos != std::string::npos, "Missing guest file extent");
  auto addr = std::stoull(output.substr(address, size_pos - address), nullptr, 16);
  auto size = std::stoull(output.substr(size_pos + 7), nullptr, 16);
  return CaptureGuestFile(vm, dir / name, addr, size);
}

static void CheckFunctionModules(CMonitor &vm,const fs::path &dir,const std::string &output)
{
  CaptureGuestFile(vm,dir,output,"FunctionRecordsProbe.BIN.Z");
  CaptureGuestFile(vm,dir,output,"ParameterSeparatorProbe.BIN.Z");
  CaptureGuestFile(vm,dir,output,"VarInitRuntimeProbe.BIN.Z");
  auto bytes=FileRead(CaptureGuestFile(vm,dir,output,"AOTBlocksProbe.BIN.Z"));
  CArcCompress header{};
  Check(ArcReadHeader(bytes.data(),bytes.size(),header) &&
        header.compressed_size==bytes.size() && header.expanded_size<1024*1024,
        "Invalid assembler block probe archive");
  Bytes image(header.expanded_size);
  CArcDecodeCtrl ctrl{};
  Check(ArcExpandBuf(bytes.data(),bytes.size(),image.data(),image.size(),&ctrl) &&
        image.size()>=32 && HasBytes(image,4,"TOSB"),
        "Cannot expand the assembler block probe module");
  // AOTBlocksProbe.HC puts the jump two displacement bytes before the boundary.
  constexpr size_t jump=32+65533;
  Check(ReadLE(image,16,8)>jump+17 && image.size()>jump+17 &&
        image[jump]==0xE9 && ReadLE(image,jump+1,4)==12 &&
        std::all_of(image.begin()+jump+5,image.begin()+jump+17,
                    [](uint8_t b) { return b==0xCC; }),
        "Forward jump across the first assembler block has the wrong displacement");
}

static void VerifyAU(CMonitor &vm, const fs::path &dir,
                     const std::string &output)
{
  CheckProgramOutput(output, "/AUProbe.HC",
                     "shift 61 4024000000000001 1 62 4024000000000001 "
                     "4026400000000000\n"
                     "back 4024000000000000 4025000000000001 4027400000000000\n"
                     "AU event FFFFFFFFFFFFCF75 0\n"
                     "AU event 308B 61\nAU event 308B 62\n"
                     "AU event 91A2 63\nAU event 10AFF 64\nAU probe 7F\n",
                     '1');
  auto file = FileRead(CaptureGuestFile(vm, dir, output, "AUProbe.AU"));
  constexpr uint64_t dates[]{0x123456786A31, 0x12345678CB47,
                             0x12345678CB47, 0x123456792C5E,
                             0x12345679A5BB};
  constexpr uint8_t notes[]{0, 61, 62, 63, 64};
  Check(file.size() == 45, "Incorrect packed AU file size");
  for (size_t i = 0; i < 5; i++)
    Check(ReadLE(file, i * 9, 8) == dates[i] && file[i * 9 + 8] == notes[i],
          "AU event differs from pinned TempleOS");
}

static void VerifyMusic(CMonitor &vm, const fs::path &dir,
                        const std::string &output)
{
  CheckProgramOutput(output, "/MusicProbe.HC",
                     "onethreefourfivesix\n"
                     "0 0 60 0 63 0 50 0 53 55 0 0 0 \n"
                     "music state 6 4 3 4 3FE0000000000000 401800000000000A\n"
                     "Music probe 7F\n", '1');
  auto file = FileRead(CaptureGuestFile(vm, dir, output, "MusicProbe.AU"));
  constexpr uint8_t notes[]{0, 0, 60, 0, 63, 0, 50, 0, 53, 55, 0, 0, 0};
  Check(file.size() == 9 * std::size(notes), "Incorrect music event count");
  uint64_t last = ReadLE(file, 0, 8);
  for (size_t i = 0; i < std::size(notes); i++) {
    auto t = ReadLE(file, 9 * i, 8);
    Check(t >= last && file[9 * i + 8] == notes[i],
          "Music event sequence differs from pinned TempleOS");
    last = t;
  }
  Check(ReadLE(file, 3 * 9, 8) > ReadLE(file, 2 * 9, 8) &&
            ReadLE(file, 9 * 9, 8) > ReadLE(file, 8 * 9, 8),
        "Music notes did not advance in time");
}

static std::string_view RedSeaName(const Bytes &image, size_t entry)
{
  const char *name = reinterpret_cast<const char *>(image.data() + entry + 2);
  auto *end = std::find(name, name + 38, '\0');
  Check(end != name + 38, "RedSea filename is unterminated");
  return {name, static_cast<size_t>(end - name)};
}

static size_t RedSeaDirectory(const Bytes &image, uint64_t cluster)
{
  Check(cluster < image.size() / 512, "RedSea directory starts outside the image");
  size_t pos = cluster * 512;
  size_t bytes = ReadLE(image, pos + 48, 8);
  Check(bytes >= 512 && bytes % 512 == 0 && bytes <= image.size() - pos,
        "RedSea directory extends outside the image");
  return pos + bytes;
}

static void VerifyCopiedTree(const Bytes &source, uint64_t src_root,
                             const Bytes &copy, uint64_t dst_root)
{
  auto src_end = RedSeaDirectory(source, src_root);
  auto dst_end = RedSeaDirectory(copy, dst_root);
  std::map<std::string_view, size_t> entries;
  for (size_t src = src_root * 512 + 128; src < src_end; src += 64) {
    auto name = RedSeaName(source, src);
    if (name.empty())
      break;
    Check(entries.emplace(name, src).second, "Source ISO has duplicate names");
  }
  for (size_t dst = dst_root * 512 + 128; dst < dst_end; dst += 64) {
    auto name = RedSeaName(copy, dst);
    if (name.empty())
      break;
    auto entry = entries.find(name);
    Check(entry != entries.end(), "Guest ISO added a directory entry");
    size_t src = entry->second;
    entries.erase(entry);
    auto attr = ReadLE(source, src, 2);
    Check(attr == ReadLE(copy, dst, 2), "Guest ISO changed file attributes");
    auto from = ReadLE(source, src + 40, 8), to = ReadLE(copy, dst + 40, 8);
    if (attr & 0x10) {
      VerifyCopiedTree(source, from, copy, to);
    } else {
      Check(ReadLE(source, src + 56, 8) == ReadLE(copy, dst + 56, 8),
            "Guest ISO changed file date");
      auto size = ReadLE(source, src + 48, 8);
      Check(size == ReadLE(copy, dst + 48, 8), "Guest ISO changed file size");
      if (size) {
        Check(from < source.size() / 512 && to < copy.size() / 512 &&
                  size <= source.size() - from * 512 && size <= copy.size() - to * 512,
              "Guest ISO file extends outside the image");
        Check(std::equal(source.begin() + from * 512,
                         source.begin() + from * 512 + size,
                         copy.begin() + to * 512),
              "Guest ISO changed file contents");
      }
    }
  }
  Check(entries.empty(), "Guest ISO lost directory entries");
}

static void VerifyGuestDataISO(const fs::path &path)
{
  Bytes data = FileRead(path);
  constexpr size_t dvd = 2048, redsea = 22 * dvd;
  Check(data.size() > redsea && data.size() % dvd == 0 &&
            HasBytes(data, 16 * dvd + 314, "TempleOS RedSea") &&
            ReadLE(data, 16 * dvd + 80, 4) == data.size() / dvd &&
            std::all_of(data.begin() + 21 * dvd, data.begin() + redsea,
                        [](auto byte) { return byte == 0; }),
        "Invalid guest-built data ISO descriptors or boot sector");
  auto root = ReadLE(data, redsea + 24, 8);
  RedSeaDirectory(data, root);
  auto nested = root * 512 + 128;
  Check(RedSeaName(data, nested) == "Units" &&
            RedSeaName(data, nested + 64).empty(),
        "Guest data ISO did not use the selected subtree");
  auto child = ReadLE(data, nested + 40, 8);
  auto end = RedSeaDirectory(data, child);
  std::string previous;
  size_t files = 0;
  for (size_t entry = child * 512 + 128;
       entry < end && !RedSeaName(data, entry).empty(); entry += 64) {
    auto name = RedSeaName(data, entry);
    Check(previous < name, "Guest ISO did not sort the source subtree");
    previous = name;
    auto size = ReadLE(data, entry + 48, 8);
    auto block = ReadLE(data, entry + 40, 8);
    Check(block < data.size() / 512 && size <= data.size() - block * 512,
          "Guest data ISO file extends outside the image");
    if (name == "Source.HC") {
      Check(size == 619 && data[block * 512] == 0x96,
            "Guest data ISO did not preserve the replaced file");
      for (size_t i = 1; i < size; i++)
        Check(data[block * 512 + i] == static_cast<uint8_t>((i * 43) ^ 0xAC),
              "Guest data ISO changed the source file bytes");
    } else {
      Check(name.size() == 8 && name.starts_with("Item") &&
                name.substr(5) == ".HC" && name[4] >= 'A' && name[4] <= 'J' &&
                size == 1 && data[block * 512] == name[4] - 'A' + 2,
            "Guest data ISO lost a nested directory entry");
    }
    files++;
  }
  Check(files == 11, "Guest data ISO has the wrong file count");
}
