// Exercise Terry A. Davis's SpriteEd.HC with SpriteNativeProbe.HC records.
class CtrlNode
{
  CtrlNode *next,*last;
  CSprite *g;
  I32 type,num,flags,xx,yy,zz;
  I32 *x,*y,*z,*w,*h;
};

CtrlNode *(*ctrl_new)(I64,CSprite *);
U0 (*ctrl_queue)(U8 *,I64,I64,CtrlNode *);
U0 (*ctrl_move)(CtrlNode *,I64,I64);
U0 (*ctrl_draw)(CDC *,CtrlNode *);
Bool (*ctrl_input)(U8 *,I64,I64,I64 *,I64);
U0 (*ctrl_init)();
U8 ctrl_data[33][16][5120],ctrl_pixels[2][64*48];
I64 ctrl_times[9];

U8 *CtrlAddress(U8 *name)
{
  CHashFun *fn=HashFind(name,adam_task->hash_table,HTT_FUN);
  if (fn) return fn->exe_addr;
  return NULL;
}

U0 CtrlCase(U8 *b,I64 n,I64 i,U8 *out)
{
  I32 *p=out;
  CtrlNode head,*pt,*last=&head;
  I64 k=0;
  if (n>1280) throw('CtrlSize');
  (*ctrl_queue)(b,I64_MAX-i*13,I64_MIN+i*11,&head);
  for (pt=head.next;pt!=&head;pt=pt->next) {
    if (pt->last!=last || ++k>64) throw('CtrlLink');
    *p++=MSize(pt);
    *p++=pt->g(U8 *)+offset(CSprite.start)-b;
    *p++=pt->g->type;
    *p++=pt->type; *p++=pt->num; *p++=pt->flags;
    *p++=pt->xx; *p++=pt->yy; *p++=pt->zz;
    *p++=pt->x(U8 *)-b;
    *p++=pt->y(U8 *)-b;
    if (pt->z) *p++=pt->z(U8 *)-b; else *p++=-1;
    if (pt->w) *p++=pt->w(U8 *)-b; else *p++=-1;
    if (pt->h) *p++=pt->h(U8 *)-b; else *p++=-1;
    last=pt;
  }
  if (head.last!=last) throw('CtrlLast');
  *p++=k;
  (*ctrl_move)(&head,i-8,5-i);
  *p++=DrawHash(b,n);
  for (pt=head.next;pt!=&head;pt=pt->next)
    pt->flags=(pt->num+i+k++ >> 1)&1;
  (*ctrl_move)(&head,0x80000000+i,-0x80000002-i);
  MemCpy(out+3840,b,n);
  QueDel(&head);
}

U0 CtrlProbe(I64 type,I64 i)
{
  I64 n=0,k,flags;
  U8 b[2048];
  MemSet(b,0,sizeof(b));
  switch (type) {
    case 0: break;
    case 30:
      for (k=1;k<30;k++) n+=DrawPack(b+n,k,(i+k)&15);
      break;
    case 31:
      flags=GetRFlags;
      CLI
      draw_sizes[SPT_PT]+=i;
      n=DrawPack(b,SPT_PT,i);
      n+=DrawPack(b+n,SPT_SHIFT,i);
      n+=DrawPack(b+n,SPT_LINE,i);
      CtrlCase(b,n+1,i,ctrl_data[type][i]);
      draw_sizes[SPT_PT]-=i;
      SetRFlags(flags);
      return;
    default: n=DrawPack(b,type,i);
  }
  CtrlCase(b,n+1,i,ctrl_data[type][i]);
}

U0 CtrlBlink()
{
  CDC *dc=DCNew(64,48);
  CtrlNode head;
  U8 b[128];
  I64 i,j,n=DrawPack(b,SPT_LINE,1),seen=0;
  DrawPack(b+n,SPT_ELLIPSE,4);
  (*ctrl_queue)(b,24,22,&head);
  for (i=0;i<120 && seen!=3;i++) {
    (*ctrl_draw)(dc,&head);
    for (j=0;j<64*48 && dc->body[j]==TRANSPARENT;j++);
    n=j<64*48;
    seen|=1<<n;
    MemCpy(ctrl_pixels[n],dc->body,64*48);
  }
  QueDel(&head);
  DCDel(dc);
  if (seen!=3) throw('CtrlDraw');
}

U0 CtrlKeys(I64 i)
{
  I64 mode=2+i%6,cur=-11,n;
  U8 *b=ctrl_data[32][i]+32;
  I64 *a=ctrl_data[32][i];
  if (i<12) {
    n=DrawPack(b,SPT_LINE,0);
    n+=DrawPack(b+n,SPT_SHIFT,3);
    DrawPack(b+n,SPT_ELLIPSE,2);
    if (i>=6) {
      if (mode&1) PostMsg(Fs,MSG_KEY_DOWN,'P',0);
      else PostMsg(Fs,MSG_KEY_DOWN,'r',0);
      mode^=1;
    }
    if (mode&1) {
      PostMsg(Fs,MSG_MS_L_DOWN,48,46);
      PostMsg(Fs,MSG_MS_MOVE,21,20);
      PostMsg(Fs,MSG_MS_L_UP,17,16);
    }
    if (!(mode&1) || mode==7)
      PostMsg(Fs,MSG_MS_L_DOWN,24,24);
    if (mode>=6) {
      PostMsg(Fs,MSG_MS_MOVE,31,27);
      PostMsg(Fs,MSG_MS_L_UP,29,36);
    }
    if (i<6)
      PostMsg(Fs,MSG_MS_R_UP,0,0);
    else {
      if (i&2) PostMsg(Fs,MSG_KEY_DOWN,CH_SHIFT_ESC,0);
      else PostMsg(Fs,MSG_KEY_DOWN,CH_ESC,0);
      PostMsg(Fs,MSG_KEY_UP,0,0);
    }
  }
  if (i<12) mode=2+i%6; else mode=i;
  a[0]=(*ctrl_input)(b,24,24,&cur,mode);
  a[1]=cur;
}

