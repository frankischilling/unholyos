#include "KCfgImage.UHPP"

#define KCFG_FIELD(c,m) {#m,offsetof(c,m),sizeof(c::m)}
#define KCFG_EMBED(c,m,t) {#m,offsetof(c,m),sizeof(c::m),KCfg##t}

static constexpr CKCfgMember KCfgCDate[]={
  KCFG_FIELD(CDate,time),KCFG_FIELD(CDate,date),{}
};

static constexpr CKCfgMember KCfgCGDTEntry[]={
  KCFG_FIELD(CGDTEntry,lo),KCFG_FIELD(CGDTEntry,hi),{}
};

static constexpr CKCfgMember KCfgCGDT[]={
  KCFG_EMBED(CGDT,null,CGDTEntry),KCFG_EMBED(CGDT,boot_ds,CGDTEntry),
  KCFG_EMBED(CGDT,boot_cs,CGDTEntry),KCFG_EMBED(CGDT,cs32,CGDTEntry),
  KCFG_EMBED(CGDT,cs64,CGDTEntry),KCFG_EMBED(CGDT,cs64_ring3,CGDTEntry),
  KCFG_EMBED(CGDT,ds,CGDTEntry),KCFG_EMBED(CGDT,ds_ring3,CGDTEntry),
  KCFG_EMBED(CGDT,tr,CGDTEntry),KCFG_EMBED(CGDT,tr_ring3,CGDTEntry),{}
};

static constexpr CKCfgMember KCfgCSysLimitBase[]={
  KCFG_FIELD(CSysLimitBase,limit),KCFG_FIELD(CSysLimitBase,base),{}
};

static constexpr CKCfgMember KCfgCMemE820[]={
  KCFG_FIELD(CMemE820,base),KCFG_FIELD(CMemE820,len),
  KCFG_FIELD(CMemE820,type),KCFG_FIELD(CMemE820,pad),{}
};

static constexpr CKCfgMember KCfgCBinFile[]={
  KCFG_FIELD(CBinFile,jmp),KCFG_FIELD(CBinFile,module_align_bits),
  KCFG_FIELD(CBinFile,reserved),KCFG_FIELD(CBinFile,bin_signature),
  KCFG_FIELD(CBinFile,org),KCFG_FIELD(CBinFile,patch_table_offset),
  KCFG_FIELD(CBinFile,file_size),{}
};

static constexpr CKCfgMember KCfgCPatchTableAbsAddr[]={
  KCFG_FIELD(CPatchTableAbsAddr,eit_abs_addr),KCFG_FIELD(CPatchTableAbsAddr,abs_addres_cnt),
  KCFG_FIELD(CPatchTableAbsAddr,zero),KCFG_FIELD(CPatchTableAbsAddr,abs_addres),{}
};

static constexpr CKCfgMember KCfgCKernel[]={
  KCFG_EMBED(CKernel,h,CBinFile),KCFG_FIELD(CKernel,jmp),
  KCFG_FIELD(CKernel,boot_src),KCFG_FIELD(CKernel,boot_blk),
  KCFG_FIELD(CKernel,boot_patch_table_base),KCFG_FIELD(CKernel,sys_run_level),
  KCFG_EMBED(CKernel,compile_time,CDate),{"start",offsetof(CKernel,boot_base),0},
  KCFG_FIELD(CKernel,boot_base),KCFG_FIELD(CKernel,mem_E801),
  KCFG_EMBED(CKernel,mem_E820,CMemE820),KCFG_FIELD(CKernel,mem_physical_space),
  KCFG_EMBED(CKernel,sys_gdt_ptr,CSysLimitBase),KCFG_FIELD(CKernel,sys_pci_busses),
  KCFG_EMBED(CKernel,sys_gdt,CGDT),{}
};

static constexpr CKCfgMember KCfgCAP16BitInit[]={
  KCFG_FIELD(CAP16BitInit,jmp),KCFG_EMBED(CAP16BitInit,ap_gdt_ptr,CSysLimitBase),{}
};

static constexpr CKCfgMember KCfgCATARep[]={
  KCFG_FIELD(CATARep,next),KCFG_FIELD(CATARep,num),KCFG_FIELD(CATARep,type),
  KCFG_FIELD(CATARep,base0),KCFG_FIELD(CATARep,base1),KCFG_FIELD(CATARep,unit),
  KCFG_FIELD(CATARep,irq),{}
};

static constexpr CKCfgMember KCfgCMBRPrt[]={
  KCFG_FIELD(CMBRPrt,active),KCFG_FIELD(CMBRPrt,start_head),
  KCFG_FIELD(CMBRPrt,start_cyl),KCFG_FIELD(CMBRPrt,type),
  KCFG_FIELD(CMBRPrt,end_head),KCFG_FIELD(CMBRPrt,end_cyl),
  KCFG_FIELD(CMBRPrt,offset),KCFG_FIELD(CMBRPrt,size),{}
};

