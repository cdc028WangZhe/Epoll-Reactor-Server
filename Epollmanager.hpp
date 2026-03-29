#pragma once
#include<sys/epoll.h>
#include<unistd.h>
#include<vector>
#include"log.hpp"

extern Log lg;
class EpollManager
{
    public:
  EpollManager()
  {
       epoll_fd=epoll_create(1);
      if(epoll_fd==-1)
      {
        lg.logmessage(Fatal,"epoll_create error");
        exit(1);
      }
  }
bool add(int fd,uint32_t events)
{
    struct epoll_event ev;
    ev.events=events;
    ev.data.fd=fd;
    int n=epoll_ctl(epoll_fd,EPOLL_CTL_ADD,fd,&ev);
    if(n==-1)
    {
        lg.logmessage(warning,"epoll_ctl ADD warning on fd %d: %d ",fd,errno);
        return false;
    }
    return true;
}
bool del(int fd)
{
     int n=epoll_ctl(epoll_fd,EPOLL_CTL_DEL,fd,nullptr);
     if(n==-1)
     {
        lg.logmessage(warning,"epoll_ctl DEL warning on fd %d : %d",fd,errno);
        return false;
     }
     return true;
}
bool mod(int fd,uint32_t events)
{
    struct epoll_event ev;
    ev.events=events;
    ev.data.fd=fd;
    int n=epoll_ctl(epoll_fd,EPOLL_CTL_MOD,fd,&ev);
    if(n==-1)
    {
        lg.logmessage(warning,"epoll_ctl MOD warning on fd %d : %d",fd,errno);
        return false;
    }
    return true;
}
int wait(std::vector<epoll_event>& events,int maxevents,int timeout)
{
     events.resize(maxevents);
    int n=epoll_wait(epoll_fd,events.data(),maxevents,timeout);
    if(n<0&&errno!=EINTR)
    {
        lg.logmessage(Fatal,"epoll_wait error");
    }
    return n;
}
~EpollManager()
{
    if(epoll_fd>0)
    {
        close(epoll_fd);
    }
}
    EpollManager(const EpollManager&)=delete;
   EpollManager& operator=(const EpollManager&)=delete;
    int epoll_fd;
};
