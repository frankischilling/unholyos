// Exercises the listing and source-link paths from Terry A. Davis's Compiler/UAsm.HC.

U8 ua_listing_code[16]={
    0x48,0xB8,0x78,0x56,0x34,0x12,0,0,0,0,0xC3,0,0,0,0,0};

U8 *ua_listing_source=
    "public I64 UAListingPad(I64 x) {return x;}\n"
    "I64 UAListingTerm(I64 x) {return x*3;}\n"
    "public I64 UAListingMapped(I64 x,I64 y,I64 z)\n"
    "{\n"
    "  return\n"
    "      UAListingTerm(x)+\n"
    "      UAListingTerm(y)+\n"
    "      UAListingTerm(z);\n"
    "}\n";

U0 UAListingProbe()
{
  U8 buf[1024],expected[512],*start=ua_listing_code,*rip,*src=NULL,*save;
  I64 check=0,jmp,i;
  CDoc *old_doc=Fs->put_doc,*doc=DocNew;
  CBlkDev *bd;
  CHashSrcSym *sym;
  CDbgInfo *map=NULL;
  Bool raw=Raw(FALSE);

  if (!Let2Drv('B',FALSE) && (bd=BlkDevNextFreeSlot('B',BDT_RAM))) {
    bd->max_blk=511;
    BlkDevAdd(bd,,FALSE,TRUE);
  }
  if (FileWrite("B:/UAListingBody.HC",ua_listing_source,StrLen(ua_listing_source))) {
    ExeFile2("B:/UAListingBody.HC");
    sym=HashFind("UAListingMapped",Fs->hash_table,HTT_FUN);
    if (sym)
      map=sym->dbg_info;
  }
  if (map)
    for (i=0;i<=map->max_line-map->min_line && !src;i++)
      if (map->body[i]) {
        rip=map->body[i];
        src=SrcEdLink(rip,1);
        if (src)
          start=rip;
      }
  rip=start;
  if (src) {
    StrPrint(expected,"$$LK,\"%p\",A=\"%s\"$$\n",start,src);
    Ui(buf,&rip);
    if (rip>start && StrMatch("UAListingBody.HC,",src) &&
        !StrNCmp(buf,expected,StrLen(expected)))
      check|=1;
    Free(src);
  }

  rip=start;
  Ui(buf,&rip,,,TRUE);
  if (rip>start && *buf && !StrMatch("$$LK,",buf))
    check|=2;

  Raw(TRUE);
  rip=start;
  Ui(buf,&rip);
  if (rip>start && *buf && !StrMatch("$$LK,",buf))
    check|=4;
  Raw(FALSE);

  rip=ua_listing_code;
  Ui(buf,&rip,64,&jmp);
  if (rip==ua_listing_code+10 && jmp==-1 &&
      StrMatch("48B878563412 MOV",buf) &&
      StrMatch("00000000    \n",buf))
    check|=8;

  if (doc) {
    doc->flags|=DOCF_NO_CURSOR;
    Fs->put_doc=doc;
    if (U(start,1)>start && Un(ua_listing_code,10)==1) {
      save=DocSave(doc);
      if (save && StrMatch("UAListingBody.HC,",save) &&
          StrMatch("48B878563412 MOV",save) &&
          StrMatch("$$HL,1$$",save) && StrMatch("$$HL,0$$",save))
        check|=0x10;
      Free(save);
    }
    Fs->put_doc=old_doc;
    DocDel(doc);
  }
  Raw(raw);
  "UAsm listing %X\n",check;
}

UAListingProbe;