static constexpr CKCfgMember KCfgCMasterBoot[]={
  KCFG_FIELD(CMasterBoot,code),KCFG_FIELD(CMasterBoot,media_id),
  KCFG_FIELD(CMasterBoot,zero),KCFG_EMBED(CMasterBoot,p,CMBRPrt),
  KCFG_FIELD(CMasterBoot,signature),{}
};

static constexpr CKCfgMember KCfgCRedSeaBoot[]={
  KCFG_FIELD(CRedSeaBoot,jump_and_nop),KCFG_FIELD(CRedSeaBoot,signature),
  KCFG_FIELD(CRedSeaBoot,reserved),KCFG_FIELD(CRedSeaBoot,drv_offset),
  KCFG_FIELD(CRedSeaBoot,sects),KCFG_FIELD(CRedSeaBoot,root_clus),
  KCFG_FIELD(CRedSeaBoot,bitmap_sects),KCFG_FIELD(CRedSeaBoot,unique_id),
  KCFG_FIELD(CRedSeaBoot,code),KCFG_FIELD(CRedSeaBoot,signature2),{}
};

static constexpr CKCfgMember KCfgCFAT32Boot[]={
  KCFG_FIELD(CFAT32Boot,jump_and_nop),KCFG_FIELD(CFAT32Boot,oem_name),
  KCFG_FIELD(CFAT32Boot,bytes_per_sect),KCFG_FIELD(CFAT32Boot,sects_per_clus),
  KCFG_FIELD(CFAT32Boot,reserved_sects),KCFG_FIELD(CFAT32Boot,copies_of_fat),
  KCFG_FIELD(CFAT32Boot,max_root_dir_entries),KCFG_FIELD(CFAT32Boot,old_sects_in_drv),
  KCFG_FIELD(CFAT32Boot,media_desc),KCFG_FIELD(CFAT32Boot,old_sects_per_fat),
  KCFG_FIELD(CFAT32Boot,sects_per_track),KCFG_FIELD(CFAT32Boot,num_heads),
  KCFG_FIELD(CFAT32Boot,hidden_sects),KCFG_FIELD(CFAT32Boot,sects),
  KCFG_FIELD(CFAT32Boot,sects_per_fat),KCFG_FIELD(CFAT32Boot,flags),
  KCFG_FIELD(CFAT32Boot,version),KCFG_FIELD(CFAT32Boot,root_clus),
  KCFG_FIELD(CFAT32Boot,file_system_info_sect),KCFG_FIELD(CFAT32Boot,backup_boot_sect),
  KCFG_FIELD(CFAT32Boot,reserved),KCFG_FIELD(CFAT32Boot,log_drv_num),
  KCFG_FIELD(CFAT32Boot,unused),KCFG_FIELD(CFAT32Boot,ext_signature),
  KCFG_FIELD(CFAT32Boot,serial_num),KCFG_FIELD(CFAT32Boot,vol_name),
  KCFG_FIELD(CFAT32Boot,fat_name),KCFG_FIELD(CFAT32Boot,code),
  KCFG_FIELD(CFAT32Boot,signature),{}
};

static constexpr CKCfgMember KCfgCFAT32FileInfoSect[]={
  KCFG_FIELD(CFAT32FileInfoSect,signature1),KCFG_FIELD(CFAT32FileInfoSect,unknown),
  KCFG_FIELD(CFAT32FileInfoSect,signature2),KCFG_FIELD(CFAT32FileInfoSect,free_clus),
  KCFG_FIELD(CFAT32FileInfoSect,most_recently_alloced),KCFG_FIELD(CFAT32FileInfoSect,reserved),
  KCFG_FIELD(CFAT32FileInfoSect,signature3),{}
};

static constexpr CKCfgMember KCfgCFAT32DirEntry[]={
  KCFG_FIELD(CFAT32DirEntry,name),KCFG_FIELD(CFAT32DirEntry,attr),
  KCFG_FIELD(CFAT32DirEntry,NTres),KCFG_FIELD(CFAT32DirEntry,CrtTimeTenth),
  KCFG_FIELD(CFAT32DirEntry,CrtTime),KCFG_FIELD(CFAT32DirEntry,CrtDate),
  KCFG_FIELD(CFAT32DirEntry,LstAccDate),KCFG_FIELD(CFAT32DirEntry,clus_hi),
  KCFG_FIELD(CFAT32DirEntry,WrtTime),KCFG_FIELD(CFAT32DirEntry,WrtDate),
  KCFG_FIELD(CFAT32DirEntry,clus_lo),KCFG_FIELD(CFAT32DirEntry,size),{}
};

static constexpr CKCfgMember KCfgCFAT32DirEntryLong[]={
  KCFG_FIELD(CFAT32DirEntryLong,ord),KCFG_FIELD(CFAT32DirEntryLong,name1),
  KCFG_FIELD(CFAT32DirEntryLong,attr),KCFG_FIELD(CFAT32DirEntryLong,type),
  KCFG_FIELD(CFAT32DirEntryLong,xsum),KCFG_FIELD(CFAT32DirEntryLong,name2),
  KCFG_FIELD(CFAT32DirEntryLong,zero),KCFG_FIELD(CFAT32DirEntryLong,name3),{}
};

