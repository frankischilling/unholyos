#assert IOAPICID==0 && IOAPICVER==1 && IOAPICARB==2

U64 pci_probe_gate[8];
U32 pci_probe_route[8];
U8 pci_probe_selector;
U8 *pci_probe_names[4]={"IntMy40","IntMy41","IntMy42","IntMy43"};

U0 PCIProbeSave()
{
  U8 *sel=dev.uncached_alias+IOAPIC_REG;
  U32 *data=dev.uncached_alias+IOAPIC_DATA;
  I64 i;
  pci_probe_selector=*sel;
  MemCpy(pci_probe_gate,dev.idt+2*I_USER,8*sizeof(U64));
  for (i=0;i<8;i++) {
    *sel=IOREDTAB+i;
    pci_probe_route[i]=*data;
  }
  *sel=IOAPICVER;
  "PCI before %X %d\n",*data,mp_cnt;
  *sel=pci_probe_selector;
}

U0 PCIProbeCheck()
{
  U8 *sel=dev.uncached_alias+IOAPIC_REG;
  U32 *data=dev.uncached_alias+IOAPIC_DATA;
  CHash *entry;
  I64 i,mask=0,cpu=0;
  if (mp_cnt>1)
    cpu=1;
  for (i=0;i<4;i++) {
    *sel=IOREDTAB+2*i;
    if ((*data&0x1BFFF)==0x10000+I_USER+i)
      mask|=1<<i;
    *sel=IOREDTAB+2*i+1;
    if (*data>>24==dev.mp_apic_ids[cpu])
      mask|=1<<(i+4);
    entry=HashFind(pci_probe_names[i],Fs->hash_table,HTT_FUN);
    if (entry && HashVal(entry)==IntEntryGet(I_USER+i) &&
        (dev.idt[2*(I_USER+i)]>>40&0xFF)==0x8E)
      mask|=1<<(i+8);
  }
  if (!progress1 && !progress2 && !progress3 && !progress4)
    mask|=0x1000;
  "PCI after %X\n",mask;
  MemCpy(dev.idt+2*I_USER,pci_probe_gate,8*sizeof(U64));
  for (i=0;i<4;i++) {
    *sel=IOREDTAB+2*i+1;
    *data=pci_probe_route[2*i+1];
    *sel=IOREDTAB+2*i;
    *data=pci_probe_route[2*i];
  }
  *sel=pci_probe_selector;
}
