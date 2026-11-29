U8 *geo_buf;
I64 geo_n;

U0 GeometryLine(CSpritePt *pt,I32 x1,I32 y1,I32 x2,I32 y2)
{
  I32 end[2];
  pt->type=SPT_LINE;
  pt->x1=x1;
  pt->y1=y1;
  end[0]=x2;
  end[1]=y2;
  MemCpy(pt(U8 *)+sizeof(CSpritePt),end,sizeof(end));
}

U0 SpriteGeometryProbe()
{
  CDC *dc=DCNew(128,112),*image,*empty_image,*measure;
  U8 empty[1],flood[10],*list=CAlloc(96),*ptr=list;
  I64 i,frame,bytes=dc->width_internal*dc->height,checks=0;
  I64 min_x,max_x,min_y,max_y,flags;
  I64 m[16],copy[16],*old_r=dc->r,old_norm;
  ptr[0]=SPT_COLOR;
  ptr[1]=RED;
  ptr+=sprite_elem_base_sizes[SPT_COLOR];
  GeometryLine(ptr,-6,1,32,9);
  ptr+=sprite_elem_base_sizes[SPT_LINE];
  GeometryLine(ptr,5,-5,12,36);
  ptr+=sprite_elem_base_sizes[SPT_LINE];
  *ptr=SPT_END;
  empty[0]=SPT_END;
  CSpritePt *seed=flood;
  seed->type=SPT_FLOOD_FILL;
  seed->x1=8;
  seed->y1=12;
  flood[sizeof(CSpritePt)]=SPT_END;
  SpriteExtents(list,&min_x,&max_x,&min_y,&max_y);
  if (min_x==-6 && max_x==32 && min_y==-5 && max_y==36)
    checks|=1;
  SpriteExtents(list,,&max_x,,&max_y);
  SpriteExtents(flood,&min_x,,&min_y);
  if (max_x==32 && max_y==36 && min_x==0x7FFFFFFFFFFFFFFF &&
      min_y==0x7FFFFFFFFFFFFFFF)
    checks|=2;
  image=Sprite2DC(list);
  empty_image=Sprite2DC(empty);
  if (image && image->width==39 && image->height==42 &&
      empty_image && empty_image->width==2 && empty_image->height==2)
    checks|=4;
  measure=DCNew(0x7FFFFFFF,0x7FFFFFFF,,TRUE);
  if (measure && measure->width==0x7FFFFFFF &&
      measure->width_internal==-0x80000000 && measure->body==NULL &&
      measure->flags&DCF_DONT_DRAW)
    checks|=8;
  DCDel(measure);
  DCDel(empty_image);

  Mat4x4IdentEqu(m);
  Mat4x4RotZ(m,0.55);
  Mat4x4TranslationAdd(m,2,5,1);
  for (i=0;i<16;i++)
    copy[i]=m[i];
  Mat4x4RotZ(dc->r,0.2);
  DCMat4x4Set(dc,dc->r);
  old_norm=dc->r_norm;
  dc->x=3;
  dc->y=5;
  dc->z=7;
  flags=dc->flags;
  geo_n=6;
  geo_buf=MAlloc(geo_n*bytes);
  for (frame=0;frame<geo_n;frame++) {
    dc->flags=flags;
    if (frame==0)
      dc->flags|=DCF_TRANSFORMATION;
    I64 flags_before=dc->flags;
    DCFill(dc,WHITE);
    dc->color=BLUE;
    switch (frame) {
      case 0:
        Sprite3Mat4x4B(dc,42,27,6,list,m);
        break;
      case 1:
        Sprite3XB(dc,42,27,6,list,0.75);
        break;
      case 2:
        Sprite3YB(dc,42,27,6,list,0.75);
        break;
      case 3:
        Sprite3ZB(dc,42,27,6,list,0.75);
        break;
      case 4:
        Sprite3ZB(dc,42,27,6,list);
        break;
      case 5:
        GrBlot(dc,37,26,image);
        break;
    }
    if (dc->flags==flags_before && dc->r==old_r && dc->r_norm==old_norm &&
        dc->x==3 && dc->y==5 && dc->z==7 && dc->color==BLUE &&
        !MemCmp(m,copy,sizeof(m)))
      checks|=1<<(8+frame);
    MemCpy(geo_buf+frame*bytes,dc->body,bytes);
  }
  " GEO %X %d %d\n",checks,frame,bytes;
  " GEOBUF %X %X %X\n",geo_buf,&geo_n,&geo_buf;
  DCDel(image);
  DCDel(dc);
  Free(list);
}

SpriteGeometryProbe;
