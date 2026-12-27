#pragma once

static void CheckLoadTestModule(CCharacterGraphicsTest &test,uint64_t owner=0)
{
  const auto [address,size,task]=test.addresses("LOADBIN ",{1,1,1});
  Check(task && (!owner || task==owner) && size>sizeof(CBinFile) && test.in_memory(address,size),
        "LoadTest did not produce a compiler module");
  const auto bin=CaptureCompilerMemory(test.vm,test.dir/"Compiler.BIN",address,size);
  const auto patch=ReadLE(bin,offsetof(CBinFile,patch_table_offset),8);
  Check(ReadLE(bin,offsetof(CBinFile,bin_signature),4)==BIN_SIGNATURE_VAL &&
        ReadLE(bin,offsetof(CBinFile,file_size),8)==size &&
        patch>=sizeof(CBinFile) && patch<size,"Invalid LoadTest compiler module");
  std::cout<<"LoadTest wrote "<<size<<" compiler bytes\n";
}

static void VerifyLoadTestModule(CCharacterGraphicsTest &test)
{
  test.cmd("I64 load_size;U8 *load_data=FileRead(load_bin,&load_size);");
  test.cmd(R"("LOADBIN %X %X %X\n",load_data,load_size,Fs;)");
  CheckLoadTestModule(test);
}

static void VerifyMulticoreLoad(CCharacterGraphicsTest &test)
{
  test.vm.ResetDeadline(180s);
  test.cmd("WinMax;AutoComplete(0);DocClear(,1);");
  test.cmd(R"(U8 *load_bin="::/Compiler/Compiler.BIN.Z";)");
  test.cmd(R"hc("Load disk %d %d %d\n",mp_cnt,!!DrvIsWritable(':'),!!FileFind(load_bin);)hc");
  test.wait_text("Load disk 4 1 0");

  // The compiler task is silent. Give it time to write the first module
  // before sending the space used by Misc/OSTestSuite.HC::TSFileChar.
  test.cmd("U0 LoadStop(CTask *task){");
  test.cmd("I64 end=cnts.jiffies+30000;");
  test.cmd("while(!FileFind(load_bin)&&cnts.jiffies<end) Sleep(50);");
  test.cmd("TaskMsg(task,NULL,MSG_KEY_DOWN,CH_SPACE,0,0);}");
  test.cmd("Spawn(&LoadStop,Fs);");
  test.enter_setup(R"hc(ExeFile2("::/Demo/MultiCore/LoadTest.HC");"Load %s\n","stopped";)hc");
  test.wait([&](const auto &cells) {
    Check(ReadText(test.dir/"serial.log").find("Except:Compiler")==std::string::npos,
          "LoadTest raised a compiler exception");
    return test.visible(cells).find("Load stopped")!=std::string::npos;
  },"LoadTest did not return after the first compiler output",3000);
  test.cmd(R"("Load workers %d %d\n",app_done,app_done_ack;)");
  test.wait_text("Load workers 1 0");
  VerifyLoadTestModule(test);
}

