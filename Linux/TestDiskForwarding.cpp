// Exercise the guest objects with private device records. No real I/O.
#include "../Kernel/KernelB.UHPP"
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <string_view>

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

// Time just the checks after the drive lock. The separate calls follow
// the old initialized path through BlkDevInit, the bounds check and write.
static void ImageTime(CBlkDev &bd,CBlkDev *base,size_t depth,bool write)
{
  using Clock=std::chrono::steady_clock;
  using Nanos=std::chrono::duration<double,std::nano>;
  const size_t runs=300000/depth;
  std::array<double,13> separate,combined;
  auto sample=[&](auto check) {
    size_t passed=0;
    auto start=Clock::now();
    for (size_t i=0;i<runs;i++)
      passed+=check();
    auto elapsed=Clock::now()-start;
    Check(passed==runs,"timed image target",depth);
    return Nanos(elapsed).count()/runs;
  };
  auto before=[&] {
    bool ready;
    return BlkDevImageChain(bd,false,&ready)==base && ready &&
           BlkDevLockTarget(&bd)==base && (!write || BlkDevImageChain(bd,true)==base);
  };
  auto after=[&] {
    bool ready;
    return BlkDevImageTarget(bd,write,&ready)==base && ready;
  };
  for (size_t i=0;i<separate.size();i++) {
    if (i&1) combined[i]=sample(after);
    separate[i]=sample(before);
    if (!(i&1)) combined[i]=sample(after);
  }
  std::sort(separate.begin(),separate.end());
  std::sort(combined.begin(),combined.end());
  const auto mid=separate.size()/2;
  std::printf("Depth %zu %s validation, separate %.1f ns, combined %.1f ns\n",
              depth,write?"write":"read",separate[mid],combined[mid]);
}

static void CheckBlockCopies()
{
  // Compare the exact forward byte order of DskCache.HC and DskBlk.HC,
  // including a source that aliases a cache entry being replaced.
  alignas(8) std::array<uint8_t,4*BLK_SIZE> expected{},actual{};
  constexpr size_t offsets[]{0,1,7,8,31,511,512,513,520,528,1024};
  constexpr size_t lengths[]{0,1,7,8,9,BLK_SIZE-1,BLK_SIZE,BLK_SIZE+1,2*BLK_SIZE};
  for (auto src:offsets)
    for (auto dst:offsets)
      for (auto n:lengths) {
        for (size_t i=0;i<expected.size();i++)
          expected[i]=uint8_t(i*37+i/13);
        actual=expected;
        for (size_t i=0;i<n;i++)
          expected[dst+i]=expected[src+i];
        BlkCopy(actual.data()+dst,actual.data()+src,n);
        Check(actual==expected,"block copy order",n);
      }
}

