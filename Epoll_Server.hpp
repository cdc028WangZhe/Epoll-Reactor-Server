#pragma once
#include<iostream>
#include<unistd.h>
#include<signal.h>
#include"daemon.hpp"
#include"Socket.hpp"
#include"log.hpp"
#include<string>
#include<sys/epoll.h>
#include<sys/eventfd.h>
#include<sys/time.h>
#include<sys/types.h>
#include<thread>
#include<queue>
#include<unordered_map>
#include<vector>
#include"HttpHandler.hpp"
#include"MinHeapTimer.hpp"
#include"Threadpool.h"
#include"Epollmanager.hpp"
#include"Connection.hpp"
#include<mutex>
#include<time.h>
#include<atomic>
#include<cerrno>
#include"protocol.hpp"

extern  std::string _deafault;
extern Log lg;

struct CloseRequest {
    int fd;
    uint64_t generation;
};

class CloseQueue
{

    public:
     void push(int fd,uint64_t generation)
     {
        std::lock_guard<std::mutex> lock(close_mtx);
        close_fds.push_back({fd,generation});
     }
    std::vector<CloseRequest> drain()
    {
         std::lock_guard<std::mutex> lock(close_mtx);
         std::vector<CloseRequest> tmp;
         tmp.swap(close_fds);
         return tmp;
    }
    std::vector<CloseRequest> close_fds;
    std::mutex close_mtx;
};
class Epoll_Server
{
public:
        Epoll_Server(uint16_t _port=8888, std::string _ip=_deafault)
                :port(_port)
                , ip(_ip)
            ,tp(threadpool::getinstance())
        {
           for(int i=0;i<65536;i++)
           {
                fd_generation[i]=0;
           } 
        }
        static void check_timeout_fun(Epoll_Server* server)
        {
            TimerNode node;
            while(true)
            {
                uint64_t now=time(NULL);
                if(server->Timer.pop_if_expired(now,node))
                {
                    server->close_queue.push(node.fd, server->fd_generation[node.fd]);
                    uint64_t val=1;
                    write(server->wakeup_fd,&val,sizeof(val));
                    lg.logmessage(info,"check timeout fd:%d",node.fd);
                }else
                {
                    uint64_t next;
                    if(server->Timer.next_expire(next))
                    {
                        uint64_t diff=next-now;
                        sleep(diff);
                    }else
                    {
                        sleep(5);
                    }
                }
            }
        }
    void recver(std::shared_ptr<Connection> conn)
    {
          if(conn->is_closed||conn->has_error)
          {
            return;
          }
          char buffer[65535];
          const size_t MAX_IN_BUFFER_SIZE = 10 * 1024 * 1024;

          while(true)
          {
            if (conn->in_buffer.readable_bytes() >= MAX_IN_BUFFER_SIZE)
            {
                lg.logmessage(warning, "Client fd %d buffer overflow! Force closing.", conn->fd);
                conn->has_error = true; // 触发状态机清理逻辑
                return;
            }
              int n=recv(conn->fd,buffer,sizeof(buffer),MSG_DONTWAIT);
              if(n<0)
              {
                if(errno==EAGAIN||errno==EWOULDBLOCK)
                {
                    break;
                }
                if(errno==EINTR)
                {
                    continue;
                }
                lg.logmessage(Fatal,"Client fd %d recv error:%s",conn->fd,strerror(errno));
                conn->has_error=true;
                return;
              }else if(n==0)
              {
                lg.logmessage(info,"Client fd %d close",conn->fd);
                conn->is_closed=true;
                return;
              }else
              {
                conn->in_buffer.append(buffer,n);
              }
          }
    }
    void sender(std::shared_ptr<Connection> conn)
    {
         while(conn->out_buffer.readable_bytes()>0)
         {
              int n=send(conn->fd,conn->out_buffer.peek(),conn->out_buffer.write_offset-conn->out_buffer.read_offset,MSG_DONTWAIT);
              if(n<0)
              {
                if(errno==EAGAIN||errno==EWOULDBLOCK)
                {
                    break;
                }
                if(errno==EINTR)
                {
                    continue;
                }
                lg.logmessage(Fatal,"Client fd %d send error:%s",conn->fd,strerror(errno));;
                conn->has_error=true;
                break;
              }else
              {
                   conn->out_buffer.retrieve(n);
              }
         }
    }
    void on_massage(std::shared_ptr<Connection> conn)
    {
        
        int process_count=0;
        while(process_count<10){
            Http_Request hr;
            if(conn->parse_state==PARSE_HEADER){
            const char* start = conn->in_buffer.peek();
            size_t len = conn->in_buffer.readable_bytes();
            const char* target = "\r\n\r\n";
            
            const char* pos = std::search(start, start + len, target, target + 4);

            if (pos == start + len) {
                return; 
            }
            size_t header_len = pos - start + 4;
            conn->header.append(start, header_len);
            conn->in_buffer.retrieve(header_len);
            conn->body_length=0;
            conn->parse_state=PARSE_BODY;
        }
             if(conn->parse_state==PARSE_BODY){
               if(conn->body_length==0)
               {
                  int pos2=conn->header.find("Content-Length:");
                  if(pos2==std::string::npos)
                  {
                    pos2=conn->header.find("content-length:");
                  }
                  if(pos2==std::string::npos) // 🌟 补上 ab 工具的大 C 小 l 格式！
                  {
                    pos2=conn->header.find("Content-length:");
                  }
                  if(pos2!=std::string::npos)
                  {
                    int pos3=conn->header.find("\r\n",pos2);
                      std::string content_length_str=conn->header.substr(pos2+15,pos3-pos2-15);
                      conn->body_length=stoi(content_length_str);
                  }
               }
               if(conn->body_length>0)
               {
                  if(conn->in_buffer.readable_bytes()<conn->body_length)
                  {
                    return;
                  }
               std::string body(conn->in_buffer.peek(),conn->in_buffer.peek()+conn->body_length);
               conn->in_buffer.retrieve(conn->body_length);
               hr.text=body;
                }else{
            hr.text="";
        }
        }
             hr.Deserialization(conn->header);
             conn->header="";
             conn->parse_state=PARSE_HEADER;
             hr.debugprint();

        if(hr.method=="GET")
        {
             Http_Get_Handler(hr,conn->out_buffer);
        }else if(hr.method=="POST")
        {
            Http_Post_Handler(hr,conn->out_buffer);
        }else
        {
             lg.logmessage(warning,"method unsupport");
             hr.headers["Connection"]="Close";
            process_bad_request(hr,conn->out_buffer);
             conn->is_closed=true;
             return;
        }
        process_count++;
        if(hr.headers["Connection"] == "close" || hr.headers["Connection"] == "Close")
        {
             conn->is_closed = true;
             return; 
        }
    }

      if(conn->in_buffer.readable_bytes()>0)
      {
        Timer.refresh(conn->fd,time(NULL)+60);
        conn->is_yielding=true;
           this->tp.push([conn,this](){
                    conn->is_yielding=false;
                    conn->write_cb(conn);
                    if(!conn->has_error)
                    conn->msg_cb(conn);
                  if (conn->is_yielding) 
                  return;
                  if(!conn->has_error)
                  conn->write_cb(conn);
                  this->Update_Epoll_State(conn);
           });
      }
    }
        void Accept()
        {
                while(true)
                {
                struct sockaddr_in Client;
                memset(&Client, 0, sizeof(Client));
                socklen_t Client_len = sizeof(Client);
                int connfd = listensock.accept(&Client,&Client_len);
                if(connfd<0)
                {
                    if(errno==EAGAIN||errno==EWOULDBLOCK)
                    {
                        break;
                    }
                   if(errno==EINTR)
                   {
                        continue;
                   }
                    return;
                }
                 bool is_add=ep.add(connfd,EPOLLIN|EPOLLET|EPOLLONESHOT);
                 if(is_add==false)
                 {
                    close(connfd);
                    continue;
                 }
                 fd_generation[connfd]++;
                 Timer.add(connfd,time(NULL)+60);
                auto conn=std::make_shared<Connection>(connfd,std::bind(&Epoll_Server::recver,this,std::placeholders::_1),
                std::bind(&Epoll_Server::sender,this,std::placeholders::_1),
                std::bind(&Epoll_Server::on_massage,this,std::placeholders::_1),
                CONN_CLIENT);
                conn->generation=fd_generation[connfd];
                 conn_map[connfd]=conn;
                 }
        }

