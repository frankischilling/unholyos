// Terry A. Davis's Adam/DolDoc/DocPopUp.HC uses the selected entry's
// original bits even when adjacent labels round to the same text.
U0 PopUpRangeProbe()
{
  I64 checks=0;
  F64 linear,factor,logarithmic;
  if (PopUpRangeI64(-7,3,3,"Signed choices\n")==-4)
    checks|=1;
  linear=PopUpRangeF64(1.0,1.5,0.25,"%.0f","Rounded choices\n");
  if (linear(U64)==0x3FF4000000000000)
    checks|=2;
  factor=PopUpRangeF64Exp(0.5,4.0,2.0,,"Factor choices\n");
  if (factor(U64)==0x3FF0000000000000)
    checks|=4;
  logarithmic=PopUpRangeF64Log(1.0,8.0,4,,"Log choices\n");
  // Exp(Ln(8)/3) lands one binary64 value below two on the original DVD.
  if (logarithmic(U64)==0x3FFFFFFFFFFFFFFF)
    checks|=8;
  if (PopUpPickLst("Primary name\0@Alias name\0Next name\0")==0)
    checks|=16;
  if (PopUp2("First",13,"Second",-19,"Button choices\n")==-19)
    checks|=32;
  "Range probe %X %X %X %X DONE\n",checks,linear,factor,logarithmic;
}

PopUpRangeProbe;
