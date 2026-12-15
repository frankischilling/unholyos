CDC *corner_img;
I64 corner_calls,corner_errors,corner_mode;

U0 CornerTransform(CDC *dc,I64 *x,I64 *y,I64 *z)
{
  if (*x!=1+4*(corner_calls==1) || *y!=1+3*(corner_calls==2) || *z!=5)
    corner_errors++;
  corner_calls++;
  if (corner_calls==1) {
    corner_img->width=3;
    corner_img->height=2;
  }
  if (corner_mode==3) *x=1;
  *x+=1;
  *y+=1;
  *z+=1;
  if (corner_calls==3 && (corner_mode==1 || corner_mode==2))
    dc->flags|=DCF_SYMMETRY;
}

U0 BlotCorners()
{
  CDC *dc=DCNew(16,7);
  I64 x,y,k,n,sample,flags,expected,depth;
  corner_img=DCNew(4,3);
  for (k=0;k<24;k++) corner_img->body[k]=k+1;
  DCDepthBufAlloc(dc);
  DCSymmetry3Set(dc,8,1,2,8,6,2,8,6,11);
  dc->transform=&CornerTransform;
  dc->brush=corner_img;
  flags=(dc->flags|DCF_TRANSFORMATION)&~(DCF_SYMMETRY|DCF_JUST_MIRROR);
  corner_errors=0;
  for (corner_mode=0;corner_mode<6;corner_mode++) {
    dc->flags=flags;
    if (corner_mode==2) dc->flags|=DCF_JUST_MIRROR;
    dc->color=ROP_XOR|CYAN;
    if (corner_mode==4) {
      dc->color=ROP_COLLISION;
      dc->collision_cnt=10;
      dc->bkcolor=WHITE;
    }
    if (corner_mode==5) {
      dc->flags|=DCF_LOCATE_NEAREST|DCF_RECORD_EXTENTS|DCF_DONT_DRAW;
      dc->cur_x=3;
      dc->cur_y=2;
      dc->nearest_dist=dc->min_x=dc->min_y=999;
      dc->max_x=dc->max_y=-1;
    }
    dc->db_z=99;
    DCFill(dc,0x55);
    DCDepthBufRst(dc);
    corner_img->width=4;
    corner_img->height=3;
    corner_calls=0;
    n=GrBlot3(dc,1,1,5,corner_img);
    if (corner_calls!=3 || n!=(corner_mode!=3) || dc->brush!=corner_img)
      corner_errors++;
    if (corner_mode==4) {
      if (dc->color!=ROP_COLLISION || dc->collision_cnt!=16) corner_errors++;
    } else if (dc->color!=(ROP_XOR|CYAN)) corner_errors++;
    if (corner_mode==5 && (dc->nearest_dist || dc->min_x!=2 || dc->min_y!=2 ||
          dc->max_x!=4 || dc->max_y!=3)) corner_errors++;
    if (corner_mode==3) {
      if (dc->db_z!=99) corner_errors++;
    } else if (dc->db_z!=6) corner_errors++;
    for (y=0;y<7;y++)
      for (x=0;x<16;x++) {
        sample=0;
        if (2<=y<=3) {
          if (corner_mode<2 && 2<=x<=4) sample=1+(y-2)*8+x-2;
          if (1<=corner_mode<=2 && 12<=x<=14) sample=1+(y-2)*8+14-x;
        }
        expected=0x55^sample;
        depth=I32_MAX;
        if (sample || corner_mode==4 && 2<=x<=4 && 2<=y<=3) depth=6;
        k=y*16+x;
        if (dc->body[k]!=expected || dc->depth_buf[k]!=depth) corner_errors++;
      }
  }
  dc->brush=NULL;
  DCDel(dc);
  DCDel(corner_img);
  "Blot corners %d DONE\n",corner_errors;
}
BlotCorners;
