#pragma once
#include<unistd.h>
#include<vector>
#include<functional>
#include<memory>

enum ConType
{
    CONN_LISTEN,
    CONN_CLIENT,
    CONN_EVENTFD,
};

enum ParseState
{
    PARSE_HEADER,
    PARSE_BODY
};
class Buffer
{
    public:
    Buffer(size_t inital_capacity=4096)
    :read_offset(0)
    ,write_offset(0)
    {
        _buffer.resize(inital_capacity);
    }
    const char* peek()
    {
        return _buffer.data()+read_offset;
    }
    void retrieve(size_t len)
    {
          if(len<readable_bytes())
          {
              read_offset+=len;
          }else
          {
            read_offset=write_offset=0;
          }
    }
    size_t readable_bytes()
    {
        return write_offset-read_offset;
    }
    void append(const char* buf,size_t len)
    {
        if(write_offset+len>_buffer.size())
        {
            if(read_offset+(_buffer.size()-write_offset)>=len)
            {
                std::copy(_buffer.begin()+read_offset,_buffer.begin()+write_offset,_buffer.begin());
                int size=write_offset-read_offset;
                read_offset=0;
                write_offset=size;
            }else
            {
                _buffer.resize(2*_buffer.size()+len);
            }
        }  
            std::copy(buf,buf+len,_buffer.begin()+write_offset);
            write_offset+=len;
    }
    std::vector<char> _buffer;
    size_t read_offset;
    size_t write_offset;
};

class Connection:public std::enable_shared_from_this<Connection>
{
   public:
   using EventCallback=std::function<void(std::shared_ptr<Connection>)>;
    Connection(int _fd,EventCallback _read_cb,EventCallback _write_cb,EventCallback _msg_cb,ConType _type,bool _owner_fd=true)
    :fd(_fd)
    ,read_cb(_read_cb)
    ,write_cb(_write_cb)
    ,msg_cb(_msg_cb)
    ,is_closed(false)
    ,has_error(false)
    ,parse_state(PARSE_HEADER)
    ,body_length(0)
    ,type(_type)
    ,is_yielding(false)
    ,owner_fd(_owner_fd)
    ,generation(0)
    {

    }
    ~Connection()
    {
        if(owner_fd&&fd>0)
        {
            close(fd);
        }
    }
    ConType type;
    Buffer in_buffer;
    Buffer out_buffer;
    bool is_closed;
    bool has_error;
    bool is_yielding;// 🌟标志当前连接是否被重新推回了线程池
    int fd;
    std::string header;
    ParseState parse_state;
    size_t body_length;
    EventCallback read_cb;
    EventCallback write_cb;
    EventCallback msg_cb;
    bool owner_fd;
    uint64_t generation;
};
