#include "../../Compiler/Native/NativeKernelImage.UHPP"
#include "../../Kernel/KCfgImage.UHPP"
#include "../../Kernel/KStart16.UHPP"
#include "../BootMedia.hpp"

#include <cstdlib>
#include <cstring>
#include <iostream>
#include <memory>
#include <string>

static void Check(bool okay,const char *message)
{
  if (!okay)
    throw std::runtime_error(message);
}

extern "C" uint8_t *KernelImageAlloc(size_t size,void *)
{
  return static_cast<uint8_t *>(std::calloc(1,size));
}

extern "C" void KernelImageFree(void *ptr)
{
  std::free(ptr);
}

// DbgDistroFilePrep uses the same RedSea layout for the embedded DVD
// and the two-boot test that prepares the drive inside the guest.
static void DebugKernels(const Bytes &image,const char *dvd,const char *ram,
                         const Bytes *drive=nullptr)
{
  CKCfg c{};
  c.home_dir="::/Home";
  c.dsk_cache_size_exp="Scale2Mem(0x80000,0x8000000)";
  c.opts[CFG_NO_MP]=c.opts[CFG_TEXT_MODE]=c.opts[CFG_DONT_PROBE]=1;
  std::string mount="bd=BlkDevNextFreeSlot('A',1);bd->unit=0;bd->RAM_dsk=";
  mount+=drive?"0x1000000;":"0x4000000;";
  mount+=
      "bd->max_blk=(4096)-1;"
      "bd->drv_offset=19<<2+(DVD_BLK_SIZE*2+DVD_BOOT_LOADER_SIZE)/BLK_SIZE;"
      "BlkDevAdd(bd,-9223372036854775808,0,0);"
      "bd=BlkDevNextFreeSlot('B',1);bd->unit=0;bd->RAM_dsk=0;"
      "bd->max_blk=(Scale2Mem(2048,0x40000))-1;"
      "bd->drv_offset=19<<2+(DVD_BLK_SIZE*2+DVD_BOOT_LOADER_SIZE)/BLK_SIZE;"
      "BlkDevAdd(bd,-9223372036854775808,0,0);";
  auto write=[](const char *path,const uint8_t *kernel,size_t size) {
    std::ofstream out(path,std::ios::binary);
    out.write(reinterpret_cast<const char *>(kernel),size);
    out.close();
    Check(bool(out),"Could not write debug kernel");
  };
  if (drive) {
    Check(drive->size()==4096*BLK_SIZE,"Wrong debug RAM drive size");
    c.boot_drv_let='A';
    c.dbg_distro_start=reinterpret_cast<const char *>(SYS_16MEG_AREA_LIMIT);
    c.opts[CFG_DBG_DISTRO]=1;
    size_t size=image.size();
    auto *p=KernelImageAlloc(size,nullptr);
    Check(p,"No memory for debug kernel");
    std::memcpy(p,image.data(),size);
    const auto result=NativeKernelDistro(p,size,c,mount.c_str(),drive->data(),drive->size(),nullptr);
    std::unique_ptr<uint8_t,decltype(&KernelImageFree)> buffer(p,KernelImageFree);
    Check(result==NL_OK,"Could not embed debug drive");
    write(ram,buffer.get(),size);
    return;
  }
  auto save=[&](char letter,const char *path) {
    auto kernel=image;
    c.boot_drv_let=letter;
    Check(NativeKernelConfigure(kernel.data(),kernel.size(),c,mount.c_str()),
          "Could not configure debug kernel");
    write(path,kernel.data(),kernel.size());
  };
  save('A',ram);
  mount+="bd=BlkDevNextFreeSlot('T',5);bd->unit=0;bd->base0=0x170;bd->base1=0;"
         "BlkDevAdd(bd,-9223372036854775808,0,0);";
  save('T',dvd);
}

int main(int argc,char **argv)
{
  const bool embed=argc==5 && std::string_view(argv[1])=="--embed";
  if (!embed && (argc!=5 || std::string_view(argv[1])!="--warm")) {
    std::cerr<<"Usage: MakeDebugDistro --embed kernel.BIN.C drive.bin debug.BIN.C\n"
               "       MakeDebugDistro --warm kernel.BIN.C dvd.BIN.C ram.BIN.C\n";
    return 2;
  }
  try {
    const auto kernel=FileRead(argv[2]);
    if (embed) {
      const auto drive=FileRead(argv[3]);
      DebugKernels(kernel,nullptr,argv[4],&drive);
    } else
      DebugKernels(kernel,argv[3],argv[4]);
  } catch (const std::exception &error) {
    std::cerr<<error.what()<<'\n';
    return 1;
  }
  return 0;
}
