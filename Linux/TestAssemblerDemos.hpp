#pragma once

struct CAssemblerDemo
{
  const char *file,*output;
  bool beeps=false;
};

constexpr CAssemblerDemo assembler_demos[]{
    {"AsmAndC1.HC",R"(Beeps:3)",true},
    {"AsmAndC2.HC",R"(Jiffies:[0-9A-F]{16})",true},
    {"AsmAndC3.HC",R"(Meaning of life:42 *\n.?Meaning of life:42 *\n.?Meaning of life:42)"},
    {"AsmHelloWorld.HC",R"(0A Hello World[\s\S]*01 Hello World)"},
    {"BuzzFizz.HC",R"(0000000000000054 FIZZ BUZZ[\s\S]*0000000000000062 BUZZ[\s\S]*0000000000000064)"},
    {"DivByHand.HC",R"(123456/10=12345)"},
    {"MulByHand.HC",R"(2\*7 +=0xE[\s\S]*100\*10=0x3E8[\s\S]*0x000000000001234568ACF13578ABCDEF)"},
    {"PutDec.HC",R"(122333221)"},
};

static void VerifyAssemblerDemos(CCharacterGraphicsTest &test)
{
  test.cmd("WinMax;AutoComplete(0);");
  for (const auto &demo:assembler_demos) {
    test.vm.ResetDeadline(80s);
    const fs::path path=fs::path("Demo/Asm")/demo.file;
    const auto finished=path.stem().string()+" done ";
    const auto report="\""+finished+"%d\\n\",6*7;";
    if (test.reference) {
      test.upload(fs::absolute(path),false,false);
      test.cmd("DocClear(,1);ExePutS(cgprobe);Free(cgprobe);"+report);
    } else
      test.cmd("DocClear(,1);ExeFile(\"::/"+path.generic_string()+"\");"+report);
    if (demo.beeps) {
      test.wait_text("Num of beeps 1-5 (3):");
      test.key("ret"); // Accept the original program's default of three beeps.
    }
    // Each beep executes time_stamp_freq >> 3 LOOP instructions. The
    // emulator can take several seconds to run three of those delays.
    const auto screen=test.visible(test.wait_text(finished+"42",demo.beeps?900:180));
    std::ofstream(test.dir/(std::string(demo.file)+".txt"))<<screen;
    if (!std::regex_search(screen,std::regex(demo.output)))
      throw std::runtime_error(std::string(demo.file)+" produced different terminal output");
    std::cout<<demo.file<<" returned after printing the expected output\n";
  }
}