         bool init()
        {
                listensock.socket();
                listensock.bind(ip, port);
                listensock.setnonblock();
                listensock.listen();
                bool is_listensock_add=ep.add(listensock.fd(),EPOLLIN|EPOLLET);
                if(is_listensock_add==false)
                {
                    return false;
                }
                auto listen_conn= std::make_shared<Connection>(listensock.fd(),nullptr,nullptr,nullptr,CONN_LISTEN,false);
                conn_map[listen_conn->fd]=listen_conn;
                wakeup_fd=eventfd(0,EFD_NONBLOCK);
                if(wakeup_fd<0)
                {
                    lg.logmessage(Fatal,"eventfd error:%s",strerror(errno));
                    return false;
                }
                bool is_wake_add=ep.add(wakeup_fd,EPOLLIN|EPOLLET);
                if(is_wake_add==false)
                {
                    return false;
                }
                auto wake_conn= std::make_shared<Connection>(wakeup_fd,nullptr,nullptr,nullptr,CONN_EVENTFD);
                conn_map[wakeup_fd]=wake_conn;
                return true;
        }
        void loop(bool isdaemon=false)
        {
                signal(SIGPIPE, SIG_IGN); // 🌟 全局忽略 SIGPIPE 信号
                if(isdaemon)
                {
                    Daemon d;
                    d.daemon();
                }
                tp.start();
                std::thread(&Epoll_Server::check_timeout_fun,this).detach();
                std::vector<struct epoll_event> active_fds;
                while(true)
                {
                    int n=ep.wait(active_fds,1000,-1);
                    if(n==0)
                    {
                        lg.logmessage(info,"epoll wait timeout");
                        continue;
                    }
                    for(int i=0;i<n;i++)
                    {
                         uint32_t events=active_fds[i].events;
                         int active_fd=active_fds[i].data.fd;
                        if(conn_map.find(active_fd)==conn_map.end())
                        {
                            continue;
                        }
                         std::shared_ptr<Connection> safe_conn=conn_map[active_fd];
                         if(safe_conn->type==CONN_LISTEN)
                         {
                            Accept();
                         }else if(safe_conn->type==CONN_EVENTFD)
                         {
                            uint64_t count;
                            while (read(wakeup_fd, &count, sizeof(count)) < 0)
                          {
                             if (errno == EINTR) continue;  // 被信号打断，重试
                             break;  // EAGAIN 或其他错误，退出
                                      }
                             std::vector<CloseRequest> close_fds=close_queue.drain();
                             for(auto req:close_fds)
                             {
                                auto it = conn_map.find(req.fd);
                          if (it != conn_map.end() && it->second->generation == req.generation)
                              {
                                    ep.del(req.fd);
                                   conn_map.erase(it);
                                 Timer.remove(req.fd);
                                      }
                                }                       
                         }else
                         {
                            tp.push([safe_conn,events,this](){
                                if (events & (EPOLLERR | EPOLLHUP))
                                  {
                         lg.logmessage(info, "Client fd %d Epoll Exception Wakeup!", safe_conn->fd);
                         safe_conn->has_error = true; 
                         this->close_queue.push(safe_conn->fd, safe_conn->generation);
                          uint64_t val = 1;
                           write(this->wakeup_fd, &val, sizeof(val));
                           return;
                                 }
                                 this->Timer.refresh(safe_conn->fd,time(NULL)+60);
                                if(events&EPOLLIN)
                                    {
                                        safe_conn->read_cb(safe_conn);
                                          if(!safe_conn->has_error&&safe_conn->in_buffer.readable_bytes()>0)
                                                  {
                                               safe_conn->msg_cb(safe_conn);
                                            }
                                    }
                                    if (safe_conn->is_yielding) 
                                     {
                                       return; 
                                                 }
                                    if (!safe_conn->has_error) 
                                    {
                                        safe_conn->write_cb(safe_conn);     
                                    }    
                                    Update_Epoll_State(safe_conn);        
                                   });
                             
                            }
                         }
                    }
                }

