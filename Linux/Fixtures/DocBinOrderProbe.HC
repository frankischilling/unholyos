// Compare field order with Terry A. Davis's Adam/DolDoc/DocPlain.HC.
CDoc *order_doc;

I64 BinOrderSeen()
{
  CDocBin *b=order_doc->bin_head.last;
  if (b==&order_doc->bin_head)
    return -1;
  return b->num;
}

U0 BinOrderFree(CDocEntry *e)
{
  Free(e->tag);
  if (e->de_flags&DOCEF_BIN_PTR_LINK)
    Free(e->bin_ptr_link);
  Free(e);
}

U0 DocBinOrderProbe()
{
  CDoc *src=DocNew;
  CDocEntry *e=DocPrint(src,"$$SP,\"Source\",BI=1$$");
  CDocBin *b=CAlloc(sizeof(CDocBin),src->mem_task);
  I64 size=0,checks=0;
  U8 *buf;
  b->data=CAlloc(1,src->mem_task);
  b->data[0]=SPT_END;
  b->size=b->use_cnt=b->num=1;
  QueIns(b,&src->bin_head);
  e->bin_data=b;
  DocBinsValidate(src);
  buf=DocSave(src,&size);
  if (buf && FileWrite("B:/Order.DD",buf,size))
    checks|=1;
  Free(buf);
  DocDel(src);

  order_doc=DocNew;
  order_doc->cur_bin_num=23;
  e=DocPrint(order_doc,"$$SP,\"Copy\",BI=17,BP=\"B:/Order.DD,1\",U=BinOrderSeen$$");
  if (e && e->type_u8==DOCT_SPRITE && e->bin_data &&
      e->bin_data==DocBinFindTag(order_doc,"Copy") && e->user_data==17)
    checks|=2;
  e=PrsDollarCmd(order_doc,"SP+BI,\"Early\",BP=\"B:/Order.DD,Source\",BI=42,U=BinOrderSeen");
  if (e->type_u8==DOCT_SPRITE && e->bin_data && e->bin_data->num==23 &&
      e->bin_num==42 && e->user_data==23 && order_doc->cur_bin_num==24)
    checks|=4;
  BinOrderFree(e);
  e=PrsDollarCmd(order_doc,"SP,\"Late\",BP=\"B:/Order.DD,1\",BI=55,U=9");
  if (e->type_u8==DOCT_ERROR && !e->bin_data && e->bin_num==55 && e->user_data==9)
    checks|=8;
  BinOrderFree(e);
  e=PrsDollarCmd(order_doc,"SP,\"Empty\",BI=31,BP=\"\",U=5");
  if (e->type_u8==DOCT_ERROR && e->bin_num==31 && e->user_data==5 &&
      e->de_flags&DOCEF_BIN_PTR_LINK && e->bin_ptr_link && !*e->bin_ptr_link)
    checks|=16;
  BinOrderFree(e);
  e=PrsDollarCmd(order_doc,"SP,\"Miss\",BI=37,BP=\"B:/Order.DD,Absent\",U=7");
  if (e->type_u8==DOCT_ERROR && !e->bin_num && e->user_data==7 &&
      e->de_flags&DOCEF_HAS_BIN && e->tag && !StrCmp(e->tag,"Miss") &&
      e->bin_ptr_link && !StrCmp(e->bin_ptr_link,"B:/Order.DD,Absent"))
    checks|=32;
  BinOrderFree(e);
  e=PrsDollarCmd(order_doc,"CB,BP=\"\",T=\"Check\"");
  if (e->type_u8==DOCT_ERROR && e->tag && !StrCmp(e->tag,"[X] Check") &&
      e->min_col==1)
    checks|=64;
  BinOrderFree(e);
  e=PrsDollarCmd(order_doc,"SP,\"Bad\",BI=9,BP=77");
  if (e->type_u8==DOCT_ERROR && !e->de_flags)
    checks|=128;
  BinOrderFree(e);
  DocDel(order_doc);
  order_doc=NULL;
  "Doc bin order %X DONE\n",checks;
}

DocBinOrderProbe;
