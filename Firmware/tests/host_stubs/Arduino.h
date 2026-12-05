#pragma once
#include <cstdint>
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <algorithm>
using std::size_t;
#define PROGMEM
#define OUTPUT 1
#define HIGH 1
#define LOW 0
#define portMAX_DELAY 0
#define pdPASS 1
#define pdMS_TO_TICKS(x) (x)
using SemaphoreHandle_t = void*;
inline uint32_t hostTime=0;
inline uint32_t millis(){return hostTime;}
inline uint32_t micros(){return hostTime*1000;}
inline void delay(int n){hostTime+=n;}
inline void vTaskDelay(int){}
inline void pinMode(int,int){}
inline void digitalWrite(int,int){}
inline SemaphoreHandle_t xSemaphoreCreateMutex(){return reinterpret_cast<void*>(1);}
#ifdef SC_HOST_CHECK_MUTEX
// Single-threaded host guard: catches nested takes and unmatched releases.
// Does not model FreeRTOS scheduling, cross-core contention or priority.
inline bool hostMutexHeld=false;
inline void xSemaphoreTake(SemaphoreHandle_t,int){if(hostMutexHeld){std::fprintf(stderr,"Nested CPU mutex acquisition\n");std::abort();}hostMutexHeld=true;}
inline void xSemaphoreGive(SemaphoreHandle_t){if(!hostMutexHeld){std::fprintf(stderr,"Unmatched CPU mutex release\n");std::abort();}hostMutexHeld=false;}
#else
inline void xSemaphoreTake(SemaphoreHandle_t,int){}
inline void xSemaphoreGive(SemaphoreHandle_t){}
#endif
inline int xTaskCreatePinnedToCore(void(*)(void*),const char*,int,void*,int,void*,int){return pdPASS;}
struct SerialMock {void begin(int){} void println(const char*){} template<class... T>void printf(const char*,T...){} int available(){return 0;} char read(){return 0;}};
inline SerialMock Serial;
class String {std::string value;public:String(const char*s=""):value(s){}const char*c_str()const{return value.c_str();}int toInt()const{return std::atoi(c_str());}size_t length()const{return value.size();}bool operator==(const char*s)const{return value==s;}bool operator!=(const char*s)const{return value!=s;}};
