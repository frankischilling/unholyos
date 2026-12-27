// Exercise the guest objects with private device records. No real I/O.
#include "../Kernel/KernelB.UHPP"
#include <cstdio>
#include <cstdlib>

CBlkDevGlbls blkdev{};

// BlkDevLockTarget asks BlkDevChk for a nullable answer.
extern "C" void RaiseHolyCEntry(uint64_t)
{
  std::abort();
}

static void Check(bool okay,const char *name,size_t slot=0)
{
  if (okay) return;
  std::fprintf(stderr,"Disk forwarding failed at slot %zu for %s\n",slot,name);
  std::exit(1);
}

int main()
{
  static_assert(BLKDEVS_NUM==DRVS_NUM);
  CBlkDev devices[BLKDEVS_NUM]{};
  CDrv drives[DRVS_NUM]{};
  CFile files[DRVS_NUM]{};
  uint8_t ram[BLK_SIZE]{};
  blkdev.blkdevs=devices;
  blkdev.drvs=drives;
  auto &base=devices[0];
  base.RAM_dsk=ram;
  for (size_t i=0;i<BLKDEVS_NUM;i++) {
    auto &bd=devices[i];
    auto &dv=drives[i];
    bd.bd_signature=BD_SIGNATURE_VAL;
    bd.type=i?BDT_ISO_FILE_WRITE:BDT_RAM;
    bd.flags=BDF_INITIALIZED;
    bd.blk_size=BLK_SIZE;
    bd.max_blk=255-8*i;
    dv.dv_signature=DRV_SIGNATURE_VAL;
    dv.bd=&bd;
    dv.fs_type=FSt_REDSEA;
    dv.data_area=dv.spc=1;
    dv.size=bd.max_blk+1;
    if (i) {
      auto &f=files[i];
      bd.file_dsk=&f;
      bd.lock_fwding=&devices[i-1];
      f.dv=&drives[i-1];
      f.flags=FF_CONTIGUOUS|FF_WRITE;
      f.de.clus=1;
      f.de.size=dv.size*BLK_SIZE;
      f.max_blk=bd.max_blk;
    }
    bool ready=false;
    Check(BlkDevImageChain(bd,true,&ready)==&base && ready,"initialized chain",i);
    Check(BlkDevLockTarget(&bd)==&base,"forwarded RAM drive",i);
  }
  auto &last=devices[BLKDEVS_NUM-1];
  for (size_t i=0;i<BLKDEVS_NUM;i++) {
    auto &bd=devices[i];
    auto &dv=drives[i];
    bd.flags&=~BDF_INITIALIZED;
    bool ready=true;
    Check(BlkDevImageChain(last,true,&ready)==&base && !ready,"cold parent",i);
    bd.flags|=BDF_INITIALIZED;
    bd.bd_signature=0;
    Check(!BlkDevLockTarget(&last),"bad device signature",i);
    bd.bd_signature=BD_SIGNATURE_VAL;
    if (&bd==&last) continue;
    dv.dv_signature=0;
    Check(!BlkDevLockTarget(&last),"bad drive signature",i);
    dv.dv_signature=DRV_SIGNATURE_VAL;
    dv.fs_type|=0x8000;
    uint64_t offset;
    Check(BlkDevLockTarget(&last)==&base &&
          !FImageByteRange(files[i+1],0,BLK_SIZE,offset),"disabled drive",i);
    dv.fs_type=FSt_REDSEA;
  }

  last.lock_fwding=&base;
  Check(!BlkDevLockTarget(&last),"skipped image");
  auto &file=files[BLKDEVS_NUM-1];
  auto &drive=drives[DRVS_NUM-1];
  last.lock_fwding=&last;
  file.dv=&drive;
  drive.data_area=file.de.clus=0;
  uint64_t offset;
  Check(FImageByteRange(file,0,BLK_SIZE,offset) && !BlkDevLockTarget(&last),
        "self-referencing extent");

  // The last slot is now the other IDE unit. Only the first 25 slots
  // belong to the image chain. The final lock belongs to this partner.
  last={};
  last.bd_signature=BD_SIGNATURE_VAL;
  last.type=BDT_ATAPI;
  base.type=BDT_ATA;
  base.base0=last.base0=0x1F0;
  base.lock_fwding=&last;
  auto *inner=&devices[BLKDEVS_NUM-2];
  Check(BlkDevImageChain(*inner)==&base && BlkDevLockTarget(inner)==&last,
        "shared IDE channel");
  last.base0=0x170;
  Check(!BlkDevLockTarget(inner),"different IDE channels");
  last.base0=base.base0;
  last.lock_fwding=&base;
  Check(!BlkDevLockTarget(inner),"channel cycle");
  last.lock_fwding=nullptr;
  base.lock_fwding=reinterpret_cast<CBlkDev *>(reinterpret_cast<uint8_t *>(&last)+1);
  Check(!BlkDevLockTarget(inner),"misaligned controller slot");
  CBlkDev outside=last;
  base.lock_fwding=&outside;
  Check(!BlkDevLockTarget(inner),"unregistered controller");
  std::puts("Checked every image depth, parent signatures, disabled filesystems and IDE forwarding");
}
