// Terry A. Davis's Adam/Opt/Utils/FileBMP.HC and Sup1Utils/FileBMP.HC.
// Call FrameDates(FALSE) for the installed service, TRUE after loading Sup1Utils.
I64 FrameDateCase(Bool supplemental,I64 first,I64 last,F64 fps,I64 expected,I64 id)
{
  I64 i,j,count,bits=0,stamp;
  CDC *dc=DCNew(8,1),*read;
  U8 *name,*mask="B:/FrameDates/*.GR.Z";
  for (i=0;i<2;i++) {
    stamp=first;
    if (i) stamp=last;
    if (supplemental) {
      name=MStrPrint("B:/FrameDates/%016X.GR.Z",stamp);
      dc->cdt(I64)=100+i;
    } else {
      name=MStrPrint("B:/FrameDates/%c.GR.Z",'A'+i);
      dc->cdt(I64)=stamp;
    }
    MemSet(dc->body,RED,dc->width_internal);
    if (i) MemSet(dc->body,GREEN,dc->width_internal);
    GRWrite(name,dc);
    read=GRRead(name);
    if (read && read->cdt(I64)==dc->cdt(I64)) bits|=16<<i;
    DCDel(read);
    Free(name);
  }
  DCDel(dc);
  count=GR2BMPLst(mask,,"B:/FrameDates/F%d.BMP.Z",fps);
  if (count==expected) bits|=1;
  for (i=0;i<expected;i++) {
    name=MStrPrint("B:/FrameDates/F%d.BMP.Z",i);
    read=BMPRead(name);
    Free(name);
    if (!read || read->width!=GR_WIDTH || read->height!=GR_HEIGHT) {
      DCDel(read);
      break;
    }
    stamp=RED;
    if (i) stamp=GREEN;
    for (j=0;j<8;j++)
      if (read->body[j]!=stamp) break;
    if (j!=8 || read->body[8]!=BLACK ||
        read->body[read->width_internal]!=BLACK) {
      DCDel(read);
      break;
    }
    DCDel(read);
  }
  if (i==expected) bits|=2;
  name=MStrPrint("B:/FrameDates/F%d.BMP.Z",expected);
  if (!FileFind(name)) bits|=4;
  Free(name);
  if (!progress1 && !progress1_max) bits|=8;
  "Frame case %d count %d checks %X\n",id,count,bits;
  Del("B:/FrameDates/*",FALSE,FALSE,FALSE);
  return bits;
}

I64 FrameDates(Bool supplemental=FALSE)
{
  I64 noreg bits=0,error=0;
  I64 contemporary;
  CDateStruct date;
  CDrv *dv=Let2Drv('B',FALSE);
  CBlkDev *ram;
  if (!dv) {
    ram=BlkDevNextFreeSlot('B',BDT_RAM);
    ram->max_blk=4095;
    BlkDevAdd(ram,,FALSE,TRUE);
    dv=Let2Drv('B',FALSE);
  }
  if (!dv || dv->bd->type!=BDT_RAM || FileFind("B:/FrameDates"))
    throw('FDates');
  if (!DirMk("B:/FrameDates")) throw('FDates');
  MemSet(&date,0,sizeof(CDateStruct));
  date.year=2026;
  date.mon=12;
  date.day_of_mon=30;
  date.hour=12;
  contemporary=Struct2Date(&date);
  try {
    bits=FrameDateCase(supplemental,-10,-4,20000.0,3,0);
    bits|=FrameDateCase(supplemental,10,16,20000.0,4,1)<<6;
    bits|=FrameDateCase(supplemental,-10,-4,24855.0,4,2)<<12;
    bits|=FrameDateCase(supplemental,contemporary,contemporary+1325,75.0,2,3)<<18;
    bits|=FrameDateCase(supplemental,-10,-8,99420.0,3,4)<<24;
  } catch {
    error=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  Del("B:/FrameDates/*",FALSE,FALSE,FALSE);
  Del("B:/FrameDates",FALSE,TRUE,FALSE);
  if (error) throw(error);
  return bits;
}

"Frame dates %X DONE\n",FrameDates;
