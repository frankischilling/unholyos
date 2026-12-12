// Exercise Terry A. Davis's Adam/Gr/GrSpritePlot.HC.
I64 draw_data[48][16][14],draw_times[9],draw_calls,draw_order,draw_edit;
I64 *draw_sizes;
U8 *draw_next;

I64 DrawHash(U8 *p,I64 n)
{
  I64 h=0;
  while (n-->0) h=h*31+*p++;
  return h;
}

U0 DrawTransform(CDC *dc,I64 *x,I64 *y,I64 *z)
{
  draw_order=draw_order*31+*x*13+*y*5+*z+dc->flags+dc->color;
  draw_calls++;
  *x+=dc->x; *y+=dc->y; *z+=dc->z;
  if (draw_calls==1) {
    dc->flags^=draw_edit;
    if (draw_next) *draw_next=SPT_END;
  }
}

I64 DrawPack(U8 *data,I64 type,I64 i)
{
  CSprite *sp=data-offset(CSprite.start);
  I64 k;
  CD3I32 *p;
  I32 *xy;
  CMeshTri *tri;
  sp->type=type;
  if (i&1) sp->type|=SPF_SEL;
  sp->p.x1=i%9-4; sp->p.y1=i%5-3;
  switch (type) {
    case SPT_COLOR: sp->c.color=i; break;
    case SPT_DITHER_COLOR: sp->d.dither_color=i+((15-i)<<8); break;
    case SPT_THICK: sp->t.thick=i%5+1; break;
    case SPT_PLANAR_SYMMETRY:
    case SPT_LINE:
    case SPT_RECT:
    case SPT_ROTATED_RECT:
    case SPT_ARROW:
      sp->pp.x2=i%6+5; sp->pp.y2=i%7+3;
      if (type==SPT_ROTATED_RECT) sp->ppa.angle=(i-7)*0.17;
      break;
    case SPT_CIRCLE: sp->pr.radius=i%5+2; break;
    case SPT_ELLIPSE:
    case SPT_POLYGON:
      sp->pwha.width=i%3+4; sp->pwha.height=i%5+3;
      sp->pwha.angle=(i-7)*0.17;
      if (type==SPT_POLYGON) sp->pwhas.sides=3+i%7;
      break;
    case SPT_POLYPT:
      sp->npu.num=19;
      sp->npu.x=i-8; sp->npu.y=1-i%4;
      for (k=0;k<8;k++) sp->npu.u[k]=k*79+i;
      break;
    case SPT_POLYLINE:
      sp->nu.num=6; xy=&sp->nu.u;
      for (k=0;k<12;k++) xy[k]=(k*7+i)%17-8;
      break;
    case SPT_BSPLINE2...SPT_BSPLINE3_CLOSED:
    case SPT_MESH:
    case SPT_SHIFTABLE_MESH:
      if (type==SPT_MESH) {
        sp->mu.vertex_cnt=5; sp->mu.tri_cnt=2;
        p=&sp->mu.u;
      } else if (type==SPT_SHIFTABLE_MESH) {
        sp->pmu.x=i-9; sp->pmu.y=3-i%5; sp->pmu.z=i+2;
        sp->pmu.vertex_cnt=5; sp->pmu.tri_cnt=2;
        p=&sp->pmu.u;
      } else {
        sp->nu.num=5;
        p=&sp->nu.u;
      }
      for (k=0;k<5;k++) {
        p[k].x=(k*7+i)%19-9; p[k].y=(k*13+i)%17-8;
        p[k].z=k*3-i;
      }
      if (type>=SPT_MESH) {
        tri=p+5;
        for (k=0;k<2;k++,tri++) {
          tri->color=RED+k;
          tri->nums[0]=k; tri->nums[1]=k+2; tri->nums[2]=k+3;
        }
      }
      break;
    case SPT_BITMAP:
      sp->pwhu.width=11; sp->pwhu.height=5;
      for (k=0;k<80;k++) sp->pwhu.u[k]=(k+i)%16;
      break;
    case SPT_TEXT...SPT_TEXT_DIAMOND:
      if (i&1) StrCpy(sp->ps.st,"A%");
      else StrCpy(sp->ps.st,"Pi");
      break;
  }
  k=draw_sizes[type];
  switch (type) {
    case SPT_POLYPT: k+=8; break;
    case SPT_POLYLINE: k+=48; break;
    case SPT_BSPLINE2...SPT_BSPLINE3_CLOSED: k+=60; break;
    case SPT_MESH:
    case SPT_SHIFTABLE_MESH: k+=60+2*sizeof(CMeshTri); break;
    case SPT_BITMAP: k+=80; break;
    case SPT_TEXT...SPT_TEXT_DIAMOND: k+=3; break;
  }
  data[k]=0;
  return k;
}

