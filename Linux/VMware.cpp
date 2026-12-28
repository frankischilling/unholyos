// Create a Workstation VM with a DVD, a private disk copy or both.
#include <algorithm>
#include <array>
#include <cstdlib>
#ifdef __linux__
#include <sys/stat.h>
#endif
#include "VMware.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

namespace fs=std::filesystem;

static void Write(const fs::path &path,const std::string &text)
{
  std::ofstream out;
  out.exceptions(std::ios::failbit|std::ios::badbit);
  out.open(path,std::ios::binary);
  out<<text;
  out.close();
}

// A relative path cannot leave a Windows drive. WSL can resolve that path
// through the Linux mount tree even when Workstation cannot.
static bool SeparateVolume(const fs::path &image,fs::path dir)
{
#ifdef __linux__
  if (std::getenv("WSL_INTEROP") || std::getenv("WSL_DISTRO_NAME")) {
    dir=fs::weakly_canonical(dir);
    while (!fs::exists(dir) && dir.has_relative_path())
      dir=dir.parent_path();
    struct stat source{},dest{};
    if (::stat(image.c_str(),&source) || ::stat(dir.c_str(),&dest))
      throw std::runtime_error("Cannot check the DVD and VM volumes");
    return source.st_dev!=dest.st_dev;
  }
#endif
  return image.root_name()!=dir.root_name();
}

static bool SameDVD(const fs::path &dir,const fs::path &image)
{
  const auto copy=dir/"Boot.iso",record=dir/"Boot.source";
  if (!fs::is_regular_file(fs::symlink_status(copy)) ||
      !fs::is_regular_file(fs::symlink_status(record)) ||
      fs::file_size(image)!=fs::file_size(copy) || fs::equivalent(image,copy))
    return false;
  std::ifstream source(record,std::ios::binary);
  const auto name=image.generic_string();
  std::string stored(name.size(),'\0');
  if (!source.read(stored.data(),stored.size()) || stored!=name || source.peek()!=EOF)
    return false;

  // The build can replace an ISO without changing its path or size.
  std::ifstream original(image,std::ios::binary),local(copy,std::ios::binary);
  std::array<char,65536> a,b;
  auto left=fs::file_size(image);
  while (left) {
    const auto n=std::min<uintmax_t>(left,a.size());
    if (!original.read(a.data(),n) || !local.read(b.data(),n) ||
        !std::equal(a.begin(),a.begin()+n,b.begin()))
      return false;
    left-=n;
  }
  return original.peek()==EOF && local.peek()==EOF && !original.bad() && !local.bad();
}

static void CheckDisk(const fs::path &image)
{
  if (!fs::is_regular_file(image))
    throw std::runtime_error("Missing IDE disk image");
  const auto bytes=fs::file_size(image);
  if (bytes<512 || bytes%512)
    throw std::runtime_error("IDE image needs whole 512-byte sectors");
}

static void Disk(const fs::path &dir,const fs::path &image)
{
  const auto flat=dir/"UnholyOS-flat.vmdk";
  if (image.empty()) {
    // Use the same geometry as the two-partition installer test.
    Write(flat,"");
    fs::resize_file(flat,32*63*255*512);
  } else
    fs::copy_file(image,flat);
  const auto sectors=fs::file_size(flat)/512;
  Write(dir/"UnholyOS.vmdk",
        "# Disk DescriptorFile\nversion=1\nCID=fffffffe\nparentCID=ffffffff\n"
        "createType=\"monolithicFlat\"\n\n# Extent description\nRW "+std::to_string(sectors)+
        " FLAT \"UnholyOS-flat.vmdk\" 0\n\n"
        "ddb.adapterType = \"ide\"\n"
        "ddb.geometry.cylinders = \""+std::to_string(std::max<uintmax_t>(1,sectors/1008))+"\"\n"
        "ddb.geometry.heads = \"16\"\n"
        "ddb.geometry.sectors = \"63\"\n");
}

static bool LocalPipeName(std::string_view name)
{
  return !name.empty() && name.size()<=240 &&
         name.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-_")==name.npos;
}

