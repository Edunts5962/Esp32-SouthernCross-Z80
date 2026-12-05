#pragma once
#include "Arduino.h"
struct WireMock {
    uint8_t sample[5]{};
    int cursor=0;
    bool contact=false;
    void touch(int x,int y) {contact=true;sample[0]=1;sample[1]=(x>>8)&15;sample[2]=x;sample[3]=(y>>8)&15;sample[4]=y;}
    void release(){contact=false;}
    void begin(int,int,int){} void setTimeOut(int){} void setClock(int){}
    void beginTransmission(uint8_t){} void write(uint8_t){}
    int endTransmission(bool=true){return 0;}
    int requestFrom(uint8_t,uint8_t){cursor=0;return contact?5:0;}
    int read(){return cursor<5?sample[cursor++]:0;}
};
inline WireMock Wire;
