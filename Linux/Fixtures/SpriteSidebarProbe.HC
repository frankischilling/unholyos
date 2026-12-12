// Compare Terry A. Davis's SpriteSideBar.HC and SpriteEd.HC queue operations.
I64 bar_data[16][16][24],bar_times[9],*bar_sizes;
U8 bar_bytes[16][16][512];
CSprite *(*bar_unpack)(U8 *);
U8 *(*bar_pack)(CSprite *,I64 *);
CSprite *(*bar_settings)(CDC *,CSprite *,I64,I64,I64,U32 *,I64 *,I64 *,I64 *);
Bool (*bar_plot)(CSprite *,I64,I64,I64);
I64 (*bar_count)(CSprite *,Bool),(*bar_all)(CSprite *,Bool);
U0 (*bar_menu)(CDoc *,CSprite *,I64);
CSprite *(*bar_apply)(CDoc *,CSprite *,I64 *);
U0 (*bar_update)(CDoc *,CDocEntry *,CSprite *);

U8 *BarAddress(U8 *name)
{
  CHashFun *fn=HashFind(name,adam_task->hash_table,HTT_FUN);
  if (fn) return fn->exe_addr;
  return NULL;
}

I64 BarHash(U8 *p,I64 n)
{
  I64 h=0;
  while (n-->0) h=h*31+*p++;
  return h;
}

U0 BarCase(U8 *stream,I64 j,I64 i,I64 *a,U8 *out)
{
  CSprite *head=(*bar_unpack)(stream),*sp;
  CDoc *doc=DocNew;
  CDocEntry *e;
  CDC *dc=DCNew(9,7);
  I64 cur=i-1,n=0,k=0,size;
  U8 *p;
  a[0]=(*bar_plot)(head,(j<<32)+i,1-i,-5);
  for (sp=head->next;sp!=head;sp=sp->next) {
    if ((n+j)%3==0) sp->type|=SPF_SEL;
    n++;
  }
  a[1]=(*bar_count)(head,TRUE);
  a[2]=(*bar_count)(head,FALSE);
  a[3]=0x13579BDF00000000;
  sp=(*bar_settings)(dc,head,cur,7-j,j-5,&a[3],&a[4],&a[5],&a[6]);
  a[7]=sp->type;
  a[8]=dc->color;
  a[9]=dc->thick;
  if (dc->flags&DCF_SYMMETRY) a[10]=BarHash(&dc->sym,sizeof(CGrSym));
  DCDel(dc);
  (*bar_menu)(doc,head,cur);
  a[11]=doc->cur_col;
  a[12]=-1;
  for (e=doc->head.next;e!=doc;e=e->next) {
    if (e->tag) a[13]=a[13]*31+BarHash(e->tag,StrLen(e->tag));
    if (e->type_u8==DOCT_MENU_VAL) {
      if (doc->cur_entry==e) a[12]=e->left_exp;
      a[14]=a[14]*31+e->left_exp;
      a[15]=a[15]*31+Bt(&e->type,DOCEt_SEL)*2+Bt(&e->de_flags,DOCEf_SEL);
      switch (j&7) {
        case 1: e->left_exp=n-k-1; break;
        case 2: e->left_exp=(k+i)%n; break;
        case 3: e->left_exp=k>>1; break;
        case 4: if (k&1) e->left_exp=-1; break;
        case 5: if (k%3==0) e->left_exp=I64_MAX; break;
        case 6: e->left_exp=0; break;
        case 7: e->left_exp=n; break;
      }
      if (j&8) BEqu(&e->type,DOCEt_SEL,k&1);
      k++;
    }
  }
  head=(*bar_apply)(doc,head,&cur);
  DocDel(doc);
  a[16]=cur;
  a[17]=(*bar_count)(head,2);
  p=(*bar_pack)(head,&size);
  a[18]=size;
  if (size<=512) MemCpy(out,p,size);
  Free(p);
  doc=DocNew;
  e=DocSprite(doc,stream);
  (*bar_update)(doc,e,head);
  a[19]=e->bin_data->size;
  a[20]=BarHash(e->bin_data->data,a[19]);
  DocDel(doc);
  a[21]=(*bar_all)(head,i);
  a[22]=(*bar_count)(head,TRUE);
  a[23]=(*bar_count)(head,FALSE);
  QueDel(head);
  Free(head);
}

