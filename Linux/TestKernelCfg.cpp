#include "../Kernel/KCfg.UHPP"
#include <cassert>
#include <cstdio>
#include <cstring>

int main()
{
  struct Range { uint64_t base,len,type; };
  constexpr Range w541[]{
    {0,0x9D000,1},{0x9D000,0x3000,2},{0x100000,0x68ACD000,1},
    {0x68BCD000,0x14162000,2},{0x100000000,0x37E600000,1},{}
  };
  static_assert(KCfgCodeLimit(w541,0x1000000,0x80000000)==0x68BCD000);
  static_assert(KCfgCodeLimit(w541,0x1000000,0x40000000)==0x40000000);
  static_assert(!KCfgCodeLimit(w541,0x70000000,0x80000000));
  constexpr Range hole[]{{0x100000,0x90000000,1},{0x50000000,0x20000,2},{}};
  static_assert(KCfgCodeLimit(hole,0x1000000,0x80000000)==0x50000000);
  static_assert(KCfgRAMRange(w541,0x104000000,0x100000,0x400000,0));
  static_assert(KCfgRAMRange(hole,0x4FF00000,0x100000,0x400000,0));
  static_assert(!KCfgRAMRange(hole,0x4FF00000,0x100200,0x400000,0));
  static_assert(!KCfgRAMRange(hole,0x200000,512,0x400000,0));
  static_assert(!KCfgRAMRange(hole,UINT64_MAX-511,512,0x400000,0));
  constexpr Range legacy[]{{}};
  static_assert(KCfgRAMRange(legacy,0x400000,512,0x400000,0x400200));
  static_assert(!KCfgRAMRange(legacy,0x400000,1024,0x400000,0x400200));
  constexpr Range invalid[]{{0x100000,UINT64_MAX,1},{}};
  static_assert(!KCfgCodeLimit(invalid,0x1000000,0x80000000));
  constexpr Range vm[]{{0,0x9F400,1},{0x100000,0x3FDE0000,1},
                       {0x3FEE0000,0x1F000,3},{0x3FEFF000,0x1000,4},
                       {0x3FF00000,0x100000,1},{}};
  constexpr auto total=vm[0].len+vm[1].len+vm[4].len;
  static_assert(total==0x3FF7F400);
  static_assert(KCfgPoolBoundary(KCfgCodeLimit(vm,0x1000000,total),total,512)==0x1FFBFA00);
  static_assert(KCfgPoolBoundary(total,total,512)==total);
  static_assert(KCfgPoolBoundary(0x10000000,total,512)==0x10000000);
  static_assert(KCfgPoolBoundary(0x68BCD7FF,0x400000000,512)==0x68BCD600);

  static_assert(KCfgHomeDrive("::/Home",'T')=='T');
  static_assert(KCfgHomeDrive("d:/Account",'T')=='D');
  static_assert(!KCfgHomeDrive("",'T'));
  static_assert(!KCfgHomeDrive("::Home",'T'));
  static_assert(!KCfgHomeDrive("1:/Home",'T'));
  static_assert(KCfgScale2Mem(0,2048,0x40000,0x80000000)==2048);
  static_assert(KCfgScale2Mem(0x40000000,2048,0x40000,0x80000000)==132096);
  static_assert(KCfgScale2Mem(0x80000000,2048,0x40000,0x80000000)==0x40000);
  static_assert(KCfgScale2Mem(0x80000000,2048,0x100000,0x100000000)==525312);
  static_assert(KCfgScale2Mem(UINT64_MAX,8192,8192,0x80000000)==8192);
  static_assert(KCfgScale2Mem(1,9,4,3)==8);
  static_assert(KCfgScale2Mem(2,9,4,3)==6);
  static_assert(KCfgScale2Mem(3,9,4,3)==4);
  static_assert(KCfgScale2Mem(0,9,4,0)==4);
  static_assert(KCfgScale2Mem(0,9,4,UINT64_MAX)==4);
  static_assert(KCfgScale2Mem(1ULL<<62,8,10,INT64_MAX)==7);

  // This object is assembled with the explicit test options in Makefile.
  assert(sys_mem_init_flag==1 && sys_mem_init_val==0xA5);
  assert(sys_heap_init_flag==1 && sys_heap_init_val==0);
  assert(sys_var_init_flag==0 && sys_var_init_val==0);
  assert(kcfg_boot_drv_let=='U' && kcfg_first_hd_drv_let=='D');
  assert(kcfg_cache_limit==0x100000000);
  assert(kcfg_first_dvd_drv_let=='U' && kcfg_mount_ide_auto==1 &&
         kcfg_mount_primary_hd==0);
  assert(!kcfg_boot_dvd_base0 && !kcfg_boot_dvd_base1 && !kcfg_boot_dvd_unit);
  assert(std::strcmp(kcfg_home_dir,"::/Account")==0);
  assert(KCfgHomeDrive(kcfg_home_dir,kcfg_boot_drv_let)=='U');
  assert(KCfgScale2Mem(0x20000000,kcfg_cache_min,kcfg_cache_max,
                      kcfg_cache_limit)==32768);
  sys_var_init_flag=1;
  sys_var_init_val=0x5A;
  assert(sys_var_init_flag==1 && sys_var_init_val==0x5A);
  std::puts("Kernel configuration checks passed");
}
