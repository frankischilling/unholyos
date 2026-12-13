// Replay mouse messages through Terry A. Davis's Adam/Gr/SpriteMain.HC.
U8 sm_records[64][16384],sm_pixels[64][64*48];
I64 sm_times[5];
CSprite *(*sm_shape)(CDC *,I64,I64,I64,I64,I64);
CSprite *(*sm_axis)(CDC *,I64,I64,I64,I64);
CSprite *(*sm_poly)(CDC *,I64,I64,I64,I64,I64,I64);
CSprite *(*sm_path)(I64,CDC *,I64,I64,I64,I64,I64);
U0 (*sm_title)(I64);
U0 (*sm_screen)(CDC *,I64,I64);
I64 (*sm_size)(CSprite *);
CSprite *(*sm_unpack)(U8 *);
I64 (*sm_bitmap)(I64,CDoc *,CDocEntry *,CSprite *,CDC *,I64,I64,I64,I64,
                 I64,Bool,I64,I64,I64,I64,I64 *);
U0 (*sm_text)(I64,CDoc *,CDocEntry *,CSprite *,CDC *,I64,I64,I64,I64,I64,
              I64 *,I64);

U8 *SmAddress(U8 *name)
{
  CHashFun *f=HashFind(name,adam_task->hash_table,HTT_FUN);
  if (!f) throw('SmFunc');
  return f->exe_addr;
}

U0 SmSave(I64 i,CDC *dc,CSprite *g)
{
  I64 *v=sm_records[i],n;
  v[0]=dc->color;
  v[1]=dc->thick;
  v[2]=dc->flags&DCF_SYMMETRY;
  if (g) {
    v[3]=MSize(g);
    v[4]=n=(*sm_size)(g);
    if (n<=0 || n>16384-40 || g->next || g->last) throw('SmRecord');
    MemCpy(v+5,&g->start,n);
    Free(g);
  }
  MemCpy(sm_pixels[i],dc->body,64*48);
}

U0 SmShape(I64 i,CDC *dc)
{
  I64 k=i/4,x=27,y=-19,a=8,b=7,c=0x00000F04;
  CSprite *g;
  if (i&1) {a=42; b=30;}
  if (i&2) {a=20; b=2; dc->thick=2;}
  PostMsg(Fs,MSG_MS_MOVE,21,12);
  PostMsg(Fs,MSG_MS_L_UP,33,23);
  if (k>=5) {
    PostMsg(Fs,MSG_MS_MOVE,10,10);
    PostMsg(Fs,MSG_MS_L_UP,12+i%4,29);
  }
  switch (k) {
    case 0: sm_shape=SmAddress("SMLine"); break;
    case 1: sm_shape=SmAddress("SMArrow"); break;
    case 2: sm_shape=SmAddress("SMRect"); break;
    case 3: sm_shape=SmAddress("SMCircle"); break;
    case 4:
      if (i&1) dc->flags|=DCF_SYMMETRY;
      g=(*sm_axis)(dc,x,y,a,b);
      break;
    case 5: sm_shape=SmAddress("SMEllipse"); break;
    case 6: g=(*sm_poly)(dc,x,y,a,b,3+i%4,c); break;
  }
  if (k!=4 && k!=6)
    g=(*sm_shape)(dc,x,y,a,b,c);
  SmSave(i,dc,g);
}

U0 SmLinePath(I64 i,CDC *dc)
{
  static I64 types[5]={SPT_POLYLINE,SPT_BSPLINE2,SPT_BSPLINE2_CLOSED,
                        SPT_BSPLINE3,SPT_BSPLINE3_CLOSED};
  I64 t=types[(i-28)/4],j,n=i%4;
  if (n==3) n=19;
  for (j=0;j<n;j++) {
    PostMsg(Fs,MSG_MS_MOVE,22,12);
    PostMsg(Fs,MSG_MS_L_UP,5+j*3,7+j*13%32);
  }
  PostMsg(Fs,MSG_MS_R_UP,11,29);
  SmSave(i,dc,(*sm_path)(t,dc,-16,9,4,4,0xB02));
}

U0 SmFreehand(I64 i,CDC *dc)
{
  static I64 steps[16]={0,1,2,3,4,5,6,7,8,340,341,342,683,1366,2731,32768};
  I64 n=steps[i-48],j,x=17;
  CSprite *g;
  F64 t;
  if (i==62) x=I64_MAX;
  if (i==63) {
    for (j=0;j<5;j++) {
      PostMsg(Fs,MSG_MS_L_UP,4+n,21);
      t=tS;
      g=(*sm_shape)(dc,x,8,4,5,BLUE);
      sm_times[j]=ToI64((tS-t)*1000000);
      if (j<4) Free(g);
    }
  } else {
    PostMsg(Fs,MSG_MS_MOVE,4,5);
    if (i>=56) {
      PostMsg(Fs,MSG_MS_MOVE,1,25);
      PostMsg(Fs,MSG_MS_MOVE,27,8);
      PostMsg(Fs,MSG_MS_MOVE,4,5);
    }
    PostMsg(Fs,MSG_MS_L_UP,4+n,5+n/2);
    g=(*sm_shape)(dc,x,8,4,5,BLUE);
  }
  SmSave(i,dc,g);
}

