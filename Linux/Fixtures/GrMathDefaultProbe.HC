#ifjit
Bool GrMathCount(U8 *aux,I64,I64,I64)
{
  (*aux(I64 *))++;
  return TRUE;
}

U16 gr_math_saved_cw=Fstcw;
Fldcw((gr_math_saved_cw&~0xF00)|0x20);
F64 GrMathSingle() {return 2*0x400921FB54442D18(F64);}
Fldcw((gr_math_saved_cw&~0xF00)|0x220);
F64 GrMathDouble() {return 2*0x400921FB54442D18(F64);}
Fclex;
Fldcw(gr_math_saved_cw);

U0 GrMathDefaultProbe()
{
  I64 count=0;
  RegPoly(&count,0,0,0,12,15,5,&GrMathCount);
  "GrMath defaults %d %016X %016X DONE\n",count,GrMathSingle()(U64),GrMathDouble()(U64);
}

GrMathDefaultProbe;
#else
public I64 *GrMathAOTOffset(I64 code)
{
  switch (code) {
    case 0: return gr_x_offsets;
    case 1: return gr_y_offsets;
    case 2: return gr_x_offsets2;
    default: return gr_y_offsets2;
  }
}
#endif
