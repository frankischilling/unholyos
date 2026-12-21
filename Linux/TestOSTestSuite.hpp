#pragma once

#include "TestOSTestDisk.hpp"

// SerializeTree reads every document under /Demo on the current drive.
// Run it before changing to the empty RAM disk used by the suite.
static void VerifyOSTestDocuments(CCharacterGraphicsTest &test)
{
  test.cmd("I64 BinCount(U8 *name){");
  test.cmd("CDoc *d=DocRead(name);CDocBin *b=d->bin_head.next;I64 n=0;");
  test.cmd("while(b!=&d->bin_head){if(b->size&&b->use_cnt)n++;b=b->next;}");
  test.cmd("DocDel(d);return n;}");
  test.cmd("I64 tsbins;");
  auto bins=[&](const std::string &file,int count) {
    test.enter_setup("tsbins=BinCount(\"::/"+file+"\");");
    test.cmd(R"("Bins %d DONE\n",tsbins;)");
    test.wait_text("Bins "+std::to_string(count)+" DONE");
  };
  bins("Demo/AcctExample/PersonalMenu.DD.Z",28);
  bins("Demo/AcctExample/TOS/TOSTheme.HC.Z",4);
  bins("Doc/Hash.DD.Z",1);
  test.enter_setup(R"hc(ExeFile2("::/Demo/Dsk/SerializeTree.HC");"Tree %d DONE\n",42;)hc");
  test.wait_text("Tree 42 DONE",500);
  const auto log=ReadText(test.dir/"serial.log");
  Check(log.find("Bin Not Found")==log.npos && log.find("Except:")==log.npos,
        "Failed to read a document while serializing the demo tree");
  std::cout<<"Read 33 attachments and returned from SerializeTree\n";
}

// Inspect only the user task's own table. Adam can already have a
// definition with the same name, and HashFind would follow that link.
static bool OSTestHasFunction(CCharacterGraphicsTest &test,uint64_t task,std::string_view name)
{
  auto &vm=test.vm;
  const auto table=ReadPhysical<1>(vm,task+offsetof(CTask,hash_table))[0];
  if (!test.in_memory(table,sizeof(CHashTable)))
    return false;
  const auto header=ReadPhysical<4>(vm,table);
  if (header[1]>=65536 || !test.in_memory(header[3],8*(header[1]+1)))
    return false;
  auto entry=ReadPhysical<1>(vm,header[3]+8*(BootSymbolHash(name)&header[1]))[0];
  for (unsigned i=0;entry && i<256 && test.in_memory(entry,24);++i) {
    const auto hash=ReadPhysical<3>(vm,entry);
    if ((hash[2]&HTG_TYPE_MASK)==HTT_FUN && test.in_memory(hash[1],name.size()+1) &&
        ReadGuestName(vm,hash[1])==name)
      return true;
    entry=hash[0];
  }
  return false;
}

