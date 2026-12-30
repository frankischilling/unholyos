// Follow the saved HolyC return addresses back from BlkWrite, including
// each recursive call in Adam/ABlkDev/ADskA.HC.
Bool CutSites(I64 m,Bool fat,Bool *frames)
{
  I64 i,n=0,off,*bp=Fs->except_rbp;
  U8 *site[TASK_EXCEPT_CALLERS];
  CHash *sym;
  site[n++]="BlkWrite";
  if (fat) site[n++]="FAT32FilesDel"; else site[n++]="RedSeaFilesDel";
  site[n++]="Del";
  if (m==0 || m==5) {
    site[n++]="DelTreeDirs";
    if (!m) site[n++]="DelTreeDirs";
  } else if (m!=2) {
    site[n++]="DelTreeFiles";
    if (m==1) {
      site[n++]="DelTreeFiles";
      site[n++]="DelTreeFiles";
    }
  }
  site[n++]="DelTree";
  site[n++]="CutFail";
  *frames=TRUE;
  for (i=0;i<n;i++) {
    if (!Fs->except_callers[i]) return FALSE;
    sym=FunSegFind(Fs->except_callers[i],&off);
    if (!sym || off<=0 || !sym->str || StrCmp(sym->str,site[i]))
      return FALSE;
    if (!bp || !ChkPtr(bp) || bp[1]!=Fs->except_callers[i]) {
      *frames=FALSE;
      bp=NULL;
    } else
      bp=*bp;
  }
  return TRUE;
}

I64 CutFail(CDrv *dv,I64 m,Bool fat)
{
  I64 bits=0,flags=dv->bd->flags,size;
  U8 *here=DirCur,*buf;
  Bool frames=FALSE;
  if (dv->bd->type!=BDT_RAM) throw('Drv');
  DirMk("Top");
  DirMk("Top/Sub");
  DirMk("Top/Sub/Dir");
  if (!FileWrite("Top/Sub/Dir/AB.BIN","new",3)) throw('File');
  if (m==4) FileWrite("Top/B.TXT","new",3);
  dv->bd->flags|=BDF_READ_ONLY;
  try {
    switch (m) {
      case 0: DelTree("Top"); break;
      case 1: DelTree("Top/*.BIN"); break;
      case 2: DelTree("Top/Sub/Dir"); break;
      case 3: DelTree("Top/Sub/Dir/AB.BIN"); break;
      case 4: DelTree("Top/*.TXT"); break;
      case 5: DelTree("Top/Sub"); break;
    }
  } catch {
    if (Fs->except_ch=='BlkDev') bits|=1;
    Fs->catch_except=TRUE;
    if (CutSites(m,fat,&frames)) bits|=2;
    if (frames) bits|=4;
    if (Fs->cur_dv==dv) bits|=8;
    if (m==4) {
      if (!StrCmp(Fs->cur_dir,"/Top")) bits|=16;
    } else if (!StrCmp(Fs->cur_dir,"/Top/Sub/Dir")) bits|=16;
    if (!dv->owning_task && !dv->bd->owning_task) bits|=32;
  }
  dv->bd->flags=flags;
  if (dv->fat_blk_dirty&1) {
    BlkRead(dv,dv->cur_fat_blk,dv->fat1+dv->cur_fat_blk_num,1);
    dv->fat_blk_dirty&=~1;
  }
  Cd(here);
  Free(here);
  buf=FileRead("Top/Sub/Dir/AB.BIN",&size);
  if (buf && size==3 && !MemCmp(buf,"new",3)) bits|=64;
  Free(buf);
  if (IsDir("Top/Sub/Dir") && (m!=4 || FileFind("Top/B.TXT"))) bits|=128;
  return bits;
}

I64 CutCases(Bool fat)
{
  I64 i,j,letter=DrvNextFreeLet('A'),bits=0;
  CBlkDev *bd;
  U0 (*fmt)(U8,Bool);
  U8 *saved=DirCur,*ram;
  fmt=&FAT32Fmt;
  for (i=0;i<6;i++) {
    bd=BlkDevNextFreeSlot(letter,BDT_RAM);
    bd->max_blk=1023;
    bd->RAM_dsk=CAlloc(1024*BLK_SIZE);
    if (BlkDevAdd(bd,,FALSE,TRUE)!=1 || !Drv(letter)) throw('Drv');
    ram=bd->RAM_dsk;
    if (fat) (*fmt)(letter,TRUE);
    j=CutFail(Fs->cur_dv,i,fat);
    bits|=j<<(i*8);
    Cd(saved);
    BlkDevDel(bd);
    Free(ram);
  }
  Free(saved);
  return bits;
}

"Delete calls %X %X DONE\n",CutCases(FALSE),CutCases(TRUE);
