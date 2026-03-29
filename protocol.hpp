#pragma once
#include"log.hpp"
#include<iostream>
#include<vector>
#include<string>
#include<sstream>
#include<unordered_map>
extern Log lg;
class Http_Request
{
public:
    bool Deserialization(std::string& head)
    {
       
        size_t start = 0;
        std::vector<std::string>_header;
        while (true)
        {
            std::string line;   
            size_t end = head.find("\r\n", start);
            if (end == std::string::npos)
            {
                return false;
            }
            line = head.substr(start, end - start);
            if (line.empty())
            {
                break;
            }
            start = end + 2;
            _header.push_back(line);
        }
        if (_header.size() < 1)
        {
            return false;
        }
        for (size_t i = 1; i < _header.size(); i++)
        {
            std::string line = _header[i];    
            ssize_t pos = line.find(":");
            if (pos == std::string::npos)
            {
                return false;
            }
            std::string key = line.substr(0, pos);
            size_t val_start = pos + 1;
            while (val_start < line.size() && std::isspace(line[val_start]))
            {
                val_start++;
            }
            std::string value = line.substr(val_start);
            headers[key] = value;
        }
        std::string first_line = _header[0];
        std::stringstream ss(first_line);
        ss >> method >> url >> http_version;
        return true;
    }
   
    void debugprint()
    {
        
        std::cout << std::endl;
        std::cout << method << " " << url << " " << http_version << std::endl;
        for (auto it = headers.begin(); it != headers.end(); it++)
        {
            std::cout << it->first << ": " << it->second << std::endl;
        }
        std::cout << std::endl;
        std::cout << text << std::endl;
        std::cout << std::endl;
    }
public:
    std::unordered_map<std::string, std::string> headers;
    std::string text;
    std::string method;
    std::string url;
    std::string http_version;
};

