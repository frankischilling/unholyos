// Exercise DskDirB.HC, DskDirContext.HC and DskStrA.HC path behavior.
U0 DirectoryPathProbe()
{
  CBlkDev *bd;
  CDirEntry *tree;
  CDirContext *ctx;
  CDoc *doc=DocNew,*saved_doc=Fs->put_doc;
  U8 *saved=DirCur,*out,*path,*block=CAlloc(BLK_SIZE);
  I64 checks=0;
  Bool old_raw=Raw(FALSE),old_silent=Silent(FALSE),found;
  if (!Let2Drv('B',FALSE)) {
    bd=BlkDevNextFreeSlot('B',BDT_RAM);
    bd->max_blk=255;
    BlkDevAdd(bd,,FALSE,TRUE);
  }
  if (!block || !DirMk("B:/PathDiag") || !DirMk("B:/PathDiag/Sub") ||
      !DirMk("B:/PathDiag/Marker") ||
      !FileWrite("B:/PathDiag/Parent.DD",block,8)) goto done;
  Fs->put_doc=doc;
  found=Cd("B:/PathDiag/Sub/Missing");
  out=DocSave(doc);
  path=DirCur;
  if (!found && !StrCmp(path,"B:/PathDiag/Sub") &&
      StrMatch("File not found: \"Missing\".",out)) checks|=1;
  Free(path);
  Free(out);
  DocClear(doc,1);

  found=IsDir("B:/PathDiag/Missing") || FileFind("B:/PathDiag/Missing/A.DD");
  out=DocSave(doc);
  path=DirCur;
  if (!found && !IsSilent && !StrCmp(path,"B:/PathDiag/Sub") &&
      !StrMatch("File not found:",out)) checks|=2;
  Free(path);
  Free(out);
  DocClear(doc,1);

  tree=FilesFind("B:/PathDiag/*.DD");
  out=DocSave(doc);
  path=DirCur;
  if (tree && !tree->next && !StrCmp(tree->name,"Parent.DD") &&
      !StrCmp(path,"B:/PathDiag/Sub") && !IsSilent &&
      !StrMatch("Invalid FileName:",out) && !StrMatch("File not found:",out))
    checks|=4;
  Free(path);
  Free(out);
  DirTreeDel(tree);
  DocClear(doc,1);

  path=DirFile("B:/PathDiag/Sub/Absent.DD","Parent","DD");
  if (path && !StrCmp(path,"B:/PathDiag/Parent.DD")) checks|=8;
  Free(path);
  path=DirFile("B:/PathDiag/Sub","Marker");
  if (path && !StrCmp(path,"B:/PathDiag/Marker")) checks|=16;
  Free(path);
  path=DirFile("B:/PathDiag/Sub","Absent","DD");
  if (path && !StrCmp(path,"B:/PathDiag/Sub/Absent.DD")) checks|=32;
  Free(path);
  DocClear(doc,1);

  found=Cd("Bad?");
  out=DocSave(doc);
  if (!found && StrMatch("Invalid FileName: \"Bad?\".",out) &&
      StrMatch("File not found: \"Bad?\".",out)) checks|=64;
  Free(out);
  DocClear(doc,1);

  ctx=DirContextNew("B:/PathDiag/Sub/NewDir",TRUE,TRUE);
  if (ctx && !StrCmp(ctx->mask,"*") && !IsSilent) checks|=128;
  DirContextDel(ctx);
  Silent(TRUE);
  found=IsDir("B:/PathDiag/Sub/NewDir") && IsSilent;
  Silent(FALSE);
  path=DirCur;
  out=DocSave(doc);
  if (found && !StrCmp(path,"B:/PathDiag/Sub") &&
      !StrMatch("File not found:",out) && !StrMatch("Make Directory:",out))
    checks|=256;
  Free(path);
  Free(out);
  DocClear(doc,1);

  if (Cd("::/") && Fs->cur_dv!=Let2Drv('B')) {
    DrvEnable('B',FALSE);
    found=Cd("B:/");
    path=DirCur;
    out=DocSave(doc);
    if (!found && !StrCmp(path,"B:/") &&
        StrMatch("File System Not Supported",out)) checks|=512;
    Free(path);
    Free(out);
    if (Cd("B:/") && Fs->cur_dv==Let2Drv('B') &&
        !StrCmp(Fs->cur_dir,"/")) checks|=1024;
    DrvEnable('B',TRUE);
    if (Cd("B:/PathDiag/Sub") && !StrCmp(Fs->cur_dir,"/PathDiag/Sub"))
      checks|=2048;
  }
done:
  Fs->put_doc=saved_doc;
  Cd(saved);
  Free(saved);
  Free(block);
  DocDel(doc);
  Silent(old_silent);
  Raw(old_raw);
  "Directory path %X\n",checks;
}

DirectoryPathProbe;