U0 SmRun()
{
  CDC *dc=DCNew(64,48);
  CHashGlblVar *v=HashFind("sprite_elem_base_sizes",adam_task->hash_table,HTT_GLBL_VAR);
  I64 *sizes=v->data_addr,old=sizes[SPT_LINE],i;
  sm_axis=SmAddress("SMPlanarSymmetry");
  sm_path=SmAddress("SMPolyLineFamily");
  sm_poly=SmAddress("SMPolygon");
  sm_title=SmAddress("SMTaskTitleSet");
  sm_screen=SmAddress("SpriteScrnInit");
  sm_size=SmAddress("SpriteElemSize");
  dc->thick=3;
  dc->color=BLUE;
  DCFill(dc,RED);
  (*sm_screen)(dc,0,0);
  if (GrPeek(dc,3,3)!=TRANSPARENT || dc->thick!=3 || dc->color!=BLUE)
    throw('SmScreen');
  SettingsPush;
  (*sm_title)(-3);
  if (StrCmp(Fs->task_title,"Insert Scrn BitMap")) throw('SmTitle');
  (*sm_title)(-4);
  if (StrCmp(Fs->task_title,"Insert Transparent Scrn BitMap")) throw('SmTitle');
  (*sm_title)(SPT_LINE);
  if (StrCmp(Fs->task_title,DefineSub(SPT_LINE,"ST_SPRITE_ELEM_TYPES")))
    throw('SmTitle');
  SettingsPop;
  MemSet(sm_records,0,sizeof(sm_records));
  for (i=0;i<64;i++) {
    DCRst(dc);
    DCFill(dc);
    if (i==3) sizes[SPT_LINE]=old+32;
    if (i<28) SmShape(i,dc);
    else if (i<48) SmLinePath(i,dc);
    else {
      sm_shape=SmAddress("SMPolyPoint");
      SmFreehand(i,dc);
    }
    if (i==3) sizes[SPT_LINE]=old;
  }
  DCDel(dc);
  "SMDATA %X %X %X\n",sm_records,sm_pixels,sm_times;
}

U0 SmMenu(I64 mode)
{
  CDC *dc=DCAlias;
  CDoc *doc=DocNew,*shape=DocNew;
  CDocEntry *e;
  CSprite *head,*g;
  I64 cur=3,flags,r;
  U8 *data;
  sm_unpack=SmAddress("Sprite2SpriteQue");
  sm_bitmap=SmAddress("SMBitMap");
  sm_text=SmAddress("SMTextFamily");
  DocPrint(shape,"Color{RED}; Shift{(4,3)}; Pt{(10,12)};");
  data=Code2Sprite(shape);
  DocDel(shape);
  head=(*sm_unpack)(data);
  e=DocSprite(doc,data,"$$SP,\"<SM>\",BI=%d$$");
  Free(data);
  flags=e->de_flags;
  if (mode<2) {
    if (mode) PostMsg(Fs,MSG_MS_L_UP,52,63);
    r=(*sm_bitmap)(SPT_BITMAP,doc,e,head,dc,40,50,56,68,WHITE,mode,
                   52,63,56,68,&cur);
    g=head->next;
    "SMIMAGE %d %d %d %d %d %d %d %d\n",mode,r,cur,g->pwhu.x1,g->pwhu.y1,
      g->pwhu.width,g->pwhu.height,g->pwhu.u[18];
    if (g->type!=SPT_BITMAP || g->next!=head || e->bin_data->size!=66 ||
        MemCmp(e->bin_data->data,&g->start,65)) throw('SmImage');
  } else {
    cur=1;
    e->de_flags|=DOCEF_DONT_DRAW;
    (*sm_text)(SPT_TEXT,doc,e,head,dc,40,50,0,0,RED,&cur,flags);
    g=head->next->next;
    if (cur!=2 || g->type!=SPT_TEXT || StrCmp(g->ps.st,"a%b") ||
        g->next->type!=SPT_SHIFT || MemCmp(e->bin_data->data+2,&g->start,13))
      throw('SmText');
  }
  if (e->de_flags!=flags) throw('SmFlags');
  QueDel(head);
  Free(head);
  DocDel(doc);
  DCDel(dc);
  "SMMENU %d OK\n",mode;
}
