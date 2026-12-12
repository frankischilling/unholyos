// Use the unmodified converter in Terry A. Davis's Sup1Utils/CvtSprite300.HC.
U8 cvt_old[16][256],cvt_new[16][256];
I64 cvt_count[16];

U0 ConvertRecords()
{
  CSprite *sp;
  I64 i,j;
  Bool old_silent=Silent;
  for (i=0;i<16;i++) {
    for (j=0;j<256;j++) cvt_old[i][j]=i*17+j*13;
    sp=cvt_old[i]-offset(CSprite.start);
    sp->type=SPT_COLOR;
    sp->c.color=i;
    sp(U8 *)+=sizeof(CSpriteColor);
    sp->type=SPT_BITMAP;
    if (i&1) sp->type|=SPF_SEL;
    sp->pwhu.x1=3; sp->pwhu.y1=1;
    sp->pwhu.width=9+i; sp->pwhu.height=2+i%3;
    sp(U8 *)+=sizeof(CSpritePtWHU8s)+((i+16)&~7)*(2+i%3);
    sp->type=SPT_ELLIPSE;
    if (i&2) sp->type|=SPF_SEL;
    sp->pwhu.x1=1+i; sp->pwhu.y1=4;
    sp->pwhu.width=21-i; sp->pwhu.height=11;
    sp(U8 *)+=sizeof(CSpritePtWHAng);
    sp->type=SPT_TEXT;
    StrCpy(sp->ps.st,"after");
    sp(U8 *)+=sizeof(CSpritePtStr)+6;
    sp->type=SPT_POLYGON;
    if (i&4) sp->type|=SPF_SEL;
    sp->pwhu.x1=7; sp->pwhu.y1=12;
    sp->pwhu.width=-3-i; sp->pwhu.height=i;
    sp->pwhas.sides=7;
    sp(U8 *)+=sizeof(CSpritePtWHAngSides);
    sp->type=SPT_END;
    MemCpy(cvt_new[i],cvt_old[i],256);
    cvt_count[i]=CvtSprite300Sprite(cvt_new[i]);
  }
  Silent(old_silent);
  "        CONVERTDATA %X %X %X\n",cvt_old,cvt_new,cvt_count;
}
