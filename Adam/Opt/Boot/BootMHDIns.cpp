#include "../../../Kernel/KernelB.hpp"
#include "../../../Kernel/BlkDev/DskAddDev.hpp"

extern "C" {
extern const uint8_t BMHD_START[],BMHD_TEMPLATE_END[];
extern const uint8_t BMHD2_START[],BMHD2_TEMPLATE_END[];
uint64_t RandU32Cpp();
void PrintCpp(const char *fmt,int64_t argc,const uint64_t *argv);
void PrintErrCpp(const char *fmt,int64_t argc,const uint64_t *argv,const uintptr_t *frame);
}

namespace {

constexpr char BOOT_DIR[]="/0000Boot";
constexpr char BOOT_DIR_BOOTMHD2_BIN_C[]="/0000Boot/BootMHD2.BIN.C";
constexpr char BOOT_DIR_OLDMBR_BIN_C[]="/0000Boot/OldMBR.BIN.C";
constexpr size_t MENU_BYTES=256,MENU_ENTRIES=8,MENU_SIZE=2*BLK_SIZE;

bool BootMHDFileSystem(const CDrv &dv)
{
  return dv.fs_type==FSt_REDSEA || dv.fs_type==FSt_FAT32;
}

void BootMHDErr(const char *s)
{
  PrintErrCpp(s,0,nullptr,nullptr);
}

bool BootMHDRead(CBlkDev &bd,CMasterBoot &mbr)
{
  return bd.type==BDT_ATA &&
      BlkDevReadBytes(bd,reinterpret_cast<uint8_t *>(&mbr),0,BLK_SIZE);
}

bool BootMHDWrite(CBlkDev &bd,const CMasterBoot &mbr)
{
  return bd.type==BDT_ATA &&
      BlkDevWriteBytes(bd,reinterpret_cast<const uint8_t *>(&mbr),0,BLK_SIZE);
}

bool BootMHDFileFind(const CDrv &dv,const char *path,CRedSeaDirEntry &de)
{
  size_t prefix;
  return FsFileLookup(dv,path,false,false,de,prefix);
}

bool BootMHDSave(CDrv &dv,const CMasterBoot &mbr)
{
  return WritableFS(dv) && (FsIsDir(dv,BOOT_DIR) || FsMkDir(dv,BOOT_DIR)) &&
      FileWriteCpp(BOOT_DIR_OLDMBR_BIN_C,reinterpret_cast<const uint8_t *>(&mbr),
                   BLK_SIZE,0,RS_ATTR_CONTIGUOUS);
}

bool BootMHDExtent(CDrv &dv,const CRedSeaDirEntry &de,uint64_t &blk)
{
  if (!de.size || de.size>MENU_SIZE || !de.clus || de.clus==uint64_t(dv.root_clus) ||
      (dv.fs_type==FSt_REDSEA && de.clus<=uint64_t(dv.data_area)) ||
      (dv.fs_type==FSt_FAT32 && (de.clus<2 || dv.spc<1)))
    return false;
  blk=Clus2BlkCpp(&dv,de.clus);
  size_t count=(de.size+BLK_SIZE-1)/BLK_SIZE;
  if (blk<uint64_t(dv.drv_offset) || count>uint64_t(dv.size) ||
      blk-dv.drv_offset>uint64_t(dv.size)-count)
    return false;
  if (dv.fs_type==FSt_FAT32 && count>uint64_t(dv.spc)) {
    uint32_t next;
    if (!FAT32GetClusLink(dv,de.clus,next) || next!=de.clus+1)
      return false;
  }
  return true;
}

uint16_t BootMHDOffset(const uint8_t *p)
{
  return uint16_t(p[0])|(uint16_t(p[1])<<8);
}

// Appendix words are emitted after the NASM templates and stay in memory.
struct CMasterBootLayout
{
  uint16_t count,lba,message,choices,size;
};

bool BootMHDLayout(CMasterBootLayout &b)
{
  constexpr size_t code=sizeof(CMasterBoot::code);
  if (uintptr_t(BMHD_TEMPLATE_END)-uintptr_t(BMHD_START)!=code+4 ||
      uintptr_t(BMHD2_TEMPLATE_END)-uintptr_t(BMHD2_START)!=MENU_SIZE+6)
    return false;
  b.count=BootMHDOffset(BMHD_START+code);
  b.lba=BootMHDOffset(BMHD_START+code+2);
  b.message=BootMHDOffset(BMHD2_START+MENU_SIZE);
  b.choices=BootMHDOffset(BMHD2_START+MENU_SIZE+2);
  b.size=BootMHDOffset(BMHD2_START+MENU_SIZE+4);
  return size_t(b.count)+2<=code && size_t(b.lba)+8<=code && b.size<=MENU_SIZE &&
      b.message+MENU_BYTES<=b.size && b.choices+MENU_ENTRIES*8<=b.size;
}

struct CMasterBootMenu
{
  uint64_t blk[MENU_ENTRIES];
  char let[MENU_ENTRIES];
  size_t count;
};

// Entry zero names the saved boot record. The remaining entries are volume LBAs.
void BootMHDDrives(CMasterBootMenu &menu,CBlkDev &bd,const char *drv_lst)
{
  for (const char *p=drv_lst;*p && menu.count<MENU_ENTRIES;p++)
    if (auto *dv=Let2DrvCpp(*p,false); dv && dv->bd==&bd && dv->drv_offset>0) {
      menu.blk[menu.count]=dv->drv_offset;
      menu.let[menu.count++]=Drv2LetCpp(dv);
    }
}

void BootMHDMenu(const CMasterBootMenu &menu,uint8_t *stage,const CMasterBootLayout &b)
{
  auto *p=reinterpret_cast<char *>(stage+b.message);
  constexpr char head[]="\n\r\n\rTempleOS Boot Loader\n\r\n\r0. Old Boot Record\n\r";
  MemCpy(p,head,sizeof(head)-1);
  p+=sizeof(head)-1;
  for (size_t i=1;i<menu.count;i++) {
    char line[]="1. Drive X\n\r";
    line[0]='0'+i;
    line[9]=menu.let[i];
    MemCpy(p,line,sizeof(line)-1);
    p+=sizeof(line)-1;
  }
  constexpr char tail[]="\n\rSelection:";
  MemCpy(p,tail,sizeof(tail));
  MemCpy(stage+b.choices,menu.blk,sizeof(menu.blk));
}

bool BootMHDResize(CDrv &dv,const CRedSeaDirEntry &prior,size_t size)
{
  CDirEntry de{};
  MemCpy(&de.attr,&prior,sizeof(prior));
  de.size=size;
  DirNewCpp(&dv,BOOT_DIR,&de,false);
  // Both reference directory writers return FALSE after publishing an entry.
  CRedSeaDirEntry current;
  return BootMHDFileFind(dv,BOOT_DIR_BOOTMHD2_BIN_C,current) &&
      current.size==size && current.clus==prior.clus;
}

bool BootMHDInstall(CDrv &dv,CMasterBootMenu &menu,const CMasterBootLayout &b,
                     bool &rollback_failed)
{
  CDiskLock lock(dv);
  if (!WritableFS(dv)) return false;
  auto &bd=*dv.bd;
  CMasterBoot mbr;
  if (!BootMHDRead(bd,mbr)) return false;

  CRedSeaDirEntry de;
  if (!BootMHDFileFind(dv,BOOT_DIR_OLDMBR_BIN_C,de)) {
    if (!BootMHDSave(dv,mbr) || !BootMHDFileFind(dv,BOOT_DIR_OLDMBR_BIN_C,de))
      return false;
  }
  if (de.size!=BLK_SIZE || !BootMHDExtent(dv,de,menu.blk[0]))
    return false;

  uint8_t stage[MENU_SIZE]{},old_stage[MENU_SIZE];
  MemCpy(stage,BMHD2_START,b.size);
  BootMHDMenu(menu,stage,b);
  uint16_t count=(b.size+BLK_SIZE-1)/BLK_SIZE;
  size_t bytes=count*BLK_SIZE;
  uint64_t blk;
  const bool replace=BootMHDFileFind(dv,BOOT_DIR_BOOTMHD2_BIN_C,de);
  const bool resize=replace && de.size!=b.size;
  // Keep the published extent while the old MBR still points to it.
  if (replace) {
    if (!BootMHDExtent(dv,de,blk) || (de.size+BLK_SIZE-1)/BLK_SIZE!=count ||
        !BlkDevReadBytes(bd,old_stage,blk*BLK_SIZE,bytes))
      return false;
    if (!BlkDevWriteBytes(bd,stage,blk*BLK_SIZE,bytes)) {
      rollback_failed=!BlkDevWriteBytes(bd,old_stage,blk*BLK_SIZE,bytes);
      return false;
    }
    if (resize && !BootMHDResize(dv,de,b.size)) {
      rollback_failed=!BlkDevWriteBytes(bd,old_stage,blk*BLK_SIZE,bytes);
      rollback_failed|=!BootMHDResize(dv,de,de.size);
      return false;
    }
  } else if (!FileWriteCpp(BOOT_DIR_BOOTMHD2_BIN_C,stage,b.size,0,RS_ATTR_CONTIGUOUS) ||
             !BootMHDFileFind(dv,BOOT_DIR_BOOTMHD2_BIN_C,de) ||
             !BootMHDExtent(dv,de,blk))
    return false;

  CMasterBoot prior=mbr;
  MemCpy(mbr.code,BMHD_START,sizeof(mbr.code));
  MemCpy(mbr.code+b.count,&count,sizeof(count));
  MemCpy(mbr.code+b.lba,&blk,sizeof(blk));
  if (!mbr.media_id) mbr.media_id=RandU32Cpp();
  mbr.zero=0;
  mbr.signature=0xAA55;
  if (BootMHDWrite(bd,mbr)) return true;
  rollback_failed=!BootMHDWrite(bd,prior);
  if (replace) rollback_failed|=!BlkDevWriteBytes(bd,old_stage,blk*BLK_SIZE,bytes);
  if (resize) rollback_failed|=!BootMHDResize(dv,de,de.size);
  return false;
}

}

