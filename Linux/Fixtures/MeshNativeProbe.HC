// Exercise Terry A. Davis's Adam/Gr/SpriteMesh.HC on caller-owned frames.
I64 model_data[16][16][16],model_times[9];
U8 model_pixels[8][96][128];

I64 ModelHash(U8 *data,I64 size)
{
  I64 h=0;
  while (size-->0) h=h*31+*data++;
  return h;
}

U0 ModelDraw(CMeshFrame *e,I64 i,I64 *a)
{
  CDC *dc=DCNew(128,96);
  CMeshEdVertex *v;
  I64 x,y,z;
  dc->x=64; dc->y=48; dc->z=GR_Z_ALL;
  dc->ls.x=11000; dc->ls.y=4000; dc->ls.z=61000;
  Mat4x4RotX(dc->r,i*0.125);
  Mat4x4RotZ(dc->r,-i*0.25);
  dc->flags|=DCF_TRANSFORMATION;
  DCDepthBufAlloc(dc);
  MemSet(dc->body,BLACK,128*96);
  v=e->vertex_head.next;
  while (v!=&e->vertex_head) {
    x=v->p.x; y=v->p.y; z=v->p.z;
    (*dc->transform)(dc,&x,&y,&z);
    v->pt.x=x; v->pt.y=y; v->pt.z=z;
    v=v->next;
  }
  e->dc=dc;
  e->depth_buf=dc->depth_buf;
  e->mp_not_done_flags=0x55;
  e->grid_on=i&1;
  Seed(732+i);
  MPDrawIt(e);
  a[12]=e->mp_not_done_flags;
  a[13]=ModelHash(dc->depth_buf,128*96*4);
  MemCpy(model_pixels[i],dc->body,128*96);
  DCDel(dc);
}

U0 ModelCase(I64 j,I64 i)
{
  CMeshFrame e,f;
  CMeshEdVertex *v,*w;
  CMeshEdTri *t;
  I64 *a=model_data[j][i],k,n=4+(i&3),size,flags=0,x,y,z;
  I32 *p,*q;
  MeshInit(&e,i&1);
  e.chain_pred=&e.vertex_head;
  e.closed=i&1;
  e.thickness=2*i-9;
  e.cur_color=RED+(i&3);
  for (k=0;k<n;k++) {
    v=MeshVertexNew(&e,((k*31+i)%67)-33,((k*47-i)%59)-29,k*3-5);
    MemCpy(&v->pt,&v->p,sizeof(CD3I32));
    v->num=k;
  }
  if (j==1) MeshFence(&e);
  else if (j==2) MeshPrism(&e);
  else MeshPolygon(&e,e.vertex_head.next,e.vertex_head.last,i&1);
  a[0]=MeshSize(&e);
  a[1]=e.vertex_cnt;
  a[2]=e.tri_cnt;
  v=MeshVertexFindNum(&e,i%n);
  a[3]=v->p.x;
  e.ms_z=i-7;
  w=MeshVertexFindScrPt(&e,i*3-25,i*4-35);
  a[4]=w->num;
  if (j==2 && i<8) ModelDraw(&e,i,a);
  MeshVertexSelAll(&e,i&1);
  MeshTriSelAll(&e,i&1);
  MeshVertexSelRect(&e,i%3,25,-15,-24,16);
  MeshTriSelRect(&e,i%3,-18,29,24,-21);
  a[5]=MeshSelCnt(&e);
  switch (j) {
    case 0:
      MeshVertexIgnoreSet(&e,TRUE);
      w=MeshVertexFindScrPt(&e,0,0);
      a[12]=-1;
      if (w) a[12]=w->num;
      break;
    case 1:
    case 2:
    case 3:
      MeshP0Capture(&e);
      MeshP0Offset(&e,13-i,-4,i*7);
      break;
    case 4:
      MeshVertexSelAll(&e,FALSE);
      MeshTriSelAll(&e,FALSE);
    case 5:
      MeshSwapAxes(&e,4*(i%3),4*((i+1)%3));
      MeshInvertAxis(&e,4*((i+2)%3));
      break;
    case 6:
      e.cur_color=ROPF_DITHER+BLUE<<16+RED;
      MeshColorTris(&e);
      MeshRevTris(&e);
      break;
    case 7:
      e.cur_vertex=e.chain_pred=v;
      e.cur_tri=e.tri_head.next;
      MeshVertexDel(&e,v);
      a[12]=!e.cur_vertex && !e.chain_pred;
      a[13]=!!e.cur_tri;
      break;
    case 8:
    case 9:
      if (i&1) {
        MeshTriSelAll(&e,TRUE);
        MeshVertexSelAll(&e,TRUE);
      }
      if (j==8) MeshClipCopy(&e);
      else MeshClipCut(&e);
      a[12]=MeshSelCnt(&e);
      MeshClipPaste(&e);
      a[13]=MeshSelCnt(&e);
      MeshClipRst;
      break;
    case 10:
      MeshClipDel(&e);
      break;
    case 11:
      t=e.tri_head.next;
      MeshTriDel(&e,t);
      break;
    case 12...15:
      e.cx=ms.pos.x-Fs->pix_left-Fs->scroll_x-(i*11-92);
      e.cy=ms.pos.y-Fs->pix_top-Fs->scroll_y-(43-i*5);
      e.cur_snap=1+i%7;
      e.w2s=Mat4x4IdentNew;
      e.s2w=Mat4x4IdentNew;
      Mat4x4RotZ(e.w2s,i*0.152);
      Mat4x4RotX(e.w2s,(j-12)*0.447);
      Mat4x4RotX(e.s2w,-(j-12)*0.447);
      Mat4x4RotZ(e.s2w,-i*0.152);
      MeshCursorW(&e,Fs,&x,&y,&z);
      a[12]=x; a[13]=y; a[14]=z;
      break;
  }
  v=e.vertex_head.next;
  while (v!=&e.vertex_head) {
    flags=31*flags+v->flags;
    v=v->next;
  }
  t=e.tri_head.next;
  while (t!=&e.tri_head) {
    flags=31*flags+t->flags;
    t=t->next;
  }
  a[6]=flags;
  a[7]=MeshSelCnt(&e);
  p=MeshSave(&e,&size);
  a[8]=size;
  a[9]=ModelHash(p,size);
  a[10]=e.vertex_cnt;
  a[11]=e.tri_cnt;
  MeshInit(&f,FALSE);
  MeshLoad(&f,p);
  q=MeshSave(&f,&size);
  a[15]=ModelHash(q,size);
  Free(q);
  Free(p);
  MeshCleanUp(&f);
  MeshCleanUp(&e);
}

