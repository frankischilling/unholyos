// Exercise Terry A. Davis's Adam/Gr/SpriteCode.HC with a caller-owned lexer.
I64 codec_data[32][8][12],codec_times[9];
U8 codec_src[32][8][512];
CSprite *(*codec_parse)(CCmpCtrl *,I64);
U0 (*codec_write)(CDoc *,CSprite *);
I64 (*codec_size)(CSprite *);

U8 *CodecAddress(U8 *name)
{
  CHashFun *fn=HashFind(name,adam_task->hash_table,HTT_FUN);
  if (fn) return fn->exe_addr;
  return NULL;
}

I64 CodecHash(U8 *p,I64 n)
{
  I64 h=0;
  while (n-->0) h=h*31+*p++;
  return h;
}

U8 *CodecInput(I64 j,I64 i)
{
  static U8 *colors[8]={"RED","LTBLUE/BROWN","BLACK","WHITE",
                        "BLUE/RED","CYAN","LTGRAY","PURPLE/GREEN"};
  static U8 *angles[8]={"0","180","-180","359.75","-45.125",
                        "12.345678","720","-811.25"};
  U8 *st,*pixels="0123aBCd _\x1F" "F";
  I64 k,n;
  switch (j) {
    case SPT_COLOR:
    case SPT_DITHER_COLOR:
      return MStrPrint("{%s};42",colors[i]);
    case SPT_THICK:
      return MStrPrint("{%d*3-4.75};42",i);
    case SPT_PLANAR_SYMMETRY:
    case SPT_LINE:
    case SPT_ARROW:
      return MStrPrint("{(%d,-3),(6+%d,0x10)};42",i-5,i);
    case SPT_TRANSFORM_ON:
    case SPT_TRANSFORM_OFF:
      return MStrPrint("{%d>2};42",i);
    case SPT_PT:
    case SPT_SHIFT:
      return MStrPrint("{(%d,-7.75)};42",i*1000000001);
    case SPT_POLYPT:
      st=CAlloc(256);
      StrCpy(st,"{(1,-2),");
      n=8+i*17;
      for (k=0;k<n;k++) st[k+8]='0'+((k+i)&7);
      StrCpy(st+n+8,"8x9};42");
      return st;
    case SPT_POLYLINE:
      return MStrPrint("{(3,%d),(0,8),(1,9),(4,0),(-1,7),};42",i);
    case SPT_RECT:
    case SPT_ROTATED_RECT:
      if (i&1) return MStrPrint("{(-1,8):(%d,-12)};42",i);
      return MStrPrint("{(0,7):(8,9),%s};42",angles[i]);
    case SPT_CIRCLE:
      return MStrPrint("{(3,-2):%d*11};42",i);
    case SPT_ELLIPSE:
      return MStrPrint("{(-1,2):(8,9),%s};42",angles[i]);
    case SPT_POLYGON:
      return MStrPrint("{%d,(1,0):(8,9),%s};42",i+3,angles[i]);
    case SPT_BSPLINE2...SPT_BSPLINE3_CLOSED:
      return MStrPrint("{(3,%d,1),(0,8,2),(1,9,3),(4,0,5),"
                       "(-1,7,8),%d};42",i,i&1);
    case SPT_FLOOD_FILL:
    case SPT_FLOOD_FILL_NOT:
      return MStrPrint("{(-4,%d),%d};42",i,i&1);
    case SPT_BITMAP:
      st=CAlloc(256);
      n=1+12*i;
      StrPrint(st,"{(-2,3):(%d,2),\n",n);
      k=StrLen(st);
      n=2*((n+7)&~7);
      for (;n>0;n--) st[k++]=pixels[n%12];
      StrCpy(st+k,"};42");
      return st;
    case SPT_MESH:
    case SPT_SHIFTABLE_MESH:
      if (i&1) st="TRUE,(-1,2,3):";
      else st="FALSE,";
      return MStrPrint("{%s(0,0,0),(2,0,0),(2,2,0),(0,2,0):"
                       "(%s,0,1,2),(BLUE,0,2,3)};42",st,colors[i]);
    case SPT_TEXT...SPT_TEXT_DIAMOND:
      return MStrPrint("{(%d,0),\"say \\\"hi\\\"\\n\" \"next\"};42",i);
  }
  return NULL;
}

