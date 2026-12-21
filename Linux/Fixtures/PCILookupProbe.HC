Bool LookupMatches(CDoc *doc,I64 m,I64 d,U8 *vendor,U8 *device)
{
  U8 *v,*n;
  Bool ok;
  PCILookUpSingle(doc,m,d,&v,&n);
  ok=!StrCmp(v,vendor) && !StrCmp(n,device) && v!=n;
  Free(v);
  Free(n);
  return ok;
}

U0 PCILookupProbe()
{
  CDoc *doc=DocNew;
  CPCIDev *first,*last;
  I64 mask=0;
  doc->flags|=DOCF_NO_CURSOR;
  DocPrint(doc,";ABC\tComment\nA\nABCD\tVendor\n\t0001\tFirst\n"
               "\t0aB2\tSecond\nCAFE\tOther\n\t0002\tElsewhere\n"
               "12Z4\tPartial\n\tFfFf0\tLong\n");
  if (LookupMatches(doc,0xABCD,1,"Vendor","First")) mask|=1;
  if (LookupMatches(doc,0xABCD,0xAB2,"Vendor","Second")) mask|=2;
  if (LookupMatches(doc,0xABCD,2,"Vendor","Unknown")) mask|=4;
  if (LookupMatches(doc,0xCAFE,2,"Other","Elsewhere")) mask|=8;
  if (LookupMatches(doc,0,1,"Unknown","Unknown")) mask|=16;
  if (LookupMatches(doc,0x10000ABCD,1,"Unknown","Unknown")) mask|=32;
  if (LookupMatches(doc,0xABCD,-65535,"Vendor","Unknown")) mask|=64;
  if (LookupMatches(doc,0x12,0xFFFF,"Partial","Long")) mask|=2048;
  if (LookupMatches(doc,0xA,0,"Unknown","Unknown")) mask|=4096;
  DocDel(doc);
  if (!StrCmp(PCI_DEV_FILE,"::/Misc/PCIDevices.DD.Z")) mask|=128;
  doc=DocRead(PCI_DEV_FILE,DOCF_PLAIN_TEXT|DOCF_NO_CURSOR);
  if (LookupMatches(doc,0x8086,0x1237,"Intel Corporation",
                    "82440LX/EX PCI & Memory")) mask|=256;
  DocDel(doc);
  PCILookUpDevs;
  first=dev.pci_head.next;
  last=dev.pci_head.last;
  if (first!=&dev.pci_head && first->vendor==PCIReadU16(0,0,0,0) &&
      first->dev_id==PCIReadU16(0,0,0,2) && first->last==&dev.pci_head &&
      last->next==&dev.pci_head) mask|=512;
  PCILookUpDevs;
  if (first==dev.pci_head.next && last==dev.pci_head.last) mask|=1024;
  "PCI lookup %X DONE\n",mask;
}

PCILookupProbe;
