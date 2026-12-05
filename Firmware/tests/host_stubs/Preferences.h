#pragma once
#include "Arduino.h"
#include <map>
#include <vector>
struct Preferences {
    static inline std::map<std::string,std::vector<uint8_t>> storage;
    std::string space;
    bool readonly=false;
    bool begin(const char* ns,bool ro){space=ns;readonly=ro;return true;}
    size_t getBytesLength(const char* key){auto i=storage.find(space+"/"+key);return i==storage.end()?0:i->second.size();}
    size_t getBytes(const char* key,void* out,size_t n){auto i=storage.find(space+"/"+key);if(i==storage.end()||i->second.size()>n)return 0;memcpy(out,i->second.data(),i->second.size());return i->second.size();}
    size_t putBytes(const char* key,const void* src,size_t n){if(readonly)return 0;auto p=(const uint8_t*)src;storage[space+"/"+key]=std::vector<uint8_t>(p,p+n);return n;}
    void end(){}
};