// Detect when LexFilePop released the input without touching a freed doc.
I64 CodecMark(CDoc *doc)
{
  Free(doc->dollar_buf);
  doc->dollar_buf_size=32768;
  doc->dollar_buf=MAlloc(doc->dollar_buf_size);
  return TaskMemUsed;
}

U0 CodecCase(I64 j,I64 i)
{
  U8 *src=CodecInput(j,i),*st,*p;
  I64 *a=codec_data[j][i],n,size,before;
  CCmpCtrl *cc=CmpCtrlNew(src,CCF_DONT_FREE_BUF);
  CDoc *doc=DocNew;
  CDocEntry *de;
  CSprite *sp;
  Lex(cc);
  sp=(*codec_parse)(cc,j);
  a[0]=cc->token;
  a[1]=!sp->next && !sp->last;
  a[2]=(*codec_size)(sp);
  a[3]=CodecHash(&sp->start,a[2]);
  Lex(cc);
  a[4]=cc->cur_i64;
  CmpCtrlDel(cc);
  Free(src);
  if (i&2) sp->type|=SPF_SEL;
  doc->flags|=DOCF_PLAIN_TEXT_TABS|DOCF_NO_CURSOR;
  (*codec_write)(doc,sp);
  Free(sp);
  de=doc->head.next;
  while (de!=&doc->head) {
    a[5]++;
    a[6]=a[6]*31+de->type;
    de=de->next;
  }
  st=DocSave(doc,&n);
  a[7]=n;
  if (n<=512) MemCpy(codec_src[j][i],st,n);
  Free(st);
  before=CodecMark(doc);
  p=Code2Sprite(doc,&size);
  a[1]|=ToBool(before-TaskMemUsed>16384)<<1;
  a[8]=size;
  if (p) {
    a[9]=CodecHash(p,size);
    doc=DocNew;
    doc->flags|=DOCF_PLAIN_TEXT_TABS|DOCF_NO_CURSOR;
    Sprite2Code(doc,p);
    st=DocSave(doc,&n);
    a[10]=n;
    a[11]=CodecHash(st,n);
    Free(st);
    Free(p);
    DocDel(doc);
  }
}

// The standalone reader allocates the bytes present in the source. Only
// inspect those bytes, even if the size in the header would imply more.
U0 CodecBitmap(I64 i)
{
  static I64 widths[8]={1,3,4,8,9,10,16,24},counts[8]={0,2,7,8,24,31,32,9};
  I64 *a=codec_data[0][i],n=counts[i],k;
  U8 src[128];
  CCmpCtrl *cc;
  CSprite *sp;
  StrPrint(src,"{(-2,3):(%d,1),",widths[i]);
  k=StrLen(src);
  MemSet(src+k,'E',n);
  StrCpy(src+k+n,"};42");
  cc=CmpCtrlNew(src,CCF_DONT_FREE_BUF);
  Lex(cc);
  sp=(*codec_parse)(cc,SPT_BITMAP);
  a[4]=cc->token;
  a[5]=(*codec_size)(sp);
  a[6]=sp->pwhu.width;
  a[7]=MSize(sp);
  if (a[7]>=offset(CSprite.start)+sizeof(CSpritePtWHU8s)+n)
    a[8]=CodecHash(&sp->pwhu.u,n);
  Free(sp);
  CmpCtrlDel(cc);
}

I64 codec_inout;

