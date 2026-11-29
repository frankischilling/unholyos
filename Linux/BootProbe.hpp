#pragma once

struct CDrv;
struct CLoadedModule;
struct CHashImport;
struct CTask;

// Guest boot checks and serial reports consumed by TestBoot.cpp.
void BootPreCompilerProbe();
void BootCompilerImageReport(const CLoadedModule &module);
void BootOpcodeResourceReport(const CDrv &dvd);
void BootKernelCfgReport();
void BootProbe();

CHashImport *BootPendingImport(CTask &task, const char *module_name,
                              const char *name);
void BootModuleReport(const CDrv &dv, CTask &task);
void BootLateImportReport(const CDrv &dv, CTask &task);
void BootHostModuleReport(const CDrv &dv, CTask &task);
void BootNativeImportReport(const CDrv &dv, CTask &task);
