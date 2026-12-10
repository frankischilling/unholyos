// Check the whole-block read in Terry A. Davis's FileSysFAT.HC.
U0 Fat32WholeExtentProbe()
{
  CDrv *dv=Let2Drv('C',FALSE);
  CFile *f;
  U8 *buf=MAlloc(3*BLK_SIZE),*data,*name="C:/WEXTENT.BIN";
  I64 checks=0,size,i,flags;
  if (!dv || dv->fs_type!=FSt_FAT32 || !buf || FileFind(name)) goto done;
  flags=dv->bd->flags;
  dv->bd->flags&=~(BDF_READ_ONLY|BDF_READ_CACHE);
  for (i=0;i<3*BLK_SIZE;i++) buf[i]=i*23+13;
  f=FOpen(name,"w",3);
  if (f) {
    if (FBlkWrite(f,buf,0,3)) {
      f->de.size=2*BLK_SIZE+7;
      FClose(f);
      data=FileRead(name,&size);
      if (data && size==2*BLK_SIZE+7 && !MemCmp(data,buf,size) && !data[size]) {
        checks|=1;
        if (MSize(data)>=3*BLK_SIZE+1 &&
            !MemCmp(data+size+1,buf+size+1,3*BLK_SIZE-size-1)) checks|=2;
      }
      Free(data);
    } else FClose(f);
  }
  if (Del(name,,,FALSE)==1 && !FileFind(name)) checks|=4;
  dv->bd->flags=flags;
done:
  Free(buf);
  "FAT whole file extent %X\n",checks;
}
Fat32WholeExtentProbe;
