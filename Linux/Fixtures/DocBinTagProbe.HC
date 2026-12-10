U0 DocBinTagProbe()
{
  CDoc *doc=DocNew;
  CDocEntry *entry=DocPrint(doc,"$$SP,\"<009> stale\",BI=42$$tail");
  CDocBin *bin=CAlloc(sizeof(CDocBin),doc->mem_task);
  I64 checks=0;

  if (entry && entry->type_u8==DOCT_SPRITE && entry->next!=doc) {
    bin->data=CAlloc(1,doc->mem_task);
    bin->data[0]=SPT_END;
    bin->size=bin->use_cnt=1;
    bin->num=42;
    QueIns(bin,&doc->bin_head);
    entry->bin_data=bin;
    DocRecalc(doc);
    if (!StrCmp(entry->tag,"<42>") && entry->max_col==4 &&
        entry->next->x==entry->x+4)
      checks|=1;
    if (bin->tag && !StrCmp(bin->tag,"<42>"))
      checks|=2;

    Bool suspended=Suspend(sys_winmgr_task);
    F64 fps=winmgr.fps;
    winmgr.fps=30.0;
    doc->flags&=~(DOCF_BWD_MOVEMENT|DOCF_DO_FULL_REFRESH);
    doc->updates_cnt=1;
    entry->bin_num=123;
    DocRecalc(doc,RECALCt_TO_SCRN);
    winmgr.fps=fps;
    Suspend(sys_winmgr_task,suspended);
    if (!StrCmp(entry->tag,"<42>"))
      checks|=4;

    DocRecalc(doc);
    if (!StrCmp(entry->tag,"<123>") && bin->tag && !StrCmp(bin->tag,"<42>"))
      checks|=8;
    Free(entry->tag);
    entry->tag=StrNew("<title>",doc->mem_task);
    DocRecalc(doc);
    if (!StrCmp(entry->tag,"<title>"))
      checks|=16;
  } else
    Free(bin);
  DocDel(doc);
  "Doc bin tag %X DONE\n",checks;
}

DocBinTagProbe;