U0 ModelTime()
{
  I32 *p=CAlloc(8+1024*12+2048*16),*q=p+2;
  I64 i,j,x,y,z,size;
  CMeshFrame e;
  F64 t;
  p[0]=1024; p[1]=2048;
  for (i=0;i<1024;i++) {
    *q++=i; *q++=i*3; *q++=i*5;
  }
  for (i=0;i<2048;i++) {
    *q++=RED; *q++=i&1023; *q++=(i+1)&1023; *q++=(i+17)&1023;
  }
  for (j=0;j<3;j++) {
    MeshInit(&e,TRUE);
    t=tS;
    MeshLoad(&e,p);
    model_times[j]=ToI64((tS-t)*1000000);
    t=tS;
    for (i=0;i<8;i++) {
      q=MeshSave(&e,&size);
      if (size!=45064 || MemCmp(p,q,size)) throw('MeshSave');
      Free(q);
    }
    model_times[j+3]=ToI64((tS-t)*1000000);
    e.w2s=Mat4x4IdentNew;
    e.s2w=Mat4x4IdentNew;
    Mat4x4RotX(e.w2s,0.57);
    Mat4x4RotX(e.s2w,-0.57);
    t=tS;
    for (i=0;i<128;i++) {
      e.ms_z=i-64;
      MeshCursorW(&e,Fs,&x,&y,&z);
    }
    model_times[j+6]=ToI64((tS-t)*1000000);
    MeshCleanUp(&e);
  }
  Free(p);
}

U0 MeshRun()
{
  I64 j,i;
  MemSet(model_data,0,sizeof(model_data));
  for (j=0;j<16;j++)
    for (i=0;i<16;i++)
      ModelCase(j,i);
  ModelTime;
  "MESHDATA %X %X %X\n",model_data,model_pixels,model_times;
}

I64 model_view[16][12];

