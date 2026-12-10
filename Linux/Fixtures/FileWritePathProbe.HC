// Exercise the directory context used by Terry A. Davis's DskFile.HC.
Bool WritePathBytes(U8 *name,U8 *expected,I64 count)
{
  I64 size;
  U8 *data=FileRead(name,&size);
  Bool okay=data && size==count && !MemCmp(data,expected,count) && !data[size];
  Free(data);
  return okay;
}

Bool WritePathResident(U8 *name,U8 *buf)
{
  CHashGeneric *before,*after;
  I64 use_cnt;
  MemCpy(buf,"Resident",8);
  if (!FileWrite(name,buf,8,0,RS_ATTR_RESIDENT)) return FALSE;
  before=HashFind(name,adam_task->hash_table,HTT_FILE);
  if (!before) return FALSE;
  use_cnt=before->use_cnt;
  buf[0]='X';
  if (!FileWrite(name,buf,5,0,RS_ATTR_RESIDENT)) return FALSE;
  after=HashFind(name,adam_task->hash_table,HTT_FILE);
  Bool okay=after && after==before && after->use_cnt==use_cnt+2 &&
      WritePathBytes(name,buf,5);
  buf[0]='Y';
  return FileWrite(name,buf,6) &&
      !HashFind(name,adam_task->hash_table,HTT_FILE) &&
      WritePathBytes(name,buf,6) && okay;
}

U0 FileWritePathProbe()
{
  CBlkDev *bd;
  CDoc *doc=DocNew,*saved_doc=Fs->put_doc;
  U8 *saved=DirCur,*cwd,*out,*buf=CAlloc(BLK_SIZE);
  Bool old_raw=Raw(FALSE),old_silent=Silent(FALSE);
  I64 checks=0,c;
  if (!Let2Drv('B',FALSE)) {
    bd=BlkDevNextFreeSlot('B',BDT_RAM);
    bd->max_blk=255;
    BlkDevAdd(bd,,FALSE,TRUE);
  }
  if (!buf || !DirMk("B:/WritePath") || !Cd("B:/WritePath")) goto done;
  MemCpy(buf,"PathData",8);
  Fs->put_doc=doc;

  // The current drive prefix does not reset the directory for FileWrite.
  c=FileWrite("B:Local.DD",buf,8);
  if (c && FileFind("B:/WritePath/Local.DD") && !FileFind("B:/Local.DD"))
    checks|=1;
  if (WritePathBytes("B:/WritePath/Local.DD",buf,8)) checks|=2;
  DocClear(doc,1);

  // FileWrite walks and creates directories before resolving '..'.
  c=FileWrite("Visit/../Outside.DD",buf,8);
  out=DocSave(doc);
  if (c && IsDir("Visit") && WritePathBytes("Outside.DD",buf,8)) checks|=4;
  if (StrMatch("File not found: \"Visit\".",out) &&
      StrMatch("Make Directory:Visit",out)) checks|=8;
  Free(out);
  DocClear(doc,1);

  c=FileWrite("Nested/Deep/Child.DD.Z",buf,8);
  out=DocSave(doc);
  if (c && WritePathBytes("Nested/Deep/Child.DD",buf,8)) checks|=16;
  if (StrMatch("Make Directory:Nested",out) &&
      StrMatch("Make Directory:Deep",out)) checks|=32;
  Free(out);
  DocClear(doc,1);

  c=FileWrite("Bad?/../Escaped.DD",buf,8);
  out=DocSave(doc);
  if (!c && !FileFind("Escaped.DD") &&
      StrMatch("Invalid FileName: \"Bad?\".",out)) checks|=64;
  Free(out);
  DocClear(doc,1);

  c=FileWrite("Created/Bad?.DD",buf,8);
  out=DocSave(doc);
  if (!c && IsDir("Created") &&
      StrMatch("Invalid FileName: \"Bad?.DD\".",out)) checks|=128;
  Free(out);
  DocClear(doc,1);

  cwd=DirCur;
  if (!StrCmp(cwd,"B:/WritePath") && !IsSilent) checks|=256;
  Free(cwd);
  if (WritePathResident("B:/WritePath/Resident.DD",buf)) checks|=512;
  if (WritePathResident("B:/WritePath/Resident.DD.Z",buf)) checks|=1024;
done:
  Fs->put_doc=saved_doc;
  Cd(saved);
  Free(saved);
  Free(buf);
  DocDel(doc);
  Silent(old_silent);
  Raw(old_raw);
  "File write path %X\n",checks;
}

FileWritePathProbe;