U0 DrawConvert(I64 j,I64 i,I64 *a)
{
  U8 b[1024],c[1024],*res;
  I64 k,n=0,m=0,type;
  CDC *img;
  CDoc *doc,*saved;
  CDocEntry *de;
  CDocBin *bin;
  MemSet(b,0,sizeof(b)); MemSet(c,0,sizeof(c));
  if (j>=40) {
    for (k=0;k<5;k++) {
      type=1+((j-40)*5+k)%29;
      n+=DrawPack(b+n,type,i);
      m+=DrawPack(c+m,type,15-i);
    }
    res=SpriteInterpolate((i-2)/11.0,b,c);
    a[0]=SpriteSize(res);
    a[1]=DrawHash(res,a[0]);
    a[2]=DrawHash(b,n); a[3]=DrawHash(c,m);
    Free(res);
    return;
  }
  n=DrawPack(b,SPT_COLOR,i);
  n+=DrawPack(b+n,SPT_SHIFT,i);
  n+=DrawPack(b+n,SPT_LINE,15-i);
  n+=DrawPack(b+n,SPT_BITMAP,i);
  if (j==39) {
    doc=DocNew;
    if (i&8) doc->cur_bin_num=0xFFFFFFF0+i;
    saved=Fs->put_doc;
    Fs->put_doc=doc;
    if (i&2) de=Sprite(b);
    else if (i&1) de=DocSprite(doc,b,"$$SP,\"Stamp\",BI=%d$$");
    else de=DocSprite(doc,b);
    Fs->put_doc=saved;
    bin=de->bin_data;
    a[0]=bin->num; a[1]=bin->size; a[2]=bin->use_cnt;
    a[3]=DrawHash(bin->data,bin->size);
    a[4]=de->de_flags; a[5]=doc->cur_bin_num;
    a[6]=doc->bin_head.next==bin;
    if (bin->tag) a[7]=DrawHash(bin->tag,StrLen(bin->tag));
    a[8]=de->bin_num;
    b[1]^=15;
    a[9]=DrawHash(bin->data,bin->size);
    DocDel(doc);
  } else {
    if (j==37) {
      n+=DrawPack(b+n,SPT_CIRCLE,i);
      n+=DrawPack(b+n,SPT_TEXT_BOX,i);
    }
    SpriteExtents(b,a,a+1,a+2,a+3);
    if (j==38) {
      img=Sprite2DC(b);
      a[4]=img->width; a[5]=img->height;
      a[6]=DrawHash(img->body,img->width_internal*img->height);
      DCDel(img);
    }
  }
}

