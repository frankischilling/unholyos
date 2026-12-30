// EdLinkCvt looks in the boot drive's symbol file for a name that is
// absent from the live table. Use a disposable RAM drive for these edits.
Bool DocIndexRow(I64 expected)
{
  U8 *file=NULL;
  I64 row=0,type=EdLinkCvt("MN:DocIndexItem",&file,,&row,EDF_BAIL);
  Bool okay;
  if (expected)
    okay=type==LK_FILE_LINE && file && *file==blkdev.boot_drv_let &&
      !StrCmp(file+1,":/Example.HC") && row==expected;
  else
    okay=type==-1 && !file;
  Free(file);
  return okay;
}

I64 index_hits;
U0 DocIndexReader(U8 *)
{
  I64 i;
  for (i=0;i<32;i++) {
    if (DocIndexRow(7)) index_hits++;
    Yield;
  }
}

Bool DocIndexReaders()
{
  I64 i,cpu=0,hits=0;
  CTask *task;
  if (mp_cnt>1) cpu=(Gs->num+1)%mp_cnt;
  index_hits=0;
  task=Spawn(&DocIndexReader,NULL,"Index reader",cpu,Fs);
  if (!task) return FALSE;
  for (i=0;i<32;i++) {
    if (DocIndexRow(7)) hits++;
    Yield;
  }
  for (i=0;i<1000 && TaskValidate(task);i++) Sleep(1);
  if (TaskValidate(task)) {
    Kill(task);
    return FALSE;
  }
  return hits==32 && index_hits==32;
}

Bool DocIndexEdit(U8 *text,I64 expected,Bool compressed=FALSE)
{
  U8 *name="Symbols.TXT";
  if (compressed) name="Symbols.TXT.Z";
  if (!FileWrite(name,text,StrLen(text))) return FALSE;
  Bool okay=DocIndexRow(expected);
  return Del(name)==1 && okay;
}

I64 DocIndexLines()
{
  I64 bits=0;
  if (DocIndexEdit("DocIndexItem\tExample.HC,14",14)) bits|=1;
  if (DocIndexEdit("ABC\tFirst.HC,1\nDocIndexItem\tExample.HC,23",23,TRUE)) bits|=2;
  if (DocIndexEdit("DocIndexItem\tExample.HC,31\r\nXYZ\tLast.HC,5",31)) bits|=4;
  if (DocIndexEdit("DocIndexItem\tExample.HC,",0)) bits|=8;
  if (DocIndexEdit("DocIndexItem\tExample.HC\n",0)) bits|=16;
  if (DocIndexEdit("DocIndexItem\t,1\n",0)) bits|=32;
  if (DocIndexEdit("DocIndexItem\tExample.HC,0\n",0)) bits|=64;
  if (DocIndexEdit("DocIndexItem\tExample.HC,-1\n",0)) bits|=128;
  if (DocIndexEdit("DocIndexItem\tExample.HC,7x\n",0)) bits|=256;
  if (DocIndexEdit("DocIndexItem\tExample.HC,9223372036854775808\n",0)) bits|=512;
  if (DocIndexEdit("DocIndexItem\tExample.HC,6\tNext.HC,5\n",0)) bits|=1024;
  if (DocIndexEdit("DocIndexItem\t\nXYZ\tLast.HC,5\n",0)) bits|=2048;
  return bits;
}

U0 DocIndexChanges()
{
  U8 boot=blkdev.boot_drv_let,*dir=DirCur,*disk=CAlloc(256*BLK_SIZE);
  U8 storage[2*BLK_SIZE],*line="DocIndexItem\tExample.HC,4\n",*s;
  I64 bytes=StrLen(line),letter=DrvNextFreeLet('A'),bits=0,rows=0;
  CBlkDev *bd=BlkDevNextFreeSlot(letter,BDT_RAM);
  CDirEntry a,b;
  CDate date=Now;
  CArcCompress *arc=storage;
  I64 (*write)(CDrv *,U8 *,U8 *,U8 *,I64,CDate,I64);
  write=&RedSeaFileWrite;
  MemSet(storage,0,sizeof(storage));
  arc->compressed_size=sizeof(CArcCompress)+bytes;
  arc->expanded_size=bytes;
  arc->compression_type=CT_NONE;
  s=&arc->body;
  MemCpy(s,line,bytes);
  bd->max_blk=255;
  bd->RAM_dsk=disk;
  if (BlkDevAdd(bd,,FALSE,TRUE)==1 && Drv(letter) && DirMk("/Doc") &&
      DirMk("/Doc/Source") && Cd("/Doc/Source")) {
    try {
      blkdev.boot_drv_let=letter;
      if (DocIndexRow(0)) bits|=1;
      if ((*write)(Fs->cur_dv,Fs->cur_dir,"Symbols.TXT.Z",storage,
          arc->compressed_size,date,RS_ATTR_COMPRESSED) &&
          DocIndexRow(4) && DocIndexRow(4)) bits|=2;
      if (FileFind("Symbols.TXT.Z",&a)) {
        s[bytes-2]='7';
        if ((*write)(Fs->cur_dv,Fs->cur_dir,"Symbols.TXT.Z",storage,
            arc->compressed_size,date,RS_ATTR_COMPRESSED) &&
            FileFind("Symbols.TXT.Z",&b)) {
          if (a.size==b.size && a.datetime==b.datetime && a.clus==b.clus)
            bits|=4;
          if (DocIndexRow(7)) bits|=8;
          Free(b.full_name);
        }
        Free(a.full_name);
      }
      arc->compression_type=255;
      if ((*write)(Fs->cur_dv,Fs->cur_dir,"Symbols.TXT.Z",storage,
          arc->compressed_size,date,RS_ATTR_COMPRESSED) && DocIndexRow(0))
        bits|=16;
      if (FileWrite("Symbols.TXT.Z",line,bytes,date) && DocIndexRow(4))
        bits|=32;
      if (Del("Symbols.TXT.Z")==1 && DocIndexRow(0)) bits|=64;
      s[bytes-2]='9';
      if (FileWrite("Symbols.TXT",s,bytes,date) && DocIndexRow(9)) bits|=128;
      s[bytes-2]='7';
      if (FileWrite("Symbols.TXT.Z",line,bytes,date,RS_ATTR_RESIDENT) &&
          DocIndexRow(4)) bits|=256;
      if (FileWrite("Symbols.TXT.Z",s,bytes,date,RS_ATTR_RESIDENT) &&
          DocIndexRow(7)) bits|=512;
      if (DocIndexReaders) bits|=4096;
      // DskFile.HC still finds the resident copy after Del.
      if (Del("Symbols.TXT.Z")==1 && DocIndexRow(7)) bits|=1024;
      if (FileWrite("Symbols.TXT.Z",line,bytes,date) && DocIndexRow(4) &&
          Del("Symbols.TXT.Z")==1 && DocIndexRow(9)) bits|=8192;
      if (Del("Symbols.TXT")==1 && DocIndexRow(0)) bits|=2048;
      rows=DocIndexLines;
    } catch
      Fs->catch_except=TRUE;
    blkdev.boot_drv_let=boot;
  }
  Cd(dir);
  BlkDevDel(bd);
  Free(disk);
  Free(dir);
  "Source index edits %X %X DONE\n",bits,rows;
}
DocIndexChanges;