static void VerifyMulticoreDemos(CCharacterGraphicsTest &test,std::string_view cpus)
{
  Check(cpus=="1" || cpus=="4","The multicore demo test expects one or four vCPUs");
  const auto cpu_count=std::stoul(std::string(cpus));
  test.vm.ResetDeadline(180s);
  test.cmd("WinMax;AutoComplete(0);");
  test.cmd(R"("Demo CPUs %d\n",mp_cnt;)");
  test.wait_text_at_column("Demo CPUs "+std::string(cpus),1);
  auto run=[&](std::string name) {
    const auto path="Demo/MultiCore/"+name+".HC";
    test.cmd("DocClear(,1);");
    if (test.reference)
      test.upload(fs::absolute(path),false,false);
    const auto exec=test.reference ? "ExePutS(cgprobe);Free(cgprobe);" :
                                     "ExeFile(\"::/"+path+"\");";
    test.cmd("DocClear(,1);"+exec+"\""+name+" returned %d\\n\",6*7;");
  };

  run("MPAdd");
  const auto sums=test.visible(test.wait([&](const auto &cells) {
    return test.visible(cells).find("PRESS A KEY")!=std::string::npos;
  },"MPAdd did not finish the benchmark",3500));
  std::ofstream(test.dir/"mp-add.txt")<<sums;
  constexpr std::string_view expected[]{"500,500","50,005,000","5,000,050,000",
    "500,000,500,000","50,000,005,000,000"};
  const std::regex sum(R"(Val:([0-9,]+))");
  const std::regex time(R"(N: *[0-9,]+ Time: *([0-9]+\.[0-9]+))");
  auto elapsed=std::sregex_iterator(sums.begin(),sums.end(),time);
  size_t runs=0;
  for (auto it=std::sregex_iterator(sums.begin(),sums.end(),sum);
       it!=std::sregex_iterator();++it,++runs) {
    Check(runs<2*std::size(expected) && (*it)[1].str()==expected[runs/2],
          "MPAdd reported an incorrect sum");
    Check(elapsed!=std::sregex_iterator(),"MPAdd omitted an elapsed time");
    std::cout<<"MPAdd "<<(*it)[1]<<" took "<<(*elapsed)[1]<<" s per sum\n";
    ++elapsed;
  }
  Check(runs==2*std::size(expected),"MPAdd did not report all ten sums");
  test.key("spc");
  test.wait([&](const auto &cells) {
    const auto screen=test.visible(cells);
    return screen.find("PRESS A KEY")!=screen.npos && screen.find("Val:")==screen.npos;
  },"MPAdd did not advance to its graph");
  const auto graph=CaptureDemoVGA(test,"mp-add-graph");
  size_t blue=0,green=0;
  for (size_t y=16;y<464;y++)
    for (size_t x=8;x<632;x++) {
      const auto p=graph.begin()+3*(640*y+x);
      blue+=std::equal(vga_colors[BLUE].begin(),vga_colors[BLUE].end(),p);
      green+=std::equal(vga_colors[GREEN].begin(),vga_colors[GREEN].end(),p);
    }
  Check(blue>1000 && green>300,"MPAdd did not draw its benchmark grid");
  test.key("spc");
  test.wait_text_at_column("MPAdd returned 42",1);

  test.vm.ResetDeadline(100s);
  run("Palindrome");
  const auto report=test.visible(test.wait([&](const auto &cells) {
    return test.visible(cells).find("Palindrome returned 42")!=std::string::npos;
  },"Palindrome did not return",1500));
  std::ofstream(test.dir/"palindrome.txt")<<report;
  const std::regex record(R"(CPU0([0-3]) Len: *([0-9]+) ([A-Z]+))");
  constexpr uint64_t stock_single=0x5C38133221242757ULL;
  constexpr std::array<uint64_t,4> stock_multi{
    0x4BEA904FAF5BF788ULL,0x405488F3091ED7EEULL,0x180AF28D3FF3B271ULL,0xA43510EFF1C426D7ULL};
  std::array<uint64_t,4> digest;
  digest.fill(14695981039346656037ULL);
  std::array<std::string,4> longest;
  for (auto it=std::sregex_iterator(report.begin(),report.end(),record);
       it!=std::sregex_iterator();++it) {
    const auto cpu=std::stoul((*it)[1]);
    const auto word=(*it)[3].str();
    Check(cpu<cpu_count && word.size()==std::stoul((*it)[2]) &&
          std::equal(word.begin(),word.end(),word.rbegin()),"Invalid palindrome record");
    Check(word.size()>longest[cpu].size(),"Palindrome reported a shorter record");
    longest[cpu]=word;
    for (const unsigned char letter:word)
      digest[cpu]=(digest[cpu]^letter)*1099511628211ULL;
    digest[cpu]=(digest[cpu]^'\n')*1099511628211ULL;
  }
  for (size_t i=0;i<cpu_count;i++) {
    Check(digest[i]==(cpu_count==1 ? stock_single : stock_multi[i]),
          "Palindrome record sequence differs from the pinned reference");
    std::cout<<"Palindrome CPU"<<i<<" "<<longest[i]<<'\n';
  }
  std::cout<<std::flush;
}
