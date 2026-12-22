// Terry A. Davis's Ui formats both address columns before decoding.
I64 UACacheTarget(I64 x)
{
  return x*3+7;
}

U0 UAsmCacheProbe()
{
  U8 *start=&UACacheTarget,*rip,buf[1024],line[1024];
  I64 raw,short_form,i,first,count,checks=0;
  Bool old=Raw(FALSE);
  CFunSegCache *cache=dbg.fun_seg_cache;
  for (raw=0;raw<=1;raw++) {
    Raw(raw);
    first=dbg.fun_seg_cache_index;
    if (!raw)
      PutSrcLink(start,1,line);
    StrPrint(line,"%24tp %24tp ",start,start+6);
    count=dbg.fun_seg_cache_index-first;
    for (short_form=0;short_form<=1;short_form++) {
      rip=start;
      first=dbg.fun_seg_cache_index;
      Ui(buf,&rip,64,,short_form);
      if (count>=2 && dbg.fun_seg_cache_index==first+count &&
          start<rip<=start+6) {
        for (i=0;i<count;i++)
          if (StrCmp(cache[(first+i)&255].str,"UACacheTarget"))
            break;
        if (i==count)
          checks|=1<<(2*raw+short_form);
      }
    }
  }
  Raw(old);
  "Ui cache %X DONE\n",checks;
}
UAsmCacheProbe;
