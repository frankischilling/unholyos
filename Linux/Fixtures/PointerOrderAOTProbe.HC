U0 PointerOrderAOTProbe()
{
  "Pointer order compile %d\n",Cmp("::/PointerOrderProbe.HC",,"B:/Order.BIN.Z");
  "Pointer order load %d\n",!!Load("B:/Order.BIN.Z",LDF_SILENT);
}

PointerOrderAOTProbe;
