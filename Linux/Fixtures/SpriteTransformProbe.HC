// Exercise Terry A. Davis's SpriteEd.HC using SpriteNativeProbe.HC records.
I64 xf_data[35][16][12],xf_times[9];
U8 xf_bytes[35][16][1280];
CSprite *(*xf_unpack)(U8 *);
U8 *(*xf_pack)(CSprite *,I64 *);
U0 (*xf_origin)(CSprite *,I64,I64,I64);
U0 (*xf_que)(CSprite *,I64 *);
CSprite *(*xf_circle)(I64 *,CSprite *),(*xf_ellipse)(I64 *,CSprite *);
CSprite *(*xf_rect)(I64 *,CSprite *,F64),(*xf_bitmap)(I64 *,CSprite *);
I64 (*xf_size)(CSprite *);

U8 *XfAddress(U8 *name)
{
  CHashFun *fn=HashFind(name,adam_task->hash_table,HTT_FUN);
  if (fn) return fn->exe_addr;
  return NULL;
}

U0 XfMatrix(I64 *r,I64 i)
{
  I64 s=1<<32;
  Mat4x4IdentEqu(r);
  switch (i) {
    case 0: break;
    case 1: r[0]=r[5]=0; break;
    case 2: r[0]=2*s; r[5]=3*s; break;
    case 3: r[0]=-s; r[5]=s/2; break;
    case 4: r[0]=r[5]=0; r[1]=-s; r[4]=s; break;
    case 5: r[0]=s/2; r[1]=3*s/4; r[4]=-s/4; break;
    default:
      Mat4x4RotZ(r,(i-11)*0.31);
      r[2]=s/3; r[6]=-s/4;
      r[8]=s/2; r[9]=s/4;
      r[3]=(i-9)*s; r[7]=-s*i/5; r[11]=3*s;
  }
}

I64 XfPath(U8 *b,I64 n)
{
  CSprite *sp=b-offset(CSprite.start);
  I64 i;
  sp->type=SPT_POLYPT;
  sp->npu.x=3;
  sp->npu.y=-7;
  sp->npu.num=n;
  for (i=0;i<(n*3+7)>>3;i++) sp->npu.u[i]=i*73+5;
  sp->npu.u[i]=0;
  return sizeof(CSpriteNumPtU8s)+i;
}

U0 XfCase(I64 type,I64 i)
{
  I64 *a=xf_data[type][i],r[16],n=0,k;
  U8 b[2048],*p;
  CSprite *head,*g,*other=NULL;
  MemSet(b,0,sizeof(b));
  XfMatrix(r,i);
  switch (type) {
    case 0: break;
    case 30: n=XfPath(b,307+i*17); break;
    case 31:
      for (k=1;k<30;k++) n+=DrawPack(b+n,k,(i+k)&15);
      break;
    default: n=DrawPack(b,type,i);
  }
  a[0]=DrawHash(b,n+1);
  head=(*xf_unpack)(b);
  g=head->next;
  switch (type) {
    case SPT_RECT:
    case SPT_ROTATED_RECT: other=(*xf_rect)(r,g,(5-i)*0.375); break;
    case SPT_CIRCLE: other=(*xf_circle)(r,g); break;
    case SPT_POLYGON:
    case SPT_ELLIPSE: other=(*xf_ellipse)(r,g); break;
    case SPT_BITMAP: other=(*xf_bitmap)(r,g); break;
  }
  if (other) {
    a[1]=(*xf_size)(other);
    a[2]=DrawHash(&other->start,a[1]);
    a[3]=MSize(other);
    Free(other);
  }
  (*xf_origin)(head,i-5,7-i,i*3-14);
  p=(*xf_pack)(head,&k);
  a[4]=DrawHash(p,k);
  Free(p);
  (*xf_que)(head,r);
  p=(*xf_pack)(head,&k);
  a[5]=k;
  a[6]=DrawHash(p,k);
  a[7]=head->next->last==head && head->last->next==head;
  Free(p);
  QueDel(head);
  Free(head);
  p=SpriteTransform(b,r);
  a[8]=SpriteSize(p);
  a[9]=DrawHash(p,a[8]);
  a[10]=DrawHash(b,n+1);
  a[11]=DrawHash(r,sizeof(r));
  if (a[8]>1280) throw('XfSize');
  MemCpy(xf_bytes[type][i],p,a[8]);
  Free(p);
}