U0 CtrlTime()
{
  CtrlNode head;
  I64 i,j,k;
  U8 *b=CAlloc(9*4096+1);
  F64 t;
  for (i=0;i<4096;i++) b[i*9]=SPT_PT|SPF_SEL;
  for (j=0;j<3;j++) {
    t=tS;
    (*ctrl_queue)(b,13,15,&head);
    ctrl_times[j]=ToI64((tS-t)*1000000);
    t=tS;
    for (k=0;k<32;k++) (*ctrl_move)(&head,11,-21);
    ctrl_times[j+3]=ToI64((tS-t)*1000000);
    t=tS;
    QueDel(&head);
    ctrl_times[j+6]=ToI64((tS-t)*1000000);
  }
  if (b[1]!=(255 & (96*11))) throw('CtrlTime');
  Free(b);
}

Bool CtrlMarker(CSprite *g,U8 *base)
{
  I64 noreg diff;
  try {
    diff=&g->start-base;
    if (diff) throw('CtrlDiff');
  } catch {
    Fs->catch_except=TRUE;
    return Fs->except_ch=='DivZero';
  }
  return FALSE;
}

U0 CtrlPaths()
{
  static I64 lengths[24]={0,1,2,3,4,5,6,7,8,9,340,341,342,343,681,682,683,684,
                          1364,1365,1366,2729,2730,2731};
  I64 i,n,bytes,r[16];
  U8 b[1056],*p;
  CSprite *g=b-offset(CSprite.start);
  Mat4x4IdentEqu(r);
  for (i=0;i<24;i++) {
    MemSet(b,0,sizeof(b));
    g->type=SPT_POLYPT|SPF_SEL;
    g->npu.num=n=lengths[i];
    bytes=(n*3+7)>>3;
    MemSet(&g->npu.u,255,bytes);
    if ((n*3)&7) g->npu.u[bytes-1]=(1<<((n*3)&7))-1;
    p=SpriteTransform(b,r);
    if (SpriteSize(b)!=SpriteSize(p) || MemCmp(b,p,SpriteSize(b)))
      throw('CtrlPath');
    Free(p);
  }
}

U0 CtrlRun()
{
  CHashGlblVar *sizes=HashFind("sprite_elem_base_sizes",adam_task->hash_table,HTT_GLBL_VAR);
  CHashDefineStr *old=HashFind("ST_SPRITE_ED_MENU",Fs->hash_table,HTT_DEFINE_STR),*fresh;
  I64 i,j;
  CSprite g;
  CtrlNode *pt;
  ctrl_new=CtrlAddress("EdSpriteNew");
  ctrl_queue=CtrlAddress("SpritePtQueNew");
  ctrl_draw=CtrlAddress("SpriteCtrlPtsDraw");
  ctrl_move=CtrlAddress("SpriteCtrlPtsMove");
  ctrl_input=CtrlAddress("SpriteSelUnselShiftPts");
  ctrl_init=CtrlAddress("GrInit3");
  draw_sizes=sizes->data_addr;
  (*ctrl_init)();
  fresh=HashFind("ST_SPRITE_ED_MENU",Fs->hash_table,HTT_DEFINE_STR);
  if (!fresh || fresh==old || fresh->cnt!=15) throw('CtrlMenu');
  for (i=0;i<15;i++)
    if (fresh->sub_idx[i]!=old->sub_idx[i]) throw('CtrlIdx');
  g.type=SPT_PT|SPF_SEL;
  if (!CtrlMarker(&g,&g.type)) throw('CtrlMark');
  pt=(*ctrl_new)(0x100000003,&g);
  if (pt->g!=&g || pt->flags!=1 || pt->type!=3 || pt->w) throw('CtrlNew');
  Free(pt);
  MemSet(ctrl_data,0,sizeof(ctrl_data));
  for (j=0;j<32;j++)
    for (i=0;i<16;i++) CtrlProbe(j,i);
  CtrlBlink;
  for (i=0;i<16;i++) CtrlKeys(i);
  CtrlPaths;
  CtrlTime;
  "CTRLDATA %X %X %X\n",ctrl_data,ctrl_pixels,ctrl_times;
}

U0 CtrlRock(U8 *path)
{
  CHashGlblVar *var;
  U8 **imgs,*src=FileRead(path),*b;
  I64 i,n;
  if (!ExeFile2(path,CCF_JUST_LOAD)) return;
  var=HashFind("imgs",Fs->hash_table,HTT_GLBL_VAR);
  if (!var) return;
  imgs=var->data_addr;
  MemSet(ctrl_data,0,sizeof(ctrl_data));
  for (i=0;i<4;i++) {
    n=SpriteSize(imgs[i]);
    b=MAlloc(n);
    MemCpy(b,imgs[i],n);
    CtrlCase(b,n,i,ctrl_data[0][i]);
    Free(b);
  }
  "CTRLROCK %X %X %X\n",ctrl_data,src,ctrl_times;
}
