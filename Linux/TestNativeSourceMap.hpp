#pragma once

inline void CCharacterGraphicsTest::RunNativeSourceMap()
{
  if (reference) {
    const auto fixture = fs::absolute("Linux/Fixtures/NativeSourceMapProbe.HC");
    upload(fixture, false, false);
    cmd("FileWrite(\"B:/NativeSourceMapProbe.HC\",cgprobe," +
        std::to_string(fs::file_size(fixture)) + ");Free(cgprobe);");
    cmd(R"hc(ExeFile2("B:/NativeSourceMapProbe.HC");0;)hc");
  } else
    cmd(R"hc(ExeFile2("::/UnholyCPPMapProbe.HC");0;)hc");
  cmd(reference ? "NativeMapProbe(TRUE);0;" : "NativeMapProbe;0;");
  if (!reference)
    wait_text_at_column("Assembly labels 2",1,"Assembly name or instruction line changed");
  wait_text_at_column("Native boot maps F", 1, "Boot source map lookup failed");
  cmd("NativeMapOpen;0;");
  const auto source = reference ? "I64 Cmp(U8 *filename" : "CExeResult ExePutS(";
  wait_text(source);
  snapshot("native-map-editor");
  key("shift-esc");
  wait_text_at_column("Native source editor 1", 1);
  wait([&](const Cells &cells) {
    const auto screen = visible(cells);
    return screen.find(source) == std::string::npos &&
           screen.find(prompt) != std::string::npos;
  }, "Source editor did not return to the prompt");
  if (!reference) {
    cmd(R"hc(ExeFile2("::/PrivateMapProbe.HC");0;)hc");
    wait_text_at_column("Private source maps 3F 3F 1 DONE",1,"Wrong C++ call target");
    auto open_body=[&](const char *address,const char *definition) {
      cmd(std::string(R"hc("Body opened %d\n",Ed("AD:)hc")+address+",1\");0;");
      wait_text(definition);
      key("shift-esc");
      wait_text_at_column("Body opened 1",1);
      cmd("DocClear(,1);0;");
    };
    open_body("private_kpc+1","FileReadGuestCpp(");
    open_body("private_cpc+1","ExePutSCpp(");
    cmd(R"hc(ExeFile2("::/SpawnCallers.HC");0;)hc");
    wait_text_at_column("Spawn callers 7 1 DONE",1,"Task exception lost its mapped callers");
    open_body("spawn_job_pc","RaiseHolyCEntry(0x65726F43746C754DULL)");
    open_body("spawn_que_pc","HOLYC_CPP SpawnQueHC,SpawnQue,");
    open_body("spawn_pc","HOLYC_CPP SpawnHC,Spawn,");
    cmd(R"(CHashFun *bf=HashFind("GrBlot",Fs->hash_table,HTT_FUN);0;)");
    cmd(R"(I64 bp=bf->dbg_info(U32 *)[2];0;)");
    cmd(R"(U8 *bn=SrcFileName(bp,64);0;)");
    cmd(R"(Bool bok=bn && !StrCmp(bn+2,"/Adam/Gr/GrBitMap.HC");0;)");
    cmd(R"("Bitmap source map %d\n",bok && SrcLineNum(bp,64)>0;0;)");
    wait_text_at_column("Bitmap source map 1", 1);
    cmd("Free(bn);0;");
    cmd(R"hc(ExeFile2("::/KeySourceProbe.HC");0;)hc");
    // The guest reopens the full editor source for each of the 120 links.
    wait_text_at_column("Key sources 1FF 120 DONE",1,
                        "Key descriptions opened the wrong source lines",600);
    cmd(R"hc("Key editor %d\n",Ed(key_source_link);Free(key_source_link);0;)hc");
    wait_text("Char  /'");
    key("shift-esc");
    wait_text_at_column("Key editor 1",1);
    cmd(R"hc(ExeFile2("::/KeyMapTargets.HC");0;)hc");
    wait_text_at_column("Key targets 3F FF 84 DONE",1,"Key handler groups or printable maps changed");
    cmd(R"hc(ExeFile2("::/KeyTargetLines.HC");0;)hc");
    wait_text_at_column("Key rows 84 DONE",1,"Key descriptions shared a source line");
  }
  if (reference)
    upload(fs::absolute("Linux/Fixtures/FunctionSizeProbe.HC"),true);
  else
    cmd(R"hc(DocClear(,1);ExeFile2("::/FunctionSizeProbe.HC");0;)hc");
  wait_text_at_column("Function sizes 3FF DONE",1,"Function size disagrees with the instruction map");
  snapshot("function-sizes");
  std::cout << "Boot source maps resolved kernel and compiler addresses and opened source\n"
            << "Function sizes matched the maps and preserved undefined sizes\n";
}
