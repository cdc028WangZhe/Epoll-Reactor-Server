#include"Epoll_Server.hpp"
#include"log.hpp"
#include<memory>

Log lg;
std::string _deafault="0.0.0.0";
std::string path="./wwwroot";
int main()
{
   char r_path[1024];
   if(realpath(path.c_str(),r_path)==nullptr)
   {
      lg.logmessage(Fatal,"realpath error");
      return -1;
   }
   path=r_path;
   std::unique_ptr<Epoll_Server> server(new Epoll_Server());
   if(!server->init())
   {
       lg.logmessage(Fatal,"server init error");
       return -1;
   }   
   server->loop();
   return 0;
}
