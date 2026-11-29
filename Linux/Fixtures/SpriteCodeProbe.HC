// Exercise Terry A. Davis's SpriteElem2Summary and Sprite2Code with packed data.
U8 *sprite_code_report;

U8 *SpriteCodeAppend(U8 *p,I64 type,I32 *words,I64 count)
{
  *p++=type;
  MemCpy(p,words,count*sizeof(I32));
  return p+count*sizeof(I32);
}

U0 SpriteCodeProbe()
{
  U8 *buf=CAlloc(1024),*p=buf,*data,*summary;
  U8 *st=StrNew("A dollar X and \"quote\"\nSecond line");
  I32 n[16];
  F64 angle=3.75;
  CDoc *doc=DocNew;
  CSprite *g;
  CMeshTri tri;
  I64 i,len,sum=0,bytes=0,count=0;
  sprite_code_report=CAlloc(8192);
  st[9]=36;
  "SPRT ABI %d %d %d %d\n",sizeof(CSprite),offset(CSprite.start),
      offset(CSprite.ps),offset(CSprite.pwhas);
  "SPRT HDR %d %d %d %d %d %d\n",sizeof(CSpritePtWHU8s),
      offset(CSpritePtWHU8s.u),sizeof(CSpritePtPtAng),
      offset(CSpritePtPtAng.angle),sizeof(CSpriteNumPtU8s),
      offset(CSpriteNumPtU8s.u);

  *p++=SPT_DITHER_COLOR;
  *p++=BROWN;
  *p++=LTBLUE;
  *p++=SPT_TRANSFORM_ON;
  n[0]=-4; n[1]=9; n[2]=16; n[3]=20;
  p=SpriteCodeAppend(p,SPT_ARROW,n,4);
  p=SpriteCodeAppend(p,SPT_ROTATED_RECT,n,4);
  MemCpy(p,&angle,sizeof(angle));
  p+=sizeof(angle);
  p=SpriteCodeAppend(p,SPT_ELLIPSE,n,4);
  MemCpy(p,&angle,sizeof(angle));
  p+=sizeof(angle);
  p=SpriteCodeAppend(p,SPT_TEXT_BOX,n,2);
  StrCpy(p,st);
  p+=StrLen(st)+1;
  Free(st);
  p=SpriteCodeAppend(p,SPT_FLOOD_FILL_NOT,n,2);
  n[0]=5; n[1]=-4; n[2]=9;
  p=SpriteCodeAppend(p,SPT_POLYPT,n,3);
  *p++=0xD1;
  *p++=0x58;
  n[0]=5;
  for (i=1;i<=15;i++)
    n[i]=i-7;
  p=SpriteCodeAppend(p,SPT_BSPLINE3_CLOSED,n,16);
  p=SpriteCodeAppend(p,SPT_POLYLINE,n,11);
  n[0]=2; n[1]=5; n[2]=81; n[3]=1;
  p=SpriteCodeAppend(p,SPT_BITMAP,n,4);
  for (i=0;i<88;i++) {
    if (i&1)
      *p++=TRANSPARENT;
    else
      *p++=i&15;
  }
  n[0]=7; n[1]=-1; n[2]=-30; n[3]=3; n[4]=1;
  for (i=5;i<14;i++)
    n[i]=i;
  p=SpriteCodeAppend(p,SPT_SHIFTABLE_MESH,n,14);
  tri.color=RED;
  tri.nums[0]=0; tri.nums[1]=1; tri.nums[2]=2;
  MemCpy(p,&tri,sizeof(tri));
  p+=sizeof(tri);
  *p++=SPT_TRANSFORM_OFF;
  *p++=SPT_END;

  for (g=buf-offset(CSprite.start);g->type&SPG_TYPE_MASK;g(U8 *)+=len) {
    len=SpriteElemSize(g);
    summary=SpriteElem2Summary(g);
    i=StrLen(summary);
    MemCpy(sprite_code_report+sum,summary,i);
    sprite_code_report[sum+i]='\n';
    sum+=i+1;
    Free(summary);
    count++;
  }
  doc->flags|=DOCF_PLAIN_TEXT_TABS|DOCF_NO_CURSOR;
  Sprite2Code(doc,buf);
  data=DocSave(doc,&bytes);
  MemCpy(sprite_code_report+4096,data,bytes);
  "SPRTCODE %d %d %d\n",count,sum,bytes;
  "CODEBUF %X %X %X\n",sprite_code_report,sprite_code_report,sprite_code_report;
  Free(data);
  Free(buf);
  DocDel(doc);
}

SpriteCodeProbe;
