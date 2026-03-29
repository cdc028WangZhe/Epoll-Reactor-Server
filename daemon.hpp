#pragma once
#include<unistd.h>
#include<string>
#include<cstdlib>
#include<signal.h>
#include<fcntl.h>
#include"log.hpp"
extern Log lg;
std::string filename = "/dev/null";
std::string workingdirectory="/";
class Daemon
{
public:
        void daemon()
        {
          signal(SIGCHLD,SIG_IGN);
          signal(SIGHUP,SIG_IGN);
           pid_t id=fork();
          if(id<0)
          {
            lg.logmessage(Fatal,"fork fail");
            exit(1);
          }else if(id>0)
          {
            exit(0);
          }
                int n=setsid();
                  if(n<0)
                  {
                     lg.logmessage(Fatal,"setsid fail");
                     exit(1);
                  }
                                  int fd = open(filename.c_str(), O_RDWR);
                                  if (fd < 0)
                                  {
                                          lg.logmessage(Fatal, "open dev/null fail");
                                          exit(1);
 }
                  dup2(fd,STDIN_FILENO);
                  dup2(fd,STDOUT_FILENO);
                  dup2(fd,STDERR_FILENO);
                  if(chdir((workingdirectory).c_str())<0)
                  {
                    lg.logmessage(Fatal,"chdir fail");
                    close(fd);
                    exit(1);
                  }
                lg.logmessage(info,"demonize successfully");

        }
 };

