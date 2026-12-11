#include "../DolDoc/DolDoc.hpp"

extern "C" void DocDCpp(uint8_t *buf,int64_t cnt);
extern "C" void PrintCpp(const char *fmt,int64_t argc,const uint64_t *argv);
extern "C" uint8_t *DumpFileRead(const char *filename,size_t *size,uint64_t *attr);
extern "C" uint64_t DumpBlkRead(CDrv *dv,uint8_t *buf,int64_t blk,int64_t cnt);
extern "C" uint64_t DumpBlkWrite(CDrv *dv,const uint8_t *buf,int64_t blk,int64_t cnt);
extern "C" uint64_t DumpView();

static bool DumpConfirm()
{
  PrintCpp("Edit and press <ESC> to write or <SHIFT-ESC>\n",0,nullptr);
  if (!DumpView())
    return false;
  PrintCpp("Write\n",0,nullptr);
  return true;
}

// The first three functions of Adam/ABlkDev/ADskA.HC by Terry A. Davis
// use DocD, which resides in the loaded compiler module.
extern "C" uint8_t *DBlkCpp(int64_t blk,uint8_t write)
{
  auto *buf=MAlloc(BLK_SIZE,CurrentTask()->data_heap);
  DumpBlkRead(CurrentTask()->cur_dv,buf,blk,1);
  DocDCpp(buf,BLK_SIZE);
  if (write && DumpConfirm())
    DumpBlkWrite(CurrentTask()->cur_dv,buf,blk,1);
  return buf;
}

extern "C" uint8_t *DClusCpp(int64_t c,uint8_t write,int64_t num)
{
  auto *buf=MAlloc(CurrentTask()->cur_dv->spc*BLK_SIZE,CurrentTask()->data_heap);
  c=ClusNumNextCpp(CurrentTask()->cur_dv,c,num);
  ClusReadCpp(CurrentTask()->cur_dv,buf,c,1);
  const uint64_t args[]{uint64_t(c)};
  PrintCpp("Clus:%X\n",1,args);
  DocDCpp(buf,CurrentTask()->cur_dv->spc*BLK_SIZE);
  if (write && DumpConfirm())
    ClusWriteCpp(CurrentTask()->cur_dv,buf,c,1);
  return buf;
}

extern "C" uint8_t *DumpCpp(const char *filename,uint8_t write)
{
  size_t size;
  auto *buf=DumpFileRead(filename,&size,nullptr);
  if (buf) {
    DocDCpp(buf,size);
    if (write && DumpConfirm())
      FileWriteCpp(filename,buf,size,0,0);
  }
  return buf;
}
