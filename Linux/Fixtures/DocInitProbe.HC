// Terry A. Davis's Adam/DolDoc/DocInit.HC parses the command defaults.
// DocChar.HC::EdLineDown reads type_flags_nontag_invis at the target column.
I64 DocInitSelection()
{
  CDoc *doc=DocNew;
  CDocEntry node[5],*head=doc;
  I64 i,bits=0,old=doldoc.type_flags_nontag_invis[0];
  MemSet(node,0,sizeof(node));
  for (i=0;i<5;i++) {
    node[i].type=DOCT_NEW_LINE;
    node[i].y=1;
    if (i) node[i].last=node+i-1;
    else node[i].last=head;
    if (i<4) node[i].next=node+i+1;
    else node[i].next=head;
  }
  doc->head.next=node;
  doc->head.last=node+4;
  node[0].y=0;
  node[1].type=DOCT_FOREGROUND;
  node[2].type=DOCT_CURSOR;
  node[4].y=2;
  doc->cur_entry=node;
  doc->x=doc->y=doc->cur_col=0;
  EdLineDown(doc,SCF_SHIFT|SC_CURSOR_DOWN);
  if (doc->cur_entry==node+3 && node[1].type&DOCET_SEL &&
      !(node[2].type&DOCET_SEL)) bits|=128;
  node[1].type=DOCT_FOREGROUND;
  doc->cur_entry=node;
  doc->x=doc->y=doc->cur_col=0;
  doldoc.type_flags_nontag_invis[0]=old^1<<DOCT_FOREGROUND^1<<DOCT_CURSOR;
  EdLineDown(doc,SCF_SHIFT|SC_CURSOR_DOWN);
  doldoc.type_flags_nontag_invis[0]=old;
  if (doc->cur_entry==node+3 && !(node[1].type&DOCET_SEL) &&
      node[2].type&DOCET_SEL) bits|=256;
  doc->head.next=doc->head.last=doc->cur_entry=head;
  DocDel(doc);
  return bits;
}

U0 DocInitProbe()
{
  CDolDocGlbls saved;
  CHashDefineStr *colors;
  CDoc *doc=DocNew;
  CDocEntry *e;
  U8 *st;
  CHashTable *table;
  CHash *h;
  I64 i,bits=0,cmds=0,flags=0,tags=0,ul=0,form=0;
  U8 *stk=GetRSP;
  MemCpy(&saved,&doldoc,sizeof(CDolDocGlbls));
  colors=DefineLstLoad("ST_COLORS","PAPER\0INK\0@JET\0");
  DocInit;
  table=doldoc.hash;
  if (table && table!=saved.hash && table->mask==511) {
    bits|=1;
    for (i=0;i<=table->mask;i++)
      for (h=table->body[i];h;h=h->next) {
        if (h->type==DHT_DOC_CMD)
          cmds+=h->use_cnt;
        if (h->type==DHT_DOC_FLAG) {
          flags+=h->use_cnt;
          if (!StrCmp(h->str,"T")) tags=h->use_cnt;
          if (!StrCmp(h->str,"UL")) ul=h->use_cnt;
        }
      }
    if (cmds==17 && tags==15 && ul==4) bits|=2;
    if (!MemCmp(saved.dft_de_flags,doldoc.dft_de_flags,DOCT_TYPES_NUM*8) &&
        !MemCmp(saved.dft_type_flags,doldoc.dft_type_flags,DOCT_TYPES_NUM*4))
      bits|=4;
    for (i=0;i<DOCT_TYPES_NUM;i++)
      if (i!=DOCT_TEXT && (doldoc.dft_de_flags[i]&DOCEF_TAG || i==DOCT_HEX_ED))
        form|=1<<i;
    if (form==doldoc.type_flags_form[0] && form==saved.type_flags_form[0])
      bits|=8;
    if ((doldoc.dft_type_flags[DOCT_LINK]&0xFFFFFFFF)==0x80000000 &&
        doldoc.dft_de_flags[DOCT_LINK]==(DOCEF_LINK|DOCEF_TAG) &&
        doldoc.dft_de_flags[DOCT_CURSOR_MOVEMENT]==(DOCEF_LEFT_EXP|DOCEF_RIGHT_EXP))
      bits|=16;
    if (!MemCmp(saved.clean_scan_codes,doldoc.clean_scan_codes,32) &&
        saved.type_flags_nontag_invis[0]==doldoc.type_flags_nontag_invis[0] &&
        saved.type_flags_data[0]==doldoc.type_flags_data[0] &&
        saved.type_flags_chk_dup[0]==doldoc.type_flags_chk_dup[0])
      bits|=32;
    doc->flags|=DOCF_COLOR_NAMES;
    e=PrsDollarCmd(doc,"JET");
    st=Doc2PlainText(doc,e);
    if (e->type_u8==DOCT_FOREGROUND && e->attr==1 &&
        !StrCmp(st,"INK") && !HashFind("RED",table,DHT_COLOR))
      bits|=512;
    Free(st);
    Free(e);
    MemCpy(&doldoc,&saved,sizeof(CDolDocGlbls));
    // DolDoc uses its own type bits on CHashGeneric entries.
    for (i=0;i<=table->mask;i++)
      for (h=table->body[i];h;h=h->next)
        h->type=0;
    HashTableDel(table);
  }
  HashRemDel(colors,Fs->hash_table);
  DocDel(doc);
  bits|=DocInitSelection;
  if (GetRSP==stk && doldoc.hash==saved.hash) bits|=64;
  "Doc init %X %d %d %d %d %X DONE\n",bits,cmds,flags,tags,ul,form;
}

DocInitProbe;
