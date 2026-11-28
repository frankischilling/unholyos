// Exercises Terry A. Davis's FunSeg.HC and the pointer formats in StrPrint.HC.
I64 CacheProbeTarget(I64 x)
{
  return x+1;
}

Bool CacheProbeEqual(U8 *actual,U8 *expected)
{
  Bool equal=actual && !StrCmp(actual,expected);
  Free(actual);
  return equal;
}

U0 FunSegCacheProbe()
{
  CFunSegCache *cache=dbg.fun_seg_cache,*entry;
  F64 stamp;
  U8 *addr=&CacheProbeTarget,*idle;
  U8 buf[128];
  I64 i,checks=0;

  if (CacheProbeEqual(MStrPrint("%p|%,p|%12tp",addr,addr,addr),
       "&CacheProbeTarget+0x0000|&CacheProbeTarget|&Cach+0x0000"))
    checks|=1;
  if (cache && sizeof(CFunSegCache)==64 && sizeof(CMPCrash)==40 &&
      sizeof(CDbgGlbls)==65 && sizeof(CFunSegCache.str)==1) {
    i=dbg.fun_seg_cache_index;
    if (CacheProbeEqual(MStrPrint("%,p",addr),"&CacheProbeTarget") &&
        dbg.fun_seg_cache_index==i+1) {
      entry=&cache[i&255];
      if (entry->base==addr && entry->limit>addr &&
          !StrCmp(entry->str,"CacheProbeTarget")) {
        checks|=2;
        stamp=entry->time_stamp;
        StrCpy(entry->str,"CachedSegment");
        if (CacheProbeEqual(MStrPrint("%,p",addr),"&CacheProbeTarget"))
          checks|=4;
        entry->time_stamp=tS+60.0;
        if (CacheProbeEqual(MStrPrint("%,p",addr),"&CachedSegment") &&
            dbg.fun_seg_cache_index==i+2)
          checks|=8;
        entry->time_stamp=stamp;
        StrCpy(entry->str,"CacheProbeTarget");
      }
    }
  }
  idle=HashVal(HashFind("SYS_IDLE_PT",Fs->hash_table,HTT_EXPORT_SYS_SYM));
  if (idle && CacheProbeEqual(MStrPrint("%p|%,p",idle,idle),
                              "SYS_IDLE_PT+0x0000|SYS_IDLE_PT"))
    checks|=0x10;
  if (CacheProbeEqual(MStrPrint("%p|%,p",1,1),"1|.") &&
      StrPrint(buf,"%P",addr)==buf &&
      CacheProbeEqual(MStrPrint("$$LK,\"&CacheProbeTarget+0x0000\",A=\"AD:0x%X\"$$",addr),
                      buf))
    checks|=0x20;
  "Function segment cache %X\n",checks;
}