static constexpr CKCfgMember KCfgCDirEntry[]={
  KCFG_FIELD(CDirEntry,next),KCFG_FIELD(CDirEntry,parent),KCFG_FIELD(CDirEntry,sub),
  KCFG_FIELD(CDirEntry,full_name),KCFG_FIELD(CDirEntry,user_data),KCFG_FIELD(CDirEntry,user_data2),
  {"start",offsetof(CDirEntry,attr),0}, // U0 marks the start of the on-disk part.
  KCFG_FIELD(CDirEntry,attr),KCFG_FIELD(CDirEntry,name),KCFG_FIELD(CDirEntry,clus),
  KCFG_FIELD(CDirEntry,size),KCFG_EMBED(CDirEntry,datetime,CDate),{}
};

static constexpr CKCfgMember KCfgCFile[]={
  KCFG_FIELD(CFile,flags),KCFG_EMBED(CFile,de,CDirEntry),KCFG_FIELD(CFile,dv),
  KCFG_FIELD(CFile,fblk_num),KCFG_FIELD(CFile,clus),KCFG_FIELD(CFile,file_clus_num),
  KCFG_FIELD(CFile,max_blk),KCFG_FIELD(CFile,clus_buf),{}
};

static constexpr CKCfgMember KCfgCBlkDev[]={
  KCFG_FIELD(CBlkDev,lock_fwding),KCFG_FIELD(CBlkDev,locked_flags),
  KCFG_FIELD(CBlkDev,bd_signature),KCFG_FIELD(CBlkDev,type),KCFG_FIELD(CBlkDev,flags),
  KCFG_FIELD(CBlkDev,first_drv_let),KCFG_FIELD(CBlkDev,unit),KCFG_FIELD(CBlkDev,pad),
  KCFG_FIELD(CBlkDev,base0),KCFG_FIELD(CBlkDev,base1),KCFG_FIELD(CBlkDev,blk_size),
  KCFG_FIELD(CBlkDev,drv_offset),KCFG_FIELD(CBlkDev,init_root_dir_blks),
  KCFG_FIELD(CBlkDev,max_blk),KCFG_FIELD(CBlkDev,dev_id_record),KCFG_FIELD(CBlkDev,RAM_dsk),
  KCFG_FIELD(CBlkDev,file_dsk_name),KCFG_FIELD(CBlkDev,file_dsk),KCFG_FIELD(CBlkDev,owning_task),
  KCFG_FIELD(CBlkDev,last_time),KCFG_FIELD(CBlkDev,max_reads),KCFG_FIELD(CBlkDev,max_writes),{}
};

static constexpr CKCfgMember KCfgCDrv[]={
  KCFG_FIELD(CDrv,locked_flags),KCFG_FIELD(CDrv,dv_signature),KCFG_FIELD(CDrv,drv_let),
  KCFG_FIELD(CDrv,pad),KCFG_FIELD(CDrv,fs_type),KCFG_FIELD(CDrv,drv_offset),
  KCFG_FIELD(CDrv,size),KCFG_FIELD(CDrv,prt_num),KCFG_FIELD(CDrv,file_system_info_sect),
  KCFG_FIELD(CDrv,fat1),KCFG_FIELD(CDrv,fat2),KCFG_FIELD(CDrv,root_clus),
  KCFG_FIELD(CDrv,data_area),KCFG_FIELD(CDrv,spc),KCFG_EMBED(CDrv,fat32_local_time_offset,CDate),
  KCFG_FIELD(CDrv,owning_task),KCFG_FIELD(CDrv,bd),KCFG_FIELD(CDrv,fis),
  KCFG_FIELD(CDrv,fat_blk_dirty),KCFG_FIELD(CDrv,cur_fat_blk_num),KCFG_FIELD(CDrv,cur_fat_blk),
  KCFG_FIELD(CDrv,next_free),KCFG_FIELD(CDrv,last_free),{}
};

#undef KCFG_EMBED
#undef KCFG_FIELD

#define KCFG_CLASS(c) {#c,0,sizeof(c),KCfg##c}
const CKCfgMember CKCfgInput::classes[]={
  KCFG_CLASS(CDate),KCFG_CLASS(CGDTEntry),KCFG_CLASS(CGDT),KCFG_CLASS(CSysLimitBase),
  KCFG_CLASS(CMemE820),KCFG_CLASS(CBinFile),KCFG_CLASS(CPatchTableAbsAddr),
  KCFG_CLASS(CKernel),KCFG_CLASS(CAP16BitInit),KCFG_CLASS(CATARep),
  KCFG_CLASS(CMBRPrt),KCFG_CLASS(CMasterBoot),
  KCFG_CLASS(CRedSeaBoot),KCFG_CLASS(CFAT32Boot),KCFG_CLASS(CFAT32FileInfoSect),
  KCFG_CLASS(CFAT32DirEntry),KCFG_CLASS(CFAT32DirEntryLong),KCFG_CLASS(CDirEntry),
  KCFG_CLASS(CFile),KCFG_CLASS(CBlkDev),KCFG_CLASS(CDrv),{}
};
#undef KCFG_CLASS
