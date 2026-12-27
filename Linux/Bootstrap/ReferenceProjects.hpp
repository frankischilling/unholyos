#pragma once

namespace ReferenceProjects
{
  // The project includes choose these files over older names in the archive.
  inline constexpr struct CVariant {
    const char *old_name,*project,*name;
  } variants[]{
    {"Adam/ABlkDev/ChkDsk.HC","Adam/ABlkDev/MakeABlkDev.HC","DskChk"},
    {"Adam/ABlkDev/PrtDsk.HC","Adam/ABlkDev/MakeABlkDev.HC","DskPrt"},
    {"Adam/Gr/GrMV.HC","Adam/Gr/MakeGr.HC","ScrnCast"},
    {"Kernel/BlkDev/DskCluster.HC","Kernel/BlkDev/MakeBlkDev.HC","DskClus"},
    {"Kernel/KEnd.HC","Kernel/Kernel.PRJ","KMain"},
  };
}