static void VerifyOSTestSuiteBuild(CCharacterGraphicsTest &test,std::string_view mode)
{
  test.vm.ResetDeadline(180s);
  test.cmd("WinMax;AutoComplete(0);DocClear(,1);");
  const bool mp=mode.starts_with("--ostest-multicore");
  if (mp && !test.reference)
    VerifyOSTestDocuments(test);
  const bool disk=mode=="--ostest-disk";
  if (!disk)
    test.setup_ram_disk("tsbd", 'B', 4095);
  const auto source=FileRead("Misc/OSTestSuite.HC");
  test.cmd(R"(I64 tslen;U8 *tssrc=FileRead("::/Misc/OSTestSuite.HC",&tslen);)");
  test.cmd(R"("TSSRC %X %X %X\n",tssrc,tslen,Fs;)");
  const auto [address,size,task]=test.addresses("TSSRC ",{1,1,1});
  Check(task && size==source.size() && test.in_memory(address,size),
        "Original OSTestSuite source extent differs from the pinned DVD");
  Check(CaptureCompilerMemory(test.vm,test.dir/"OSTestSuite.HC",address,size)==source,
        "Original OSTestSuite bytes differ from the pinned DVD");
  if (disk) {
    test.enter_setup("Free(tssrc);");
    VerifyOSTestDisk(test);
    return;
  }
  const bool games=mode.starts_with("--ostest-games");
  const bool apps=mode.starts_with("--ostest-apps");
  const bool split=apps || games || mp;
  if (split) {
    // Use the original declarations and calls in two separate RAM files.
    // The normal run below still starts at BlackDiamond on the original DVD.
    const std::string_view text(reinterpret_cast<const char *>(source.data()),size);
    const auto defs=text.find("U0 OSTestSuite()");
    const auto begin=text.find(mp?R"(TS("RadixDort");)":
                               apps?R"(TS("ToTheFront");)":R"(TS("RawHide");)",defs);
    const auto end=text.find(mp?R"(TS("SpritePlot");)":
                             apps?R"(TS("RawHide");)":R"(TS("RadixDort");)",begin);
    Check(defs<begin && begin<end && end<size,"Missing application suite boundaries");
    test.enter_setup("FileWrite(\"B:/Defs.HC\",tssrc,"+std::to_string(defs)+");");
    test.enter_setup("FileWrite(\"B:/Calls.HC\",tssrc+"+std::to_string(begin)+","+
                     std::to_string(end-begin)+");");
  }
  test.cmd("Free(tssrc);");
  test.upload_file("Linux/Fixtures/OSTestSuite.PRJ","B:/TS.PRJ");
  test.cmd(R"(DocClear(,1);"TS compile %d\n",Cmp("B:/TS.PRJ",,"B:/TS.BIN");)");
  test.wait_text("TS compile 0");
  test.cmd(R"(I64 tsbinsz;U8 *tsbin=FileRead("B:/TS.BIN",&tsbinsz);)");
  test.cmd(R"("TSBIN %X %X %X\n",tsbin,tsbinsz,Fs;)");
  const auto [module,module_size,module_task]=test.addresses("TSBIN ",{1,1,1});
  Check(module_task && module_size>sizeof(CBinFile) && test.in_memory(module,module_size),
        "OSTestSuite AOT module has an invalid extent");
  const auto bin=CaptureCompilerMemory(test.vm,test.dir/"OSTestSuite.BIN",module,module_size);
  Check(ReadLE(bin,offsetof(CBinFile,bin_signature),4)==BIN_SIGNATURE_VAL &&
        ReadLE(bin,offsetof(CBinFile,file_size),8)==module_size &&
        ReadLE(bin,offsetof(CBinFile,patch_table_offset),8)>=sizeof(CBinFile) &&
        ReadLE(bin,offsetof(CBinFile,patch_table_offset),8)<module_size,
        "OSTestSuite AOT module header is invalid");
  test.cmd("Free(tsbin);");
  test.cmd(R"(6*7;)");
  test.wait_text("=42");
  test.snapshot("ostest-build");
  std::cout<<"Original OSTestSuite compiled to a "<<module_size<<"-byte AOT module\n";
  if (mode.starts_with("--ostest-build"))
    return;
  if (mp) {
    test.cmd(R"(U8 *load_bin="::/Compiler/Compiler.BIN.Z";)");
    test.cmd(R"hc("TS MP %d %d %d\n",mp_cnt,!!DrvIsWritable(':'),!!FileFind(load_bin);)hc");
    // The original read-only DVD already includes Compiler.BIN.Z.
    test.wait_text(test.reference?"TS MP 4 0 1":"TS MP 4 1 0");
  }
  test.enter_setup(R"(HomeSet("B:/");Drv('B');)");
  test.cmd(R"("TS writable %d DONE\n",DrvIsWritable('~')&&DrvIsWritable('B');)");
  test.wait_text("TS writable 1 DONE");
  test.cmd(R"(I64 tsregsz;U8 *tsreg=DocSave(sys_registry_doc,&tsregsz);)");
  test.cmd(R"("TS registry %d DONE\n",FileWrite("B:/Registry.HC.Z",tsreg,tsregsz)>0;)");
  test.wait_text("TS registry 1 DONE");
  test.cmd(R"(Free(tsreg);sys_registry_doc=DocRead("B:/Registry.HC.Z");)");
  if (split) {
    test.cmd(R"(ExeFile("B:/Defs.HC");)");
    test.cmd(R"("TSPROG %X %X %X\n",&ts_i,progress3_desc,adam_task;)");
  } else
    test.cmd(R"("TSPROG %X %X %X\n",&progress4,progress3_desc,adam_task;)");
  const auto progress=test.addresses("TSPROG ",{8,48,1});
  const auto tasks=[&] {
    std::vector<uint64_t> result;
    auto task=progress[2];
    while (result.size()<128 && test.in_memory(task,sizeof(CTask)) &&
           std::find(result.begin(),result.end(),task)==result.end()) {
      result.push_back(task);
      task=ReadPhysical<1>(test.vm,task+offsetof(CTask,next_task))[0];
    }
    return result;
  };
  const auto initial_tasks=tasks();
  Check(initial_tasks.size()>1,"Missing OSTestSuite scheduler task chain");
  test.vm.ResetDeadline(600s);
  if (split) {
    if (games && !mode.starts_with("--ostest-games-fresh")) {
      test.cmd(R"(RegWrite("TempleOS/XCaliber","I64 best_score=0;\nI64 msg_flags=3;\n");)");
    }
    const auto first=std::to_string(mp?25:apps?13:18);
    test.cmd("ts_t0=tS;ts_i="+first+R"(;"TS ready %d\n",ts_i;)");
    test.wait_text("TS ready "+first);
    test.cmd(R"(ExeFile("B:/Calls.HC");"TS calls %d DONE\n",ts_i;)");
  } else
    test.cmd(R"(ExeFile("T:/Misc/OSTestSuite.HC");)");
  const bool prefix=mode.starts_with("--ostest-prefix");
  const bool titanium_entry=mode.starts_with("--ostest-prefix-titanium");
  constexpr std::string_view opening[]{"0. BlackDiamond","1. Talons","2. FlatTops",
      "3. DunGen","4. FPS","5. ZoneOut","6. Varoom","7. Rocket",
      "8. RocketScience","9. BattleLines","10. BigGuns","11. FlapBat",
      "12. Titanium","13. ToTheFront"};
  constexpr std::string_view middle[]{"13. ToTheFront","14. Psalmody","15. JukeBox",
      "16. Span","17. Strut"};
  constexpr std::string_view later[]{"18. RawHide","19. KeepAway","20. XCaliber",
      "21. Wenceslas","22. BomberGolf","23. TheDead","24. TreeCheckers"};
  constexpr std::string_view multicore[]{"25. RadixDort","26. MPAdd","27. Primes","28. Palindrome",
      "29. MPRadix","30. LoadTest","31. MPPrint","32. Lock","33. Interrupts"};
  constexpr std::string_view functions[]{"RadixSort","MPAdd","Primes","Palindrome",
      "MPRadixSortDemo","Job1","MPPrintDemo","LockedInc","IntTest"};
  static_assert(std::size(multicore)==std::size(functions));
  std::span<const std::string_view> names=opening;
  if (apps) names=middle;
  if (games) names=later;
  if (mp) names=multicore;
  std::vector<bool> started(names.size());
  uint64_t last=UINT64_MAX;
  std::string last_desc;
  auto changed=Clock::now();
  while (Clock::now()-changed<120s) {
    // TS increments ts_i before calling each app. DrawIt in TTFDraw.HC
    // resets the progress bars every frame, including the suite's label.
    const auto counter=ReadPhysical<1>(test.vm,progress[0])[0];
    const auto stage=split?counter-1:counter;
    const auto words=ReadPhysical<6>(test.vm,progress[1]);
    const auto bytes=std::bit_cast<std::array<char,48>>(words);
    const std::string desc(bytes.begin(),std::find(bytes.begin(),bytes.end(),0));
    if (stage!=last || desc!=last_desc) {
      last=stage;
      last_desc=desc;
      changed=Clock::now();
      std::cout<<"OSTestSuite progress "<<stage<<" "<<desc<<std::endl;
    }
    const auto cells=test.capture();
    // An incremented progress counter alone is not evidence that a game ran.
    // User() starts a child of Adam. Exclude popup and input filter tasks.
    const auto index=mp?stage-25:apps?stage-13:games?stage-18:stage;
    const bool reset_label=apps && stage==13 && desc.empty();
    if (index<names.size() && !started[index] &&
        (reset_label || desc.find(names[index])!=std::string::npos)) {
      const auto live=tasks();
      for (const auto task:live) {
        if (std::find(initial_tasks.begin(),initial_tasks.end(),task)!=initial_tasks.end() ||
            ReadPhysical<1>(test.vm,task+offsetof(CTask,task_signature),'w')[0]!=
                TASK_SIGNATURE_VAL ||
            ReadPhysical<1>(test.vm,task+offsetof(CTask,parent_task))[0]!=progress[2])
          continue;
        if (mp) {
          if (!OSTestHasFunction(test,task,functions[index]))
            continue;
        } else if (apps && stage==15) {
          // JukeBox has no DrawIt. SingleSong starts a named child and
          // keeps it running while the song chooser opens again.
          const auto popup=ReadPhysical<1>(test.vm,task+offsetof(CTask,popup_task))[0];
          if (!popup || test.visible(cells).find("Graphics Words No Nothing")==std::string::npos)
            continue;
          bool song=false;
          for (const auto child:live) {
            if (child==popup ||
                ReadPhysical<1>(test.vm,child+offsetof(CTask,parent_task))[0]!=task ||
                ReadPhysical<1>(test.vm,child+offsetof(CTask,title_src),'b')[0]!=TTS_LOCKED_CONST)
              continue;
            const auto title=ReadPhysical<4>(test.vm,child+offsetof(CTask,task_title));
            const auto text=std::bit_cast<std::array<char,32>>(title);
            const std::string name(text.begin(),std::find(text.begin(),text.end(),0));
            if (name.empty() || name.size()==text.size()) continue;
            std::cout<<"JukeBox song task "<<name<<std::endl;
            song=true;
            break;
          }
          if (!song) continue;
        } else if (!ReadPhysical<1>(test.vm,task+offsetof(CTask,draw_it))[0])
          continue;
        if (reset_label && !ReadPhysical<1>(test.vm,task+offsetof(CTask,task_end_cb))[0])
          continue;
        if (split && ReadPhysical<1>(test.vm,progress[0])[0]!=counter)
          break;
        started[index]=true;
        std::cout<<"OSTestSuite entered "<<names[index]<<std::endl;
        break;
      }
    }
    if (mp && test.visible(cells).find("TS calls 34 DONE")!=std::string::npos) {
      for (size_t i=0;i<names.size();++i) {
        if (test.reference && i==5)
          continue; // LoadTest requires a writable boot drive.
        if (!started[i])
          throw std::runtime_error("Missing demo function for "+std::string(names[i]));
      }
      if (!test.reference) {
        Check(ReadText(test.dir/"serial.log").find("Except:Compiler")==std::string::npos,
              "Compiler exception in the multicore sequence");
        VerifyLoadTestModule(test);
      }
      test.snapshot("ostest-multicore");
      std::cout<<"OSTestSuite returned from RadixSort through Interrupts\n";
      return;
    }
    if (split && !mp &&
        test.visible(cells).find(apps?"TS calls 18 DONE":"TS calls 25 DONE")!=std::string::npos) {
      Check(std::all_of(started.begin(),started.end(),[](bool value){return value;}),
            "An application returned without its drawing callback or JukeBox song task");
      test.snapshot(apps?"ostest-apps":"ostest-games");
      std::cout<<(apps?"Original application sequences returned from ToTheFront through Strut\n":
                       "Original game sequences returned from RawHide through TreeCheckers\n");
      return;
    }
    if (titanium_entry && stage==12 && started[12]) {
      Check(std::all_of(started.begin(),started.begin()+13,[](bool value){return value;}),
            "OSTestSuite reached Titanium without running all preceding games");
      test.snapshot("ostest-titanium-entry");
      std::cout<<"Original OSTestSuite ran the first twelve games and entered Titanium\n";
      return;
    }
    if (prefix && !titanium_entry && stage>=std::size(names) && !desc.empty()) {
      Check(std::all_of(started.begin(),started.end(),[](bool value){return value;}),
            "OSTestSuite advanced without running all fourteen original games");
      test.snapshot("ostest-prefix");
      std::cout<<"Original OSTestSuite ran the first fourteen games and reached Psalmody\n";
      return;
    }
    if (!split && test.visible(cells).find("Elapsed Time:")!=std::string::npos && stage==0) {
      Check(std::all_of(started.begin(),started.end(),[](bool value){return value;}),
            "OSTestSuite elapsed report appeared without running the original prefix");
      test.snapshot("ostest-completed");
      return;
    }
    std::this_thread::sleep_for(60ms);
  }
  test.capture();
  test.snapshot("ostest-stalled");
  // Preserve task and queue state when the original input sequence stalls.
  // Do not inject input or otherwise advance the guest after a failure.
  for (const auto address:tasks()) {
    if (ReadPhysical<1>(test.vm,address+offsetof(CTask,task_signature),'w')[0]!=
        TASK_SIGNATURE_VAL)
      continue;
    const auto field=[&](size_t offset) {
      return ReadPhysical<1>(test.vm,address+offset)[0];
    };
    const auto head=address+offsetof(CTask,srv_ctrl)+offsetof(CJobCtrl,next_waiting);
    const auto next=ReadPhysical<1>(test.vm,head)[0];
    std::cerr<<"OSTestSuite task "<<std::hex<<address
             <<" parent="<<field(offsetof(CTask,parent_task))
             <<" flags="<<ReadPhysical<1>(test.vm,address+offsetof(CTask,task_flags),'w')[0]
             <<" rip="<<field(offsetof(CTask,rip))
             <<" rsp="<<field(offsetof(CTask,rsp))
             <<" draw="<<field(offsetof(CTask,draw_it))
             <<" wake="<<field(offsetof(CTask,wake_jiffy))
             <<" waiting="<<next;
    if (next!=head && test.in_memory(next,sizeof(CJob)))
      std::cerr<<" job="<<ReadPhysical<1>(test.vm,next+offsetof(CJob,job_code))[0]
               <<" msg="<<ReadPhysical<1>(test.vm,next+offsetof(CJob,msg_code))[0];
    std::cerr<<std::dec<<std::endl;
  }
  throw std::runtime_error("OSTestSuite stopped progressing at stage "+std::to_string(last)+
                           "\n"+test.visible(test.capture()));
}
