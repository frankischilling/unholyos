// Repeat the size-sensitive checks in RuntimeProbe.BIN and DocProbe.BIN.
// The archived TOSB files include the original 16-byte header in their totals.
Bool LayoutMemory()
{
  U8 *src=MAlloc(24,NULL), *zero=CAlloc(9,adam_task);
  I64 *values=src(I64 *);
  CTask *task=Fs;
  Bool ok=MSize(src)==24 && MSize2(src)==24+sizeof(CMemUsed) &&
          MHeapCtrl(src)==task->data_heap &&
          MHeapCtrl(zero)==adam_task->data_heap &&
          MSize(NULL)==0 && MSize2(NULL)==0 && !MHeapCtrl(NULL) &&
          !MAllocIdent(NULL,NULL) && !zero[0] && !zero[8];
  ok=ok && MemSetI64(values,0x0123456789ABCDEF,3)==values+3 &&
           values[0]==0x0123456789ABCDEF && values[2]==values[0] &&
           MemSet(src,0x15A,1)==src+1 && src[0]==0x5A && src[1]==0xCD;
  U8 *copy=MAllocIdent(src,adam_task->code_heap);
  ok=ok && copy!=src && MHeapCtrl(copy)==adam_task->code_heap &&
           copy[0]==0x5A && (copy(I64 *))[2]==values[2];
  values[0]=-8;
  ok=ok && MSize(src+8)==24 && MSize2(src+8)==24+sizeof(CMemUsed) &&
           MHeapCtrl(src+8)==task->data_heap;
  Free(src+8);
  Free(copy);
  Free(zero);
  Free(NULL);
  return ok;
}

Bool LayoutDocString(U8 *owned,U8 *expected)
{
  Bool ok=owned && !StrCmp(owned,expected);
  Free(owned);
  return ok;
}

// DocSize includes the document, find/replace state and dollar buffer.
Bool LayoutDocNew()
{
  CTask *task=Fs;
  I64 before=task->data_heap->used_u8s;
  CDoc *doc=DocNew;
  if (!doc)
    return FALSE;
  Bool ok=doc->doc_signature==DOC_SIGNATURE_VAL &&
      doc->head.type_u8==DOCT_ERROR && doc->head.next==doc && doc->head.last==doc &&
      doc->cur_entry==doc && doc->bin_head.next==&doc->bin_head &&
      doc->win_task==task && doc->mem_task==task && !doc->owning_task &&
      !doc->locked_flags && doc->max_entries==I64_MAX && doc->cur_bin_num==1 &&
      doc->find_replace->scan_fwd && doc->find_replace->match_case &&
      doc->dollar_buf_size==84 && doc->settings_head.page_len==66 &&
      doc->settings_head.dft_text_attr==0xF0 &&
      !StrCmp(doc->filename.name,"~/Tmp.DD.Z") && DocSize(doc)==0x4B8+3*(sizeof(CMemUsed)-16);
  DocDel(doc);
  DocDel(NULL);
  return ok && !DocSize(NULL) && task->data_heap->used_u8s==before;
}

// This line adds nine entries, five tags and one link target.
Bool LayoutDocText()
{
  CTask *task=Fs;
  I64 before=task->data_heap->used_u8s,size;
  U8 *raw="A\tB\r\n$$FG,4$$hi$$$$x$$LK,\"ref\",A=\"FI:::/Doc/X.DD\"$$\nend";
  CDoc *doc=DocNew;
  DocLoad(doc,raw,StrLen(raw));
  CDocEntry *a=doc->head.next,*tab=a->next,*b=tab->next,*cr=b->next,
      *fg=cr->next,*text=fg->next,*link=text->next,*lf=link->next,*end=lf->next;
  Bool ok=doc->cur_entry==a && a->type==0xF000 && a->max_col==1 &&
      tab->type_u8==DOCT_TAB && tab->x==1 && b->x==8 &&
      cr->type_u8==DOCT_NEW_LINE && cr->y==0 &&
      fg->type_u8==DOCT_FOREGROUND && fg->attr==4 && fg->y==1 &&
      text->type==0xF400 && text->max_col==4 && !StrCmp(text->tag,"hi$$x") &&
      link->type==0x8000F41C && link->x==4 && link->max_col==1 &&
      !StrCmp(link->aux_str,"FI:::/Doc/X.DD") &&
      lf->y==1 && end->y==2 && end->next==doc && DocSize(doc)==0x9E8+18*(sizeof(CMemUsed)-16);
  U8 *saved=DocSave(doc,&size);
  ok=LayoutDocString(saved,"A\tB\n$$FG,4$$hi$$$$x$$LK,\"ref\",A=\"FI:::/Doc/X.DD\"$$\nend") &&
      ok && size==0x30;
  DocDel(doc);
  return ok && task->data_heap->used_u8s==before;
}

U0 HeapLayoutProbe()
{
  I64 mask=0;
  if (LayoutMemory) mask|=1;
  if (LayoutDocNew) mask|=2;
  if (LayoutDocText) mask|=4;
  "Heap layout %X DONE\n",mask;
}

HeapLayoutProbe;
