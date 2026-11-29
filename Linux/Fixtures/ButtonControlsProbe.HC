Bool ButtonPixels(CCtrl *c,CDC *dc,CDC *want,U8 *text,I64 x,I32 color)
{
  I64 i,j;
  DCFill(want,TRANSPARENT);
  DCFill(dc,TRANSPARENT);
  (*c->draw_it)(dc,c);
  want->color=BLACK;
  GrRect(want,4,3,40,16);
  want->color=color;
  GrRect(want,6,5,36,12);
  want->color=color^(WHITE<<16+WHITE);
  GrPrint(want,x,7,"%s",text);
  for (j=0;j<22;j++)
    for (i=0;i<48;i++)
      if (GrPeek0(dc,i,j)!=GrPeek0(want,i,j))
        return FALSE;
  return dc->color==want->color;
}

U0 ButtonControlsProbe()
{
  I64 bits=0,before,ctrl_size;
  I32 colors[3];
  U8 *labels="A\0LONG\0";
  CCtrlBttnState state,*owned;
  CCtrl *c,*d,*prev=Fs->last_ctrl;
  CDC *dc=DCNew(48,22),*want=DCNew(48,22);
  colors[0]=BLUE;
  colors[1]=LTGREEN | (RED<<16);
  colors[2]=RED;
  MemSet(&state,0xA5,sizeof(CCtrlBttnState));
  c=CtrlBttnNew(4,3,,,3,labels,colors,&state);
  if (sizeof(CCtrlBttnState)==40 && offset(CCtrlBttnState.flags)==16 &&
      offset(CCtrlBttnState.state_texts)==24 &&
      offset(CCtrlBttnState.state_colors)==32)
    bits|=1;
  if (c->state==&state && !state.state && !state.flags && state.num_states==3 &&
      state.state_texts==labels && state.state_colors==colors &&
      c->win_task==Fs && c->flags==CTRLF_SHOW && c->type==CTRLT_GENERIC &&
      c->last==prev && Fs->last_ctrl==c &&
      c->left==4 && c->right==43 && c->top==3 && c->bottom==18)
    bits|=2;
  if (ButtonPixels(c,dc,want,"A",20,colors[0]))
    bits|=4;
  (*c->left_click)(c,9,9,TRUE);
  (*c->left_click)(c,9,9,FALSE);
  if (state.state==1 && ButtonPixels(c,dc,want,"LONG",8,colors[1]))
    bits|=8;
  (*c->left_click)(c,9,9,TRUE);
  if (state.state==2 && ButtonPixels(c,dc,want,"A",20,colors[2]))
    bits|=16;
  (*c->left_click)(c,9,9,TRUE);
  CtrlBttnDel(c);
  if (!state.state && state.num_states==3 && Fs->last_ctrl==prev)
    bits|=32;

  d=CtrlBttnNew(1,2,,,,labels,colors);
  owned=d->state;
  if (owned->flags==BTF_DONT_FREE && owned->num_states==1 &&
      d->right==16 && d->bottom==17 && BTTN_BORDER==2) {
    before=Fs->data_heap->used_u8s;
    ctrl_size=MSize2(d);
    CtrlBttnDel(d);
    if (before-Fs->data_heap->used_u8s==ctrl_size)
      bits|=64;
  } else
    CtrlBttnDel(d);
  Free(owned);

  d=CtrlBttnNew(1,2,20,12,1,labels,colors);
  before=Fs->data_heap->used_u8s;
  ctrl_size=MSize2(d)+MSize2(d->state);
  d->flags=0;
  CtrlBttnDel(d);
  if (before-Fs->data_heap->used_u8s==ctrl_size && Fs->last_ctrl==prev)
    bits|=128;
  DCDel(want);
  DCDel(dc);
  "Button controls %X\n",bits;
  "Button controls done\n";
}

ButtonControlsProbe;
