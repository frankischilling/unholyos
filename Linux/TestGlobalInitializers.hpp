#pragma once

static void VerifyGlobalInitializers(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(240s);
  test.enter_setup("WinMax;AutoComplete(0);");
  test.enter_setup("CBlkDev *gvbd=BlkDevNextFreeSlot('B',BDT_RAM);");
  test.enter_setup("gvbd->max_blk=511;BlkDevAdd(gvbd,,0,1);Drv('B');");
  test.enter_setup("I64 dsz;U8 *dout;");
  auto write=[&](const std::string &name,std::string_view source) {
    test.enter_setup("FileWrite(\""+name+"\",\""+std::string(source)+"\\n\","+
                     std::to_string(source.size()+1)+");");
  };
  auto command=[&](std::string_view line,std::string_view answer) {
    test.enter_setup(line);
    test.wait_text(answer);
  };
  test.enter_setup("I64 gvself=(&gvself)(I64);");
  command(R"("GV self %d\n",gvself==(&gvself)(I64);)","GV self 1");
  command(R"("GV code heap %d\n",MHeapCtrl(&gvself)==Fs->code_heap;)","GV code heap 1");
  test.enter_setup(R"(CHash *gvrecord=HashFind("gvself",Fs->hash_table,HTT_GLBL_VAR);)");
  command(R"("GV record heap %d\n",MHeapCtrl(gvrecord)==Fs->code_heap;)","GV record heap 1");

  test.enter_setup("U8 *gvtext=CAlloc(128);");
  test.enter_setup(R"(StrCpy(gvtext,"\x23exe {Option(OPTf_GLBLS_ON_DATA_HEAP,1);};\n");)");
  test.enter_setup(R"(CatPrint(gvtext,"I64 gvheap=77;\n");)");
  test.enter_setup(R"(FileWrite("HEAP.HC",gvtext,StrLen(gvtext));Free(gvtext);)");
  test.enter_setup(R"(ExeFile("HEAP.HC");)");
  command(R"("GV heap %d %d\n",gvheap,MHeapCtrl(&gvheap)==Fs->data_heap;)",
          "GV heap 77 1");

  test.enter_setup("extern I64 gvalias;");
  test.enter_setup("I64 GVRead(){return gvalias;}");
  write("ALIAS.HC","I64 gvalias=64 }");
  command(R"("GV alias result %d\n",ExeFile("ALIAS.HC");)","GV alias result 0");
  command(R"("GV alias value %d %d\n",gvalias,GVRead;)","GV alias value 64 64");

  test.enter_setup("class GVPair {I64 a,b;};");
  write("PART.HC","GVPair gvpart={17,MissingGVValue};");
  command(R"("GV part result %d\n",ExeFile("PART.HC");)","GV part result 0");
  command(R"("GV part value %d\n",gvpart.a;)","GV part value 17");

  const auto *demo=test.reference ? "GlblVars.HC.Z" : "GlblVars.HC";
  command(std::string(R"("GV demo %d\n",ExeFile("T:/Demo/)")+demo+R"(");)","GV demo 0");
  test.enter_setup(R"(CHashGlblVar *gvzero=HashFind("g1",Fs->hash_table,HTT_GLBL_VAR);)");
  command(R"(if(gvzero) "GV zero %d %d\n",gvzero->dim.next->cnt,gvzero->size;)",
          "GV zero 0 0");

  test.enter_setup(R"(U8 *gvs="I64 gvl=\n42;\nI64 gvline=73;\n";)");
  test.enter_setup(R"(FileWrite("LINK.HC",gvs,StrLen(gvs));)");
  test.enter_setup(R"(ExeFile("LINK.HC");)");
  test.enter_setup(R"(CHashSrcSym *gvlk=HashFind("gvl",Fs->hash_table,HTT_GLBL_VAR);)");
  command(R"("GV split link %s\n",gvlk->src_link;)","GV split link FL:B:/LINK.HC,1");
  test.enter_setup(R"(gvlk=HashFind("gvline",Fs->hash_table,HTT_GLBL_VAR);)");
  command(R"("GV inline link %s\n",gvlk->src_link;)","GV inline link FL:B:/LINK.HC,3");

  write("SELF.HC","public I64i gvaot=(&gvaot)(I64i);");
  command(R"("GV cmp %d\n",Cmp("SELF.HC",,"SELF.BIN");)","GV cmp 0");
  test.enter_setup(R"(Load("SELF.BIN");)");
  test.enter_setup("CHash *gvload;I64 *gvptr=NULL;");
  test.enter_setup(R"(gvload=HashFind("gvaot",Fs->hash_table,HTT_EXPORT_SYS_SYM);)");
  test.enter_setup("if(gvload)gvptr=HashVal(gvload);");
  command(R"(if(gvptr) "GV loaded %d\n",*gvptr==gvptr(I64);)","GV loaded 1");

  write("FAIL.HC","public I64i gvfail=91 }");
  command(R"("GV fail %d\n",Cmp("FAIL.HC",,"FAIL.BIN");)","GV fail 1");
  command(R"("GV output %d\n",FileFind("FAIL.BIN")==0;)","GV output 1");
  test.enter_setup(R"(CHash *gvbad=HashFind("gvfail",Fs->hash_table,HTT_GLBL_VAR);)");
  command(R"("GV hidden %d\n",gvbad==NULL;)","GV hidden 1");
  test.save_diagnostic("global-initializers.dd");
  std::cout<<"HolyC globals matched declaration visibility, initializer writes and AOT self-reference\n";
}