static std::string SerialPort(unsigned port,const std::string &pipe)
{
  const auto key="serial"+std::to_string(port)+".";
  std::string text=key+"present = \"TRUE\"\n"+key+"startConnected = \"TRUE\"\n";
  if (pipe.empty())
    return text+key+"fileType = \"file\"\n"+key+"fileName = \"serial.log\"\n";
  return text+key+"fileType = \"pipe\"\n"+
         key+R"(fileName = "\\.\pipe\)"+pipe+"\"\n"+
         key+"pipe.endPoint = \"server\"\n"+key+"tryNoRxLoss = \"TRUE\"\n";
}

static bool SamePipe(std::string_view a,std::string_view b)
{
  // Workstation's Windows pipe names are case insensitive.
  auto fold=[](char ch) { return ch>='A' && ch<='Z' ? ch-'A'+'a' : ch; };
  return std::equal(a.begin(),a.end(),b.begin(),b.end(),
                    [&](char x,char y) { return fold(x)==fold(y); });
}

static void CheckPort(const fs::path &config,unsigned port,const std::string &pipe)
{
  if (pipe.empty())
    return;
  const auto key="serial"+std::to_string(port)+".";
  const auto path=key+R"(fileName = "\\.\pipe\)"+pipe+'"';
  std::ifstream in(config);
  std::string line;
  bool found=false,server=false,type=false,present=false;
  while (std::getline(in,line)) {
    if (line.ends_with('\r'))
      line.pop_back();
    if (!line.starts_with(key))
      continue;
    if (line.starts_with(key+"fileName = ")) found=SamePipe(line,path);
    if (line.starts_with(key+"fileType = ")) type=line==key+"fileType = \"pipe\"";
    if (line.starts_with(key+"present = ")) present=line==key+"present = \"TRUE\"";
    if (line.starts_with(key+"pipe.endPoint = ")) server=line==key+"pipe.endPoint = \"server\"";
  }
  if (!found || !server || !type || !present)
    throw std::runtime_error(port ? "Existing VM uses a different paste configuration. See docs/HostPaste.md"
                                  : "Existing VM uses a different COM1 connection. Choose a fresh VMWARE_DIR");
}

