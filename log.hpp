#pragma once
#include<iostream>
#include<string>
#include<time.h>
#include<unistd.h>
#include<stdarg.h>
#include<fcntl.h>
#define SIZE 1024
#define screen 0
#define File 1
#define ClassFile 2
enum
{
    info,
    debug,
    warning,
    Fatal,
};
class Log
{
private:
    std::string memssage;
    int method;
public:
    Log(int _method = screen)
        :method(_method)
    {

    }
    void logmessage(int leval, const char* format, ...)
    {
        const char* _leval;
        switch (leval)
        {
        case info:
            _leval = "info";
            break;
        case debug:
            _leval = "debug";
            break;
        case warning:
            _leval = "warning";
            break;
        case Fatal:
            _leval = "Fatal";
            break;
        default:
            _leval= "unknow";
            break;
        }
        char timebuffer[SIZE];
        time_t t = time(NULL);
        struct tm* localTime = localtime(&t);
        snprintf(timebuffer, SIZE, "[%d-%d-%d-%d:%d]", localTime->tm_year + 1900, localTime->tm_mon + 1, localTime->tm_mday, localTime->tm_hour, localTime->tm_min);
        char rightbuffer[SIZE];
        va_list arg;
        va_start(arg, format);
        vsnprintf(rightbuffer, SIZE, format, arg);
        va_end(arg);
        char finalbuffer[2 * SIZE];
        int len = snprintf(finalbuffer, sizeof(finalbuffer), "[%s]%s:%s\n", _leval, timebuffer, rightbuffer);
        int fd=-1;
        switch (method)
        {
        case screen:
            std::cout << finalbuffer;
            break;
        case File:
            fd = open("log.txt", O_WRONLY | O_CREAT | O_APPEND, 0666);
            if (fd >= 0)
            {
                write(fd, finalbuffer, len);
                close(fd);
            }
            break;
        case ClassFile:
            switch (leval)
            {
            case info:
                fd = open("log/info.txt", O_WRONLY | O_CREAT | O_APPEND, 0666);
                break;
            case debug:
                fd = open("log/debug.txt", O_WRONLY | O_CREAT | O_APPEND, 0666);
                break;
            case warning:
                fd = open("log/Warning.txt", O_WRONLY | O_CREAT | O_APPEND, 0666);
                break;
            case Fatal:
                fd = open("log/Fatal.txt", O_WRONLY | O_CREAT | O_APPEND, 0666);
                break;
            }
            if (fd >= 0)
            {
                write(fd, finalbuffer, len);
                close(fd);
            }
        }
    }
};
extern Log lg;