U0 BarLayout(I64 i)
{
  U8 buf[80],*p;
  I64 flags=GetRFlags,old,old_pt,old_end,n;
  CSprite *head;
  MemSet(buf,0,sizeof(buf));
  buf[0]=SPF_SEL+SPT_COLOR;
  buf[1]=RED;
  buf[i+2]=SPT_TRANSFORM_ON;
  CLI
  old=bar_sizes[SPT_COLOR];
  old_end=bar_sizes[SPT_END];
  old_pt=bar_sizes[SPT_PT];
  bar_sizes[SPT_COLOR]=i+2;
  bar_sizes[SPT_END]=i+1;
  bar_sizes[SPT_PT]=i+9;
  head=(*bar_unpack)(buf);
  (*bar_plot)(head,2-i,i+1,0);
  p=(*bar_pack)(head,&n);
  bar_sizes[SPT_COLOR]=old;
  bar_sizes[SPT_END]=old_end;
  bar_sizes[SPT_PT]=old_pt;
  SetRFlags(flags);
  bar_data[15][i][0]=n;
  if (n<=64) MemCpy(bar_bytes[15][i]+448,p,n-i);
  Free(p);
  QueDel(head);
  Free(head);
}

U0 BarTime()
{
  I64 i,j,cur;
  CDoc *doc;
  CDocEntry *e;
  CSprite *head;
  U8 *stream=CAlloc(1024*9+1);
  F64 t;
  for (i=0;i<1024;i++) stream[9*i]=SPT_PT;
  for (j=0;j<3;j++) {
    cur=1000;
    head=(*bar_unpack)(stream);
    doc=DocNew;
    t=tS;
    (*bar_menu)(doc,head,cur);
    bar_times[j]=ToI64((tS-t)*1000000);
    t=tS;
    head=(*bar_apply)(doc,head,&cur);
    bar_times[3+j]=ToI64((tS-t)*1000000);
    for (e=doc->head.next;e!=doc;e=e->next)
      if (e->type_u8==DOCT_MENU_VAL) e->left_exp=1023-e->left_exp;
    t=tS;
    head=(*bar_apply)(doc,head,&cur);
    bar_times[6+j]=ToI64((tS-t)*1000000);
    DocDel(doc);
    QueDel(head);
    Free(head);
  }
  Free(stream);
}

U0 BarRun()
{
  CHashGlblVar *sizes=HashFind("sprite_elem_base_sizes",adam_task->hash_table,HTT_GLBL_VAR);
  I64 i,j;
  CDoc *doc=DocNew;
  U8 *p;
  bar_sizes=sizes->data_addr;
  bar_unpack=BarAddress("Sprite2SpriteQue");
  bar_pack=BarAddress("SpriteQue2Sprite");
  bar_settings=BarAddress("SpriteSetSettings");
  bar_plot=BarAddress("SpritePolyPtPlot");
  bar_count=BarAddress("SpriteQueSelCnt");
  bar_all=BarAddress("SpriteQueSelAll");
  bar_menu=BarAddress("SpriteSideBarPickNew");
  bar_apply=BarAddress("SpriteSideBar2SpriteQue");
  bar_update=BarAddress("SpriteEdUpdate");
  MemSet(bar_data,0,sizeof(bar_data));
  MemSet(bar_bytes,0,sizeof(bar_bytes));
  DocPrint(doc,"Color{RED}; Thick{4}; Shift{(11,-5)}; Color{BROWN/LTBLUE};\n"
    "PlanarSymmetry{(0,2),(6,7)}; Pt{(0,0)}; Shift{(-8,12)};\n"
    "Line{(1,2),(3,4)}; PlanarSymmetry{(1,1),(1,1)};\n"
    "Text{(2,3),\"quoted \\\"text\\\"\"}; PolyLine{(1,2),(3,4),(5,6)};");
  p=Code2Sprite(doc);
  DocDel(doc);
  if (!p) return;
  for (i=0;i<16;i++) {
    for (j=0;j<16;j++) BarCase(p,j,i,bar_data[j][i],bar_bytes[j][i]);
    BarLayout(i);
  }
  Free(p);
  BarTime;
  "BARDATA %X %X %X\n",bar_data,bar_bytes,bar_times;
}

U0 BarRock(U8 *path)
{
  CHashGlblVar *var;
  U8 **imgs,*src;
  I64 i;
  src=FileRead(path);
  if (!ExeFile2(path,CCF_JUST_LOAD)) return;
  var=HashFind("imgs",Fs->hash_table,HTT_GLBL_VAR);
  if (!var) return;
  imgs=var->data_addr;
  MemSet(bar_data,0,sizeof(bar_data));
  MemSet(bar_bytes,0,sizeof(bar_bytes));
  for (i=0;i<4;i++) BarCase(imgs[i],i,i,bar_data[0][i],bar_bytes[0][i]);
  "BARROCK %X %X %X\n",bar_data,bar_bytes,src;
}
