U0 DocLayoutProbe()
{
  I64 checks=0;
  CDoc *doc=DocNew;
  CDocEntry *lead,*html,*tail;

  DocPrint(doc,"ab$$HC,\"<b>\"$$cd");
  lead=doc->head.next;
  html=lead->next;
  tail=html->next;
  if (lead->type_u8==DOCT_TEXT && html->type_u8==DOCT_HTML_CODE &&
      tail->type_u8==DOCT_TEXT && !StrCmp(html->tag,"<b>")) {
    checks|=1;
    DocBottom(doc);
    if (tail->x-lead->x==5 && tail->y==lead->y &&
        (html->type>>8&15)==DOC_COLOR_BIN)
      checks|=2;
    DocRecalc(doc,RECALCt_NORMAL|RECALCF_TO_HTML);
    if (tail->x-lead->x==2 && tail->y==lead->y)
      checks|=4;
    doc->cur_entry=html;
    doc->cur_col=0;
    DocRecalc(doc);
    if ((html->settings.final_u32_attr^html->type)&0xFF00==0xFF00)
      checks|=8;
    DocHighlightCursor(FALSE,doc);
    DocRecalc(doc);
    if (!((html->settings.final_u32_attr^html->type)&0xFF00))
      checks|=16;
  }
  DocClear(doc,TRUE);
  DocPrint(doc,"$$TX+H,\"Keep\"$$Drop");
  DocClear(doc);
  lead=doc->head.next;
  if (lead!=doc && lead->de_flags&DOCEF_HOLD &&
      !StrCmp(lead->tag,"Keep") && lead->next==doc)
    checks|=32;
  DocClear(doc,TRUE);
  if (doc->head.next==doc && !FilesFindMatch("Readme.TXT",FILEMASK_SRC) &&
      FilesFindMatch("Readme.TXT",FILEMASK_TXT) &&
      FilesFindMatch("Notes.DD.Z",FILEMASK_DD) &&
      FilesFindMatch("Example.HC.Z",FILEMASK_JIT) &&
      FilesFindMatch("Build.PRJ",FILEMASK_AOT) &&
      FilesFindMatch("Picture.GR.Z",FILEMASK_GR))
    checks|=64;
  DocDel(doc);
  "Doc layout %X DONE\n",checks;
}

DocLayoutProbe;
