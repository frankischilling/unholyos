#pragma once

#include "TestMPVector.hpp"

static int TestKernelMP(const char *qemu,const fs::path &image,
                        std::string_view profile,const fs::path &dir,
                        bool reference)
{
  try {
    const bool no_mp=profile=="no-mp";
    const bool one_cpu=profile=="one-cpu";
    Check(no_mp || one_cpu || profile=="smp","Unknown multiprocessing profile");
    fs::create_directories(dir);
    const auto *accel=reference?nullptr:std::getenv("FRAME_ACCEL");
    CMonitor vm(qemu,image,dir,FrameMachine(accel),"512",false,{},false,reference,false,{},
                one_cpu?"1":"4");
    vm.Connect(accel);
    const auto boot=reference?std::string{}:vm.Boot(dir/"serial.log");
    CCharacterGraphicsTest test{.vm=vm,.dir=dir,.boot=boot,.reference=reference,
        .tic=false,.breaks=false,.screen_capture=false,.spline=false,
        .flood_fill=false,.blot=false,.sprite_flood=false,.music_demo=false,
        .text_probes={},.module_files={},.memory_limit=0x20000000,
        .startup_output={},.stock=CStockStartup::None,.desktop=CDesktopTest::None};
    test.WaitDesktop("T:/Home>");
    if (!reference)
      test.cmd("_extern SYS_MP_CNT_LOCK I64 mp_cnt_lock;");
    test.cmd("I64 mb_r=Bt(&sys_run_level,RLf_MP),mb_c=Gs->num,mb_t=!!Gs->tss;");
    test.cmd("I64 mb_e=0;");
    test.cmd("try{MPInt(I_WAKE,mp_cnt);}catch{"
             "mb_e=Fs->except_ch=='MultCore';Fs->catch_except=TRUE;}");
    test.cmd(R"("MP boot %s %d %d %d %d %d\n","ready",mp_cnt,mb_r,mb_c,mb_t,mb_e;)");
    const auto expected=std::string("MP boot ready ")+(no_mp || one_cpu?"1":"4")+
                        (no_mp?" 0 0 1 0":" 1 0 1 1");
    test.wait_text(expected);
    test.cmd(R"("AP lock %s %d\n","ready",Bt(&mp_cnt_lock,0);)");
    const char *lock=no_mp?"AP lock ready 0":"AP lock ready 1";
    test.wait_text(lock);
    if (!no_mp) {
      CheckMPVector([&]<size_t N>(uint64_t address,std::array<uint8_t,N> &bytes) {
        const auto data=ReadPhysical<N>(vm,address,'b');
        std::copy(data.begin(),data.end(),bytes.begin());
      });
      test.cmd(R"("AP vector %s %s\n","end",Define("DD_MP_VECT_END");)");
      test.wait_text("AP vector end 00097030");
    }
    std::cout<<expected<<'\n'<<lock<<'\n';
    vm.Quit();
    return 0;
  } catch (const std::exception &error) {
    std::cerr<<error.what()<<'\n'<<"Evidence: "<<dir<<'\n';
    return 1;
  }
}
