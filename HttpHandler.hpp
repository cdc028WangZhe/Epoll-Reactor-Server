#pragma once
#include<iostream>
#include<fstream>
#include<string>
#include<sys/types.h>
#include<unistd.h>
#include<time.h>
#include"Connection.hpp"
#include<unordered_map>
#include"protocol.hpp"
#include"log.hpp"
#define BUFFER_SIZE 1024
#define RECV_TIMEOUT 1
#define RECV_ERROR -1
#define CLIENT_CLOSE 2
#include<queue>
#include<mutex>
#include<atomic>
extern Log lg;
extern std::string path;

std::string read_file(std::string file_path)
{
    std::ifstream file(file_path, std::ios::binary);
    if (!file.is_open())
    {
        lg.logmessage(info, "file not found:%s", file_path.c_str());
        return "";
    }
    std::streampos start = file.tellg();
    file.seekg(0, std::ios::end);
    std::streampos end = file.tellg();
    size_t file_size = end - start;
    std::string content;
    content.resize(file_size);
    file.seekg(0, std::ios::beg);
    file.read(&content[0], file_size);
    file.close();
    return content;
}

std::string Http_Get_Handler(Http_Request& hr);

void process_bad_request(Http_Request& hr, Buffer& out_buffer)
{
    lg.logmessage(Fatal, "bad request body");
    std::string headler_line = "HTTP/1.0 400 Bad Request\r\n";
    std::string header;
    if(hr.headers["Connection"]=="close"||hr.headers["Connection"]=="Close")
    {
           header="Connection: Close\r\n";
    }else if(hr.headers["Connection"]=="keep-alive"||hr.headers["Connection"]=="Keep-Alive")
    {
         header="Connection: Keep-Alive\r\n";
    }
    std::string content = "Bad Request";
    header += "Content-Length: " + std::to_string(content.size()) + "\r\n";
    header += "Content-Type: text/plain\r\n";
    header += "\r\n";
    out_buffer.append(headler_line.c_str(), headler_line.size());
    out_buffer.append(header.c_str(), header.size());
    out_buffer.append(content.c_str(), content.size());
}
bool process_calculation(std::unordered_map<std::string, std::string>& val, int& result)
{
    int a = std::stoi(val["a"]);
    int b = std::stoi(val["b"]);

    std::string op = val["op"];
    if (op == "+" || op == "%2B" || op == "%2b") 
    {
        op = "+";
    }
    else if (op == "-" || op == "%2D" || op == "%2d")
    {
        op = "-";
    }
    else if (op == "*" || op == "%2A" || op == "%2a") 
    {
        op = "*";
    }
    else if (op == "/" || op == "%2F" || op == "%2f")
    {
        op = "/";
    }
    else
    {
        lg.logmessage(Fatal, "unsupported operator:%s", op.c_str());
        return false;
    }

    switch (op[0]) 
    {
        case '+': 
            result = a + b;
            break;
        case '-': 
            result = a - b;
            break;
        case '*': 
            result = a * b;
            break;
        case '/': 
            if (b == 0)
            {
                lg.logmessage(warning, "division by zero");
                return false;
            }
            result = a / b;
            break; 
    }

    return true;
}

