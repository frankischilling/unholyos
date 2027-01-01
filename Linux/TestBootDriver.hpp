#pragma once

#include "TestBootMedia.hpp"
#include "TestQemuMonitor.hpp"
#include "TestDesktopBoot.hpp"
#include "TestKernelBoot.hpp"
#include "TestVgaGames.hpp"
#include "TestStrings.hpp"
#include "TestFileBackedRedSea.hpp"
#include "TestCharacterGraphics.hpp"

void VerifyFixedArea(CMonitor &vm, const CBootMedia &media,
                     uint64_t heap,
                     const std::string &registers,
                     const std::string &output, CBootPhase phase,
                     bool mounted,const CCompilerState &compiler,const CBootSymbols &symbols);

void VerifyAdamHelp(CCharacterGraphicsTest &test);
void VerifyDolDocHelp(CCharacterGraphicsTest &test,bool hard_drive,std::string_view mode);
bool IsSpriteDrawingMode(std::string_view mode);
int TestSpriteDrawing(int argc,char **argv,bool reference);

int TestDistroBoot(const char *qemu, const fs::path &media,
                   const fs::path &dir, bool hard_drive, bool reference,
                   std::string_view mode, const char *cpus="1",
                   const char *catalog=nullptr,bool first_boot=true);
bool DistroHardDrive(std::string_view mode);
bool IsDistroBootMode(std::string_view mode);
bool IsDistroBootCpuMode(std::string_view mode);
void VerifyTourFiles(const fs::path &media);
void WaitDistroDesktop(CCharacterGraphicsTest &test,const char *prompt,
                      bool optional_tour=false);
bool DistroOnce(const fs::path &media);
void AnswerDistroOnce(CCharacterGraphicsTest &test,bool hard_drive,bool capture);
void WaitPostInstallStart(CCharacterGraphicsTest &test,bool staff,bool bundled=false);
void DeclinePostInstallExtras(CCharacterGraphicsTest &test, bool bundled = false);
int TestCatalogMedia(const char *qemu,const fs::path &image,const fs::path &dir);

fs::path CaptureGuestFile(CMonitor &vm, const fs::path &image,
                          uint64_t addr, uint64_t size);
fs::path CaptureGuestFile(CMonitor &vm, const fs::path &dir,
                          const std::string &output, const char *name);
void ChooseHDBoot(CMonitor &vm,const fs::path &dir,char drive='D');
void ChangeDVD(CMonitor &vm,const fs::path &media);
Bytes SupplementaryDVD(bool scan);
void WriteDVDImage(const fs::path &image,const Bytes &disc);
