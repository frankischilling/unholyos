U0 DefaultHeapPoolProbe()
{
  I64 saved_flags=GetRFlags,used,checks=0;
  CHeapCtrl *hc=HeapCtrlInit(,,NULL);
  CMemBlk *block=NULL;
  U8 *one;
  if (hc && !hc->bp) {
    checks|=1;
    CLI
    used=sys_code_bp->used_u8s;
    one=MAlloc(8192,hc);
    if (one && MHeapCtrl(one)==hc && !hc->bp && hc->alloced_u8s>0 &&
        sys_code_bp->used_u8s==used+hc->alloced_u8s) {
      checks|=2;
      block=hc->next_mem_blk;
    }
    HeapCtrlDel(hc);
    // Deleting the heap can also return the block that held its header.
    if (block && block->mb_signature==MBS_UNUSED_SIGNATURE_VAL &&
        sys_code_bp->used_u8s<=used && !(GetRFlags&0x200))
      checks|=4;
    SetRFlags(saved_flags);
  }
  "Default heap pool %X DONE\n",checks;
}
DefaultHeapPoolProbe;
