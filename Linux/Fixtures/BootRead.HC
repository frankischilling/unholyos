// The scratch disk is the only source and destination for BootMHDOldWrite.
// Its empty 0000Boot directory has no boot sector to restore.
CTask *boot_call_owner;
U8 boot_call_text[384];
I64 boot_call_count,boot_dirs;
U8 boot_path_error[192];

Bool BootCallText(U8 *s)
{
  if (Fs!=boot_call_owner) return FALSE;
  if (StrMatch("ERROR:",s)) {
    boot_call_count++;
    if (!StrCmp(s,boot_path_error)) boot_dirs++;
    if (StrLen(s)<sizeof(boot_call_text))
      StrCpy(boot_call_text,s);
  }
  return TRUE;
}

Bool BootCallMatch(I64 count,U8 *prefix,U8 *name)
{
  U8 *msg=MStrPrint("%s$$LTRED$$$$BK,1$$ERROR:$$FG$$$$BK,0$$ File not found: \"%s\".\n",
                    prefix,name);
  Bool match=boot_call_count==count && !StrCmp(msg,boot_call_text);
  Free(msg);
  boot_call_count=0;
  *boot_call_text=0;
  return match;
}

I64 BootReadInner(Bool fat,U8 letter)
{
  I64 bits=0;
  U8 *kind="RedSeaCd",buf[STR_LEN];
  CDirContext *dirc;
  Bool (*step)(U8 *,I64);
  if (fat) {
    kind="FAT32Cd";
    step=&FAT32Cd;
  }
  else step=&RedSeaCd;
  if (!(*step)("NoDir",Fs->cur_dv->root_clus)) {
    StrPrint(buf,"%s &BootReadInner &BootReadParent &BootReadTest ",kind);
    if (BootCallMatch(1,buf,"NoDir")) bits|=1;
  }
  if (!Cd("NoDir")) {
    StrPrint(buf,"%s &Cd &BootReadInner &BootReadParent ",kind);
    if (BootCallMatch(1,buf,"NoDir")) bits|=2;
  }
  dirc=DirContextNew("NoDir/X");
  if (!dirc) {
    StrPrint(buf,"%s &Cd &DirContextNew &BootReadInner ",kind);
    if (BootCallMatch(1,buf,"NoDir")) bits|=4;
  } else DirContextDel(dirc);
  StrPrint(boot_path_error,"%s &Cd &DirContextNew &FileRead "
           "$$LTRED$$$$BK,1$$ERROR:$$FG$$$$BK,0$$ File not found: \"NoDir\".\n",kind);
  boot_dirs=0;
  Free(FileRead("NoDir/X"));
  if (BootCallMatch(5,"&FileRead &BootReadInner &BootReadParent &BootReadTest ","NoDir/X") && boot_dirs==4)
    bits|=8;
  BootRAM("NoKernel.BIN.C");
  if (BootCallMatch(1,"&FileRead &BootRAM &BootReadInner &BootReadParent ","NoKernel.BIN.C"))
    bits|=16;
  BootMHDOldWrite(letter,letter);
  if (BootCallMatch(1,"&FileRead &BootMHDOldWrite &BootReadInner &BootReadParent ",
        "/0000Boot/OldMBR.BIN.C")) bits|=32;
  if (Fs->cur_dv->drv_let==letter && !StrCmp(Fs->cur_dir,"/")) bits|=64;
  return bits;
}

I64 BootReadParent(Bool fat,U8 letter)
{
  I64 bits=BootReadInner(fat,letter);
  return bits;
}

I64 BootReadTest(Bool fat)
{
  U8 letter=DrvNextFreeLet('A'),*saved=DirCur,*ram=CAlloc(1024*BLK_SIZE);
  CBlkDev *bd=BlkDevNextFreeSlot(letter,BDT_RAM);
  CKeyDevEntry *hook;
  U0 (*fmt)(U8,Bool);
  I64 bits=0;
  Bool raw;
  bd->max_blk=1023;
  bd->RAM_dsk=ram;
  if (BlkDevAdd(bd,,FALSE,TRUE)!=1 || !Drv(letter) || Fs->cur_dv->bd!=bd ||
      bd->type!=BDT_RAM) throw('Drv');
  fmt=&FAT32Fmt;
  if (fat) (*fmt)(letter,TRUE);
  if (!DirMk("0000Boot")) throw('File');
  raw=Raw(ON);
  boot_call_owner=Fs;
  boot_call_count=0;
  *boot_call_text=*boot_path_error=0;
  hook=KeyDevAdd(NULL,&BootCallText,0x20000000);
  try
    bits=BootReadParent(fat,letter);
  catch
    Fs->catch_except=TRUE;
  KeyDevRem(hook);
  boot_call_owner=NULL;
  Raw(raw);
  if (boot_dirs!=4)
    "Directory messages %d of 4\n",boot_dirs;
  Cd(saved);
  BlkDevDel(bd);
  Free(ram);
  Free(saved);
  return bits;
}

I64 BootReadErrors()
{
  U8 storage[BLK_SIZE];
  CArcCompress *arc=storage;
  I64 (*write)(CDrv *,U8 *,U8 *,U8 *,I64,CDate,I64);
  I64 bits=0;
  if (Let2Drv('B')->bd->type!=BDT_RAM || FileFind("B:/MissingBoot.BIN.Z"))
    return 0;
  MemSet(storage,0,sizeof(storage));
  arc->compressed_size=sizeof(CArcCompress);
  arc->compression_type=255;
  write=&RedSeaFileWrite;
  (*write)(Let2Drv('B'),"/","MissingBoot.BIN.Z",storage,sizeof(CArcCompress),
           Now,RS_ATTR_COMPRESSED);
  try BootRAM("?:/MissingBoot.BIN.C");
  catch {
    if (Fs->except_ch=='Drv') bits|=1;
    Fs->catch_except=TRUE;
  }
  try BootRAM("B:/MissingBoot.BIN.Z");
  catch {
    if (Fs->except_ch=='Compress') bits|=2;
    Fs->catch_except=TRUE;
  }
  Del("B:/MissingBoot.BIN.Z",,,FALSE);
  return bits;
}

// A successful BootDVDProbe returns before Free(img). Its two failed
// reads on the next call must leave the caller's heap unchanged.
I64 DVDProbeHeap()
{
  CBlkDev bd;
  CHeapCtrl *hc=Fs->data_heap;
  U8 *img=CAlloc(DVD_BLK_SIZE);
  U32 blk=sys_boot_blk;
  I64 bytes=MSize2(img),n,bits=0;
  Bool old=Silent,found,(*probe)(CBlkDev *bd);
  Free(img);
  probe=&BootDVDProbe;
  MemCpy(&bd,Let2BlkDev('T'),sizeof(CBlkDev));
  n=hc->used_u8s;
  found=(*probe)(&bd);
  if (found && hc->used_u8s-n==bytes) bits|=1;
  sys_boot_blk=16;
  n=hc->used_u8s;
  found=(*probe)(&bd);
  if (!found && hc->used_u8s==n) bits|=2;
  sys_boot_blk=blk;
  Silent(old);
  return bits;
}

"Boot readers %X %X %X %X DONE\n",BootReadTest(FALSE),BootReadTest(TRUE),
      BootReadErrors,DVDProbeHeap;
