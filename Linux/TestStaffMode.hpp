#pragma once

static std::vector<std::string> StaffExitLines(const std::string &doc)
{
  const std::regex trace(
      R"((?:^|\n)((?:&Exit)\+0x[0-9a-fA-F]{4}(?::[^:\r\n]+){5})\r?(?=\n|$))");
  std::vector<std::string> lines;
  for (std::sregex_iterator it(doc.begin(),doc.end(),trace),end;it!=end;++it)
    lines.push_back((*it)[1].str());
  return lines;
}

static int TestStaffMode(const char *qemu,const fs::path &image,
                         const fs::path &dir,bool reference,bool boot_enabled)
{
  try {
    fs::create_directories(dir);
    const auto *accel=reference?nullptr:std::getenv("FRAME_ACCEL");
    CMonitor vm(qemu,image,dir,FrameMachine(accel),"512",false,{},false,true);
    vm.Connect(accel);
    const auto boot=reference?std::string{}:vm.Boot(dir/"serial.log");
    CCharacterGraphicsTest test{.vm=vm,.dir=dir,.boot=boot,.reference=reference,
        .tic=false,.breaks=false,.screen_capture=false,.spline=false,
        .flood_fill=false,.blot=false,.sprite_flood=false,.music_demo=false,
        .text_probes={},.module_files={},.memory_limit=0x20000000,
        .startup_output={},.stock=CStockStartup::None,.desktop=CDesktopTest::None};
    if (reference || boot.find("text base ")!=std::string::npos)
      test.WaitDesktop("T:/Home>");
    else {
      // The distribution DVD runs Once before the terminal accepts commands.
      vm.ResetDeadline(150s);
      test.base=ReadPhysical<1>(vm,ReadBootExport(vm,"gr")+
                               offsetof(CGrGlbls,text_base))[0];
      Check(test.in_memory(test.base,sizeof(CCharacterGraphicsTest::Cells)),
            "Invalid text buffer");
      test.wait_text("Install onto hard drive (y or n)?");
      test.key("n");
      test.wait_text("Take Tour(y or n)?");
      test.key("n");
      test.wait_text("Take Tour(y or n)? NO");
      test.wait_text("T:/Home>");
    }

    test.prepare_graphics_upload();
    test.cmd("I64 staff_n;U8 *staff_doc;CTask *staff_worker;");
    test.cmd(R"("STAFF %s %X %X %X\n","slots",&staff_doc,&staff_n,&sys_staff_mode_flag;)");
    const auto slots=test.addresses("STAFF slots ",{8,8,1});
    Check(ReadPhysical<1>(vm,slots[2],'b')[0]==boot_enabled,
          "Unexpected StaffMode boot flag");
    test.cmd("sys_staff_mode_flag=0;");
    test.cmd("I64 staff_runs=0,staff_word;");
    test.cmd("U0 StaffInner(I64 x){staff_runs++;if(x)Exit;}");
    test.cmd("U0 StaffOuter(I64 x){U8 *p=&Fs->stk->stk_base;StaffInner(x);"
             "staff_word=*(p+Fs->stk->stk_size)(U64 *);}");

    auto capture=[&](std::string_view stage) {
      test.cmd("staff_doc=DocSave(DocPut(adam_task),&staff_n);");
      test.cmd("\"Staff log %s\\n\",\""+std::string(stage)+"\";");
      test.wait_text("Staff log "+std::string(stage));
      const auto address=ReadPhysical<1>(vm,slots[0])[0];
      const auto size=ReadPhysical<1>(vm,slots[1])[0];
      Check(size && size<0x100000 && test.in_memory(address,size),
            "Invalid Adam document extent");
      const auto path=dir/(std::string(stage)+".dd");
      vm.Command(R"({"execute":"pmemsave","arguments":{"val":)"+
                 std::to_string(address)+R"(,"size":)"+std::to_string(size)+
                 R"(,"filename":")"+path.string()+R"("}})");
      Check(fs::file_size(path)==size,"Incomplete Adam document capture");
      test.cmd("Free(staff_doc);");
      return StaffExitLines(ReadText(path));
    };
    auto run_worker=[&](bool explicit_exit) {
      test.cmd(explicit_exit?"staff_worker=Spawn(&StaffOuter,1);"
                            :"staff_worker=Spawn(&StaffOuter,0);");
      test.cmd("DeathWait(&staff_worker);");
    };

    const auto initial=capture("initial");
    run_worker(true);
    Check(capture("disabled")==initial,"Disabled StaffMode added a trace");
    test.cmd("sys_staff_mode_flag=1;");
    run_worker(true);
    const auto explicit_trace=capture("explicit");
    Check(explicit_trace.size()==initial.size()+1 &&
          std::equal(initial.begin(),initial.end(),explicit_trace.begin()),
          "Explicit Exit did not add one StaffMode trace");
    const std::regex nested(
        R"(^&Exit\+0x[0-9a-fA-F]{4}:([^:]+):([^:]+):&Exit\+0x[0-9a-fA-F]{4}:0:0$)");
    std::smatch frames;
    Check(std::regex_match(explicit_trace.back(),frames,nested) &&
          frames[1]!="0" && frames[2]!="0","Missing nested caller frames");
    run_worker(false);
    const auto return_trace=capture("returned");
    Check(return_trace.size()==explicit_trace.size()+1 &&
          std::equal(explicit_trace.begin(),explicit_trace.end(),return_trace.begin()),
          "Task return did not add one StaffMode trace");
    const auto &line=return_trace.back();
    Check(line.ends_with(":0:0:0:0"),"Task return had extra caller frames");
    const auto start=line.find(':')+1;
    test.cmd(R"("Staff %s %p END\n","word",staff_word;)");
    test.wait_text("Staff word "+line.substr(start,line.find(':',start)-start)+" END");
    test.cmd("sys_staff_mode_flag=0;");
    run_worker(false);
    Check(capture("reset")==return_trace,"Reset StaffMode added a trace");
    test.cmd(R"("Staff %s %d\n","workers",staff_runs;)");
    test.wait_text("Staff workers 4");
    std::cout<<explicit_trace.back()<<'\n'<<return_trace.back()<<'\n';
    std::cout<<"StaffMode logged explicit Exit and task return\n";
    test.upload(fs::absolute("Linux/Fixtures/StaffFrames.HC"),true,true,true);
    test.wait_text("Staff frames FF DONE");
    std::cout<<"Staff frames FF DONE\n";
    vm.Quit();
    return 0;
  } catch (const std::exception &error) {
    std::cerr<<error.what()<<'\n'<<"Evidence: "<<dir<<'\n';
    return 1;
  }
}
