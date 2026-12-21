U0 IntegerPointerAOTProbe()
{
  "IP compile %d\n",Cmp("::/IntegerPointerProbe.HC",,"B:/IP.BIN.Z");
  "IP load %d\n",!!Load("B:/IP.BIN.Z",LDF_SILENT);
}

IntegerPointerAOTProbe;