U0 XfTime()
{
  I64 r[16],i,j,k,n;
  F64 start;
  U8 *b=CAlloc(65536),*p;
  XfMatrix(r,7);
  for (k=0;k<3;k++) {
    n=0;
    switch (k) {
      case 0: XfPath(b,8192); break;
      case 1: for (i=0;i<256;i++) n+=DrawPack(b+n,SPT_BSPLINE3,i); break;
      case 2: for (i=0;i<128;i++) n+=DrawPack(b+n,SPT_ELLIPSE,i%16); break;
    }
    for (i=0;i<3;i++) {
      start=tS;
      for (j=0;j<4;j++) {
        p=SpriteTransform(b,r);
        Free(p);
      }
      xf_times[k*3+i]=ToI64((tS-start)*1000000);
    }
    p=SpriteTransform(b,r);
    n=SpriteSize(p);
    if (n>16*1280) throw('XfSize');
    xf_data[k+32][0][0]=n;
    MemCpy(xf_bytes[k+32],p,n);
    Free(p);
  }
  Free(b);
}

U0 XfRun()
{
  CHashGlblVar *sizes=HashFind("sprite_elem_base_sizes",adam_task->hash_table,HTT_GLBL_VAR);
  CHashGlblVar *map=HashFind("polypt_map",adam_task->hash_table,HTT_GLBL_VAR);
  U8 *directions=map->data_addr;
  I64 j,i,flags,old_x,old_y,old_map;
  draw_sizes=sizes->data_addr;
  xf_unpack=XfAddress("Sprite2SpriteQue");
  xf_pack=XfAddress("SpriteQue2Sprite");
  xf_origin=XfAddress("SpriteSetOrigin");
  xf_que=XfAddress("SpriteTransformQue");
  xf_circle=XfAddress("SpriteTransformCircle");
  xf_ellipse=XfAddress("SpriteTransformEllipse");
  xf_rect=XfAddress("SpriteTransformRect");
  xf_bitmap=XfAddress("SpriteTransformBitMap");
  xf_size=XfAddress("SpriteElemSize");
  MemSet(xf_data,0,sizeof(xf_data));
  MemSet(xf_bytes,0,sizeof(xf_bytes));
  for (j=0;j<32;j++)
    for (i=0;i<16;i++) {
      if (j==SPT_POLYPT && i==15) {
        flags=GetRFlags;
        CLI
        old_x=gr_x_offsets[0]; old_y=gr_y_offsets[7];
        old_map=directions[1];
        gr_x_offsets[0]=4; gr_y_offsets[7]=-3;
        directions[1]=5;
        XfCase(j,i);
        directions[1]=old_map;
        gr_x_offsets[0]=old_x; gr_y_offsets[7]=old_y;
        SetRFlags(flags);
      } else
        XfCase(j,i);
    }
  XfTime;
  "XFDATA %X %X %X\n",xf_data,xf_bytes,xf_times;
}

U0 XfHymn(U8 *path)
{
  U8 *src=FileRead(path),*p,*q;
  CDoc *doc=DocRead(path,DOCF_NO_CURSOR);
  CDocBin *b=doc->bin_head.next;
  CDC *dc=DCNew(640,480);
  I64 i,r[16],n;
  U8 *frames=CAlloc(8*640*480);
  MemSet(xf_bytes,0,sizeof(xf_bytes));
  for (i=0;i<8;i++) {
    Mat4x4IdentEqu(r);
    Mat4x4RotZ(r,(i-4)*0.17);
    p=SpriteInterpolate(i/7.0,b->data,b->next->data);
    q=SpriteTransform(p,r);
    n=SpriteSize(q);
    if (n>16*1280) throw('XfSize');
    MemCpy(xf_bytes[i],q,n);
    DCFill(dc,WHITE);
    Sprite3(dc,200,5,0,q);
    MemCpy(frames+640*480*i,dc->body,640*480);
    Free(q);
    Free(p);
  }
  DCDel(dc);
  DocDel(doc);
  "XFHYMN %X %X %X\n",src,xf_bytes,frames;
}
