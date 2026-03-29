#pragma once
#include<arpa/inet.h>
#include<netinet/in.h>
#include<fcntl.h>
#include<unistd.h>
#include<string>
#include<cstring>
#include<cstdlib>
#include"log.hpp"
extern Log lg;
const int MAXCONNNUM =500;
enum
{
    Socket_Error = 1,
    Bind_Error,
    Listen_Error,
    Accept_Error,
    Connect_Error,
    Usage_Error,
    Setnonblock_Error,
};

class sock
{
public:
    sock()
        :socketfd(-1)
    {

    }
    ~sock()
    {
        if (socketfd >= 0)
        {
            ::close(socketfd);
        }
    }
    int fd()
    {
        return socketfd;
   }
    void socket()
    {
        socketfd = ::socket(AF_INET, SOCK_STREAM, 0);
        
        if (socketfd < 0)
        {
           
            lg.logmessage(Fatal, "socket error");
            socketfd = -1;
            exit(Socket_Error);
        }
        int opt = 1;
        setsockopt(socketfd, SOL_SOCKET, SO_REUSEADDR | SO_REUSEPORT, &opt, sizeof(opt));
      
        lg.logmessage(info, "socket successfully");
    }

    void bind(std::string ip, uint16_t port)
    {
        
        if (socketfd < 0) 
        {
            lg.logmessage(Fatal, "socket not created");  
            exit(Socket_Error); 
        }

      
        struct sockaddr_in server;  
        memset(&server, 0, sizeof(server));  

       
        server.sin_family = AF_INET;  
        server.sin_port = htons(port);  
        if (ip == "0.0.0.0")  
        {
          
            server.sin_addr.s_addr = INADDR_ANY; 
        }
        else if (inet_pton(AF_INET, ip.c_str(), &server.sin_addr) <= 0)  
        {
           
            lg.logmessage(Fatal, "inet_pton fail");  
            ::close(socketfd);  
            socketfd = -1;  
            exit(Bind_Error);  
        }
        socklen_t serverlen = sizeof(server);  
        int n = ::bind(socketfd, (struct sockaddr*)&server, serverlen);  
        if (n < 0)  
        {
            lg.logmessage(Fatal, "bind error");  
            ::close(socketfd);  
            socketfd = -1;  
            exit(Bind_Error);  

        }
        lg.logmessage(info, "bind successfully");  
    }
   
    void listen()
    {
       
        if (socketfd < 0)
        {
            lg.logmessage(Fatal, "socket not created");
            exit(Socket_Error);
        }
        int n = ::listen(socketfd, MAXCONNNUM);
        if (n < 0)
        {
            lg.logmessage(Fatal, "listen error");
            ::close(socketfd);
            socketfd = -1;
            exit(Listen_Error);
        }
        lg.logmessage(info, "listen successfully");
    }

      void setnonblock()
    {
        int flags = fcntl(socketfd, F_GETFL, 0);
        if(flags < 0)
        {
            lg.logmessage(Fatal, "fcntl error");
            exit(Setnonblock_Error);
        }
        flags |= O_NONBLOCK;
        if(fcntl(socketfd, F_SETFL, flags)< 0)
        {
            lg.logmessage(Fatal, "fcntl error");
            exit(Setnonblock_Error);
        }
    }

    int accept(struct sockaddr_in* client, socklen_t* clientlen)
    {
        
        if (socketfd < 0)
        {
            
            lg.logmessage(Fatal, "socket not created");
            exit(Socket_Error);
        }

        int client_fd = ::accept(socketfd, (struct sockaddr*)client, clientlen);
        if (client_fd < 0)
        {
            if(errno == EAGAIN ||  errno == EWOULDBLOCK){
            return -1;
            }
            lg.logmessage(Fatal, "accept error");
            return -1;
        }

        lg.logmessage(info, "accept successfully");
        return client_fd;
    }
    void connect(struct sockaddr_in* server, socklen_t serverlen)
    {
        if (socketfd < 0)
        {
            lg.logmessage(Fatal, "socket not created");
            exit(Socket_Error);
        }
        int n = ::connect(socketfd, (struct sockaddr*)server, serverlen);
        if (n < 0)
        {
            lg.logmessage(Fatal, "connect error");
            ::close(socketfd);
            socketfd = -1;
            exit(Connect_Error);
        }
        lg.logmessage(info, "connect successfully");
    }
    void close()
    {
        if (socketfd >= 0)
        {
            ::close(socketfd);
            socketfd = -1;
        }
    }
    sock(const sock&) = delete;
    sock& operator=(const sock&) = delete;
private:
    int socketfd;
};

