// Exercise the VMX and DVD copy without starting Workstation.
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <sys/wait.h>
#include <unistd.h>

namespace fs=std::filesystem;

static void Write(const fs::path &path,const std::string &bytes)
{
  std::ofstream file;
  file.exceptions(std::ios::failbit|std::ios::badbit);
  file.open(path,std::ios::binary);
  file.write(bytes.data(),bytes.size());
  file.close();
}

static std::string Read(const fs::path &path)
{
  std::ifstream file(path,std::ios::binary);
  if (!file)
    throw std::runtime_error("Missing "+path.string());
  return {std::istreambuf_iterator<char>(file),{}};
}

static void Run(const char *tool,const fs::path &image,const fs::path &dir,
                bool copy,bool pass,const char *slot="1:0")
{
  auto pid=fork();
  if (!pid) {
    if (copy)
      execl(tool,tool,"--copy-dvd","dvd",image.c_str(),dir.c_str(),"",slot,nullptr);
    else
      execl(tool,tool,"stock",image.c_str(),dir.c_str(),"",slot,nullptr);
    _exit(127);
  }
  int result;
  if (pid<0 || waitpid(pid,&result,0)!=pid || !WIFEXITED(result) ||
      WEXITSTATUS(result)!=(pass ? 0 : 1))
    throw std::runtime_error("Unexpected VMware result for "+dir.string());
}

int main(int argc,char **argv)
try {
  if (argc!=2)
    throw std::runtime_error("Usage: TestVMwareDVD path-to-VMware");
  auto name=(fs::temp_directory_path()/"vmware-dvd-XXXXXX").string();
  if (!mkdtemp(name.data()))
    throw std::runtime_error("Cannot create temporary VM directory");
  const auto root=fs::canonical(name);
  const auto iso=root/"test dvd.iso",other=root/"other.iso";
  const auto local=root/"local",vm=root/"VM with spaces",copy=vm/"Boot.iso";
  const std::string data(65537,'\xAA');
  Write(iso,data);
  Run(argv[1],iso,local,false,true);
  Run(argv[1],iso,local,false,true);
  if (fs::exists(local/"Boot.iso") ||
      Read(local/"Boot.vmx").find("ide1:0.fileName = \"../test dvd.iso\"")==std::string::npos)
    throw std::runtime_error("A local DVD needs a relative path");
  Run(argv[1],iso,vm,true,true);
  const auto vmx=Read(vm/"Boot.vmx");
  if (vmx.find("ide1:0.fileName = \"Boot.iso\"")==vmx.npos ||
      fs::equivalent(iso,copy) || Read(copy)!=data)
    throw std::runtime_error("Missing private DVD copy");
  Run(argv[1],iso,vm,true,true);
  Run(argv[1],iso,vm,true,false,"0:1");
  Write(other,data);
  Run(argv[1],other,vm,true,false);
  auto changed=data;
  changed.back()=0;
  Write(iso,changed);
  Run(argv[1],iso,vm,true,false);
  if (Read(copy)!=data || Read(iso)!=changed || Read(vm/"Boot.vmx")!=vmx)
    throw std::runtime_error("Setup replaced an existing VM or its input");
  Write(iso,data);
  Write(copy,data.substr(1));
  Run(argv[1],iso,vm,true,false);
  fs::remove(copy);
  Run(argv[1],iso,vm,true,false);
  fs::create_symlink(iso,copy);
  Run(argv[1],iso,vm,true,false);
  if (!fs::is_symlink(copy) || Read(iso)!=data || Read(vm/"Boot.vmx")!=vmx)
    throw std::runtime_error("Setup modified the VM or its linked source");
  fs::remove_all(root);
  std::cout<<"Verified relative and copied DVDs, reuse and six rejected changes\n";
} catch (const std::exception &e) {
  std::cerr<<e.what()<<'\n';
  return 1;
}