void Http_Post_Handler(Http_Request& hr,Buffer& out_buffer) {
    std::string res;
    std::unordered_map<std::string, std::string>val;
    size_t start = 0;
    if (hr.url == "/calc")
    {
        std::string body = hr.text;
        size_t pos1 = body.find("&");
        if (pos1 == std::string::npos)
        {
             process_bad_request(hr, out_buffer);
            return;
        }
        std::string expression = body.substr(start, pos1);
        size_t pos2 = expression.find("=");
        if (pos2 == std::string::npos)
        {
             process_bad_request(hr, out_buffer);
            return;
        }
        std::string result_key_str = expression.substr(start, pos2);
        std::string result_value_str = expression.substr(pos2 + 1);
        val[result_key_str] = result_value_str;
        start = pos1 + 1;
        pos1 = body.find("&", start);
        if (pos1 == std::string::npos)
        {
             process_bad_request(hr, out_buffer);
            return;
        }
        pos2 = body.find("=", start);
        if (pos2 == std::string::npos || pos2 > pos1)
        {
             process_bad_request(hr, out_buffer);
            return;
        }
        result_key_str = body.substr(start, pos2 - start);
        result_value_str = body.substr(pos2 + 1, pos1 - pos2 - 1);
        val[result_key_str] = result_value_str;
        start = pos1 + 1;
        pos2 = body.find("=", start);
        if (pos2 == std::string::npos)
        {
             process_bad_request(hr, out_buffer);
            return;
        }
        result_key_str = body.substr(start, pos2 - start);
        result_value_str = body.substr(pos2 + 1);
        val[result_key_str] = result_value_str;
        int calc_result;
        if (process_calculation(val, calc_result) == false)
        {
             process_bad_request(hr, out_buffer);
            return;
        }
        std::string headler_line = "HTTP/1.0 200 OK\r\n";
        std::string header;
        if(hr.headers["Connection"]=="close"|| hr.headers["Connection"]=="Close")
        {
             header ="Connection: Close\r\n";
        }else if(hr.headers["Connection"]=="keep-alive"|| hr.headers["Connection"]=="Keep-Alive")
        {
           header="Connection: Keep-Alive\r\n";   
        }
        header += "Content-Type: text/html\r\n";
        std::string content = "<html><head><meta charset='UTF-8'></head><body>";
        content += "<h2>计算结果展示</h2>";
        content += "<p style='font-size:24px;'>结果为: " + std::to_string(calc_result) + "</p>";
        content += "<a href='/'>返回首页</a>";
        content += "</body></html>";
        header += "Content-Length: " + std::to_string(content.size()) + "\r\n";
        header += "\r\n";
        out_buffer.append(headler_line.c_str(), headler_line.size());
        out_buffer.append(header.c_str(), header.size());
        out_buffer.append(content.c_str(), content.size());
    }
    else
    {
        lg.logmessage(Fatal, "unsupported post url:%s", hr.url.c_str());
         process_bad_request(hr, out_buffer);
        return;
    }
}
static std::unordered_map<std::string, std::string> map = {
    {".html","text/html"},
    {".css","text/css"},
    {".png","image/png"},
    {".jpg","image/jpeg"}
};
    static std::string suffix_handler(std::string suffix)
    {
        auto pos = map.find(suffix);
        if (pos == map.end())
        {
            return map[".html"];
        }
        return map[suffix];

    }
 
void Http_Get_Handler(Http_Request& hr,Buffer& out_buffer)
{
    std::string file_path;
    std::string content_type;
    if (hr.url == "/" || hr.url == "/index.html")
    {
        file_path = path + "/index.html";
        content_type = "text/html";
    }
    else
    {
        file_path = path + hr.url;
        ssize_t pos = file_path.rfind(".");
        if (pos == std::string::npos)
        {
            content_type = "text/html";
        }
        else {
            std::string suffix = file_path.substr(pos);
            content_type = suffix_handler(suffix);
        }
    }
    std::string body = read_file(file_path);
    std::string headler_line;
    std::string header;
    if (body.empty())
    {

        headler_line = "HTTP/1.0 404 Not Found\r\n";
          if(hr.headers["Connection"]=="close")
        {
            header += "Connection: Close\r\n";
        }
        else if(hr.headers["Connection"]=="keep-alive"||hr.headers["Connection"]=="Keep-Alive")
        {
            header+="Connection: Keep-Alive\r\n";
        }
        std::string content = read_file(path + "/404.html");
        header += "Content-Length: " + std::to_string(content.size()) + "\r\n";
        header += "Content-Type: text/html\r\n";
        header += "\r\n";
        out_buffer.append(headler_line.c_str(), headler_line.size());
        out_buffer.append(header.c_str(), header.size());
        out_buffer.append(content.c_str(), content.size());
    }
    else
    {
        headler_line = "HTTP/1.0 200 OK\r\n";
        header += "Content-Length: " + std::to_string(body.size()) + "\r\n";
        if(hr.headers["Connection"]=="close"||hr.headers["Connection"]=="Close")
        {
            header += "Connection: Close\r\n";
        }
        else if(hr.headers["Connection"]=="keep-alive"||hr.headers["Connection"]=="Keep-Alive")
        {
            header+="Connection: Keep-Alive\r\n";
        }
        header += "Content-type: " + content_type + "\r\n";
        header += "\r\n";
        out_buffer.append(headler_line.c_str(), headler_line.size());
        out_buffer.append(header.c_str(), header.size());
        out_buffer.append(body.c_str(), body.size());
    }
}