U0 DrawCase(CDC *dc,I64 j,I64 i)
{
  U8 b[512];
  I64 *a=draw_data[j][i],n,k,r[16],*old_r=dc->r,flags,old;
  F64 angle=(i-7)*0.17;
  Seed(128+i);
  if (37<=j<=46) {
    DrawConvert(j,i,a);
    return;
  }
  dc->flags=0;
  DCRst(dc);
  DCFill(dc,WHITE);
  if (dc->depth_buf) DCDepthBufRst(dc);
  DCSymmetrySet(dc,13,0,13,1);
  dc->color=ROPF_DITHER+(RED<<16)+BLUE;
  dc->x=3; dc->y=2; dc->z=1;
  dc->cur_x=11; dc->cur_y=8;
  dc->nearest_dist=12345; dc->db_z=17;
  draw_calls=draw_order=draw_edit=0;
  draw_next=NULL;
  if (i&1) dc->flags|=DCF_RECORD_EXTENTS|DCF_LOCATE_NEAREST;
  if (i&2) dc->flags|=DCF_TRANSFORMATION;
  if (i&4) dc->flags|=DCF_SYMMETRY;
  if (i&8) dc->transform=&DrawTransform;
  MemSet(b,0,sizeof(b));
  if (j<30) {
    n=DrawPack(b,j,i);
    n+=DrawPack(b+n,SPT_PT,i+1);
    n+=DrawPack(b+n,SPT_LINE,i+3);
    Sprite3(dc,12,10,3,b,i%3==1);
  } else if (j<=34) {
    n=DrawPack(b,SPT_RECT,i);
    n+=DrawPack(b+n,SPT_POLYPT,i);
    n+=DrawPack(b+n,SPT_LINE,i);
    switch (j) {
      case 30: Sprite3B(dc,12,10,3,b); break;
      case 31:
        Mat4x4IdentEqu(r);
        Mat4x4RotZ(r,angle);
        Sprite3Mat4x4B(dc,12,10,3,b,r);
        a[13]=DrawHash(r,sizeof(r));
        break;
      case 32: Sprite3XB(dc,12,10,3,b,angle); break;
      case 33: Sprite3YB(dc,12,10,3,b,angle); break;
      case 34: Sprite3ZB(dc,12,10,3,b,angle); break;
    }
  } else if (j==47) {
    b[0]=SPT_COLOR; b[1]=i;
    DrawPack(b+2+i,SPT_PT,i);
    flags=GetRFlags;
    CLI
    old=draw_sizes[SPT_COLOR];
    draw_sizes[SPT_COLOR]=i+2;
    Sprite3(dc,12,10,3,b);
    draw_sizes[SPT_COLOR]=old;
    SetRFlags(flags);
  } else {
    dc->flags|=DCF_TRANSFORMATION;
    dc->transform=&DrawTransform;
    if (j==35) {
      draw_edit=DCF_TRANSFORMATION;
      n=DrawPack(b,SPT_SHIFTABLE_MESH,i);
    } else {
      n=DrawPack(b,SPT_PT,i);
      draw_next=b+n;
    }
    n+=DrawPack(b+n,SPT_LINE,i);
    Sprite3(dc,12,10,3,b);
  }
  a[0]=DrawHash(dc->body,32*24);
  if (dc->depth_buf)
    for (k=0;k<32*24;k++) a[1]=a[1]*31+dc->depth_buf[k];
  a[2]=dc->db_z; a[3]=dc->nearest_dist;
  a[4]=dc->flags; a[5]=dc->color; a[6]=dc->thick;
  a[7]=draw_order; a[8]=draw_calls;
  a[9]=dc->x*65536+dc->y*256+dc->z;
  a[10]=DrawHash(&dc->sym,sizeof(CGrSym));
  a[11]=dc->r==old_r; a[12]=dc->r_norm;
}

U0 DrawRun()
{
  CHashGlblVar *sizes=HashFind("sprite_elem_base_sizes",adam_task->hash_table,HTT_GLBL_VAR);
  CDC *dc=DCNew(32,24),*flat=DCNew(32,24);
  I64 i,j,n;
  U8 *b=CAlloc(32768);
  F64 start;
  draw_sizes=sizes->data_addr;
  DCDepthBufAlloc(dc);
  for (j=0;j<48;j++)
    for (i=0;i<16;i++)
      if (i&4 || j==35) DrawCase(dc,j,i);
      else DrawCase(flat,j,i);
  DCDel(dc); DCDel(flat);
  dc=DCNew(64,48);
  for (j=0;j<3;j++) {
    n=0;
    for (i=0;i<512;i++) n+=DrawPack(b+n,SPT_PT,i%16);
    start=tS;
    for (i=0;i<64;i++) Sprite3(dc,32,24,0,b);
    draw_times[j]=ToI64((tS-start)*1000000);
    n=0;
    for (i=0;i<32;i++) n+=DrawPack(b+n,SPT_POLYPT,i%16);
    start=tS;
    for (i=0;i<64;i++) Sprite3(dc,32,24,0,b);
    draw_times[j+3]=ToI64((tS-start)*1000000);
    n=DrawPack(b,SPT_LINE,j);
    n+=DrawPack(b+n,SPT_RECT,j);
    start=tS;
    for (i=0;i<512;i++) Sprite3ZB(dc,32,24,0,b,i*0.01);
    draw_times[j+6]=ToI64((tS-start)*1000000);
  }
  DCDel(dc); Free(b);
  "DRAWDATA %X %X %X\n",draw_data,draw_times,&Sprite3;
}
