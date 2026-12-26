#pragma once

#include "../../Kernel/KernelA.UHPP"
#include <cmath>
#include <sstream>

// Terry A. Davis's DVD suite calls TS once before each test. Use the actual
// strings in the installed file, including the two hard spaces in DoRandDemo.
static std::vector<std::string> SuiteStages(const Bytes &suite)
{
  const std::string text(suite.begin(),suite.end());
  std::vector<std::string> stages;
  size_t at=0;
  while ((at=text.find("TS(\"",at))!=text.npos) {
    at+=4;
    const auto end=text.find("\")",at);
    Require(end!=text.npos && end>at,"Invalid TS call in OSTestSuite");
    stages.emplace_back(text,at,end-at);
    at=end+2;
  }
  Require(stages.size()==171,"Expected 171 original TS calls");
  return stages;
}

static size_t VerifySuiteModule(const CFiles &files,const std::string &line)
{
  const std::string module="Compiler/Compiler.BIN.Z";
  const auto bin=Expand(module,FindFile(files,module));
  Require(bin.size()>sizeof(CBinFile) && HasBytes(bin,offsetof(CBinFile,bin_signature),"TOSB") &&
          ReadLE(bin,offsetof(CBinFile,file_size),8)==bin.size(),
          "Invalid LoadTest module header");
  const auto patch=ReadLE(bin,offsetof(CBinFile,patch_table_offset),8);
  Require(patch>=sizeof(CBinFile) && patch<bin.size(),"Invalid LoadTest patch table");
  uint64_t sum=0;
  for (auto b:bin)
    sum=sum*31+b;
  Require(line=="OS suite end 171 171 1 "+std::to_string(bin.size())+" "+std::to_string(int64_t(sum)),
          "LoadTest module differs from guest result: "+line);
  return bin.size();
}

static void VerifySuiteLog(const std::vector<std::string> &stages,const fs::path &path,
                           const CFiles &files)
{
  std::ifstream log(path);
  Require(bool(log),"Cannot read suite serial log");
  bool started=false,finished=false,compiler_error=false;
  size_t next=0,bytes=0;
  double previous=0;
  std::string line;
  while (std::getline(log,line)) {
    if (line.ends_with('\r'))
      line.pop_back();
    Require(line.find("Bin Not Found")==line.npos && line.find("Panic")==line.npos &&
            line.find("UnholyOS: fatal")==line.npos,"Guest failure: "+line);
    if (line.starts_with("Except:")) {
      Require(started && next && !finished,"Exception outside OSTestSuite");
      const auto &stage=stages[next-1];
      if (line.starts_with("Except:Compiler:") && stage=="GlblVars" && !compiler_error)
        compiler_error=true;
      else if (stage=="Exceptions" && (line.starts_with("Except:Point1:") ||
                                       line.starts_with("Except:Point3:")))
        continue;
      else
        Require(line.starts_with("Except::") && (stage=="Strut" || stage=="WebLog" ||
                stage=="MorseCode" || stage=="Hanoi"),"Unexpected exception in "+stage+": "+line);
    } else if (line.starts_with("OS suite begin")) {
      Require(!started && line=="OS suite begin 4 1 0 C","Wrong suite start: "+line);
      started=true;
    } else if (line.starts_with("OS step ")) {
      Require(started && !finished && next<stages.size(),"Unexpected stage: "+line);
      std::istringstream input(line.substr(8));
      size_t seen,ts;
      double seconds;
      std::string desc;
      Require((input>>seen>>ts>>seconds) && std::isfinite(seconds) && seconds>=previous &&
              seen==next+1 && ts==seen && std::getline(input,desc) &&
              desc==" "+std::to_string(next)+". "+stages[next],
              "Expected stage "+std::to_string(next)+" "+stages[next]+", got "+line);
      previous=seconds;
      next++;
    } else if (line.starts_with("OS suite end")) {
      Require(started && !finished && next==stages.size() && compiler_error,
              "Missing stages or GlblVars exception");
      bytes=VerifySuiteModule(files,line);
      finished=true;
    } else
      Require(!line.starts_with("OS "),"Invalid suite record: "+line);
  }
  Require(log.eof() && finished,"Incomplete suite after "+std::to_string(next)+" stages");
  std::cout<<"Verified "<<next<<" stages and "<<bytes<<" LoadTest compiler bytes\n";
}

static void VerifyWorkstationSuite(const CFiles &files,const fs::path &source,
                                   const fs::path &other,bool result)
{
  const std::string name="Misc/OSTestSuite.HC";
  const auto &suite=FindFile(files,name);
  Require(suite==FileRead(source),"Installed OSTestSuite differs from DVD source");
  const auto stages=SuiteStages(suite);
  if (!result) {
    const std::string once="Home/Once.HC.Z";
    Require(Expand(once,FindFile(files,once))==FileRead(other),"Missing suite startup code");
    Require(!files.contains("Compiler/Compiler.BIN.Z"),"LoadTest module already exists");
    std::cout<<"Verified writable suite input with "<<stages.size()<<" stages\n";
    return;
  }
  VerifySuiteLog(stages,other,files);
}