// Port of Adam/Opt/Boot/BootMHDIns.HC by Terry A. Davis.
extern "C" void BootMHDOldReadCpp(uint8_t src_drv,uint8_t dst_drv)
{
  auto *bd=Let2BlkDevCpp(src_drv,true);
  if (!DrvCpp(dst_drv)) return;
  auto &dv=*CurrentTask()->cur_dv;
  if (!BootMHDFileSystem(dv)) {
    BootMHDErr("File System Not Supported\n");
    return;
  }
  CMasterBoot mbr;
  if (!BootMHDRead(*bd,mbr) || !BootMHDSave(dv,mbr))
    BootMHDErr("Could not save old boot record\n");
}

extern "C" void BootMHDOldWriteCpp(uint8_t src_drv,uint8_t dst_drv)
{
  auto *bd=Let2BlkDevCpp(dst_drv,true);
  if (!DrvCpp(src_drv)) return;
  size_t size;
  auto *old=FileReadCpp(BOOT_DIR_OLDMBR_BIN_C,&size,nullptr);
  if (!old) return;
  bool okay=size==BLK_SIZE && BootMHDWrite(*bd,*reinterpret_cast<const CMasterBoot *>(old));
  Free(old);
  if (!okay) BootMHDErr("Could not restore old boot record\n");
}

