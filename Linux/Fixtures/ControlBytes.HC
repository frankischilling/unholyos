// Bool argument bytes in Terry A. Davis's CtrlsBttn.HC, CtrlsA.HC,
// DolDoc/DocForm.HC and DolDoc/DocPlain.HC.
U0 ControlBytes()
{
  I64 values[10];
  I64 i,checks=0,button=0,horz=0,vert=0,fwd=0,bwd=0,flags_ok=0,outputs=0;
  I64 flags,result,want_state,want_clicked,want_flags,want_type;
  U32 type;
  Bool down;
  U8 *stack=GetRSP,*tag,*link,*html;
  U8 bytes[4];
  CCtrl c;
  CCtrlBttnState state;
  CWinScroll scroll;
  CDoc *doc;
  CDocEntry *entry,*first=NULL,*last=NULL;
  CCmpCtrl *cc;

  values[0]=0;
  values[1]=1;
  values[2]=2;
  values[3]=3;
  values[4]=127;
  values[5]=128;
  values[6]=255;
  values[7]=256;
  values[8]=257;
  values[9]=-1;
  MemSet(&c,0,sizeof(c));
  MemSet(&state,0,sizeof(state));
  MemSet(&scroll,0,sizeof(scroll));
  c.win_task=Fs;
  state.num_states=3;
  scroll.min=-2;
  scroll.max=25;
  doc=DocNew;
  doc->flags|=DOCF_NO_CURSOR;
  DocPrint(doc,"gap$$BT,\"First\"$$gap$$BT,\"Last\"$$gap");
  doc->flags|=DOCF_FORM;
  entry=doc->head.next;
  while (entry!=doc) {
    if (entry->type_u8==DOCT_BTTN) {
      if (!first)
        first=entry;
      last=entry;
    }
    entry=entry->next;
  }

  for (i=0;i<10;i++) {
    down=values[i](U8)!=0;
    want_state=2;
    want_clicked=CTRLF_CAPTURE_LEFT_MS;
    want_flags=0x12345678;
    want_type=0x1234;
    if (down) {
      want_state=0;
      want_clicked|=CTRLF_CLICKED;
      want_flags|=1<<DOCEf_UNDERLINE;
      want_type|=1<<DOCEf_UNDERLINE;
    }
    c.state=&state;
    state.state=2;
    LeftClickCtrlBttn(&c,0,0,values[i]);
    if (state.state==want_state)
      button++;

    c.state=&scroll;
    c.flags=CTRLF_CAPTURE_LEFT_MS|CTRLF_CLICKED;
    scroll.flags=0;
    LeftClickHWinScroll(&c,17,23,values[i]);
    if (c.flags==want_clicked &&
        scroll.flags==1<<WSSf_SET_TO_POS)
      horz++;
    c.flags=CTRLF_CAPTURE_LEFT_MS|CTRLF_CLICKED;
    scroll.flags=0;
    LeftClickVWinScroll(&c,17,23,values[i]);
    if (c.flags==want_clicked &&
        scroll.flags==1<<WSSf_SET_TO_POS)
      vert++;

    doc->cur_entry=doc->head.last;
    DocFormFwd(doc,values[i]);
    if (last && (down && doc->cur_entry==doc || !down && doc->cur_entry==last))
      fwd++;
    doc->cur_entry=doc->head.next;
    DocFormBwd(doc,values[i]);
    if (first && (down && doc->cur_entry==doc || !down && doc->cur_entry==first))
      bwd++;

    cc=CmpCtrlNew("UL;",CCF_DONT_FREE_BUF);
    Lex(cc);
    flags=0x12345678;
    type=0x1234;
    result=PrsDocFlagSingle(cc,&flags,&type,values[i]);
    if (result==DOCEf_UNDERLINE && cc->token==';' &&
        flags==want_flags && type==want_type)
      flags_ok++;
    CmpCtrlDel(cc);

    bytes[0]=0x53;
    bytes[1]=bytes[2]=values[i];
    bytes[3]=0xA7;
    tag=link=NULL;
    html=INVALID_PTR;
    if (!GetLink(-1,&tag,&link,&bytes[1],&bytes[2],&html) &&
        !tag && !link && !html && bytes[0]==0x53 &&
        !bytes[1] && !bytes[2] && bytes[3]==0xA7)
      outputs++;
  }
  DocDel(doc);
  if (button==10) checks|=1;
  if (horz==10) checks|=2;
  if (vert==10) checks|=4;
  if (fwd==10) checks|=8;
  if (bwd==10) checks|=16;
  if (flags_ok==10) checks|=32;
  if (outputs==10) checks|=64;
  if (GetRSP==stack) checks|=128;
  "Control bytes %X DONE\n",checks;
}
ControlBytes;
