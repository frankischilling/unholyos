// UnholyOS only. Copy the address into a detached symbol, never remove
// the definition that the desktop still uses.
Bool ResidentStorage(U8 *name)
{
  I64 used=Fs->data_heap->used_u8s;
  CHashGlblVar *def=HashFind(name,Fs->hash_table,HTT_GLBL_VAR),*g;
  if (!def || !def->data_addr || def->flags&GVF_ALIAS) return FALSE;
  g=CAlloc(sizeof(CHashGlblVar));
  g->type=HTT_GLBL_VAR;
  g->data_addr=def->data_addr;
  g->size=def->size;
  HashDel(g);
  return used==Fs->data_heap->used_u8s &&
    HashFind(name,Fs->hash_table,HTT_GLBL_VAR)==def && HashEntrySize2(def)>def->size;
}

"Resident storage %d %d DONE\n",ResidentStorage("gr"),
    ResidentStorage("fp_old_final_scrn_update");
