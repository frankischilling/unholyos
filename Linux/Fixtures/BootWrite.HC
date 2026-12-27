// Compiler/CMain.HC::Cmp writes the map and the binary separately.
// These binary writes run only on a newly allocated RAM drive.
CTask *boot_write_owner;
U8 *boot_write_fs;
U8 boot_write_mismatch[256];
I64 boot_write_case,boot_write_lines,boot_write_errors,boot_write_reports;
I64 (*boot_write_cmp)(U8 *,U8 *,U8 *,U8);

Bool BootWriteText(U8 *s)
{
  U8 *head=NULL,*msg,*name="Bad*",*reason="Invalid FileName";
  if (Fs!=boot_write_owner) return FALSE;
  if (StrMatch("Errs:",s)) boot_write_reports++;
  if (StrMatch("ERROR:",s)) {
    if (boot_write_case==4 && !boot_write_errors) {
      head=MStrPrint("%sFileWrite &FileWrite &Cmp &BootWriteCase",boot_write_fs);
      name="Bad*.BIN.Z";
    } else if (boot_write_case==5)
      switch (boot_write_errors) {
        case 0:
          head=MStrPrint("%sFileFind %sCd &Cd &DirContextNew",boot_write_fs,boot_write_fs);
          break;
        case 1:
          head=MStrPrint("%sCd &Cd &DirContextNew &FileWrite",boot_write_fs);
          reason="File not found";
          break;
        case 2:
          head=MStrPrint("%sFileFind &FileFind &DirMk &Cd",boot_write_fs);
          break;
        case 3:
          head=StrNew("&DirMk &Cd &DirContextNew &FileWrite");
          break;
      }
    if (head) {
      msg=MStrPrint("%s $$LTRED$$$$BK,1$$ERROR:$$FG$$$$BK,0$$ %s: \"%s\".\n",head,reason,name);
      if (!StrCmp(s,msg)) boot_write_lines++;
      else if (StrLen(s)<sizeof(boot_write_mismatch))
        StrCpy(boot_write_mismatch,s);
      Free(msg);
      Free(head);
    }
    boot_write_errors++;
  }
  return TRUE;
}

Bool BootWriteCase(I64 n)
{
  CDrv *dv=Fs->cur_dv;
  CBlkDev *bd=dv->bd;
  CCmpCtrl *cc=Fs->last_cc;
  U8 *output="Object.BIN.Z",*cwd=DirCur,*expected="/",*data;
  I64 code=0,lines=0,flags=bd->flags,size;
  I64 noreg error=0,rc=-1;
  Bool ok;
  boot_write_case=n;
  boot_write_lines=boot_write_errors=boot_write_reports=0;
  switch (n) {
    case 1: output="?:/Object.BIN.Z"; code='Drv'; break;
    case 2:
      output="Sub/Object.BIN.Z";
      expected="/Sub";
      bd->flags|=BDF_READ_ONLY;
      code='BlkDev';
      break;
    case 3: output="Bad%s/X.BIN.Z"; code='StrPrint'; break;
    case 4: output="Bad*.BIN.Z"; lines=1; break;
    case 5: output="Bad*/X.BIN.Z"; lines=4; break;
  }
  try rc=(*boot_write_cmp)("Try.PRJ.Z",NULL,output,0);
  catch {
    error=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  bd->flags=flags;
  ok=error==code && rc==-!!code && boot_write_reports==!code &&
     boot_write_errors==lines && boot_write_lines==lines &&
     Fs->cur_dv==dv && !StrCmp(expected,Fs->cur_dir) && Fs->last_cc==cc &&
     !dv->owning_task && !bd->owning_task;
  Cd(cwd);
  Free(cwd);
  if (n)
    return ok && !FileFind("Object.BIN.Z") && !FileFind("Sub/Object.BIN.Z");
  data=FileRead("Object.BIN.Z",&size);
  ok=ok && data && size==48 && data[sizeof(CBinFile)]==0x51;
  Free(data);
  Del("Object.BIN.Z",,,FALSE);
  return ok;
}

I64 BootWriteTest(Bool fat)
{
  U8 letter=DrvNextFreeLet('A'),*saved=DirCur,*ram=CAlloc(1024*BLK_SIZE);
  U8 *src="asm { DU8 0x51; }\n";
  CBlkDev *bd=BlkDevNextFreeSlot(letter,BDT_RAM);
  CKeyDevEntry *hook;
  CHashFun *fn=HashFind("Cmp",Fs->hash_table,HTT_FUN);
  U0 (*fmt)(U8,Bool);
  I64 bits=0,i;
  Bool raw;
  // ProbeProject.HC defines Cmp as a wrapper on the small test DVD.
  // Call the guest function itself so its caller is BootWriteCase.
  if (!fn) throw('Cmp');
  boot_write_cmp=HashVal(fn);
  bd->max_blk=1023;
  bd->RAM_dsk=ram;
  if (BlkDevAdd(bd,,FALSE,TRUE)!=1 || !Drv(letter) || Fs->cur_dv->bd!=bd ||
      bd->type!=BDT_RAM) throw('Drv');
  boot_write_fs="RedSea";
  if (fat) {
    fmt=&FAT32Fmt;
    (*fmt)(letter,TRUE);
    boot_write_fs="FAT32";
  }
  if (!DirMk("Sub") || !FileWrite("Try.PRJ.Z",src,StrLen(src))) throw('File');
  raw=Raw(ON);
  boot_write_owner=Fs;
  *boot_write_mismatch=0;
  hook=KeyDevAdd(NULL,&BootWriteText,0x20000000);
  try {
    for (i=1;i<=5;i++) {
      if (BootWriteCase(i)) bits|=1<<(i-1);
      if (BootWriteCase(0)) bits|=32<<(i-1);
    }
  } catch
    Fs->catch_except=TRUE;
  KeyDevRem(hook);
  boot_write_owner=NULL;
  Raw(raw);
  if (*boot_write_mismatch) "Unexpected write diagnostic %s",boot_write_mismatch;
  Cd(saved);
  BlkDevDel(bd);
  Free(ram);
  Free(saved);
  return bits;
}

"Boot writes %X %X DONE\n",BootWriteTest(FALSE),BootWriteTest(TRUE);
