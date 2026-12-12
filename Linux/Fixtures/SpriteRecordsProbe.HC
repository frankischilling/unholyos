// Exercise Terry A. Davis's Adam/Gr/SpriteNew.HC on packed sprite streams.
I64 record_data[32][16][10],record_times[9];
U8 record_text[30][16][96];
I64 (*record_base)(I64);
I64 (*record_size)(CSprite *);
I64 (*record_types)(U8 *);
U0 (*record_sel)(U8 *,Bool);
I64 *record_sizes;

U8 *RecordAddress(U8 *name)
{
  CHashFun *fn=HashFind(name,adam_task->hash_table,HTT_FUN);
  if (fn) return fn->exe_addr;
  return NULL;
}

I64 RecordHash(U8 *data,I64 n)
{
  I64 h=0;
  while (n-->0) h=h*31+*data++;
  return h;
}

U0 RecordCase(I64 j,I64 i)
{
  U8 data[1024],*label;
  CSprite *sp=data-offset(CSprite.start);
  I64 *a=record_data[j][i],n,k,flags,old,old_end;
  MemSet(data,0,sizeof(data));
  if (j==30) {
    data[0]=SPT_COLOR;
    data[1]=GREEN;
    data[i+2]=SPT_TRANSFORM_ON;
    data[i+3]=SPF_SEL;
    flags=GetRFlags;
    CLI
    old=record_sizes[SPT_COLOR];
    old_end=record_sizes[SPT_END];
    record_sizes[SPT_COLOR]=i+2;
    record_sizes[SPT_END]=i+1;
    a[0]=(*record_base)(SPT_COLOR+SPF_SEL);
    a[1]=(*record_size)(sp);
    a[2]=SpriteSize(data);
    a[3]=(*record_types)(data);
    (*record_sel)(data,TRUE);
    a[4]=data[i+2];
    (*record_sel)(data,FALSE);
    a[5]=data[i+2];
    a[6]=data[i+3];
    record_sizes[SPT_COLOR]=old;
    record_sizes[SPT_END]=old_end;
    SetRFlags(flags);
    return;
  }
  if (j==31) {
    data[0]=SPT_TRANSFORM_ON;
    data[1]=SPT_TYPES_NUM+i;
    a[0]=(*record_types)(data);
    data[1]|=SPF_SEL;
    a[1]=(*record_types)(data);
    data[0]=SPT_POLYLINE;
    sp->nu.num=-i;
    a[2]=(*record_size)(sp);
    data[0]=SPT_POLYPT;
    a[3]=(*record_size)(sp);
    data[0]=SPT_BSPLINE3;
    a[4]=(*record_size)(sp);
    data[0]=SPT_BITMAP;
    sp->pwhu.width=-i; sp->pwhu.height=7;
    a[5]=(*record_size)(sp);
    data[0]=SPT_MESH;
    sp->mu.vertex_cnt=-i; sp->mu.tri_cnt=i+3;
    a[6]=(*record_size)(sp);
    return;
  }
  for (k=0;k<512;k++) data[k]=i*53+k*17;
  sp->type=j;
  if (i&1) sp->type|=SPF_SEL;
  switch (j) {
    case SPT_COLOR: sp->c.color=i; break;
    case SPT_DITHER_COLOR: sp->d.dither_color=i+((15-i)<<8); break;
    case SPT_POLYLINE:
    case SPT_POLYPT:
    case SPT_BSPLINE2...SPT_BSPLINE3_CLOSED: sp->nu.num=i; break;
    case SPT_BITMAP:
      sp->pwhu.width=i+1; sp->pwhu.height=i%5+1;
      break;
    case SPT_MESH:
      sp->mu.vertex_cnt=i; sp->mu.tri_cnt=15-i;
      break;
    case SPT_SHIFTABLE_MESH:
      sp->pmu.vertex_cnt=i; sp->pmu.tri_cnt=15-i;
      break;
    case SPT_TEXT...SPT_TEXT_DIAMOND:
      StrCpy(sp->ps.st,"A quoted \"line\" $$ \t\n with a long tail");
      sp->ps.st[i*2]=0;
      break;
  }
  a[0]=(*record_base)(sp->type);
  a[1]=n=(*record_size)(sp);
  data[n]=SPT_THICK;
  data[n+5]=SPT_TRANSFORM_OFF+SPF_SEL;
  data[n+6]=SPF_SEL;
  a[2]=SpriteSize(data);
  a[3]=(*record_types)(data);
  label=SpriteElem2Summary(sp);
  StrCpy(record_text[j][i],label);
  Free(label);
  a[4]=RecordHash(data,512);
  (*record_sel)(data,TRUE);
  a[5]=RecordHash(data,512);
  a[6]=SpriteSize(data);
  a[7]=(*record_types)(data);
  (*record_sel)(data,FALSE);
  a[8]=RecordHash(data,512);
  a[9]=data[n+6];
}

U0 RecordRun()
{
  CHashGlblVar *sizes=HashFind("sprite_elem_base_sizes",adam_task->hash_table,HTT_GLBL_VAR);
  I64 i,j;
  F64 start;
  U8 *data=CAlloc(1024*9+1);
  record_sizes=sizes->data_addr;
  record_base=RecordAddress("SpriteElemQuedBaseSize");
  record_size=RecordAddress("SpriteElemSize");
  record_types=RecordAddress("SpriteTypeMask");
  record_sel=RecordAddress("SpriteSelAll");
  for (j=0;j<32;j++)
    for (i=0;i<16;i++) RecordCase(j,i);
  for (i=0;i<1024;i++) data[i*9]=SPT_PT;
  for (j=0;j<3;j++) {
    start=tS;
    for (i=0;i<64;i++) SpriteSize(data);
    record_times[j]=ToI64((tS-start)*1000000);
    start=tS;
    for (i=0;i<64;i++) (*record_types)(data);
    record_times[j+3]=ToI64((tS-start)*1000000);
    start=tS;
    for (i=0;i<64;i++) (*record_sel)(data,i&1);
    record_times[j+6]=ToI64((tS-start)*1000000);
  }
  Free(data);
  "RECORDDATA %X %X %X\n",record_data,record_text,record_times;
}