int main(int argc,char **argv)
{
  const bool timing=argc==2 && std::string_view(argv[1])=="--timing";
  if (argc!=1 && !timing) {
    std::fputs("Usage: TestDiskForwarding [--timing]\n",stderr);
    return 2;
  }
  CheckBlockCopies();
  static_assert(BLKDEVS_NUM==DRVS_NUM);
  CBlkDev devices[BLKDEVS_NUM]{};
  CDrv drives[DRVS_NUM]{};
  CFile files[DRVS_NUM]{};
  uint8_t ram[BLK_SIZE]{};
  blkdev.blkdevs=devices;
  blkdev.drvs=drives;
  Check(!BlkDevRegistered(nullptr),"null device");
  Check(!BlkDevRegistered(devices+BLKDEVS_NUM),"past the last slot");
  Check(!BlkDevRegistered(reinterpret_cast<CBlkDev *>(uintptr_t(devices)-sizeof(CBlkDev))),
        "before the first slot");
  // Each slot must protect its backing drive as soon as the guest
  // publishes the signature, including a lone image in a high slot.
  for (size_t i=0;i<BLKDEVS_NUM;i++) {
    auto &image=devices[i];
    auto &parent=devices[i?0:1];
    parent.type=BDT_RAM;
    parent.RAM_dsk=ram;
    parent.bd_signature=BD_SIGNATURE_VAL;
    image.lock_fwding=&parent;
    image.type=BDT_ISO_FILE_READ;
    Check(!BlkDevImageBacking(&parent),"unsigned image",i);
    image.bd_signature=BD_SIGNATURE_VAL;
    Check(BlkDevImageBacking(&parent),"live image",i);
    image.type=BDT_ISO_FILE_WRITE;
    CBlkDev alias=parent;
    Check(BlkDevImageBacking(&alias),"shared image storage",i);
    image.lock_fwding=nullptr;
    Check(!BlkDevImageBacking(&parent),"removed forwarding",i);
    image.file_dsk=files+i;
    files[i].dv=drives+i;
    drives[i].dv_signature=DRV_SIGNATURE_VAL;
    drives[i].bd=&parent;
    Check(BlkDevImageBacking(&parent),"open image",i);
    image.bd_signature=0;
    Check(!BlkDevImageBacking(&parent),"closed image",i);
    image={};
    parent={};
    files[i]={};
    drives[i]={};
  }
  auto &base=devices[0];
  base.RAM_dsk=ram;
  for (size_t i=0;i<BLKDEVS_NUM;i++) {
    auto &bd=devices[i];
    auto &dv=drives[i];
    Check(!BlkDevRegistered(&bd),"unsigned slot",i);
    bd.bd_signature=BD_SIGNATURE_VAL;
    Check(BlkDevRegistered(&bd),"registered slot",i);
    for (size_t n=1;n<sizeof(CBlkDev);n++)
      Check(!BlkDevRegistered(reinterpret_cast<CBlkDev *>(uintptr_t(&bd)+n)),
            "inside a device record",i);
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
    Check(BlkDevLockTarget(&bd)==&base && BlkDevTransferTarget(&bd)==&base,
          "forwarded RAM drive",i);
    Check(BlkDevLockFwding(&bd)==&base,"owner before opening a file",i);
    if (i) {
      uint64_t pos;
      Check(FImageTransferRange(bd,true,0,BLK_SIZE,pos) && pos==BLK_SIZE &&
            FImageTransferRange(bd,false,bd.max_blk*BLK_SIZE,BLK_SIZE,pos) &&
            pos==uint64_t(bd.max_blk+1)*BLK_SIZE &&
            !FImageTransferRange(bd,false,bd.max_blk*BLK_SIZE,BLK_SIZE+1,pos),
            "backing file bounds",i);
      // A private "wc" stream is already allocated. BlkDevAdd has
      // not linked the new drive to its backing controller yet.
      auto local=bd;
      auto pending=files[i];
      local.file_dsk=&pending;
      local.lock_fwding=nullptr;
      pending.flags|=FF_NEEDS_WRITE;
      Check(BlkDevTransferTarget(&local)==&local && BlkDevLockFwding(&local)==&local &&
            BlkDevImageChain(local,true)==&base &&
            FImageTransferRange(local,true,0,BLK_SIZE,pos) && pos==BLK_SIZE &&
            !FImageTransferRange(local,true,bd.max_blk*BLK_SIZE,BLK_SIZE+1,pos),
            "private preallocated stream",i);
      for (auto flag:{FF_NEW_FILE,FF_BUF_DIRTY}) {
        pending.flags|=flag;
        Check(!BlkDevImageChain(local,true) && !FImageTransferRange(local,true,0,BLK_SIZE,pos),
              "unfinished private extent",i);
        pending.flags&=~flag;
      }
      pending.dv=nullptr;
      Check(!BlkDevImageChain(local,false) && !FImageTransferRange(local,false,0,BLK_SIZE,pos),
            "missing private parent",i);
      files[i].flags|=FF_NEEDS_WRITE;
      Check(!BlkDevImageChain(bd,true) && !FImageTransferRange(bd,true,0,BLK_SIZE,pos),
            "unfinished published stream",i);
      files[i].flags&=~FF_NEEDS_WRITE;
      bd.lock_fwding=nullptr;
      Check(!BlkDevTransferTarget(&bd) && !BlkDevImageChain(bd,false) &&
            !FImageTransferRange(bd,true,0,BLK_SIZE,pos),"missing published parent",i);
      bd.lock_fwding=&devices[i-1];
      ready=false;
      Check(BlkDevImageTarget(bd,true,&ready)==&base && ready,"writable target",i);
      if (timing && (i<=2 || i==8 || i==BLKDEVS_NUM-1)) {
        ImageTime(bd,&base,i,false);
        ImageTime(bd,&base,i,true);
      }
    }
  }
  auto &last=devices[BLKDEVS_NUM-1];
  for (size_t i=0;i<BLKDEVS_NUM;i++) {
    auto &bd=devices[i];
    auto &dv=drives[i];
    bd.flags&=~BDF_INITIALIZED;
    bool ready=true;
    Check(BlkDevImageChain(last,true,&ready)==&base && !ready,"cold parent",i);
    ready=true;
    Check(BlkDevImageTarget(last,true,&ready)==&base && !ready,"cold target",i);
    bd.flags|=BDF_INITIALIZED;
    bd.flags|=BDF_READ_ONLY;
    Check(BlkDevImageTarget(last,false,&ready)==&base && ready &&
          !BlkDevImageTarget(last,true,nullptr),"read-only parent",i);
    bd.flags&=~BDF_READ_ONLY;
    if (i) {
      auto &f=files[i];
      uint64_t pos;
      bd.type=BDT_ISO_FILE_READ;
      f.flags&=~FF_WRITE;
      Check(FImageTransferRange(bd,false,0,BLK_SIZE,pos) &&
            !FImageTransferRange(bd,true,0,BLK_SIZE,pos),"immutable stream",i);
      Check(BlkDevImageTarget(last,false,&ready)==&base && ready &&
            !BlkDevImageTarget(last,true,nullptr),"read-only stream",i);
      bd.type=BDT_ISO_FILE_WRITE;
      f.flags|=FF_WRITE|FF_BUF_DIRTY;
      Check(!BlkDevImageTarget(last,false,nullptr) &&
            !BlkDevImageTarget(last,true,nullptr) &&
            !FImageTransferRange(bd,true,0,BLK_SIZE,pos),"dirty stream",i);
      f.flags&=~FF_BUF_DIRTY;
      ++f.max_blk;
      Check(!BlkDevImageTarget(last,false,nullptr) &&
            !FImageTransferRange(bd,false,0,BLK_SIZE,pos),"extent changed",i);
      --f.max_blk;
    }
    bd.bd_signature=0;
    Check(!BlkDevLockTarget(&last) && !BlkDevTransferTarget(&last),"bad device signature",i);
    bd.bd_signature=BD_SIGNATURE_VAL;
    if (&bd==&last) continue;
    dv.dv_signature=0;
    Check(!BlkDevLockTarget(&last),"bad drive signature",i);
    dv.dv_signature=DRV_SIGNATURE_VAL;
    uint64_t offset;
    const auto size=dv.size;
    dv.size=1;
    Check(!BlkDevLockTarget(&last) && BlkDevTransferTarget(&last)==&base &&
          !FImageByteRange(files[i+1],0,BLK_SIZE,offset) &&
          FImageTransferRange(devices[i+1],false,0,BLK_SIZE,offset),
          "defer drive size to the locked parent",i);
    dv.size=size;
    dv.fs_type|=0x8000;
    Check(BlkDevLockTarget(&last)==&base &&
          !FImageByteRange(files[i+1],0,BLK_SIZE,offset) &&
          FImageTransferRange(devices[i+1],false,0,BLK_SIZE,offset),"disabled image extent",i);
    dv.fs_type=FSt_REDSEA;
  }

  const auto saved=last;
  last.type=BDT_ISO_FILE_READ;
  last.flags=BDF_READ_ONLY;
  last.lock_fwding=nullptr;
  last.max_blk=-1;
  last.file_dsk->de.size=1;
  Check(BlkDevLockTarget(&last)==&last && !BlkDevImageTarget(last,false,nullptr),
        "short image unlock only");
  last=saved;
  last.file_dsk->de.size=(last.max_blk+1)*BLK_SIZE;
  last.lock_fwding=&base;
  uint64_t offset;
  Check(!BlkDevLockTarget(&last) && !FImageTransferRange(last,true,0,BLK_SIZE,offset),
        "skipped image");
  auto &file=files[BLKDEVS_NUM-1];
  auto &drive=drives[DRVS_NUM-1];
  last.lock_fwding=&last;
  file.dv=&drive;
  drive.data_area=file.de.clus=0;
  Check(FImageByteRange(file,0,BLK_SIZE,offset) && !BlkDevLockTarget(&last) &&
        !BlkDevTransferTarget(&last),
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
  bool ready=false;
  Check(BlkDevImageChain(*inner)==&base && BlkDevLockTarget(inner)==&last &&
        BlkDevImageTarget(*inner,true,&ready)==&last && ready,
        "shared IDE channel");
  last.base0=0x170;
  Check(!BlkDevLockTarget(inner) && !BlkDevImageTarget(*inner,false,nullptr),
        "different IDE channels");
  last.base0=base.base0;
  last.lock_fwding=&base;
  Check(!BlkDevLockTarget(inner),"channel cycle");
  Check(!BlkDevLockFwding(inner),"owner cycle");
  last.lock_fwding=nullptr;
  base.lock_fwding=reinterpret_cast<CBlkDev *>(reinterpret_cast<uint8_t *>(&last)+1);
  Check(!BlkDevLockTarget(inner) && !BlkDevTransferTarget(inner),"misaligned controller slot");
  CBlkDev outside=last;
  base.lock_fwding=&outside;
  Check(!BlkDevLockTarget(inner),"unregistered controller");
  Check(BlkDevLockFwding(inner)==&outside,"private controller");
  outside.lock_fwding=&outside;
  Check(!BlkDevLockFwding(&outside),"self forwarding");
  outside.lock_fwding=nullptr;
  last.lock_fwding=&outside;
  base.lock_fwding=&last;
  Check(BlkDevLockFwding(inner)==&outside,"private extension of a full table");
  inner->bd_signature=0;
  Check(!BlkDevLockFwding(inner),"invalid owner source");
  std::puts("Checked every image depth, write access, cold and changed extents and IDE forwarding");
}
