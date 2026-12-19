#pragma once

#include "TestBootJobHeaders.hpp"

// Declarations from Terry A. Davis's Kernel/BlkDev and Adam/ABlkDev.
namespace DiskHeaders {
constexpr JobHeaders::CBinding bindings[]{
    {"ATAPIStartStop","DskATA.HC.Z,144","File/System",FF_RET1,3,false},
    {"ATAReadBlks","DskATA.HC.Z,353","File/System",FF_RET1,4,false},
    {"ATAProbe","DskATA.HC.Z,376","File/System",FF_RET1,3,false},
    {"ATAWriteBlks","DskATA.HC.Z,464","File/System",FF_RET1,4,false},
    {"ATARep","DskATAId.HC.Z,134","PCI;Info;File/System;Devices",FF_RET1,3,true},
    {"ATARepFind","DskATAId.HC.Z,197","Install",FF_RET1,2,false},
    {"ATAIDDrvs","DskATAId.HC.Z,207","File/System",FF_RET1,3,true},
    {"ATAMount","DskATAId.HC.Z,248","File/System",FF_RET1,5,false},
    {"MountIDEAuto","DskATAId.HC.Z,263","File/System",0,0,true},
    {"DskCacheInit","DskCache.HC.Z,1","File/System",FF_RET1,1,false},
    {"DskCacheInvalidate","DskDrv.HC.Z,218","File/System",FF_RET1,1,true},
    {"FSize","DskCFile.HC.Z,1","File/CFile",FF_RET1,1,true},
    {"FOpen","DskCFile.HC.Z,9","File/CFile",FF_RET1,3,true},
    {"FClose","DskCFile.HC.Z,73","File/CFile",FF_RET1,1,true},
    {"FBlkRead","DskCFile.HC.Z,129","File/CFile",FF_RET1,4,true},
    {"FBlkWrite","DskCFile.HC.Z,181","File/CFile",FF_RET1,4,true},
    {"DirContextDel","DskDirContext.HC.Z,1","File/Internal",FF_RET1,2,true},
    {"DirContextNew","DskDirContext.HC.Z,23","File/Internal",FF_RET1,4,true},
    {"DirNew","DskDirA.HC.Z,1","File/Internal",FF_RET1,4,true},
    {"FileAttr","DskStrA.HC.Z,238","File/Internal",FF_RET1,2,false},
    {"DirEntryDel","DskDirA.HC.Z,14","File/Program Routines",FF_RET1,1,true},
    {"DirEntryDel2","DskDirA.HC.Z,23","File/Program Routines",FF_RET1,1,true},
    {"DirTreeDel","DskDirA.HC.Z,33","File/Program Routines",FF_RET1,1,true},
    {"DirTreeDel2","DskDirA.HC.Z,46","File/Program Routines",FF_RET1,1,true},
    {"FileFind","DskFind.HC.Z,54","File/Program Routines",FF_RET1,3,true},
    {"FileRead","DskFile.HC.Z,1","File/Program Routines",FF_RET1,3,true},
    {"FileWrite","DskFile.HC.Z,79","File/Program Routines",FF_RET1,5,true},
    {"FilesFind","DskFind.HC.Z,27","File/Program Routines;File/FileNames",FF_RET1,2,true},
    {"BlkDevChk","DskBlkDev.HC.Z,168","File/Low Level",FF_RET1,2,true},
    {"BlkDevDel","DskBlkDev.HC.Z,159","File/Low Level",FF_RET1,1,true},
    {"BlkDevLock","DskBlkDev.HC.Z,1","File/Low Level",FF_RET1,1,true},
    {"BlkDevNextFreeSlot","DskBlkDev.HC.Z,125","File/Low Level",FF_RET1,2,true},
    {"BlkDevUnlock","DskBlkDev.HC.Z,15","File/Low Level",FF_RET1,2,true},
    {"BlkDevsRelease","DskBlkDev.HC.Z,114","File/Low Level",0,0,true},
    {"BlkRead","DskBlk.HC.Z,31","File/Low Level",FF_RET1,4,true},
    {"BlkWrite","DskBlk.HC.Z,71","File/Low Level",FF_RET1,4,true},
    {"BlkWriteZero","DskBlk.HC.Z,2","File/Low Level",FF_RET1,3,true},
    {"Clus2Blk","DskClus.HC.Z,31","File/Low Level",FF_RET1,2,true},
    {"ClusAlloc","DskClus.HC.Z,128","File/Low Level",FF_RET1,4,true},
    {"ClusBlkRead","DskClus.HC.Z,44","File/Low Level",FF_RET1,4,true},
    {"ClusBlkWrite","DskClus.HC.Z,86","File/Low Level",FF_RET1,4,true},
    {"ClusNumNext","DskClus.HC.Z,1","File/Low Level",FF_RET1,3,true},
    {"ClusRead","DskClus.HC.Z,81","File/Low Level",FF_RET1,4,true},
    {"ClusWrite","DskClus.HC.Z,123","File/Low Level",FF_RET1,4,true},
    {"CopySingle","DskCopy.HC.Z,23","File/Low Level",FF_RET1,2,false},
    {"Drv2Let","DskDrv.HC.Z,153","File/Low Level",FF_RET1,1,true},
    {"DrvChk","DskDrv.HC.Z,142","File/Low Level",FF_RET1,2,true},
    {"DrvDel","DskDrv.HC.Z,69","File/Low Level",FF_RET1,1,true},
    {"DrvLock","DskDrv.HC.Z,1","File/Low Level",FF_RET1,1,true},
    {"DrvMakeFreeSlot","DskDrv.HC.Z,38","File/Low Level",FF_RET1,1,true},
    {"DrvModelNum","DskDrv.HC.Z,303","File/Low Level",FF_RET1,1,true},
    {"DrvNextFreeLet","DskDrv.HC.Z,51","File/Low Level",FF_RET1,1,true},
    {"DrvSerialNum","DskDrv.HC.Z,288","File/Low Level",FF_RET1,1,true},
    {"DrvTextAttrGet","DskDrv.HC.Z,321","File/Low Level",FF_RET1,1,true},
    {"DrvUnlock","DskDrv.HC.Z,14","File/Low Level",FF_RET1,2,true},
    {"DrvsRelease","DskDrv.HC.Z,27","File/Low Level",0,0,true},
    {"FAT32FreeClus","FileSysFAT.HC.Z,399","File/Low Level",FF_RET1,2,false},
    {"Let2BlkDev","DskBlkDev.HC.Z,180","File/Low Level",FF_RET1,2,true},
    {"Let2BlkDevType","DskDrv.HC.Z,172","File/Low Level",FF_RET1,1,true},
    {"Let2Drv","DskDrv.HC.Z,188","File/Low Level",FF_RET1,2,true},
    {"Let2Let","DskDrv.HC.Z,161","File/Low Level",FF_RET1,1,true},
    {"Name2DirClus","DskStrB.HC.Z,10","File/Low Level",FF_RET1,2,false},
    {"Name2ParentDirClus","DskStrB.HC.Z,50","File/Low Level",FF_RET1,2,false},
    {"RedSeaFreeClus","FileSysRedSea.HC.Z,248","File/Low Level",FF_RET1,3,false},
    {"DrvEnable","DskAddDev.HC.Z,170","Install",FF_RET1,2,true},
    {"BlkDevAdd","DskAddDev.HC.Z,27","File/System",FF_RET1,4,false}};

constexpr JobHeaders::CBinding paths[]{
    {"Cd2DirEntry","BlkDev/DskStrA.HC.Z,221","File/FileNames",FF_RET1,2,false},
    {"DirCur","BlkDev/DskStrA.HC.Z,281","File/FileNames",FF_RET1,2,true},
    {"DirFile","BlkDev/DskStrA.HC.Z,294","File/FileNames",FF_RET1,3,true},
    {"DirNameAbs","BlkDev/DskStrA.HC.Z,108","File/FileNames",FF_RET1,1,true},
    {"DrvIsWritable","BlkDev/DskDrv.HC.Z,206","File/FileNames",FF_RET1,2,true},
    {"ExtChg","BlkDev/DskStrA.HC.Z,203","File/FileNames",FF_RET1,2,true},
    {"ExtDft","BlkDev/DskStrA.HC.Z,212","File/FileNames",FF_RET1,2,true},
    {"FileExtDot","BlkDev/DskStrA.HC.Z,1","File/FileNames",FF_RET1,1,true},
    {"FileExtRem","BlkDev/DskStrA.HC.Z,10","File/FileNames",FF_RET1,2,true},
    {"FileNameAbs","BlkDev/DskStrA.HC.Z,171","File/FileNames",FF_RET1,2,true},
    {"FileNameChk","BlkDev/DskStrA.HC.Z,249","File/FileNames",FF_RET1,1,true},
    {"FilesFindMatch","BlkDev/DskStrA.HC.Z,40","File/FileNames",FF_RET1,3,true},
    {"IsDir","BlkDev/DskDirB.HC.Z,87","File/FileNames",FF_RET1,1,true},
    {"IsDotC","BlkDev/DskStrA.HC.Z,31","File/FileNames",FF_RET1,1,true},
    {"IsDotZ","BlkDev/DskStrA.HC.Z,22","File/FileNames",FF_RET1,1,true},
    {"PutDirLink","BlkDev/DskDirA.HC.Z,197","File/FileNames",FF_RET1,2,true},
    {"PutFileLink","BlkDev/DskDirA.HC.Z,160","File/FileNames",FF_RET1,4,true},
    {"ToFileLine","EdLite.HC.Z,303","File/FileNames",FF_RET1,3,true},
    {"ToggleZorNotZ","BlkDev/DskStrA.HC.Z,265","File/FileNames",FF_RET1,1,true},
    {"FileNameTmpTxt","BlkDev/DskStrA.HC.Z,276","File/FileNames;Misc",0,0,true},
    {"Cd","BlkDev/DskDirB.HC.Z,9","File/Cmd Line (Typically);Cmd Line (Typically)",FF_RET1,2,true},
    {"Del","BlkDev/DskCopy.HC.Z,82","File/Cmd Line (Typically);Cmd Line (Typically)",FF_RET1,4,true},
    {"Dir","BlkDev/DskDirB.HC.Z,102","File/Cmd Line (Typically);Cmd Line (Typically)",FF_RET1,2,true},
    {"DirMk","BlkDev/DskDirB.HC.Z,162","File/Cmd Line (Typically);Cmd Line (Typically)",FF_RET1,2,true},
    {"Drv","BlkDev/DskDrv.HC.Z,263","File/Cmd Line (Typically);Cmd Line (Typically)",FF_RET1,1,true},
    {"DskChg","BlkDev/DskDrv.HC.Z,237","File/Cmd Line (Typically);Cmd Line (Typically)",FF_RET1,1,true},
    {"HomeSet","BlkDev/DskDirB.HC.Z,1","File/Cmd Line (Typically);Cmd Line (Typically)",FF_RET1,1,true},
    {"DrvMap","BlkDev/DskDrv.HC.Z,252","File/Cmd Line (Typically);Cmd Line (Typically);Install",FF_RET1,2,true},
    {"DrvRep","BlkDev/DskDrv.HC.Z,331","Info;File/Cmd Line (Typically);Cmd Line (Typically);Install",0,0,true}};

constexpr char mount_index[]="Install;File/Cmd Line (Typically);Cmd Line (Typically);";
constexpr JobHeaders::CBinding commands[]{
    {"Mount2","Mount.HC.Z,2",mount_index,FF_RET1,3,false},
    {"Mount","Mount.HC.Z,138",mount_index,FF_RET1,1,true},
    {"Unmount","Mount.HC.Z,143",mount_index,FF_RET1,1,true},
    {"MountFile","Mount.HC.Z,148",mount_index,FF_RET1,1,true},
    {"DBlk","ADskA.HC.Z,2","File/Cmd Line (Typically);Cmd Line (Typically)",FF_RET1,2,true},
    {"DClus","ADskA.HC.Z,21","File/Cmd Line (Typically);Cmd Line (Typically)",FF_RET1,3,true},
    {"Dump","ADskA.HC.Z,42","File/Cmd Line (Typically);Cmd Line (Typically)",FF_RET1,2,true},
    {"Copy","ADskA.HC.Z,61","File/Cmd Line (Typically);Cmd Line (Typically)",FF_RET1,2,true},
    {"Move","ADskA.HC.Z,94","File/Cmd Line (Typically);Cmd Line (Typically)",FF_RET1,2,true},
    {"CopyTree2","ADskA.HC.Z,103","File/Cmd Line (Typically);Cmd Line (Typically)",FF_RET1,4,false},
    {"CopyTree","ADskA.HC.Z,122","File/Cmd Line (Typically);Cmd Line (Typically)",FF_RET1,3,true},
    {"DelTreeDirs","ADskA.HC.Z,161","File/Cmd Line (Typically);Cmd Line (Typically)",FF_RET1,1,false},
    {"DelTreeFiles","ADskA.HC.Z,177","File/Cmd Line (Typically);Cmd Line (Typically)",FF_RET1,1,false},
    {"DelTree","ADskA.HC.Z,193","File/Cmd Line (Typically);Cmd Line (Typically)",FF_RET1,2,true},
    {"TouchFile","ADskA.HC.Z,207","File/Cmd Line (Typically);Cmd Line (Typically)",FF_RET1,3,false},
    {"Touch","ADskA.HC.Z,232","File/Cmd Line (Typically);Cmd Line (Typically)",FF_RET1,4,true},
    {"DirTreeSerializeSize","ADskB.HC.Z,2","File/Internal",FF_RET1,1,false},
    {"DirTreeSerializeFill","ADskB.HC.Z,13","File/Internal",FF_RET1,2,false},
    {"DirTreeSerialize","ADskB.HC.Z,32","File/Internal",FF_RET1,2,true},
    {"DirTreeUnserialize2","ADskB.HC.Z,41","File/Internal",FF_RET1,2,false},
    {"DirTreeUnserialize","ADskB.HC.Z,56","File/Internal",FF_RET1,1,true},
    {"FOFlatten","ADskB.HC.Z,64","File/Program Routines",FF_RET1,3,false},
    {"Size1","ADskB.HC.Z,80","File/Program Routines",FF_RET1,3,false},
    {"Size","ADskB.HC.Z,103","File/Program Routines",FF_RET1,3,true},
    {"FileCnt","ADskB.HC.Z,119","File/Program Routines",FF_RET1,1,true},
    {"FF","ADskB.HC.Z,133","File/Cmd Line (Typically);Cmd Line (Typically)",FF_RET1,2,true},
    {"Zip","ADskB.HC.Z,150","File/Cmd Line (Typically);Cmd Line (Typically)",FF_RET1,2,true},
    {"Unzip","ADskB.HC.Z,170","File/Cmd Line (Typically);Cmd Line (Typically)",FF_RET1,2,true}};

constexpr JobHeaders::CBinding reports[]{
    {"LineRep1","LineRep.HC,3","Cmd Line (Typically)",FF_RET1,1,false},
    {"LineRep2","LineRep.HC,23","Cmd Line (Typically)",FF_RET1,2,false},
    {"LineRep","LineRep.HC,36","Cmd Line (Typically)",FF_RET1,2,true},
    {"SizeRep1","LineRep.HC,55","Cmd Line (Typically)",FF_RET1,2,false},
    {"SizeRep2","LineRep.HC,75","Cmd Line (Typically)",FF_RET1,2,false},
    {"SizeRep","LineRep.HC,91","Cmd Line (Typically)",FF_RET1,2,true}};

constexpr char partition_index[]="Install;File/Cmd Line (Typically);Cmd Line (Typically)";
constexpr char check_index[]="Info;File/Cmd Line (Typically);Cmd Line (Typically)";
constexpr JobHeaders::CBinding checks[]{
    {"DskPrt","DskPrt.HC,13",partition_index,FF_DOT_DOT_DOT,1,true},
    {"ChkDskConfirm","DskChk.HC,2",check_index,FF_RET1,2,false},
    {"RedSeaChkDskLst","DskChk.HC,13",check_index,FF_RET1,6,false},
    {"RedSeaChkDsk","DskChk.HC,47",check_index,FF_RET1,3,false},
    {"FAT32ChkDskLst","DskChk.HC,106",check_index,FF_RET1,6,false},
    {"FAT32ChkDsk","DskChk.HC,152",check_index,FF_RET1,3,false},
    {"DskChk","DskChk.HC,207",check_index,FF_RET1,3,true},
    {"RedSeaDrvView","DskChk.HC,232",check_index,FF_RET1,1,false},
    {"FAT32DrvView","DskChk.HC,274",check_index,FF_RET1,1,false},
    {"DrvView","DskChk.HC,316",check_index,FF_RET1,1,true},
    {"DskView","DskChk.HC,333",check_index,FF_RET1,1,true},
    {"RedSeaUnusedDrvSpace","DskChk.HC,388",check_index,FF_RET1,1,false},
    {"FAT32UnusedDrvSpace","DskChk.HC,406",check_index,FF_RET1,1,false},
    {"DrvUnused","DskChk.HC,424",check_index,FF_RET1,1,true}};
constexpr auto count=std::size(bindings)+std::size(paths)+std::size(commands)+
                     std::size(reports)+std::size(checks)+3; // CPlannedDrv and two defines

inline void PartitionDefine(CMonitor &vm,const std::array<uint64_t,11> &def,
                            std::set<std::string> &symbols)
{
  const auto name=ReadGuestName(vm,def[1]);
  const bool round=name=="ROUND_DRV_TO";
  Check((round || name=="DRV_HEADER") && uint32_t(def[2])==HTT_DEFINE_STR &&
            ReadGuestName(vm,def[3])==(round ? "FL:::/Adam/ABlkDev/DskPrt.HC,3" :
                                               "FL:::/Adam/ABlkDev/DskPrt.HC,4") &&
            ReadGuestName(vm,def[4])==partition_index &&
            ReadGuestName(vm,def[8])==(round ? "(63*255)" : "63") &&
            !def[9] && def[10]==UINT64_MAX && symbols.insert(name).second,
        "Invalid partition definition");
}
}
