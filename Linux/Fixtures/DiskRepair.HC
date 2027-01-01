// Native repair guards. Damage only the private RAM disk built here.
I64 DskRepair()
{
  CDirContext *dirc;
  CBlkDev *bd;
  CDrv *dv;
  CDirEntry de,*p;
  I64 letter=DrvNextFreeLet('A'),i,c,n=0,live,link,b=0,e;
  U8 *ram,*buf,*read,*before,*root,*saved,*name="Keep.BIN";
  U32 *map,*other;
  U0 (*fmt)(U8,Bool);
  if (!letter || !(dirc=DirContextNew(".",,,TRUE))) return 0;
  bd=BlkDevNextFreeSlot(letter,BDT_RAM);
  bd->max_blk=1023;
  bd->RAM_dsk=ram=CAlloc(1024*BLK_SIZE);
  buf=CAlloc(2*BLK_SIZE);
  buf[699]=42;
  before=MAlloc(BLK_SIZE);
  root=MAlloc(BLK_SIZE);
  saved=MAlloc(BLK_SIZE);
  if (BlkDevAdd(bd,,FALSE,TRUE)!=1 || !Drv(letter)) goto done;
  dv=Fs->cur_dv;
  if (dv->bd!=bd || bd->type!=BDT_RAM || dv->fs_type!=FSt_REDSEA) goto done;
  if (!FileWrite(name,buf,700) || !BlkRead(dv,root,dv->root_clus,1)) goto done;
  MemCpy(saved,root,BLK_SIZE);
  for (i=0;i<BLK_SIZE/CDIR_SIZE;i++) {
    p=root+i*CDIR_SIZE-offset(CDirEntry.start);
    if (!StrCmp(p->name,name)) break;
  }
  if (i>=BLK_SIZE/CDIR_SIZE) goto done;
  MemSet(p->name,'X',CDIR_FILENAME_LEN);
  c=ClusAlloc(dv,,1,TRUE);
  if (c<=0 || !BlkRead(dv,before,dv->fat1,1) ||
      !BlkWrite(dv,root,dv->root_clus,1)) goto done;
  e=DskChk(letter,TRUE,FALSE);
  if (e==1 && !dv->owning_task && !bd->owning_task) b|=1;
  if (BlkRead(dv,root,dv->fat1,1) && !MemCmp(root,before,BLK_SIZE)) b|=2;
  if (!BlkWrite(dv,saved,dv->root_clus,1)) goto done;
  if (DskChk(letter,TRUE,FALSE)==1 && !DskChk(letter)) b|=4;
  fmt=&FAT32Fmt;
  (*fmt)(letter,TRUE);
  if (dv->fs_type!=FSt_FAT32 || !FileWrite(name,buf,700) ||
      !FileFind(name,&de)) goto done;
  live=de.clus;
  Free(de.full_name);
  c=ClusAlloc(dv,,1,TRUE);
  if (!(2<c<BLK_SIZE/4) || !(2<live<BLK_SIZE/4) || c==live) goto done;
  if (!BlkRead(dv,before,dv->fat1,1)) goto done;
  map=before;
  link=map[live];
  if (!link || map[c]<0x0FFFFFF8) goto done;
  map[c]=live;
  if (!BlkWrite(dv,map,dv->fat1,1) || !BlkWrite(dv,map,dv->fat2,1)) goto done;
  if (DskChk(letter,TRUE,FALSE)==1 && !DskChk(letter)) b|=8;
  other=saved;
  if (BlkRead(dv,map,dv->fat1,1) && BlkRead(dv,other,dv->fat2,1) &&
      !map[c] && map[live]==link && !MemCmp(map,other,BLK_SIZE)) b|=16;
  read=FileRead(name,&n);
  if (n==700 && read && !MemCmp(read,buf,n)) b|=32;
  Free(read);
done:
  DirContextDel(dirc);
  if (bd->bd_signature==BD_SIGNATURE_VAL) BlkDevDel(bd);
  Free(saved);
  Free(root);
  Free(before);
  Free(buf);
  Free(ram);
  return b;
}

"Disk repair %X DONE\n",DskRepair;
