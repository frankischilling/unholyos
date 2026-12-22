// Terry A. Davis's Adam/Gr/GrComposites.HC and GrPrimatives.HC.
#ifaot
extern class CMeshTri;
import U0 DCFill(CDC *dc,CColorROPU32 val);
import Bool GrTextBox3(CDC *dc,I64 x,I64 y,I64 z,U8 *s,I64 border=2);
import Bool GrTextDiamond3(CDC *dc,I64 x,I64 y,I64 z,U8 *s,I64 border=2);
import I64 Gr3Mesh(CDC *dc,I64 n,CD3I32 *p,I64 cnt,CMeshTri *tri);
import I64 GrPrint3(CDC *dc,I64 x,I64 y,I64 z,U8 *fmt,...);
import I64 GrVPrint3(CDC *dc,I64 x,I64 y,I64 z,U8 *fmt,...);
#endif

CHeapCtrl *composite_empty;
I64 composite_calls;

U0 CompositeTransform(CDC *dc,I64 *x,I64 *y,I64 *z)
{
  if (dc && x && y && z)
    composite_calls++;
  Fs->data_heap=composite_empty;
}

U0 GrCompositeProbe()
{
  CDC *dc=DCNew(64,32),*copy=DCNew(64,32);
  CHeapCtrl *save=Fs->data_heap,*temp=HeapCtrlInit(,Fs,save->bp);
  CBlkPool *bp=CAlloc(sizeof(CBlkPool));
  CD3I32 p[3];
  I64 i,bits=0,flags=dc->flags,bytes=dc->width_internal*dc->height;
  Bool single=SingleUser(TRUE),raw=Raw(TRUE);
  composite_empty=HeapCtrlInit(,Fs,bp);
  MemSet(p,0,sizeof(p));
  DCFill(dc,WHITE);
  dc->color=BLUE;
  dc->transform=&CompositeTransform;
  for (i=0;i<9;i++) {
    composite_calls=0;
    dc->flags=flags;
    if (i==2 || 4<=i<=7) dc->flags|=DCF_TRANSFORMATION;
    if (i==3 || i==6 || i==8) dc->flags|=DCF_SYMMETRY;
    try {
      if (4<=i<=6) Fs->data_heap=temp;
      else Fs->data_heap=composite_empty;
      switch (i) {
        case 0: GrTextBox3(dc,8,8,0,"A"); break;
        case 1: GrTextDiamond3(dc,24,16,0,"B"); break;
        case 2:
        case 3:
        case 6: Gr3Mesh(dc,3,p,0,NULL); break;
        case 4: GrPrint3(dc,8,8,0,"%s","C"); break;
        case 5: GrVPrint3(dc,8,8,0,"%s","D"); break;
        case 7:
        case 8: Gr3Mesh(dc,0,NULL,0,NULL); break;
      }
      Fs->data_heap=save;
    } catch {
      Fs->data_heap=save;
      if (Fs->except_ch=='OutMem' && !composite_empty->used_u8s &&
          composite_calls==(4<=i<=6)+2*(i==6))
        bits|=1<<i;
      Fs->catch_except=TRUE;
    }
  }
  dc->flags=flags;
  DCFill(copy,WHITE);
  copy->color=BLUE;
  if (!MemCmp(dc->body,copy->body,bytes)) bits|=512;
  // The first glyph writes into the source string on the first bitmap.
  DCFill(dc,WHITE);
  StrCpy(dc->body+64,"ABC%");
  dc->body[64+8]=0;
  MemCpy(copy->body,dc->body,bytes);
  if (GrTextBox3(dc,0,0,0,dc->body+64) && GrTextBox3(copy,0,0,0,"ABC%") &&
      !MemCmp(dc->body,copy->body,bytes))
    bits|=1024;
  if (GrPrint3(dc,1,1,0,"%d %s %X",17,"Ok",10)==7 &&
      GrVPrint3(dc,0,0,0,"AB")==2)
    bits|=2048;
  HeapCtrlDel(temp);
  HeapCtrlDel(composite_empty);
  Free(bp);
  Raw(raw);
  SingleUser(single);
  DCDel(copy);
  DCDel(dc);
  "Composite heap %X DONE\n",bits;
}
GrCompositeProbe;
