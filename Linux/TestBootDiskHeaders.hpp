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
    {"FBlkWrite","DskCFile.HC.Z,181","File/CFile",FF_RET1,4,true}};
}
