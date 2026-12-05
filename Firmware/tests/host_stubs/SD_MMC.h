#pragma once
#include "Arduino.h"
#include <map>
#include <vector>
#include <set>
#define FILE_READ "r"
#define FILE_WRITE "w"
class File {
    std::vector<uint8_t>* data=nullptr;
    size_t pos=0;
    std::map<std::string,std::vector<uint8_t>>* directory=nullptr;
    std::vector<std::string> paths;
    std::set<std::string>* dirs=nullptr;
    std::string path;
public:
    File()=default;
    explicit File(std::vector<uint8_t>*p,const std::string &name=""):data(p),path(name){}
    File(std::map<std::string,std::vector<uint8_t>> *d,const std::string &name,std::set<std::string>* dd=nullptr):directory(d),path(name),dirs(dd) {
        std::string prefix=path+"/";
        std::set<std::string> unique;
        for(auto &f:*d)if(f.first.compare(0,prefix.size(),prefix)==0){
            auto end=f.first.find('/',prefix.size());
            unique.insert(f.first.substr(0,end));
        }
        if(dirs)for(const auto &p:*dirs)if(p.compare(0,prefix.size(),prefix)==0){auto end=p.find('/',prefix.size());unique.insert(p.substr(0,end));}
        paths.assign(unique.begin(),unique.end());
    }
    explicit operator bool()const{return data||directory;}
    bool isDirectory()const{return directory!=nullptr;}
    const char* name()const{return path.c_str();}
    File openNextFile(){if(!directory||pos>=paths.size())return File();auto p=paths[pos++];auto f=directory->find(p);return f==directory->end()?File(directory,p,dirs):File(&f->second,p);}
    size_t size()const{return data?data->size():0;}
    size_t read(uint8_t *d,size_t n){if(!data)return 0;n=std::min(n,data->size()-pos);memcpy(d,data->data()+pos,n);pos+=n;return n;}
    size_t write(const uint8_t*d,size_t n){if(!data)return 0;data->insert(data->end(),d,d+n);return n;}
    void close(){}
};
struct SDMock {
    std::map<std::string,std::vector<uint8_t>> files;
    bool setPins(int,int,int,int,int,int){return true;}
    bool begin(const char*,bool,bool){return true;}
    std::set<std::string> dirs;
    bool mkdir(const char*p){dirs.insert(p);return true;}
    uint64_t totalBytes(){return 32ULL*1024*1024;}
    uint64_t usedBytes(){uint64_t n=0;for(auto &f:files)n+=f.second.size();return n;}
    int failRenameAt=-1, corruptRenameAt=-1, renameCalls=0;
    bool remove(const char *p){return files.erase(p)>0;}
    bool rename(const char *a,const char *b){
        int call=renameCalls++;if(call==failRenameAt)return false;
        auto i=files.find(a);if(i==files.end()||files.count(b))return false;
        files[b]=std::move(i->second);files.erase(i);
        if(call==corruptRenameAt && !files[b].empty())files[b][0]^=1;return true;
    }
    bool exists(const char*p){return files.count(p)>0||dirs.count(p)>0;}
    File open(const char*p,const char*mode){if(*mode=='w'){files[p].clear();return File(&files[p],p);}auto i=files.find(p);if(i!=files.end())return File(&i->second,p);for(auto &f:files)if(f.first.find(std::string(p)+"/")==0)return File(&files,p,&dirs);if(dirs.count(p)||std::string(p)=="/SouthernCross/PROGRAMS"||std::string(p)=="/SouthernCross/PROGRAMS/RC10"||std::string(p)=="/SouthernCross/PROGRAMS/BIN"||std::string(p)=="/SouthernCross/PROGRAMS/HEX")return File(&files,p,&dirs);return File();}
};
inline SDMock SD_MMC;
