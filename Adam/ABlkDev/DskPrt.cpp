#include "../../Kernel/KernelB.hpp"
#include "../../Kernel/BlkDev/DskAddDev.hpp"

extern "C" void PrintCpp(const char *fmt,int64_t argc,const uint64_t *argv);
extern "C" uint64_t YorNCpp();
extern "C" int64_t GetI64Cpp(const char *msg,int64_t dft,int64_t lo,int64_t hi);
extern "C" void FmtCpp(uint8_t drv_let,uint8_t quick,uint8_t confirm,int64_t type);
extern "C" uint64_t MountCpp(uint8_t caller_is_prtdsk);

namespace {

constexpr int64_t ROUND_DRV_TO=63*255;
constexpr int64_t DRV_HEADER=63;

struct CPlannedDrv
{
  CPlannedDrv *next,*last;
  int64_t size;
  bool pri;
};

int64_t FloorDrv(int64_t size)
{
  return size-size%ROUND_DRV_TO;
}

int64_t CeilDrv(int64_t size)
{
  return FloorDrv(size+ROUND_DRV_TO-1);
}

void DskPrtEntry(CMasterBoot &mbr,size_t slot,uint8_t head,uint8_t type,
                 uint32_t offset,uint32_t size)
{
  CMBRPrt p{0x80,head,0x101,type,0xFE,0xFFFF,offset,size};
  MemCpy(reinterpret_cast<uint8_t *>(&mbr)+offsetof(CMasterBoot,p)+slot*sizeof(p),
         &p,sizeof(p));
}

}

// Port of Adam/ABlkDev/DskPrt.HC by Terry A. Davis.
extern "C" int64_t DskPrtCpp(uint8_t drv_let,int64_t argc,const uint64_t *argv)
{
  PutS("This command does not play well\n"
       "with other operating systems.\n"
       "You really should use another\n"
       "operating system's partitioner.\n"
       "If you use this, it may, in fact,\n"
       "make your hard drive impossible\n"
       "to repartition with other operating\n"
       "systems until you set block zero to zero\n"
       "with $LK,\"BootMHDZero\",\"MN:BootMHDZero\"$()\n\n\n"
       "Continue");
  if (!argc && !YorNCpp())
    return 0;
  PutS("\n");
  auto *bd=drv_let?Let2BlkDevCpp(drv_let,false):nullptr;
  if (!bd) {
    drv_let=MountCpp(true);
    if (drv_let)
      bd=Let2BlkDevCpp(drv_let,false);
  }
  if (!bd || bd->type!=BDT_ATA || bd->max_blk<0)
    return 0;
  if (bd->flags&BDF_READ_ONLY) {
    PutS("Drive Read Only\n");
    return 0;
  }

  CPlannedDrv head{&head,&head,0,false},plan['L'-'C'+1]{};
  bool pri=true;
  int64_t pri_cnt=0,cur_arg=0,drv_let2=bd->first_drv_let;
  int64_t total=bd->max_blk+1,remaining=FloorDrv(total);
  size_t count=0;
  while (remaining>=ROUND_DRV_TO) {
    if (drv_let2>'L')
      return 0;
    auto *tmppp=&plan[count];
    uint64_t args[]={uint64_t(drv_let2),uint64_t(remaining-DRV_HEADER),
                     uint64_t(remaining-DRV_HEADER)};
    PrintCpp("$RED$Partition %C$FG$\n",1,args);
    if (pri) {
      PutS("Primary Partition");
      tmppp->pri=argc>cur_arg || YorNCpp();
      if (tmppp->pri)
        pri_cnt++;
      pri=tmppp->pri && pri_cnt<3;
    }
    PrintCpp("\nBlocks Remaining:%d (0x%X)\n",2,args+1);
    do {
      if (argc>cur_arg) {
        int64_t blocks=F64ToI64(F64MulBits(argv[cur_arg++],F64FromI64(total)),
                                 0x0C00);
        if (blocks<=0)
          return 0;
        tmppp->size=blocks>=remaining?remaining:CeilDrv(blocks);
      } else
        tmppp->size=CeilDrv(GetI64Cpp("Size in Blocks  :",remaining-DRV_HEADER,
                                       1,remaining-DRV_HEADER)+DRV_HEADER);
    } while (tmppp->size<ROUND_DRV_TO || tmppp->size>remaining);
    tmppp->last=head.last;
    tmppp->next=&head;
    head.last->next=tmppp;
    head.last=tmppp;
    remaining-=tmppp->size;
    drv_let2++;
    count++;
  }

  PutS("\n\n!!! Repartition Drive !!!\n\n");
  auto *tmppp=head.next;
  drv_let2=bd->first_drv_let;
  while (tmppp!=&head) {
    const uint64_t args[]={uint64_t(drv_let2),uint64_t(tmppp->size)};
    PrintCpp("Drive %C:%08X ",2,args);
    PutS(tmppp->pri?"Primary\n":"Logical\n");
    tmppp=tmppp->next;
    drv_let2++;
  }
  if (!argc && !AreYouSureCpp())
    return total;
  if (!count || !pri_cnt)
    return 0;

  CATAPartitionTable tables['L'-'C'+1]{};
  auto &mbr=tables[0].mbr;
  mbr.signature=0xAA55;
  remaining=FloorDrv(total)-ROUND_DRV_TO;
  tmppp=head.next;
  int64_t offset=0,ext_base=0;
  for (int64_t i=0;i<pri_cnt;i++) {
    DskPrtEntry(mbr,i,0,1,offset+DRV_HEADER,tmppp->size-DRV_HEADER);
    offset+=tmppp->size;
    remaining-=tmppp->size;
    tmppp=tmppp->next;
  }
  if (tmppp!=&head) {
    ext_base=offset;
    DskPrtEntry(mbr,pri_cnt,0,0xF,offset,remaining);
  }

  size_t table_count=1;
  while (tmppp!=&head) {
    auto &table=tables[table_count++];
    table.blk=offset;
    table.mbr.signature=0xAA55;
    DskPrtEntry(table.mbr,0,1,1,DRV_HEADER,tmppp->size-DRV_HEADER);
    offset+=tmppp->size;
    tmppp=tmppp->next;
    if (tmppp!=&head)
      DskPrtEntry(table.mbr,1,0,5,offset-ext_base,tmppp->size);
  }

  if (!ATARepartition(*bd,tables,table_count,count))
    return 0;
  for (int64_t i=bd->first_drv_let;i<drv_let2;i++)
    FmtCpp(i,true,false,FSt_FAT32);
  return total;
}
