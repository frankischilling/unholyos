// Terry A. Davis's Kernel/BlkDev/DskDirContext.HC, DskDirB.HC and DskFind.HC.
Bool DirectoryPathError(I64 which)
{
  I64 error=0;
  U8 *s=NULL,*cwd;
  CDirContext *dirc=NULL;
  CDirEntry de;
  Bool silent,okay;
  Silent(FALSE);
  MemSet(&de,0xA5,sizeof(CDirEntry));
  try {
    switch (which) {
      case 0: Del("Bad%s/*"); break;
      case 1: Del("Bad%s",TRUE); break;
      case 2: IsDir("Bad%s"); break;
      case 3: s=DirFile("Bad%%s"); break;
      case 4: FileFind("Bad%s/Missing.TXT",&de,FUF_Z_OR_NOT_Z|FUF_SCAN_PARENTS); break;
      case 5: dirc=DirContextNew("Bad%s",TRUE); break;
      case 6: DirTreeDel(FilesFind("Bad%s",FUF_RECURSE)); break;
    }
  } catch {
    error=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  silent=IsSilent;
  Silent(FALSE);
  cwd=DirCur;
  okay=error=='StrPrint' && !StrCmp(cwd+2,"/") &&
    silent==(which!=0);
  if (which==4 && de.next!=0xA5A5A5A5A5A5A5A5)
    okay=FALSE;
  Free(cwd);
  Free(s);
  DirContextDel(dirc);
  return okay;
}

U0 DirectoryPathErrorProbe()
{
  U8 *saved=DirCur;
  I64 letter=DrvNextFreeLet('A');
  CBlkDev *bd=BlkDevNextFreeSlot(letter,BDT_RAM);
  CDirEntry de;
  I64 bits=0,i;
  Bool silent=IsSilent;
  bd->max_blk=255;
  if (BlkDevAdd(bd,,FALSE,TRUE)==1 && Drv(letter)) {
    if (DirMk("Seed") && FileFind("Seed",&de,FUF_JUST_DIRS)) {
      // Publish the literal percent without passing it through FileWrite.
      StrCpy(de.name,"Bad%s");
      DirNew(Fs->cur_dv,Fs->cur_dir,&de,FALSE);
      Free(de.full_name);
      if (FileFind("Bad%s",,FUF_JUST_DIRS)) {
        bits|=1;
        for (i=0;i<7;i++)
          if (DirectoryPathError(i)) bits|=2<<i;
      }
    }
    Cd(saved);
    BlkDevDel(bd);
  }
  Silent(silent);
  Free(saved);
  "Directory path errors %X DONE\n",bits;
}

DirectoryPathErrorProbe;
