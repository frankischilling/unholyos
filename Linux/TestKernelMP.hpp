#pragma once

static int TestKernelMP(const char *qemu,const fs::path &image,
                        std::string_view profile,const fs::path &dir,
                        bool reference)
{
  try {
    const bool no_mp=profile=="no-mp";
    const bool one_cpu=profile=="one-cpu";
    Check(no_mp || one_cpu || profile=="smp","Unknown multiprocessing profile");
    fs::create_directories(dir);
    CMonitor vm(qemu,image,dir,"pc","512",false,{},false,reference,false,{},
                one_cpu?"1":"4");
    vm.Connect();
    const auto boot=reference?std::string{}:vm.Boot(dir/"serial.log");
    CCharacterGraphicsTest test{.vm=vm,.dir=dir,.boot=boot,.reference=reference,
        .tic=false,.breaks=false,.screen_capture=false,.spline=false,
        .flood_fill=false,.blot=false,.sprite_flood=false,.music_demo=false,
        .text_probes={},.module_files={},.memory_limit=0x20000000,
        .startup_output={},.stock=CStockStartup::None,.desktop=CDesktopTest::None};
    test.WaitDesktop("T:/Home>");
    test.cmd("WinMax;AutoComplete(0);");
    test.cmd("_extern SYS_MP_CNT_LOCK I64 boot_mp_lock;");
    test.cmd("I64 mp_caught=0;try{MPInt(I_WAKE,mp_cnt);}catch{"
             "mp_caught=Fs->except_ch=='MultCore';Fs->catch_except=TRUE;}");
    test.cmd(R"("MP boot %s %d %d %d %d %d %d\n","ready",mp_cnt,)"
             "Bt(&sys_run_level,RLf_MP),Gs->num,!!Gs->tss,mp_caught,Bt(&boot_mp_lock,0);");
    const auto expected=std::string("MP boot ready ")+(no_mp || one_cpu?"1":"4")+
                        (no_mp?" 0 0 1 0 0":" 1 0 1 1 1");
    test.wait_text(expected);
    std::cout<<expected<<'\n';
    vm.Quit();
    return 0;
  } catch (const std::exception &error) {
    std::cerr<<error.what()<<'\n'<<"Evidence: "<<dir<<'\n';
    return 1;
  }
}
