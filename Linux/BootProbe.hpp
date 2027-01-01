#pragma once

#include <stdint.h>

struct CDrv;
struct CJob;
struct CLoadedModule;
struct CHashImport;
struct CTask;
struct CExeResult;

// Guest boot checks and serial reports consumed by TestBoot.cpp.
void BootPreCompilerProbe();
void BootCompilerImageReport(const CLoadedModule &module);
void BootOpcodeResourceReport(const CDrv &dvd);
void BootKernelCfgReport();
void BootProbe();
void BootProbeServeSpawn(CJob *job);
void BootHexField(const char *label, uint64_t value);
void BootHexLast(const char *label,uint64_t value);
void BootProgramStart(const char *path);
void BootProgramFinish(const char *path,uint64_t checks);

CHashImport *BootPendingImport(CTask &task, const char *module_name,
                              const char *name);
void BootModuleReport(const CDrv &dv, CTask &task);
void BootLateImportReport(const CDrv &dv, CTask &task);
void BootHostModuleReport(const CDrv &dv, CTask &task);
void BootNativeImportReport(const CDrv &dv, CTask &task);
void BootSoundReport(const CDrv &dvd, CTask &task);
void BootProbeIndex(const CDrv *dv);
bool BootProbeExists(const CDrv &dv,const char *path);
CExeResult BootFileProgramReport(const CDrv &dv, const char *path);
void BootGuestFileReport(const CDrv &dv, const char *path);
bool BootCompileModule(const char *source,const char *path);
void BootSourceModuleReport(const CDrv &dvd, CTask &task, const char *source,bool separate=false);
