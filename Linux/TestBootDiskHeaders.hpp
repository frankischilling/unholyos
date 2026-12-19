#pragma once

#include "TestBootJobHeaders.hpp"

// Public declarations and internal bindings from Terry A. Davis's Kernel/BlkDev.
namespace DiskHeaders {
constexpr JobHeaders::CBinding bindings[]{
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
    {"FilesFind","DskFind.HC.Z,27","File/Program Routines;File/FileNames",FF_RET1,2,true}};
}
