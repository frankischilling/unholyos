U0 Fat32InfoProbe()
{
  I64 flags,checks=0,c;
  CDrv *dv=Let2Drv('C',FALSE);
  U8 *info,*saved=MAlloc(BLK_SIZE),*disk=MAlloc(BLK_SIZE);
  U0 (*free_cluster)(CDrv *drive,I64 start);
  free_cluster=&FAT32FreeClus;
  if (!dv || dv->fs_type!=FSt_FAT32 || !dv->fis || !saved || !disk)
    goto done;
  flags=dv->bd->flags;
  dv->bd->flags&=~(BDF_READ_ONLY|BDF_READ_CACHE);
  info=dv->fis;
  if (!BlkRead(dv,saved,dv->file_system_info_sect,1))
    goto restore_flags;
  if ((&dv->fis)(U8 *)-dv(U8 *)==112 &&
      MSize(info)==BLK_SIZE && !MemCmp(saved,info,BLK_SIZE) &&
      dv->fis->signature1=='RRaA' && dv->fis->signature2=='rrAa')
    checks|=1;
  dv->fis->most_recently_alloced=2048;
  c=ClusAlloc(dv,0,1);
  if (c==2049 && dv->fis==info && dv->fis->most_recently_alloced==c &&
      dv->fis->free_clus==0xFFFFFFFF &&
      BlkRead(dv,disk,dv->file_system_info_sect,1) && !MemCmp(disk,info,BLK_SIZE))
    checks|=2;
  if (1<c<0x0FFFFFF8) {
    (*free_cluster)(dv,c);
    if (dv->fis->most_recently_alloced==c && dv->fis==info)
      checks|=4;
  }
  MemCpy(info,saved,BLK_SIZE);
  BlkWrite(dv,saved,dv->file_system_info_sect,1);
restore_flags:
  dv->bd->flags=flags;
done:
  Free(saved);
  Free(disk);
  "FAT32 FSInfo %X DONE\n",checks;
}
Fat32InfoProbe;
