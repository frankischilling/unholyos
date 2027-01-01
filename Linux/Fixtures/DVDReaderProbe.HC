// Terry A. Davis's Kernel/BlkDev/DskCDDVD.HC::DVDImageWriteTask.
// Exercise the file reader alone. No optical commands are issued.
class CDualBuf
{
  U8 *buf0,*buf1;
  I64 in_buf,out_buf,cnt;
  U8 *filename;
  CBlkDev *dvd_bd;
};

extern U0 DVDImageWriteTask(CDualBuf *d);

#assert sizeof(CDualBuf)==56
#assert offset(CDualBuf.buf0)==0
#assert offset(CDualBuf.buf1)==8
#assert offset(CDualBuf.in_buf)==16
#assert offset(CDualBuf.out_buf)==24
#assert offset(CDualBuf.cnt)==32
#assert offset(CDualBuf.filename)==40
#assert offset(CDualBuf.dvd_bd)==48

I64 DVDReaderCase(I64 limit,I64 count,I64 first)
{
  CBlkDev bd;
  CDualBuf d;
  U0 (*reader)(CDualBuf *);
  U8 *src=MAlloc(count*BLK_SIZE),*stk=GetRSP,*a,*b;
  I64 i,bits=0,n=MinI64(128,limit);
  reader=&DVDImageWriteTask;
  MemSet(&bd,0,sizeof(CBlkDev));
  bd.max_writes=limit;
  d.filename="B:/DualBuf.BIN";
  d.cnt=count;
  d.in_buf=d.out_buf=first;
  d.dvd_bd=&bd;
  d.buf0=MAlloc((n+1)*BLK_SIZE);
  d.buf1=MAlloc((n+1)*BLK_SIZE);
  MemSet(d.buf0,0xA5,(n+1)*BLK_SIZE);
  MemSet(d.buf1,0xA5,(n+1)*BLK_SIZE);
  for (i=0;i<count;i++)
    MemSet(src+i*BLK_SIZE,i+1,BLK_SIZE);
  if (!FileWrite(d.filename,src,count*BLK_SIZE)) goto done;
  if (first)
    (*reader)(&d);
  else
    DVDImageWriteTask(&d);
  if (first&1) {
    a=d.buf1;
    b=d.buf0;
  } else {
    a=d.buf0;
    b=d.buf1;
  }
  if (d.in_buf==first+2 && d.out_buf==first && d.cnt==count) bits|=1;
  if (!MemCmp(a,src,n*BLK_SIZE) && a[n*BLK_SIZE]==0xA5) bits|=2;
  if (!MemCmp(b,src+n*BLK_SIZE,(count-n)*BLK_SIZE) &&
      b[(count-n)*BLK_SIZE]==0xA5) bits|=4;
  if (d.dvd_bd->max_writes==limit && GetRSP==stk) bits|=8;
  Del(d.filename);
done:
  Free(d.buf1);
  Free(d.buf0);
  Free(src);
  return bits;
}

I64 DVDReaderWait()
{
  CBlkDev bd;
  CDualBuf d;
  CTask *task;
  U8 src[3*BLK_SIZE];
  I64 bits=0;
  MemSet(&bd,0,sizeof(CBlkDev));
  bd.max_writes=1;
  d.filename="B:/BufWait.BIN";
  d.cnt=3;
  d.in_buf=d.out_buf=0;
  d.dvd_bd=&bd;
  d.buf0=CAlloc(BLK_SIZE);
  d.buf1=CAlloc(BLK_SIZE);
  MemSet(src,1,BLK_SIZE);
  MemSet(src+BLK_SIZE,2,BLK_SIZE);
  MemSet(src+2*BLK_SIZE,3,BLK_SIZE);
  if (FileFind(d.filename) || !FileWrite(d.filename,src,sizeof(src))) goto done;
  task=Spawn(&DVDImageWriteTask,&d,"DVD reader",-1,Fs);
  if (task) {
    while (d.in_buf<2 && TaskValidate(task)) Yield;
    Yield;
    if (TaskValidate(task) && d.in_buf==2 && !d.out_buf &&
        !MemCmp(d.buf0,src,BLK_SIZE) &&
        !MemCmp(d.buf1,src+BLK_SIZE,BLK_SIZE)) bits|=1;
    d.out_buf=1;
    while (TaskValidate(task)) Yield;
    if (d.in_buf==3 && d.out_buf==1 &&
        !MemCmp(d.buf0,src+2*BLK_SIZE,BLK_SIZE) &&
        !MemCmp(d.buf1,src+BLK_SIZE,BLK_SIZE)) bits|=2;
  }
  Del(d.filename);
done:
  Free(d.buf1);
  Free(d.buf0);
  return bits;
}

U0 DVDReaderProbe()
{
  CDrv *dv=Let2Drv('B',FALSE);
  CBlkDev *bd;
  I64 a=0,b=0,c=0;
  if (!dv) {
    bd=BlkDevNextFreeSlot('B',BDT_RAM);
    bd->max_blk=1023;
    if (BlkDevAdd(bd,,FALSE,TRUE)==1) dv=Let2Drv('B',FALSE);
  }
  if (dv && dv->bd->type==BDT_RAM && !FileFind("B:/DualBuf.BIN")) {
    a=DVDReaderCase(3,5,1);
    b=DVDReaderCase(160,129,0);
    c=DVDReaderWait;
  }
  "DVD reader %X %X %X DONE\n",a,b,c;
}

DVDReaderProbe;
