U0 FloatPointerOrderAOTProbe()
{
  "FP order compile %d\n",Cmp("::/FloatPointerOrderProbe.HC",,"B:/FPOrder.BIN.Z");
  "FP order load %d\n",!!Load("B:/FPOrder.BIN.Z",LDF_SILENT);
}

FloatPointerOrderAOTProbe;
