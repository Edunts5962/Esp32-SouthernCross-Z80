#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include "ScratchBuffer.h"

// Laboratory protocols, NOT verified board decoding or pin-level emulation.
class AdvancedExtensions {
public:
    enum Card : uint8_t { CF=1, CART=2, DEBUG=4 };
    static constexpr unsigned SectorSize=512, Sectors=8, DiskSize=SectorSize*Sectors;
    static constexpr unsigned BankSize=8192, CartSize=2*BankSize, MaxCartSize=32*BankSize;
    static bool validCartSize(size_t size) { return size>=CartSize && size<=MaxCartSize && size%BankSize==0; }
    enum BusKind : uint8_t { MemRead, MemWrite, PortRead, PortWrite };
    struct BusEvent { uint16_t address; uint8_t value, kind; };
    uint8_t enabled=0;
    uint8_t disk[DiskSize]{}, cart[CartSize]{}, sector[SectorSize]{};
    // A WRITE BUFFER transfer is staged until the last byte is received.
    // Aborting a partial transfer must not expose a half-written buffer.
    uint8_t pendingBuffer[SectorSize]{};
    ScratchBuffer<uint8_t> extraCart; // allocated only for images larger than 16 KiB
    uint8_t cartBanks=2;
    bool diskMounted=false, diskDirty=false, cartMounted=false;
    bool eightBit=true;
    uint8_t multipleBlock=0;
    uint32_t cfAborts=0, invalidCartBanks=0;
    uint8_t bank=0, cfStatus=0, cfError=0, cfCommand=0, features=0, count=1;
    uint8_t lbaBytes[4]{};
    uint16_t offset=0;
    uint32_t diskReads=0,diskWrites=0,cartReads=0;
    uint8_t transfer=0, remaining=0; // 0 idle, 1 read, 2 write, 3 identify/read buffer, 4 write buffer
    BusEvent events[64]{};
    unsigned eventHead=0,eventCount=0;
    bool ioOnly=false;
    void clearTrace() { eventHead=eventCount=0; }
    void resetCF() {
        cfError=cfCommand=features=transfer=remaining=0;
        count=1; eightBit=true; multipleBlock=0; cfAborts=0; offset=0; memset(lbaBytes,0,sizeof(lbaBytes));
        cfStatus=diskMounted?0x40:0;
        diskReads=diskWrites=0;
    }
    void reset() {
        resetCF();bank=0;cartReads=invalidCartBanks=0;clearTrace();
    }
    void uninstallAll() { enabled=0; reset(); }
    void record(BusKind kind,uint16_t address,uint8_t value) {
        if(!(enabled&DEBUG) || (ioOnly && kind<PortRead)) return;
        events[eventHead]={address,value,uint8_t(kind)};
        eventHead=(eventHead+1)%64;
        if(eventCount<64) ++eventCount;
    }
    BusEvent latest(unsigned i) const {
        return i<eventCount?events[(eventHead+63-i)%64]:BusEvent{};
    }
    bool mountDisk(const uint8_t *image,size_t size) {
        if(!image || size!=DiskSize || diskDirty || transfer) return false;
        memcpy(disk,image,DiskSize); diskMounted=true; resetCF(); return true;
    }
    bool mountCart(const uint8_t *image,size_t size) {
        if(!image || !validCartSize(size)) return false;
        ScratchBuffer<uint8_t> extra;
        if(size>CartSize)extra=makeScratch<uint8_t>(size-CartSize);
        if(size>CartSize && !extra)return false;
        if(size>CartSize)memcpy(extra.get(),image+CartSize,size-CartSize);
        memcpy(cart,image,CartSize);
        extraCart=std::move(extra);cartBanks=uint8_t(size/BankSize);
        cartMounted=true;bank=0;cartReads=invalidCartBanks=0;return true;
    }
    bool mapped(uint16_t a) const { return (enabled&CART) && cartMounted && bank<cartBanks && (bank<2 || extraCart) && a>=0x6000 && a<0x8000; }
    uint8_t read(uint16_t a) const { if(!mapped(a))return 0xff;
        return bank<2?cart[unsigned(bank)*BankSize+a-0x6000]:extraCart[unsigned(bank-2)*BankSize+a-0x6000]; }
    uint32_t lba() const {
        return uint32_t(lbaBytes[0])|(uint32_t(lbaBytes[1])<<8)|(uint32_t(lbaBytes[2])<<16)|(uint32_t(lbaBytes[3]&15)<<24);
    }
    void fail(uint8_t error) { ++cfAborts; transfer=remaining=0; offset=0; cfError=error; cfStatus=(diskMounted?0x40:0)|1; }
    void setLba(uint32_t value) {
        for(unsigned i=0;i<3;++i)lbaBytes[i]=uint8_t(value>>(i*8));
        lbaBytes[3]=uint8_t((lbaBytes[3]&0xf0)|((value>>24)&15));
    }
    void prepareSector() {
        offset=0;
        if(transfer==1)memcpy(sector,disk+lba()*SectorSize,SectorSize);
        else memset(sector,0,SectorSize);
        cfStatus=0x48;
    }
    void finishSector() {
        if(transfer==1)++diskReads;
        else {memcpy(disk+lba()*SectorSize,sector,SectorSize);diskDirty=true;++diskWrites;}
        --remaining;
        if(!remaining){transfer=0;cfStatus=0x40;return;} // legacy final LBA and offset retained
        setLba(lba()+1);count=remaining;prepareSector();
    }
    void identify() {
        memset(sector,0,sizeof(sector));
        auto word=[&](unsigned i,uint16_t v){sector[2*i]=uint8_t(v);sector[2*i+1]=uint8_t(v>>8);};
        auto text=[&](unsigned i,unsigned n,const char *value){
            size_t len=strlen(value);
            for(unsigned j=0;j<n*2;++j)sector[2*i+(j^1u)]=j<len?uint8_t(value[j]):uint8_t(' ');
        };
        word(0,0x848a); // CFA-style virtual device
        word(1,1);word(3,1);word(6,Sectors);
        text(10,10,"SC-LAB-0001");text(23,4,"1.3.4");text(27,20,"SOUTHERN CROSS VIRTUAL CF");
        word(47,0x8001); // maximum supported multiple block: one sector
        word(59,uint16_t(0x0100|multipleBlock));
        word(49,0x0200);word(53,1);word(54,1);word(55,1);word(56,Sectors);
        word(57,Sectors);word(60,Sectors);
        transfer=3;remaining=1;offset=0;cfStatus=0x48;
    }
    void command(uint8_t cmd) {
        if(transfer){fail(4);return;}
        cfCommand=cmd;offset=0;cfError=0;remaining=0;
        if(!diskMounted){fail(4);return;}
        cfStatus=0x40;
        if(cmd==0xef && features==1){eightBit=true;return;}
        if(cmd==0xef && features==0x81){fail(4);return;} // 16-bit bus not provided
        if(cmd==0xec){identify();return;}
        if(cmd==0xc6){
            // CFA requires block size 1; larger blocks are optional.
            multipleBlock=0;
            if(count>1){fail(4);return;}
            multipleBlock=count;
            return;
        }
        if(cmd==0xc4 || cmd==0xc5){
            if(!multipleBlock){fail(4);return;}
            cmd=cmd==0xc4?0x20:0x30;
        }
        // CFA PIO sector-buffer commands; never touch persistent disk data.
        if(cmd==0xe4 || cmd==0xe8){
            transfer=cmd==0xe4?3:4;remaining=1;offset=0;cfStatus=0x48;return;
        }
        // Flash has no physical head to seek; validate address only.
        if((cmd&0xf0)==0x70){if(lba()>=Sectors)fail(0x10);return;}
        if((cmd&0xf0)==0x10){return;} // recalibrate: no head, logical success
        // No volatile sector cache: FLUSH completes the virtual RAM medium,
        // but only the explicit SD save persists the disk image.
        if(cmd==0xe7 || cmd==0x90)return;
        if(cmd==0x40 || cmd==0x41){
            if(!count || lba()>=Sectors || count>Sectors-lba()){fail(0x10);return;}
            return;
        }
        if(cmd==0x21)cmd=0x20;
        if(cmd==0x31)cmd=0x30;
        if(cmd!=0x20 && cmd!=0x30){fail(4);return;}
        if(!count || lba()>=Sectors || count>Sectors-lba()){fail(0x10);return;}
        remaining=count;transfer=cmd==0x20?1:2;prepareSector();
    }
    bool handles(uint8_t p) const {
        return ((enabled&CF)&&p>=0x48&&p<=0x4f)||((enabled&CART)&&p>=0x50&&p<=0x51);
    }
    uint8_t input(uint8_t p) {
        if(p==0x50)return bank;
        if(p==0x51)return cartMounted?cartBanks:0;
        switch(p){
            case 0x48: {
                if(transfer!=1 && transfer!=3){fail(4);return 0xff;}
                uint8_t v=sector[offset++];
                if(offset==SectorSize){if(transfer==3){transfer=remaining=0;cfStatus=0x40;}else finishSector();}
                return v;
            }
            case 0x49:return cfError;
            case 0x4a:return count;
            case 0x4b:case 0x4c:case 0x4d:case 0x4e:return lbaBytes[p-0x4b];
            case 0x4f:return cfStatus;
            default:return 0xff;
        }
    }
    void output(uint8_t p,uint8_t v) {
        if(p==0x50){
            if(cartMounted && v<cartBanks)bank=v;
            else ++invalidCartBanks;
            return;
        }
        if(p==0x51)return;
        if(p>=0x49&&p<=0x4e && transfer){fail(4);return;} // lock sector address during transfer
        switch(p){
            case 0x48:
                if(transfer!=2 && transfer!=4){fail(4);return;}
                if(transfer==4) pendingBuffer[offset++]=v;
                else sector[offset++]=v;
                if(offset==SectorSize){
                    if(transfer==4){
                        memcpy(sector,pendingBuffer,SectorSize);
                        transfer=remaining=0;cfStatus=0x40;
                    }
                    else finishSector();
                }
                break;
            case 0x49:features=v;break;
            case 0x4a:count=v;break;
            case 0x4b:case 0x4c:case 0x4d:case 0x4e:lbaBytes[p-0x4b]=v;break;
            case 0x4f:command(v);break;
        }
    }
};
