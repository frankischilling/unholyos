// Terry A. Davis's Adam/DolDoc/DocBin.HC. Use a RAM file with one sprite.
U0 DocBinCommands()
{
  CDoc *src=DocNew,*doc=DocNew;
  CDocEntry *e=CAlloc(sizeof(CDocEntry));
  CDocBin *b=CAlloc(sizeof(CDocBin),src->mem_task),*old;
  I64 size=0,res=0;
  U8 *buf;

  CDocEntry *sprite=DocPrint(src,"$$SP,\"Source\",BI=42$$");
  b->data=CAlloc(1,src->mem_task);
  b->data[0]=SPT_END;
  b->num=42;
  b->size=b->use_cnt=1;
  QueIns(b,&src->bin_head);
  if (DocBinFindNum(src,42)==b && !DocBinFindNum(src,0x10000002A) &&
      !DocBinFindTag(src,NULL)) res|=1;
  src->flags&=~DOCF_FORM;
  DocRecalc(src);
  if (!sprite->bin_data) res|=256;
  src->flags|=DOCF_FORM;
  DocRecalc(src);
  if (sprite->bin_data==b) res|=512;
  src->flags&=~DOCF_FORM;
  DocBinsValidate(src);
  if (DocBinFindTag(src,"Source")==b && !DocBinFindTag(src,"source") &&
      DocBinFindNum(src,1)==b && !DocBinFindNum(src,42)) res|=2;
  buf=DocSave(src,&size);
  if (buf && FileWrite("B:/Bin,Src.DD",buf,size)) res|=4;
  Free(buf);

  e->tag="Copy";
  e->de_flags=DOCEF_HAS_BIN|DOCEF_TAG;
  e->bin_ptr_link="B:/Bin,Src.DD,Source";
  e->bin_num=17;
  if (DocBinPtrRst(doc,e)==17 && doc->cur_bin_num==1 &&
      (old=e->bin_data) && old==DocBinFindTag(doc,"Copy") &&
      old->data!=b->data && old->size==1 && *old->data==SPT_END) {
    res|=8;
    old->use_cnt=2;
    e->bin_ptr_link="B:/Bin,Src.DD,1";
    if (DocBinPtrRst(doc,e)==17 && old->use_cnt==1 &&
        DocBinFindNum(doc,17)==old && e->bin_data!=old &&
        e->bin_data->use_cnt==2 && doc->bin_head.last==e->bin_data) res|=16;
    DocBinDel(doc,old);
  }
  e->bin_num=0;
  doc->cur_bin_num=23;
  if (DocBinPtrRst(doc,e)==23 && doc->cur_bin_num==24 && e->bin_num==23 &&
      DocBinFindNum(doc,23)==e->bin_data) res|=32;
  e->bin_ptr_link="B:/Bin,Src.DD,Absent";
  if (!DocBinPtrRst(doc,e) && !e->bin_num && doc->cur_bin_num==24) res|=64;
  e->bin_num=11;
  e->bin_ptr_link="";
  if (!DocBinPtrRst(doc,e) && e->bin_num==11) res|=128;
  Free(e);
  DocDel(src);
  DocDel(doc);
  "Doc bin commands %X DONE\n",res;
}
DocBinCommands;
