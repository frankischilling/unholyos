U0 FunctionPtrCastRejectProbe()
{
  Bool okay=FALSE,old_silent=Silent(TRUE);
  try {
    ExePutS2("U0 CastRejectUnderTest(){I64 target=0;target(I64 (*)(I64))(7);}");
  } catch {
    okay=Fs->except_ch=='Compiler';
    Fs->catch_except=TRUE;
  }
  Silent(old_silent);
  "Direct cast rejected %d DONE\n",okay;
}

FunctionPtrCastRejectProbe;
