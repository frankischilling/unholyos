#pragma once

static void VerifyTaskReport(CCharacterGraphicsTest &test,unsigned cpus)
{
  test.cmd("WinMax;AutoComplete(0);");
  test.cmd(R"("TRM %X %X %X\n",&ms.pos.x,&ms.lb,&ms.rb;)");
  const auto mouse=test.addresses("TRM ",{16,1,1});

  test.cmd("U0 ReportChild(){Btr(&Fs->display_flags,DISPLAYf_SHOW);while(1)Sleep(100);}");
  test.enter_setup(R"(CTask *tr_child=Spawn(&ReportChild,,"Report child",,Fs);)");
  test.enter_setup(R"(StrCpy(tr_child->task_title,"Report child");WinToTop;)");
  test.enter_setup(R"("TRT %X %X %X\n",tr_child,Fs,&mp_cnt;)");
  const auto [child,parent,count]=test.addresses("TRT ",{sizeof(CTask),sizeof(CTask),8});
  Check(child!=parent,"TaskRep test used its own task as the child");
  Check(ReadPhysical<1>(test.vm,count)[0]==cpus,"TaskRep guest CPU count differs");
  const auto child_sig=child+offsetof(CTask,task_signature);
  Check(ReadPhysical<1>(test.vm,child_sig,'w')[0]==TASK_SIGNATURE_VAL,
        "TaskRep child did not start");

  std::ostringstream address;
  address<<std::uppercase<<std::hex<<std::setfill('0')<<std::setw(8)<<child;
  const auto tag=address.str();
  test.cmd(R"(DocClear;TaskRep;"TaskRep ready %d\n",mp_cnt;)");
  const auto ready="TaskRep ready "+std::to_string(cpus);
  const auto cells=test.wait([&](const auto &frame) {
    const auto screen=test.visible(frame);
    const auto index=screen.find(tag);
    return screen.find(ready)!=std::string::npos && index!=std::string::npos &&
           screen.find("Report child",index)<screen.find('\n',index);
  },"TaskRep did not finish with the child next to its macro link");
  const auto screen=test.visible(cells);
  for (unsigned cpu=0;cpu<cpus;cpu++) {
    std::ostringstream heading;
    heading<<"CPU"<<std::uppercase<<std::hex<<std::setfill('0')<<std::setw(2)<<cpu;
    Check(screen.find(heading.str())!=std::string::npos,"TaskRep omitted a CPU");
  }
  test.snapshot("task-report-before");
  test.click_cell(screen.find(tag),mouse);
  test.wait([&](const auto &) {
    return ReadPhysical<1>(test.vm,child_sig,'w')[0]!=TASK_SIGNATURE_VAL;
  },"Clicking the TaskRep macro did not kill its child");

  test.cmd(R"(DocClear;TaskRep;"TaskRep result %d\n",!TaskValidate(tr_child);)");
  const auto after=test.visible(test.wait_text("TaskRep result 1"));
  Check(after.find("Report child")==std::string::npos &&
        after.find("CPU00")!=std::string::npos,
        "TaskRep did not refresh the report after killing the child");
  test.snapshot("task-report-after");
  std::cout<<"TaskRep ran the child task's Kill macro from its report\n";
}
