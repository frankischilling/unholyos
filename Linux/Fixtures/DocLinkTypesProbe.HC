U0 DocLinkTypesProbe()
{
  CHashDefineStr *types;
  CDoc *doc=DocNew;
  U8 *addr=MStrPrint("%d",doc),*file=addr,*needle=addr,*link;
  I64 num=77,bits=0;

  if (EdLinkCvt(NULL,&file,&needle,&num,EDF_BAIL)==-1 &&
      file==addr && needle==addr && num==77) bits|=1;
  if (EdLinkCvt("",&file,&needle,&num,EDF_BAIL)==-1 &&
      file==addr && needle==addr && num==77) bits|=2;

  DocPrint(doc,"first\nsecond\nthird");
  types=DefineLstLoad("ST_LINK_TYPES",
    "FI\0FA\0FF\0FL\0MN\0PI\0PF\0PL\0BF\0DN\0HI\0AD\0AI\0AA\0AF\0XL\0@LL\0");
  file=needle=NULL;
  link=MStrPrint("xL:%s,2",addr);
  if (EdLinkCvt(link,&file,&needle,&num)==LK_DOC_LINE && file &&
      !StrCmp(file,addr) && !needle && num==2) bits|=4;
  Free(file);
  Free(needle);
  if (Ed(link,EDF_BAIL) && doc->cur_entry->y==1) bits|=8;
  Free(link);
  if (EdLinkCvt("Ll:23,5",,,&num)==LK_DOC_LINE && num==5 &&
      EdLinkCvt("AL:23,5")==-1) bits|=16;
  if (HashRemDel(types,Fs->hash_table) &&
      EdLinkCvt("AL:23,3",,,&num)==LK_DOC_LINE && num==3 &&
      EdLinkCvt("XL:23,3")==-1) bits|=32;
  Free(addr);
  DocDel(doc);
  "Doc link types %X DONE\n",bits;
}
DocLinkTypesProbe;