int main(int argc,char **argv)
try {
  unsigned cpus=1,memory=1024;
  bool set_cpus=false,set_memory=false,copy_dvd=false;
  fs::path scratch,menu_floppy;
  std::string comm;
  while (argc>=3) {
    const std::string_view option=argv[1];
    if (option=="--copy-dvd" && !copy_dvd) {
      copy_dvd=true;
      argv++;
      argc--;
      continue;
    }
    if (option=="--cpus" && !set_cpus) {
      cpus=VMwareCPUCount(argv[2]);
      set_cpus=true;
    } else if (option=="--memory" && !set_memory) {
      const std::string_view value=argv[2];
      const auto end=value.data()+value.size();
      const auto parsed=std::from_chars(value.data(),end,memory);
      if (parsed.ec!=std::errc{} || parsed.ptr!=end || !memory)
        throw std::runtime_error("VMWARE_MEMORY must be a positive number of MiB");
      set_memory=true;
    } else if (option=="--comm-pipe") {
      if (!comm.empty() || !LocalPipeName(argv[2]))
        throw std::runtime_error("Specify one local COM1 pipe name");
      comm=argv[2];
    } else if (option=="--menu-floppy") {
      if (!menu_floppy.empty() || !*argv[2])
        throw std::runtime_error("Specify one menu floppy");
      menu_floppy=fs::canonical(argv[2]);
    } else if (option=="--scratch-disk") {
      if (!scratch.empty())
        throw std::runtime_error("Specify only one scratch disk");
      if (!*argv[2])
        throw std::runtime_error("Missing scratch disk path");
      scratch=fs::canonical(argv[2]);
    } else break;
    argv+=2;
    argc-=2;
  }
  if (argc<4 || argc>6)
    throw std::runtime_error("Usage: VMware [--cpus count] [--memory MiB] [--copy-dvd] [--scratch-disk image] [--menu-floppy image] [--comm-pipe name] dvd|stock|disk|install image vm-directory [paste-pipe-name [dvd-ide-slot]]");
  const std::string mode=argv[1];
  const bool disk=mode=="disk";
  const bool install=mode=="install";
  if (!disk && !install && mode!="dvd" && mode!="stock")
    throw std::runtime_error("Unknown VMware boot medium");
  const std::string slot=argc==6 ? argv[5] : "1:0";
  if ((disk && argc==6) ||
      (slot!="0:0" && slot!="0:1" && slot!="1:0" && slot!="1:1"))
    throw std::runtime_error("DVD IDE slot must be 0:0, 0:1, 1:0 or 1:1 in dvd or stock mode");
  const auto dvd="ide"+slot+".";
  const std::string pipe=argc>=5 ? argv[4] : "";
  if (!pipe.empty() && (mode=="stock" || !LocalPipeName(pipe)))
    throw std::runtime_error("Supply a local pipe name for an UnholyOS VM");
  if (!comm.empty() && SamePipe(comm,pipe))
    throw std::runtime_error("COM1 and paste need different pipe names");
  const fs::path image=fs::canonical(argv[2]),dir=fs::absolute(argv[3]);
  if ((disk || install) && copy_dvd)
    throw std::runtime_error("--copy-dvd requires dvd or stock");
  if (!disk && !install)
    copy_dvd=copy_dvd || SeparateVolume(image,dir);
  if (!fs::is_regular_file(image) || !fs::file_size(image))
    throw std::runtime_error("Missing boot image");
  if (install && (!scratch.empty() || slot=="0:0" || fs::exists(dir)))
    throw std::runtime_error("An installation needs a new VM directory and IDE 0:0 for its blank disk");
  if (!scratch.empty()) {
    if (disk || slot=="0:0")
      throw std::runtime_error("The scratch disk needs IDE 0:0 and a separate boot DVD");
    CheckDisk(scratch);
    if (fs::equivalent(scratch,image))
      throw std::runtime_error("The scratch disk and boot DVD must be separate files");
    if (fs::exists(dir))
      throw std::runtime_error("A scratch disk needs a fresh VM directory");
  }
  if (!menu_floppy.empty()) {
    if (!disk || fs::exists(dir))
      throw std::runtime_error("Menu tests need a new disk VM directory");
    if (!fs::is_regular_file(menu_floppy) || fs::file_size(menu_floppy)!=1440*1024 ||
        fs::equivalent(menu_floppy,image))
      throw std::runtime_error("Expected a separate 1.44 MiB menu floppy");
  }
  const std::string name=disk ? "UnholyOS" : install ? "UnholyOS Install" :
                         mode=="stock" ? "TempleOS DVD" : "UnholyOS DVD";
  const auto config=dir/"Boot.vmx";
  if (fs::exists(dir)) {
    if (!fs::is_regular_file(config) ||
        (disk && (!fs::is_regular_file(dir/"UnholyOS.vmdk") ||
                  !fs::is_regular_file(dir/"UnholyOS-flat.vmdk"))))
      throw std::runtime_error("Incomplete VM directory. Choose a fresh VMWARE_DIR");
    if (set_cpus || set_memory) {
      std::ifstream in(config);
      std::string line,setting,ram;
      while (std::getline(in,line)) {
        if (line.ends_with('\r'))
          line.pop_back();
        if (line.starts_with("numvcpus = "))
          setting=line;
        if (line.starts_with("memsize = "))
          ram=line;
      }
      // Workstation can omit the default value when it saves a VM.
      if (setting.empty())
        setting="numvcpus = \"1\"";
      if (set_memory && ram!="memsize = \""+std::to_string(memory)+"\"")
        throw std::runtime_error("Existing VM uses a different memory size. Choose a fresh VMWARE_DIR");
      if (set_cpus && setting!="numvcpus = \""+std::to_string(cpus)+"\"")
        throw std::runtime_error("Existing VM uses a different CPU count. Choose a fresh VMWARE_DIR");
    }
    if (!disk) {
      std::ifstream in(config);
      const auto key=dvd+"fileName = \"";
      std::string line,medium;
      while (std::getline(in,line))
        if (line.starts_with(key) && line.rfind('"')>key.size())
          medium=line.substr(key.size(),line.rfind('"')-key.size());
      std::replace(medium.begin(),medium.end(),'\\','/');
      std::error_code ec;
      if (copy_dvd) {
        if (medium!="Boot.iso" || !SameDVD(dir,image))
          throw std::runtime_error("Existing VM uses a different DVD copy or IDE slot. Choose a fresh VMWARE_DIR");
      } else if (medium.empty() || !fs::equivalent(dir/medium,image,ec))
        throw std::runtime_error("Existing VM uses a different DVD or IDE slot. Choose a fresh VMWARE_DIR");
    }
    CheckPort(config,0,comm);
    CheckPort(config,1,pipe);
    std::cout<<"Keeping existing machine "<<config<<'\n';
    return 0;
  }
  const auto iso=install ? "Install.iso" : copy_dvd ? "Boot.iso" :
                 fs::relative(image,dir).generic_string();
  if (!disk && (iso.empty() || iso.find_first_of("\"\n\r|")!=iso.npos))
    throw std::runtime_error("Cannot represent the DVD path in a VMX file");
  if (disk)
    CheckDisk(image);
  if (!fs::create_directories(dir))
    throw std::runtime_error("Cannot create VM directory");
  if (copy_dvd) {
    fs::copy_file(image,dir/iso);
    Write(dir/"Boot.source",image.generic_string());
  }
  if (install) {
    fs::copy_file(image,dir/iso);
    Disk(dir,{});
  } else if (disk)
    Disk(dir,image);
  else if (!scratch.empty())
    Disk(dir,scratch);
  std::string vmx=
    ".encoding = \"UTF-8\"\n"
    "config.version = \"8\"\n"
    "virtualHW.version = \"17\"\n"
    "displayName = \""+name+"\"\n"
    "guestOS = \"other-64\"\n"
    "firmware = \"bios\"\n"
    "memsize = \""+std::to_string(memory)+"\"\n"
    "numvcpus = \""+std::to_string(cpus)+"\"\n"
    "svga.present = \"TRUE\"\n"
    "mks.enable3d = \"FALSE\"\n"
    "gui.enableStretchGuest = \"TRUE\"\n"
    "ethernet0.present = \"FALSE\"\n"
    "usb.present = \"FALSE\"\n"
    "sound.present = \"FALSE\"\n"+SerialPort(0,comm);
  if (menu_floppy.empty())
    vmx+="floppy0.present = \"FALSE\"\n";
  else {
    fs::copy_file(menu_floppy,dir/"Menu.flp");
    vmx+="floppy0.present = \"TRUE\"\n"
         "floppy0.fileType = \"file\"\n"
         "floppy0.fileName = \"Menu.flp\"\n"
         "floppy0.startConnected = \"TRUE\"\n";
  }
  if (!pipe.empty())
    vmx+=SerialPort(1,pipe);
  if (disk || install || !scratch.empty())
    vmx+="ide0:0.present = \"TRUE\"\n"
         "ide0:0.fileName = \"UnholyOS.vmdk\"\n"
         "ide0:0.deviceType = \"disk\"\n";
  if (disk)
    vmx+=menu_floppy.empty() ? "bios.bootOrder = \"hdd\"\n" :
                              "bios.bootOrder = \"floppy,hdd\"\n";
  else
    vmx+=dvd+"present = \"TRUE\"\n"+
         dvd+"fileName = \""+iso+"\"\n"+
         dvd+"deviceType = \"cdrom-image\"\n"+
         dvd+"startConnected = \"TRUE\"\n"+
         (install ? "bios.bootOrder = \"hdd,cdrom\"\n" : "bios.bootOrder = \"cdrom\"\n");
  Write(config,vmx);
  std::cout<<"Created "<<config<<'\n';
} catch (const std::exception &err) {
  std::cerr<<err.what()<<'\n';
  return 1;
}