extern "C" void BootMHDZeroCpp(uint8_t dst_drv)
{
  CMasterBoot mbr{};
  if (!BootMHDWrite(*Let2BlkDevCpp(dst_drv,true),mbr))
    BootMHDErr("Could not clear master boot record\n");
}

extern "C" uint64_t BootMHDInsCpp(uint8_t drv_let,const char *drv_lst)
{
  auto *dv=Let2DrvCpp(drv_let,false);
  if (!dv || !DrvCpp(drv_let) || !BootMHDFileSystem(*dv)) {
    BootMHDErr("File System Not Supported\n");
    return false;
  }
  CMasterBootLayout layout;
  CMasterBootMenu menu{{},{},1};
  BootMHDDrives(menu,*dv->bd,drv_lst?drv_lst:"ABCDEFGHIJKLMNOPQRSTUVWXYZ");
  for (size_t i=1;i<menu.count;i++) {
    const uint64_t args[]{uint8_t(menu.let[i]),menu.blk[i]};
    PrintCpp("Drive %C:%16X\n",2,args);
  }
  bool rollback_failed=false;
  if (BootMHDLayout(layout) && BootMHDInstall(*dv,menu,layout,rollback_failed))
    return true;
  if (rollback_failed) BootMHDErr("Boot loader rollback failed\n");
  BootMHDErr("No Boot Loader Image\n");
  return false;
}