             Epoll_Server(const Epoll_Server&)=delete;
             Epoll_Server& operator=(const Epoll_Server&)=delete;    
private:
       void Update_Epoll_State(std::shared_ptr<Connection> safe_conn)
       {
       
           if(safe_conn->has_error)
            {
                uint64_t error_fd=1; 
                this->close_queue.push(safe_conn->fd, safe_conn->generation);
                write(wakeup_fd,&error_fd,sizeof(error_fd));
                                    }else
                                    {
                                        uint32_t new_event=EPOLLET|EPOLLONESHOT;
                                        if(safe_conn->is_closed)
                                        {
                                              if(safe_conn->out_buffer.readable_bytes()>0)
                                              {
                                                new_event|=EPOLLOUT;
                                                this->ep.mod(safe_conn->fd,new_event);
                                              }else
                                              {
                                                uint64_t close_fd=1;
                                                this->close_queue.push(safe_conn->fd, safe_conn->generation);
                                                write(wakeup_fd,&close_fd,sizeof(close_fd));
                                              }
                                        }else
                                        {
                                            new_event|=EPOLLIN;
                                            if(safe_conn->out_buffer.readable_bytes()>0)
                                            {
                                                new_event|=EPOLLOUT;
                                            }
                                            this->ep.mod(safe_conn->fd,new_event);
                                        }
                                    }
            
       }
        sock listensock;
        uint16_t port;
        std::string ip;
        EpollManager ep;        
        threadpool& tp;
        int wakeup_fd;
        CloseQueue close_queue;
        std::unordered_map<int,std::shared_ptr<Connection>> conn_map;
        MinHeapTimer Timer;
        uint64_t fd_generation[65536];
};


