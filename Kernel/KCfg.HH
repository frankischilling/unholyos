// HolyC interface to KCfg.BIN. Record and options from Terry A. Davis's Kernel/KCfg.HC.
extern U8 *kernel_cfg_options;

#define CFG_MEM_INIT		0
#define CFG_HEAP_INIT		1
#define CFG_VAR_INIT		2
#define CFG_STAFF_MODE		3
#define CFG_HOME_DIR		4
#define CFG_NO_MP		5
#define CFG_TEXT_MODE		6
#define CFG_DONT_PROBE		7
#define CFG_MOUNT_IDE_AUTO	8
#define CFG_DBG_DISTRO	9
#define CFG_OPTIONS_NUM		10

#define CFG_HELP		10

class CKCfg
{
  U8 *dsk_cache_size_exp;
  CDoc *add_dev;
  U8 *dbg_distro_file,*dbg_distro_start;
  U8 *home_dir;
  Bool opts[CFG_OPTIONS_NUM];
  U8 mem_init_val,heap_init_val,var_init_val,
	boot_drv_let,mount_ide_auto_hd_let,mount_ide_auto_cd_let;
};

extern CDoc *KCfgAddDev(CKCfg *c);
extern U0 KCfgOptions(CKCfg *c);
extern CKCfg *KCfgNew();
extern U0 KCfgDel(CKCfg *c);
