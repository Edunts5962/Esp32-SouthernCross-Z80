#pragma once
#include "Arduino.h"
#include <functional>
#include <map>
#define HTTP_GET 0
#define HTTP_POST 1
struct WebServer {
    explicit WebServer(int){}
    std::map<std::pair<std::string,int>,std::function<void()>> routes;
    std::map<std::string,std::string> args;
    std::map<std::string,std::string> requestHeaders,responseHeaders;
    int status=0;
    std::string body;
    bool authenticate(const char*,const char*){return true;}
    void requestAuthentication(){status=401;}
    void sendHeader(const char* key,const char* value){responseHeaders[key]=value;}
    void send(int code,const char*,const char* text){status=code;body=text;}
    void send_P(int code,const char* type,const char* text){send(code,type,text);}
    void send_P(int code,const char*,const char* text,size_t length){status=code;body.assign(text,length);}
    void collectHeaders(const char*[],size_t){}
    template<class T> void on(const char* path,int method,T fn){routes[{path,method}]=fn;}
    void begin(){}
    void handleClient(){}
    String header(const char* key){auto it=requestHeaders.find(key);return it==requestHeaders.end()?String(std::string(key)=="X-SC-Action"?"1":""):String(it->second.c_str());}
    bool hasArg(const char* name){return args.count(name)!=0;}
    String arg(const char* name){auto it=args.find(name);return it==args.end()?String(""):String(it->second.c_str());}
    int request(const char* path,int method,std::map<std::string,std::string> params={}){
        args=std::move(params);status=0;body.clear();responseHeaders.clear();auto it=routes.find({path,method});
        if(it==routes.end())return 404;
        it->second();return status;
    }
};
