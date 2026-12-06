CDocSettings doc_tag_first,doc_tag_second;
I64 doc_tag_calls,doc_tag_indent;

U8 *DocTagChangeSettings(CDoc *,CDocEntry *entry,CTask *mem_task)
{
  MemCpy(&doc_tag_first,&entry->settings,sizeof(CDocSettings));
  doc_tag_calls++;
  entry->settings.indent=doc_tag_indent;
  entry->settings.page_len=60;
  entry->settings.shifted_x=3;
  entry->settings.cur_text_attr=0x47;
  entry->settings.dft_text_attr=0x27;
  return StrNew("live",mem_task);
}

U8 *DocTagReadSettings(CDoc *,CDocEntry *entry,CTask *mem_task)
{
  MemCpy(&doc_tag_second,&entry->settings,sizeof(CDocSettings));
  doc_tag_calls++;
  return StrNew("next",mem_task);
}

U0 DocTagSettingsProbe()
{
  CDoc *doc=DocNew;
  CDocEntry *margin,*live,*newline,*next;
  I64 checks=0;
  I64 old_text_attr=Fs->text_attr;
  F64 fps=winmgr.fps;

  doc->flags|=DOCF_NO_CURSOR;
  doc->settings_head.indent=2;
  doc->settings_head.page_len=70;
  doc->settings_head.cur_text_attr=0x1E;
  doc->settings_head.dft_text_attr=0x1E;
  margin=DocPrint(doc,"$$LM,3$$");
  live=DocPrint(doc,"$$TX+TC,\"seed\"$$");
  DocPrint(doc,"\n");
  newline=live->next;
  DocPrint(doc,"$$FG$$");
  next=DocPrint(doc,"$$TX+TC,\"later\"$$");
  live->tag_cb=&DocTagChangeSettings;
  next->tag_cb=&DocTagReadSettings;
  doc_tag_calls=0;
  doc_tag_indent=5;
  DocRecalc(doc);
  if (doc_tag_calls==2 && !StrCmp(live->tag,"live") && !StrCmp(next->tag,"next"))
    checks|=1;
  if (doc_tag_first.indent==2 && doc_tag_first.left_margin==3 &&
      doc_tag_first.page_len==70 && doc_tag_first.cur_text_attr==0x1E)
    checks|=2;
  if (live->settings.indent==5 && live->settings.page_len==60 &&
      live->settings.dft_text_attr==0x27 && live->settings.cur_text_attr==0x47)
    checks|=4;
  if (newline->type_u8==DOCT_NEW_LINE && newline->settings.indent==5 &&
      newline->settings.cur_text_attr==0x47 &&
      newline->settings.final_u32_attr.u8[1]==0x1E)
    checks|=8;
  if (doc_tag_second.left_margin==3 && doc_tag_second.indent==5 &&
      doc_tag_second.page_len==60 && doc_tag_second.shifted_x==3 &&
      doc_tag_second.cur_text_attr==0x17 && doc_tag_second.dft_text_attr==0x27)
    checks|=16;
  if (live->x==5 && next->x==8 && next->y==1 &&
      next->settings.final_u32_attr.u8[1]==0x17 &&
      (next->settings.final_u32_attr>>16&31)==3)
    checks|=32;
  if (margin->settings.left_margin==3 && doc_tag_first.final_u32_attr.u8[1]==0x1E &&
      doc_tag_second.final_u32_attr.u8[1]==0x1E)
    checks|=64;

  Fs->text_attr=0x1E;
  winmgr.fps=30.0;
  doc->updates_cnt=1;
  doc_tag_indent=7;
  DocRecalc(doc,RECALCt_TO_SCRN);
  winmgr.fps=fps;
  Fs->text_attr=old_text_attr;
  if (doc_tag_calls==4 && doc->updates_cnt==2 && doc_tag_first.indent==2 &&
      live->settings.indent==7 && doc_tag_second.indent==7 && next->x==8)
    checks|=128;
  if (checks!=0xFF)
    "Doc tag details %d %d %d %d %X %X %X %X\n",doc_tag_calls,live->x,next->x,next->y,
        doc_tag_first.final_u32_attr,doc_tag_second.final_u32_attr,
        newline->settings.final_u32_attr,next->settings.final_u32_attr;
  DocDel(doc);
  "Doc tag settings %X DONE\n",checks;
}
DocTagSettingsProbe;
