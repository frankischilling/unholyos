#include "GodText.hpp"

#include <algorithm>
#include <cerrno>
#include <fcntl.h>
#include <sstream>
#include <sys/wait.h>
#include <unistd.h>

namespace fs=std::filesystem;

static void Check(bool okay,const char *message)
{
  if (!okay) throw std::runtime_error(message);
}

static std::string Run(const fs::path &dir,const fs::path &program,const char *file=nullptr)
{
  const auto exe=fs::absolute(program);
  auto pid=fork();
  Check(pid>=0,"Could not start text command");
  if (!pid) {
    if (chdir(dir.c_str())) _exit(126);
    int fd=open("output",O_WRONLY|O_CREAT|O_TRUNC,0600);
    if (fd<0 || dup2(fd,STDOUT_FILENO)<0) _exit(126);
    close(fd);
    execl(exe.c_str(),exe.c_str(),file,static_cast<char *>(nullptr));
    _exit(127);
  }
  int status;
  pid_t result;
  do { result=waitpid(pid,&status,0); } while (result<0 && errno==EINTR);
  Check(result==pid && WIFEXITED(status) && !WEXITSTATUS(status),"Text command failed");
  std::ifstream output(dir/"output",std::ios::binary);
  Check(bool(output),"No command output");
  return {std::istreambuf_iterator<char>(output),{}};
}

static void CheckPassage(const fs::path &dir,const fs::path &exe,const fs::path &source)
{
  const auto output=Run(dir,exe);
  std::istringstream header(output);
  std::string label;
  unsigned line;
  Check(header>>label>>line && label=="Line" && header.get()==':' && header.get()=='\n' &&
        line && line<=100000,"Wrong GodPassage heading");
  std::ifstream in(source,std::ios::binary);
  Check(bool(in),"Missing passage fixture");
  std::vector<std::string> lines;
  for (std::string s;std::getline(in,s);)
    lines.push_back(in.eof()?s:s+'\n');
  auto start=lines.size()-std::min<size_t>(line,lines.size());
  std::string expected;
  for (auto i=start;i<lines.size() && i<start+16;i++)
    expected+=lines[i];
  Check(output.substr(header.tellg())==expected,"Wrong GodPassage text");
}

static void CheckWords(const fs::path &dir,const fs::path &exe,unsigned count)
{
  auto output=Run(dir,exe,"words");
  Check(output.ends_with(" \n"),"Missing trailing space or newline");
  std::istringstream in(output);
  bool used[200]{};
  unsigned word;
  while (count--) {
    Check(in>>word && word<200 && !used[word],"Duplicate or invalid dictionary line");
    used[word]=true;
  }
  in>>std::ws;
  Check(in.eof(),"Too many words");
}

int main(int argc,char **argv)
{
  if (argc!=6) return 2;
  char path[]="/tmp/unholyos-text-XXXXXX";
  if (!mkdtemp(path)) return 1;
  const fs::path dir=path;
  try {
    Check(Passage("one\n\ntwo\n",2)=="\ntwo\n" && Passage("one\ntwo",1)=="two" &&
          Passage("abc",100000)=="abc" && Passage("",9).empty(),"Passage boundaries");
    CheckPassage(dir,argv[1],"Misc/Bible.TXT");
    std::ofstream(dir/"Bible.TXT")<<"First\n\nLast";
    CheckPassage(dir,argv[1],dir/"Bible.TXT");
    {
      std::ofstream words(dir/"words");
      for (unsigned i=0;i<200;i++) words<<i<<'\n';
    }
    CheckWords(dir,argv[2],10);
    CheckWords(dir,argv[3],100);
    CheckWords(dir,argv[4],32);
    CheckWords(dir,argv[5],32);
    std::ofstream(dir/"words")<<"twice\ntwice";
    Check(Run(dir,argv[2],"words")=="twice twice \n","Short dictionary lost a line");
    std::ofstream(dir/"words",std::ios::trunc).close();
    Check(Run(dir,argv[4],"words")=="\n","Empty dictionary output");
    Check(Run(dir,argv[5]).ends_with(" \n"),"Default dictionary unavailable");
    fs::remove_all(dir);
    std::cout<<"Verified passage offsets and all four dictionary commands\n";
    return 0;
  } catch (const std::exception &e) {
    std::cerr<<e.what()<<"\nEvidence: "<<dir<<'\n';
    return 1;
  }
}