U0 CodecErrors(I64 i)
{
  static U8 *ok[8]={"","Pt","// comment\n","Pt{(1,2)};Color",
                     "Color{RED};","Transform{ON};","Pt{}","Thick{codec_inout};"};
  static U8 *bad[8]={"{(0,1)}","{(1,2);","{(1,2)}!","{(1,2),};",
                      "{(1,2)}42","{(1,2)0};","{(1,2),0};","{(1,2)}("};
  CDoc *doc=DocNew,*errors=DocNew,*old=DocPut;
  CCmpCtrl *cc;
  I64 *a=codec_data[0][i],n,before;
  U8 *p;
  Fs->put_doc=errors;
  DocPrint(doc,"%s",ok[i]);
  before=CodecMark(doc);
  codec_inout=42;
  p=Code2Sprite(doc,&codec_inout);
  n=codec_inout;
  a[0]=!!p;
  a[1]=n;
  if (p) a[2]=CodecHash(p,n);
  a[3]=before-TaskMemUsed>16384;
  if (!a[3]) DocDel(doc);
  Free(p);
  doc=DocNew;
  DocRst(errors,TRUE);
  cc=CmpCtrlNew(bad[i],CCF_DONT_FREE_BUF);
  Lex(cc);
  a=codec_data[30][i];
  try {
    Free((*codec_parse)(cc,SPT_PT));
  } catch {
    a[0]=Fs->except_ch;
    Fs->catch_except=TRUE;
  }
  a[1]=cc->token;
  a[2]=cc->error_cnt;
  CmpCtrlDel(cc);
  DocRst(errors,TRUE);
  DocPrint(doc,"Color{CYAN}; Pt%s 0; Pt{(1,2)};",bad[i]);
  a=codec_data[31][i];
  n=42;
  p=Code2Sprite(doc,&n);
  a[0]=!!p;
  a[1]=n;
  Free(p);
  if (DocLock(doc)) {
    a[2]=1;
    DocUnlock(doc);
  }
  p=DocSave(errors);
  a[3]=!!StrMatch("Expecting",p);
  Free(p);
  Fs->put_doc=old;
  DocDel(doc);
  DocDel(errors);
}

U0 CodecTime()
{
  U8 data[2200],*p;
  I64 i,k;
  CSprite *sp=data-offset(CSprite.start);
  CDoc *doc;
  F64 t;
  for (k=0;k<2;k++) {
    MemSet(data,0,sizeof(data));
    if (k) {
      sp->type=SPT_POLYPT;
      sp->npu.num=3000;
      MemSet(&sp->npu.u,0x53,1125);
    } else {
      sp->type=SPT_BITMAP;
      sp->pwhu.width=64;
      sp->pwhu.height=32;
      MemSet(&sp->pwhu.u,6,2048);
    }
    for (i=0;i<3;i++) {
      doc=DocNew;
      t=tS;
      Sprite2Code(doc,data);
      codec_times[k*3+i]=ToI64((tS-t)*1000000);
      if (k) {
        t=tS;
        p=Code2Sprite(doc);
        codec_times[6+i]=ToI64((tS-t)*1000000);
        Free(p);
      }
      if (!k) DocDel(doc);
    }
  }
}

U0 CodecRun()
{
  I64 i,j;
  MemSet(codec_data,0,sizeof(codec_data));
  MemSet(codec_src,0,sizeof(codec_src));
  codec_parse=CodecAddress("Code2SpriteElem");
  codec_write=CodecAddress("SpriteElem2Code");
  codec_size=CodecAddress("SpriteElemSize");
  for (i=0;i<8;i++) {
    CodecErrors(i);
    CodecBitmap(i);
    for (j=1;j<30;j++) CodecCase(j,i);
  }
  CodecTime;
  "CODECDATA %X %X %X\n",codec_data,codec_src,codec_times;
}

// Pass the original WaterRock frame table through the text editor.
I64 rock_sizes[4][3];
U8 rock_text[4][8192],rock_bytes[4][2048];

U0 CodecRock(U8 *path)
{
  CHashGlblVar *var;
  U8 **imgs,*p,*st;
  I64 i,n,size;
  CDoc *doc;
  if (!ExeFile2(path,CCF_JUST_LOAD)) return;
  var=HashFind("imgs",Fs->hash_table,HTT_GLBL_VAR);
  if (!var) return;
  imgs=var->data_addr;
  MemSet(rock_text,0,sizeof(rock_text));
  MemSet(rock_bytes,0,sizeof(rock_bytes));
  for (i=0;i<4;i++) {
    doc=DocNew;
    doc->flags|=DOCF_PLAIN_TEXT_TABS|DOCF_NO_CURSOR;
    rock_sizes[i][0]=SpriteSize(imgs[i]);
    Sprite2Code(doc,imgs[i]);
    st=DocSave(doc,&n);
    p=Code2Sprite(doc,&size);
    if (!p || n>8192 || size>2048) return;
    rock_sizes[i][1]=n;
    rock_sizes[i][2]=size;
    MemCpy(rock_text[i],st,n);
    MemCpy(rock_bytes[i],p,size);
    Free(p);
    Free(st);
  }
  "ROCKDATA %X %X %X\n",rock_sizes,rock_text,rock_bytes;
}
