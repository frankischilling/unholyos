// Terry A. Davis's FileSysFAT.HC reads through the selected FAT sector.
// On this test disk the last long name in cluster 2 continues in cluster 9.
U0 DirChainProbe()
{
  CDrv *dv=Let2Drv('C',FALSE);
  CDirEntry *(*find)(U8 *,I64,CDirEntry *,I64 *),*list;
  U0 (*select)(CDrv *,I64,I64);
  U8 *old=DirCur;
  U32 *fat;
  I64 bits=0,size=-1;
  find=&FAT32FilesFind;
  select=&DrvFATBlkSet;
  if (!dv || dv->fs_type!=FSt_FAT32 || dv->root_clus!=2 || dv->spc!=2 ||
        dv->drv_offset!=2048 || dv->size!=132130 || !Cd("C:/")) goto done;
  (*select)(dv,2,3);
  fat=dv->cur_fat_blk;
  if (!fat || fat[2]!=9 || dv->fat_blk_dirty) goto done;
  list=(*find)("LongNameExample.txt",0,NULL,&size);
  if (list && list->clus==11 && !list->next && size==2048) bits|=1;
  DirTreeDel(list);
  fat[2]=0x10000009;
  list=(*find)("LongNameExample.txt",0,NULL,&size);
  if (!list && size==1024) bits|=2;
  DirTreeDel(list);
  list=FilesFind("C:/LongNameExample.txt");
  if (!list && !dv->cur_fat_blk_num && fat[2]==0x10000009 && !dv->fat_blk_dirty)
    bits|=4;
  DirTreeDel(list);
  fat[2]=9;
  list=FilesFind("C:/LongNameExample.txt");
  if (list && list->clus==11 && !list->next && !dv->owning_task) bits|=8;
  DirTreeDel(list);
done:
  Cd(old);
  Free(old);
  "Directory chain %X DONE\n",bits;
}

DirChainProbe;
