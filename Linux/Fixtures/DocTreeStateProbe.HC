// Check the insertion point and path rules in Terry A. Davis's DocTree.HC.
public U0 DocTreeStateProbe()
{
  CDoc *doc=DocNew;
  CDocEntry *tree,*start,*end,*parent,*first;
  I64 bits=0;

  doc->head.x=7;
  doc->head.y=13;
  doc->head.page_line_num=27;
  doc->head.settings.indent=9;
  doc->settings_head.dft_text_attr=0x5E;
  if (DocTreeMake(doc,"/Root//One") &&
      DocTreeFind(doc,"Root/One",&tree,&start,&end) &&
      tree->x==7 && tree->y==13 && tree->page_line_num==27 &&
      tree->settings.indent==9 && tree->next->type==(DOCT_NEW_LINE|0x5E00) &&
      doc->cur_entry==end && !doc->cur_col)
    bits|=1;
  first=tree;

  if (DocTreeFind(doc,"Root",,,&parent)) {
    parent->x=19;
    parent->y=87;
    parent->page_line_num=99;
    parent->settings.indent=5;
    if (DocTreeMake(doc,"Root/Two") &&
        DocTreeFind(doc,"/Root/Two/",&tree,&start,&end) &&
        tree->x==19 && tree->y==87 && tree->page_line_num==99 &&
        tree->settings.indent==5 && tree->next->type==(DOCT_NEW_LINE|0x5E00) &&
        end->next==parent && doc->cur_entry==end)
      bits|=2;
  }
  if (!DocTreeMake(doc,"Root/One") &&
      DocTreeFind(doc,"Root/One",&tree,&start,&end) &&
      tree==first && doc->cur_entry==end &&
      !DocTreeFind(doc,"Root/One//",&tree,&start,&end) &&
      tree==doc && start==doc && end==doc)
    bits|=4;
  if (!DocTreeFind(doc,"Root/On") && !DocTreeFind(doc,"Root/OneMore") &&
      !DocTreeFind(doc,"root/One") && !DocTreeFind(doc,"///") &&
      DocTreeFind(doc,"///Root///Two/"))
    bits|=8;
  DocDel(doc);

  doc=DocNew;
  first=DocPrint(doc,"$$TR+C,\"Loose\"$$\n");
  if (!DocTreeFind(doc,"Loose",&tree,&start,&end) &&
      tree==first && start==doc && end==doc)
    bits|=16;
  if (!DocTreeWrite(doc,"Loose",FALSE,"one") &&
      doc->head.last->type_u8==DOCT_TEXT && !StrCmp(doc->head.last->tag,"one"))
    bits|=32;
  if (!DocTreeAppend(doc,"Loose",FALSE,"two") &&
      doc->head.last->type_u8==DOCT_TEXT && !StrCmp(doc->head.last->tag,"two") &&
      doc->cur_entry==doc)
    bits|=64;
  DocDel(doc);

  doc=DocNew;
  doc->flags|=DOCF_PLAIN_TEXT;
  if (DocTreeMake(doc,"Plain") && !doc->cur_entry &&
      doc->head.next->type_u8==DOCT_TEXT &&
      !StrCmp(doc->head.next->tag,"$$TR+C,\"Plain\"$$") &&
      !StrCmp(doc->head.last->tag,"$$ID,-2$$"))
    bits|=128;
  doc->cur_entry=doc;
  DocDel(doc);
  "Tree state %X DONE\n",bits;
}

DocTreeStateProbe;
