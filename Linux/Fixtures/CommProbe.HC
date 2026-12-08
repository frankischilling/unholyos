U8 *comm_saved_irq3=IntEntryGet(0x23),*comm_saved_irq4=IntEntryGet(0x24);

#include "T:/Doc/Comm.HC"

CComm *comm_probe;
U8 comm_saved_mask,comm_saved_lcr,comm_saved_mcr,comm_saved_ier;
U8 comm_saved_lo,comm_saved_hi;

U0 CommProbeInit()
{
  I64 base=0x3F8,res=0,flags=GetRFlags;

  if (comm_ports[1].base==base && comm_ports[2].base==0x2F8 &&
      comm_ports[3].base==0x3E8 && comm_ports[4].base==0x2E8 &&
      IntEntryGet(0x23)==&IRQComm3 && IntEntryGet(0x24)==&IRQComm4)
    res|=1;

  comm_saved_mask=InU8(0x21);
  comm_saved_lcr=InU8(base+3);
  comm_saved_mcr=InU8(base+4);
  OutU8(base+3,0x80);
  comm_saved_lo=InU8(base);
  comm_saved_hi=InU8(base+1);
  OutU8(base+3,3);
  comm_saved_ier=InU8(base+1);

  comm_probe=CommInit8n1(1,115200);
  if (comm_probe==&comm_ports[1] && Bt(&comm_probe->flags,COMf_ENABLED) &&
      comm_probe->RX_fifo->mask==255 && comm_probe->TX_fifo->mask==255 &&
      InU8(base+3)==3 && InU8(base+1)==1 && !(InU8(0x21)&0x18))
    res|=2;
  if ((GetRFlags&0x200)==(flags&0x200))
    res|=4;
  "Comm init %X\n",res;
}

U0 CommProbeTransmit()
{
  static U8 bytes[4]={0xA5,0,0xFF,0x80};

  CommPutBlk(1,bytes,sizeof(bytes));
  CommPrint(1,"%X=%d",0xA5,256);
  "Comm sent %d\n",!FifoU8Cnt(comm_probe->TX_fifo) && InU8(0x3F9)==1;
}

U0 CommProbeReceive()
{
  I64 deadline=cnts.jiffies+JIFFY_FREQ;
  U8 ch;

  while (!FifoU8Rem(comm_probe->RX_fifo,&ch)) {
    if (cnts.jiffies>=deadline) {
      "Comm receive timeout\n";
      return;
    }
    Sleep(1);
  }
  "Comm received %02X\n",ch;
}

U0 CommProbeDone()
{
  I64 base=0x3F8;
  Bool okay;

  comm_probe=CommInit8n1(1,9600);
  PUSHFD
  CLI
  OutU8(base+3,0x80);
  okay=InU8(base)==12 && !InU8(base+1) &&
      !FifoU8Cnt(comm_probe->RX_fifo) && !FifoU8Cnt(comm_probe->TX_fifo);
  OutU8(base,comm_saved_lo);
  OutU8(base+1,comm_saved_hi);
  OutU8(base+3,3);
  OutU8(base+1,comm_saved_ier);
  OutU8(base+4,comm_saved_mcr);
  OutU8(base+3,comm_saved_lcr);
  OutU8(0x21,comm_saved_mask);
  IntEntrySet(0x23,comm_saved_irq3);
  IntEntrySet(0x24,comm_saved_irq4);
  FifoU8Del(comm_probe->RX_fifo);
  FifoU8Del(comm_probe->TX_fifo);
  comm_probe->RX_fifo=comm_probe->TX_fifo=NULL;
  comm_probe->flags=0;
  POPFD
  "Comm restored %d\n",okay && IntEntryGet(0x23)==comm_saved_irq3 &&
      IntEntryGet(0x24)==comm_saved_irq4 && InU8(0x21)==comm_saved_mask;
}

CommProbeInit;
