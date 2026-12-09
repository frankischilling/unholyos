// Call Terry A. Davis's KernelC.HH helpers from compiled HolyC.
I64 KernelHelperHex()
{
  U8 buf[24],*end;
  I64 res=0;
  MemSet(buf,'#',sizeof(buf));
  end=StrPrintHex(buf+1,-2,20);
  if (end==buf+21 && !MemCmp(buf+1,"FFFFFFFFFFFFFFFFFFFE",20) &&
      buf[0]=='#' && *end=='#') res|=1;
  if (StrPrintHex(buf,0,0)==buf && buf[0]=='#') res|=2;
  if (StrPrintHex(buf+1,0xABCDE,3)==buf+4 &&
      !MemCmp(buf+1,"CDE",3) && buf[4]=='F') res|=4;
  return res;
}

I64 KernelHelperDate()
{
  CDate saved=local_time_offset,date;
  CDateStruct ds;
  U8 *day,*time,*expected;
  I64 res=0;
  MemSet(&ds,0,sizeof(ds));
  ds.year=2024;
  ds.mon=2;
  ds.day_of_mon=29;
  ds.hour=21;
  ds.min=5;
  ds.sec=9;
  ds.sec100=50;
  date=Struct2Date(&ds);
  local_time_offset=0x40000000;
  day=MPrintDate(date);
  time=MPrintTime(date);
  if (day && !StrCmp(day,"03/01/24")) res|=8;
  if (time && !StrCmp(time,"03:05:09")) res|=16;
  Free(day);
  Free(time);
  local_time_offset=0;
  ds.year=-12;
  date=Struct2Date(&ds);
  day=MPrintDate(date);
  expected=MStrPrint("%D",date);
  if (day && expected && !StrCmp(day,expected)) res|=32;
  Free(day);
  Free(expected);
  local_time_offset=saved;
  return res;
}

I64 KernelHelperEdit()
{
  U8 *filename="B:/KernelLink.DD",*buf=CAlloc(BLK_SIZE),*result;
  Bool raw=IsRaw,debug=IsDbgMode,single=IsSingleUser;
  I64 size,res=0;
  if (!buf) return 0;
  MemCpy(buf,"one\ntwo\n",8);
  if (FileWrite(filename,buf,8)) {
    PostMsg(Fs,MSG_KEY_DOWN,'X',0);
    PostMsg(Fs,MSG_KEY_DOWN,CH_ESC,0);
    if (EdLiteFileLine("FL:B:/KernelLink.DD,2")) {
      result=FileRead(filename,&size);
      if (result && size>=9 && !StrCmp(result,"one\nXtwo\n")) res|=64;
      Free(result);
    }
    if (IsRaw==raw && IsDbgMode==debug && IsSingleUser==single) res|=128;
  }
  Free(buf);
  return res;
}

U0 KernelHelpersProbe()
{
  "Kernel helpers %X\n",KernelHelperHex|KernelHelperDate|KernelHelperEdit;
}

KernelHelpersProbe;
