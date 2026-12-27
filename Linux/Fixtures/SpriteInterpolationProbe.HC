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

// The second list has one more point in each path and a second
// triangle in each mesh. Keep a fixed record after the variable ones.
I64 MixLonger(U8 *list,I64 last)
{
  U8 *ptr=list;
  I64 i,j,n=3+last,type,words;
  I32 header[5],points[12],tri[8];
  static U8 types[7]={SPT_POLYLINE,SPT_BSPLINE2,SPT_BSPLINE2_CLOSED,
                      SPT_BSPLINE3,SPT_BSPLINE3_CLOSED,SPT_MESH,SPT_SHIFTABLE_MESH};
  tri[0]=RED+last;
  tri[1]=0;tri[2]=1;tri[3]=2;
  tri[4]=GREEN;
  tri[5]=1;tri[6]=2;tri[7]=3;
  for (i=0;i<7;i++) {
    type=types[i];
    for (j=0;j<12;j++)
      points[j]=i*17-j*21+last*(1024+5*j);
    if (type==SPT_SHIFTABLE_MESH) {
      header[0]=123+last;header[1]=-9;header[2]=42;
      header[3]=n;header[4]=1+last;
      ptr=MixElem(ptr,type,header,5);
    } else {
      header[0]=n;header[1]=1+last;
      ptr=MixElem(ptr,type,header,1+(type==SPT_MESH));
    }
    if (last)
      ptr[-sprite_elem_base_sizes[type]]|=SPF_SEL;
    words=n*3;
    if (type==SPT_POLYLINE)
      words=n*2;
    MemCpy(ptr,points,words*sizeof(I32));
    ptr+=words*sizeof(I32);
    if (type==SPT_MESH || type==SPT_SHIFTABLE_MESH) {
      MemCpy(ptr,tri,16*(1+last));
      ptr+=16*(1+last);
    }
  }
  ptr=MixElem(ptr,SPT_PT,points,2);
  *ptr++=SPT_END;
  return ptr-list;
}

// Compare the two products in GrSpritePlot.HC at the ends of the
// signed coordinate range and one 32.32 unit either side of halfway.
Bool MixLimits()
{
  static I32 x[7]={I32_MIN,-65537,-1,0,1,65537,I32_MAX};
  static I64 weights[9]={0,1,0x55555555,0x7FFFFFFF,0x80000000,0x80000001,
                         0xAAAAAAAB,0xFFFFFFFF,0x100000000};
  I64 i,j,k,t0,t1,s=1<<32;
  I32 a[2],b[2],p[2];
  U8 first[10],last[10],*r;
  for (i=0;i<7;i++)
    for (j=0;j<7;j++) {
      a[0]=b[1]=x[i];
      a[1]=b[0]=x[j];
      *MixElem(first,SPT_PT,a,2)=SPT_END;
      *MixElem(last,SPT_PT,b,2)=SPT_END;
      last[0]|=SPF_SEL;
      for (k=0;k<9;k++) {
        t1=weights[k];
        t0=s-t1;
        r=SpriteInterpolate(ToF64(t1)/s,first,last);
        MemCpy(p,r+1,sizeof(p));
        Free(r);
        if (p[0]!=(a[0]*t0+b[0]*t1)>>32 ||
            p[1]!=(a[1]*t0+b[1]*t1)>>32)
          return FALSE;
      }
    }
  return TRUE;
}

U0 SpriteInterpolationProbe()
{
  U8 *first=CAlloc(512),*last=CAlloc(512),*p;
  U8 incompatible[1];
  I64 first_size=MixSprite(first,0),last_size=MixSprite(last,1),i,j,sz,checks=0;
  F64 t;
  mix_n=12;
  mix_buf=CAlloc(mix_n*512);
  for (i=0;i<mix_n;i++) {
    if (i==6 && (MixLonger(first,0)!=337 || MixLonger(last,1)!=449))
      break;
    j=i%6;
    if (j<3)
      t=j*0.125;
    else
      t=(j-1)*0.25;
    p=SpriteInterpolate(t,first,last);
    sz=SpriteSize(p);
    if (i<6) {
      if ((i<3 && sz==first_size && p[1]==BLUE) ||
          (i>=3 && sz==last_size && p[1]==BLUE+1))
        checks|=1<<i;
      if (i==0 && !MemCmp(first,p,sz))
        checks|=0x40;
      if (i==5 && !MemCmp(last,p,sz))
        checks|=0x80;
    } else if ((j<3 && sz==337 && !(p[0]&SPF_SEL)) ||
               (j>=3 && sz==449 && p[0]&SPF_SEL))
      checks|=0x200<<j;
    if (0<sz<=512)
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
  if (MixLimits) checks|=0x8000;
  " GEOMIX %X %d %d\n",checks,first_size,last_size;
  " MIXBUF %X %X %X\n",mix_buf,&mix_n,&mix_buf;
  Free(first);
  Free(last);
}

SpriteInterpolationProbe;
