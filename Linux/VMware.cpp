// Create a Workstation VM with a DVD, a private disk copy or both.
#include <algorithm>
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
  const auto sectors=fs::file_size(image)/512;
  fs::copy_file(image,dir/"UnholyOS-flat.vmdk");
  Write(dir/"UnholyOS.vmdk",
        "# Disk DescriptorFile\nversion=1\nCID=fffffffe\nparentCID=ffffffff\n"
        "createType=\"monolithicFlat\"\n\n# Extent description\nRW "+std::to_string(sectors)+
        " FLAT \"UnholyOS-flat.vmdk\" 0\n\n"
        "ddb.adapterType = \"ide\"\n"
        "ddb.geometry.cylinders = \""+std::to_string(std::max<uintmax_t>(1,sectors/1008))+"\"\n"
        "ddb.geometry.heads = \"16\"\n"
        "ddb.geometry.sectors = \"63\"\n");
}

int main(int argc,char **argv)
try {
  unsigned cpus=1,memory=1024;
  bool set_cpus=false,set_memory=false;
  fs::path scratch;
  while (argc>=3) {
    const std::string_view option=argv[1];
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
    throw std::runtime_error("Usage: VMware [--cpus count] [--memory MiB] [--scratch-disk image] dvd|stock|disk image vm-directory [paste-pipe-name [dvd-ide-slot]]");
  const std::string mode=argv[1];
  const bool disk=mode=="disk";
  if (!disk && mode!="dvd" && mode!="stock")
    throw std::runtime_error("Unknown VMware boot medium");
  const std::string slot=argc==6 ? argv[5] : "1:0";
  if ((disk && argc==6) ||
      (slot!="0:0" && slot!="0:1" && slot!="1:0" && slot!="1:1"))
    throw std::runtime_error("DVD IDE slot must be 0:0, 0:1, 1:0 or 1:1 in dvd or stock mode");
  const auto dvd="ide"+slot+".";
  const std::string pipe=argc>=5 ? argv[4] : "";
  if (!pipe.empty() && (mode=="stock" ||
      pipe.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-_")!=pipe.npos))
    throw std::runtime_error("Supply a local pipe name for an UnholyOS VM");
  const fs::path image=fs::canonical(argv[2]),dir=fs::absolute(argv[3]);
  if (!fs::is_regular_file(image) || !fs::file_size(image))
    throw std::runtime_error("Missing boot image");
  if (!scratch.empty()) {
    if (disk || slot=="0:0")
      throw std::runtime_error("The scratch disk needs IDE 0:0 and a separate boot DVD");
    CheckDisk(scratch);
    if (fs::equivalent(scratch,image))
      throw std::runtime_error("The scratch disk and boot DVD must be separate files");
    if (fs::exists(dir))
      throw std::runtime_error("A scratch disk needs a fresh VM directory");
  }
  const std::string name=disk ? "UnholyOS" : mode=="stock" ? "TempleOS DVD" : "UnholyOS DVD";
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
      if (medium.empty() || !fs::equivalent(dir/medium,image,ec))
        throw std::runtime_error("Existing VM uses a different DVD or IDE slot. Choose a fresh VMWARE_DIR");
    }
    if (!pipe.empty()) {
      std::ifstream in(config);
      const std::string key=R"(serial1.fileName = "\\.\pipe\)"+pipe+'"';
      std::string line;
      while (std::getline(in,line) && line!=key) {}
      if (line!=key)
        throw std::runtime_error("Existing VM uses a different paste configuration. See docs/HostPaste.md");
    }
    std::cout<<"Keeping existing machine "<<config<<'\n';
    return 0;
  }
  const auto iso=fs::relative(image,dir).generic_string();
  if (!disk && (iso.empty() || iso.find_first_of("\"\n\r|")!=iso.npos))
    throw std::runtime_error("Cannot represent the DVD path in a VMX file");
  if (disk)
    CheckDisk(image);
  if (!fs::create_directories(dir))
    throw std::runtime_error("Cannot create VM directory");
  if (disk)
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
    "floppy0.present = \"FALSE\"\n"
    "ethernet0.present = \"FALSE\"\n"
    "usb.present = \"FALSE\"\n"
    "sound.present = \"FALSE\"\n"
    "serial0.present = \"TRUE\"\n"
    "serial0.fileType = \"file\"\n"
    "serial0.fileName = \"serial.log\"\n"
    "serial0.startConnected = \"TRUE\"\n";
  if (!pipe.empty())
    vmx+="serial1.present = \"TRUE\"\n"
         "serial1.fileType = \"pipe\"\n"
         R"(serial1.fileName = "\\.\pipe\)"+pipe+"\"\n"
         "serial1.pipe.endPoint = \"server\"\n"
         "serial1.startConnected = \"TRUE\"\n"
         "serial1.tryNoRxLoss = \"TRUE\"\n";
  if (disk || !scratch.empty())
    vmx+="ide0:0.present = \"TRUE\"\n"
         "ide0:0.fileName = \"UnholyOS.vmdk\"\n"
         "ide0:0.deviceType = \"disk\"\n";
  if (disk)
    vmx+="bios.bootOrder = \"hdd\"\n";
  else
    vmx+=dvd+"present = \"TRUE\"\n"+
         dvd+"fileName = \""+iso+"\"\n"+
         dvd+"deviceType = \"cdrom-image\"\n"+
         dvd+"startConnected = \"TRUE\"\n"
         "bios.bootOrder = \"cdrom\"\n";
  Write(config,vmx);
  std::cout<<"Created "<<config<<'\n';
} catch (const std::exception &err) {
  std::cerr<<err.what()<<'\n';
  return 1;
}
