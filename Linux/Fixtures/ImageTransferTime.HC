// The inner image and RAM disk caches stay off. The outer cache
// changes only between batches. Timing includes all task switches.
Bool ImageTransferTime(CDrv *inner,CDrv *outer,U8 *buf,U8 *out)
{
  I64 mode,i,j,t;
  outer->bd->flags&=~BDF_READ_CACHE;
  for (mode=0;mode<2;mode++) {
    if (mode) outer->bd->flags|=BDF_READ_CACHE;
    for (i=0;i<9;i++) {
      t=GetTSC;
      for (j=0;j<256;j++) {
        *buf=j;
        if (!BlkWrite(inner,buf,170,2) || !BlkRead(inner,out,170,2) ||
            MemCmp(buf,out,1024)) return FALSE;
      }
      t=GetTSC-t;
      "Image clocks %d %d %d\n",mode,i,t;
    }
  }
  return TRUE;
}

"Image timing %d DONE\n",ImageTransfers(&ImageTransferTime);
