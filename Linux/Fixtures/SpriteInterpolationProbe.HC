U8 *mix_buf;
I64 mix_n;

U8 *MixElem(U8 *ptr,I64 type,I32 *fields,I64 count)
{
  *ptr=type;
  MemCpy(ptr+1,fields,count*sizeof(I32));
  return ptr+sprite_elem_base_sizes[type];
}

I64 MixSprite(U8 *list,I64 last)
{
  U8 *ptr=list,*st;
  I32 words[12],head[5],tri[4];
  F64 angle=0.25+last*0.5;
  I64 i;
  for (i=0;i<12;i++)
    words[i]=7*i-11+last*(3+i);
  *ptr++=SPT_COLOR;
  *ptr++=BLUE+last;
  ptr=MixElem(ptr,SPT_SHIFT,words,2);
  ptr=MixElem(ptr,SPT_LINE,words,4);
  ptr=MixElem(ptr,SPT_ROTATED_RECT,words,4);
  MemCpy(ptr-sizeof(F64),&angle,sizeof(F64));
  ptr=MixElem(ptr,SPT_CIRCLE,words,3);
  ptr=MixElem(ptr,SPT_ELLIPSE,words,4);
  MemCpy(ptr-sizeof(F64),&angle,sizeof(F64));
  ptr=MixElem(ptr,SPT_TEXT,words,2);
  if (last)
    st="SECOND";
  else
    st="A";
  StrCpy(ptr,st);
  ptr+=StrLen(st)+1;
  head[0]=4;
  ptr=MixElem(ptr,SPT_POLYLINE,head,1);
  MemCpy(ptr,words,8*sizeof(I32));
  ptr+=8*sizeof(I32);
  ptr=MixElem(ptr,SPT_BSPLINE3_CLOSED,head,1);
  MemCpy(ptr,words,sizeof(words));
  ptr+=sizeof(words);
  head[0]=3;
  head[1]=1;
  ptr=MixElem(ptr,SPT_MESH,head,2);
  MemCpy(ptr,words,9*sizeof(I32));
  ptr+=9*sizeof(I32);
  tri[0]=BLUE+last;
  tri[1]=0;
  tri[2]=1;
  tri[3]=2;
  MemCpy(ptr,tri,sizeof(tri));
  ptr+=sizeof(tri);
  head[0]=last*10;
  head[1]=last*20;
  head[2]=last*30;
  head[3]=3;
  head[4]=1;
  ptr=MixElem(ptr,SPT_SHIFTABLE_MESH,head,5);
  MemCpy(ptr,words,9*sizeof(I32));
  ptr+=9*sizeof(I32);
  MemCpy(ptr,tri,sizeof(tri));
  ptr+=sizeof(tri);
  *ptr++=SPT_END;
  return ptr-list;
}

U0 SpriteInterpolationProbe()
{
  U8 *first=CAlloc(512),*last=CAlloc(512),*p;
  U8 incompatible[1];
  I64 first_size=MixSprite(first,0),last_size=MixSprite(last,1),i,sz,checks=0;
  F64 t;
  mix_n=6;
  mix_buf=CAlloc(mix_n*512);
  for (i=0;i<mix_n;i++) {
    if (i<3)
      t=i*0.125;
    else
      t=(i-1)*0.25;
    p=SpriteInterpolate(t,first,last);
    sz=SpriteSize(p);
    if ((i<3 && sz==first_size && p[1]==BLUE) ||
        (i>=3 && sz==last_size && p[1]==BLUE+1))
      checks|=1<<i;
    if (i==0 && !MemCmp(first,p,sz))
      checks|=0x40;
    if (i==5 && !MemCmp(last,p,sz))
      checks|=0x80;
    MemCpy(mix_buf+i*512,p,sz);
    Free(p);
  }
  incompatible[0]=SPT_END;
  try {
    p=SpriteInterpolate(0.75,first,incompatible);
    Free(p);
  } catch {
    if (Fs->except_ch=='Graphics')
      checks|=0x100;
    Fs->catch_except=TRUE;
  }
  " GEOMIX %X %d %d\n",checks,first_size,last_size;
  " MIXBUF %X %X %X\n",mix_buf,&mix_n,&mix_buf;
  Free(first);
  Free(last);
}

SpriteInterpolationProbe;
