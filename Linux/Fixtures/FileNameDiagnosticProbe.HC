// Check the diagnostics from Terry A. Davis's DskFind.HC and DskFile.HC.
Bool FileNameDiagnosticOrder(U8 *text,U8 *order,Bool missing=FALSE)
{
  U8 *msg;
  while (*order) {
    if (*order++=='A') msg="Invalid FileName: \"Bad?.DD\".";
    else msg="Invalid FileName: \"Bad?.DD.Z\".";
    if (!(text=StrMatch("Invalid FileName: ",text)) ||
        StrMatch(msg,text)!=text) return FALSE;
    text+=StrLen(msg);
  }
  if (StrMatch("Invalid FileName: ",text)) return FALSE;
  if (missing)
    return StrMatch("File not found: \"B:/NameDiag/Sub/Bad?.DD\".",text)!=NULL;
  return !StrMatch("File not found: ",text);
}

U0 FileNameDiagnosticProbe()
{
  CDrv *dv=Let2Drv('B',FALSE);
  CBlkDev *bd;
  CDoc *saved=Fs->put_doc,*doc=DocNew;
  U8 *out,*data,*block=CAlloc(BLK_SIZE);
  U8 *bad="B:/NameDiag/Sub/Bad?.DD",*name="B:/ABCDEFGHIJKLMNOPQRSTUVWXYZ01234567.DD";
  I64 checks=0,size=-1,attr=-1;
  Bool found,old_silent,old_raw=Raw(FALSE);
  if (!dv) {
    bd=BlkDevNextFreeSlot('B',BDT_RAM);
    bd->max_blk=127;
    if (BlkDevAdd(bd,,FALSE,TRUE)==1) dv=Let2Drv('B',FALSE);
  }
  if (!dv || !block || !DirMk("B:/NameDiag") || !DirMk("B:/NameDiag/Sub"))
    goto done;
  MemCpy(block,"DATA",4);
  if (!FileWrite(name,block,4)) goto done;

  Fs->put_doc=doc;
  found=FileFind("B:/Bad?.DD");
  out=DocSave(doc);
  if (!found && FileNameDiagnosticOrder(out,"A")) checks|=1;
  Free(out);
  DocClear(doc,1);

  found=FileFind(bad,,FUF_Z_OR_NOT_Z|FUF_SCAN_PARENTS);
  out=DocSave(doc);
  if (!found && FileNameDiagnosticOrder(out,"AZAAZZ")) checks|=2;
  Free(out);
  DocClear(doc,1);

  data=FileRead(bad,&size,&attr);
  out=DocSave(doc);
  if (!data && !size && !attr && FileNameDiagnosticOrder(out,"AZAAZZ",TRUE))
    checks|=4;
  Free(data);
  Free(out);
  DocClear(doc,1);

  data=FileRead("B:/ABCDEFGHIJKLMNOPQRSTUVWXYZ01234567.DD.Z",&size,&attr);
  out=DocSave(doc);
  if (data && size==4 && !MemCmp(data,"DATA",4) &&
      StrMatch("Invalid FileName: \"ABCDEFGHIJKLMNOPQRSTUVWXYZ01234567.DD.Z\".",out) &&
      !StrMatch("File not found: ",out)) checks|=8;
  Free(data);
  Free(out);
  DocClear(doc,1);

  old_silent=Silent(TRUE);
  found=FileFind("B:/Bad?.DD");
  Silent(old_silent);
  out=DocSave(doc);
  if (!found && !StrMatch("Invalid FileName: ",out)) checks|=16;
  Free(out);
done:
  Fs->put_doc=saved;
  DocDel(doc);
  Free(block);
  Raw(old_raw);
  "File name diagnostic %X\n",checks;
}

FileNameDiagnosticProbe;
