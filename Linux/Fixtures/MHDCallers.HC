// BootMHDIns.HC catches an invalid drive. The backup routines let Drv escape.
// All valid letters here refer to the private RAM disk.
CTask *mhd_owner;
U64 mhd_hash=1,mhd_pass=0;
I64 mhd_lines=0,mhd_tags=0;

Bool MHDFailText(U8 *s)
{
  if (Fs!=mhd_owner) return FALSE;
  if (StrMatch("ERROR:",s) || StrMatch("WARNING:",s)) {
    mhd_lines++;
    while (*s) mhd_hash=mhd_hash*131^*s++;
  } else if (StrMatch("Except:",s))
    mhd_tags+=!StrCmp(s,"Except:Drv:");
  return TRUE;
}

U0 MHDFailCall(U8 letter,CDrv *dv,I64 i)
{
  I64 old=dv->fs_type,exc=0,res=-1,expected=-1,code=0;
  if (dv!=Fs->cur_dv || dv->bd->type!=BDT_RAM) return;
  try {
    if (i>=10 && i<=12) {
      if (i==10) DirMk("Sub");
      if (!Cd("Sub")) throw('Dir');
    }
    if (i<3 || i>=9) dv->fs_type=0;
    switch (i) {
      case 0: BootMHDOldRead(letter,letter); break;
      case 1: res=BootMHDIns(letter); break;
      case 2: BootMHDOldWrite(letter,letter); break;
      case 3: BootMHDOldWrite(letter,letter); break;
      case 4: res=BootMHDIns('?'); break;
      case 5: BootMHDOldRead('?',letter); break;
      case 6: BootMHDOldWrite(letter,'?'); break;
      case 7: BootMHDOldRead(letter,'?'); break;
      case 8: BootMHDOldWrite('?',letter); break;
      case 9: case 10: res=Cd("Test"); break;
      case 11: res=FileFind("Test"); break;
      case 12: res=FilesFind("Test",FUF_SINGLE); break;
      case 13: res=Cd("Again",TRUE); break;
    }
  } catch {
    exc=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  dv->fs_type=old;
  Cd("/");
  if (i==1 || i==4 || i==9 || i==13) expected=0;
  if ((i>=5 && i<=8) || (i>=10 && i<=12)) code='Drv';
  if (exc==code && dv==Fs->cur_dv && res==expected)
    mhd_pass|=1<<i;
}

U0 MHDFailSub(U8 letter,CDrv *dv)
{
  I64 i;
  for (i=0;i<14;i++)
    MHDFailCall(letter,dv,i);
}

U0 MHDFail()
{
  I64 letter=DrvNextFreeLet('A');
  CBlkDev *bd=BlkDevNextFreeSlot(letter,BDT_RAM);
  CKeyDevEntry *hook;
  U8 *saved=DirCur,*ram;
  Bool raw;
  bd->max_blk=1023;
  bd->RAM_dsk=ram=CAlloc(1024*BLK_SIZE);
  if (BlkDevAdd(bd,,FALSE,TRUE)==1 && Drv(letter) &&
      Fs->cur_dv->bd==bd && bd->type==BDT_RAM) {
    raw=Raw(ON);
    mhd_owner=Fs;
    hook=KeyDevAdd(NULL,&MHDFailText,0x20000000);
    MHDFailSub(letter,Fs->cur_dv);
    KeyDevRem(hook);
    mhd_owner=NULL;
    Raw(raw);
    Cd(saved);
    BlkDevDel(bd);
    Free(ram);
  }
  Free(saved);
  "Installer callers %X %d %d %X DONE\n",mhd_pass,mhd_lines,mhd_tags,mhd_hash;
}
MHDFail;
