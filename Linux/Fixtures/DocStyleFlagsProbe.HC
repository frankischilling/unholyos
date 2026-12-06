U0 DocStyleFlagsProbe()
{
  CDoc *doc=DocNew;
  CDocEntry *entry,*normal=NULL,*styled=NULL,*hidden=NULL,*off=NULL,*last=NULL;
  U8 *saved;
  I64 bits=0,size;

  doc->flags|=DOCF_NO_CURSOR;
  DocPrint(doc,"base$$BK,1$$$$IV,1$$$$UL,1$$styled\n"
        "hidden$$UL,0$$$$IV,0$$$$BK,0$$off$$UL,1$$last");
  for (entry=doc->head.next;entry!=doc;entry=entry->next)
    if (entry->type_u8==DOCT_TEXT && entry->tag) {
      if (!StrCmp(entry->tag,"base"))
        normal=entry;
      else if (!StrCmp(entry->tag,"styled"))
        styled=entry;
      else if (!StrCmp(entry->tag,"hidden"))
        hidden=entry;
      else if (!StrCmp(entry->tag,"off"))
        off=entry;
      else if (!StrCmp(entry->tag,"last"))
        last=entry;
    }
  if (normal && styled && hidden && off && last) {
    DocRecalc(doc);
    if (!(normal->de_flags&DOCG_BL_IV_UL) &&
        (styled->de_flags&DOCG_BL_IV_UL)==DOCG_BL_IV_UL &&
        (styled->settings.final_u32_attr&DOCG_BL_IV_UL)==DOCG_BL_IV_UL &&
        !(styled->type&DOCG_BL_IV_UL))
      bits|=1;
    if (!(off->de_flags&DOCG_BL_IV_UL) &&
        (last->de_flags&DOCG_BL_IV_UL)==ATTRF_UNDERLINE &&
        (doc->flags&DOCG_BL_IV_UL)==ATTRF_UNDERLINE)
      bits|=2;
    hidden->de_flags=(hidden->de_flags&~DOCG_BL_IV_UL)|DOCEF_FILTER_SKIP;
    DocRecalc(doc);
    if ((hidden->de_flags&DOCG_BL_IV_UL)==DOCG_BL_IV_UL &&
        hidden->de_flags&DOCEF_FILTER_SKIP && hidden->y==styled->y+1)
      bits|=4;
    saved=DocSave(doc,&size);
    if (saved && size==StrLen(saved) &&
        StrFind("styled\nhidden",saved) && StrFind("off$UL,1$last",saved))
      bits|=8;
    Free(saved);
  }
  DocDel(doc);
  "Doc style flags %X DONE\n",bits;
}
DocStyleFlagsProbe;