U0 ModelView()
{
  U8 *mem=MAlloc(sizeof(CMeshFrame)+8);
  CMeshFrame *e=mem;
  I64 *guard=mem+sizeof(CMeshFrame),*p,*q,*r,*a,i;
  CCtrl *c;
  CViewAngles *s;
  CHashFun *fn;
  U0 (*draw)(CTask *,CDC *);
  CDC *dc;
  CMeshEdVertex *v;
  I64 sx=Fs->scroll_x,sy=Fs->scroll_y;
  F64 scale;
  SettingsPush;
  c=ViewAnglesNew;
  s=c->state;
  *guard=12345;
  MeshInit(e,TRUE);
  for (i=0;i<16;i++) {
    a=model_view[i];
    s->ax=0.125*i;
    s->ay=0.046875*i;
    s->az=-0.375*i;
    e->flip_y=i&1;
    e->view_scale=0.5+i*0.125;
    e->cur_snap=i%6+1;
    p=MeshW2S(e,Fs);
    q=MeshS2W(e,Fs);
    r=MeshSetW2S(e,Fs);
    a[0]=ModelHash(p,128);
    a[1]=ModelHash(q,128);
    a[2]=!MemCmp(p,r,128) && !MemCmp(q,e->s2w,128) && r!=e->w2s;
    Free(p); Free(q); Free(r);
    Fs->horz_scroll.pos=23-i*3;
    Fs->vert_scroll.pos=-31+i*5;
    Fs->scroll_x=ms.pos.x-Fs->pix_left-Fs->pix_width/2-(i*13-91);
    Fs->scroll_y=ms.pos.y-Fs->pix_top-Fs->pix_height/2-(i*7-57);
    scale=1.5;
    if (i&2) scale=1.0/1.5;
    MeshScaleZoom(e,scale);
    a[3]=Fs->horz_scroll.pos;
    a[4]=Fs->vert_scroll.pos;
    a[5]=e->view_scale(U64);
    a[6]=e->cx; a[7]=e->cy;
    a[8]=ms_grid.x; a[9]=ms_grid.y; a[10]=ms_grid.z;
    a[11]=*guard;
  }
  Fs->horz_scroll.pos=Fs->vert_scroll.pos=0;
  Fs->scroll_x=sx; Fs->scroll_y=sy;
  GridInit;
  v=MeshVertexNew(e,15,20,35);
  e->ms_z=25;
  dc=DCNew(640,480);
  // Adam/DolDoc/DocGr.HC also defines DrawIt.
  i=1;
  while (fn=HashFind("DrawIt",adam_task->hash_table,HTT_FUN,i++))
    if (fn->src_link && StrMatch("SpriteMesh.HC",fn->src_link)) break;
  if (!fn) throw('NoDraw');
  draw=fn->exe_addr;
  FramePtrAdd("CMeshFrame",e);
  (*draw)(Fs,dc);
  FramePtrDel("CMeshFrame");
  if (*guard!=12345 || e->mp_not_done_flags || e->dc!=dc || !v->pt.z)
    throw('DrawIt');
  DCDel(dc);
  MeshCleanUp(e);
  Free(mem);
  ViewAnglesDel;
  SettingsPop;
  "MODELVIEW %X %X %X\n",model_view,model_view,model_view;
}

// Read the meshes from Terry A. Davis's doing.HC and internal.HC.
U8 model_saved[8192],*model_frames;
I64 model_counts[6];
F64 model_beats[4]={0,15.875,16,24.5};

I64 ModelEdit(I32 *src,I64 len)
{
  CMeshFrame e;
  I64 size;
  I32 *out;
  MeshInit(&e,FALSE);
  MeshLoad(&e,src);
  out=MeshSave(&e,&size);
  if (MemCmp(src,out,size)) throw('Save');
  Free(out);
  MeshSwapAxes(&e,0,8);
  MeshInvertAxis(&e,4);
  MeshRevTris(&e);
  out=MeshSave(&e,&size);
  if (len+size>sizeof(model_saved)) throw('Size');
  MemCpy(model_saved+len,out,size);
  Free(out);
  MeshCleanUp(&e);
  return size;
}

U0 ModelHymn(U8 *path,I64 n)
{
  CDoc *doc=DocRead(path,DOCF_NO_CURSOR);
  CDocBin *bin=doc->bin_head.next;
  CSprite *g;
  I32 *src;
  I64 i,len=0,cnt=0,area=640*480;
  CHashFun *fn;
  CHashGlblVar *var;
  U0 (*draw)(CTask *,CDC *);
  F64 start,*base;
  CDC *dc;
  if (bin==&doc->bin_head) throw('NoSprite');
  for (g=bin->data-offset(CSprite.start);g->type&SPG_TYPE_MASK;
        g(U8 *)+=SpriteElemSize(g)) {
    if (g->type&SPG_TYPE_MASK==SPT_MESH)
      src=&g->mu.vertex_cnt;
    else if (g->type&SPG_TYPE_MASK==SPT_SHIFTABLE_MESH)
      src=&g->pmu.vertex_cnt;
    else
      src=NULL;
    if (src) {
      len+=ModelEdit(src,len);
      cnt++;
    }
  }
  DocDel(doc);
  model_counts[0]=cnt;
  model_counts[1]=len;
  MusicSettingsRst;
  music.tempo=0.0;
  if (!ExeFile2(path,CCF_JUST_LOAD)) return;
  fn=HashFind("DrawIt",Fs->hash_table,HTT_FUN);
  var=HashFind("t0",Fs->hash_table,HTT_GLBL_VAR);
  if (!fn || !var) return;
  draw=fn->exe_addr;
  base=var->data_addr;
  *base=0.0;
  model_frames=MAlloc(4*5*area);
  for (i=0;i<4;i++) {
    dc=DCNew(640,480);
    MemSet(dc->body,LTCYAN,area);
    Seed(1234567+i);
    music.last_Beat=model_beats[i];
    start=tS;
    (*draw)(Fs,dc);
    model_counts[2+i]=ToI64((tS-start)*1000000);
    MemCpy(model_frames+5*i*area,dc->body,area);
    MemCpy(model_frames+(5*i+1)*area,dc->depth_buf,4*area);
    DCDel(dc);
  }
  MusicSettingsRst;
  "MODELSONG%d %X %X %X\n",n,model_counts,model_saved,model_frames;
}
