"""Generate original Z80 maze and Conway Life for the SC4 matrix."""
from build_led_demos import Code, ROOT, ORIGIN

# Outer wall except exit cell; a route exists from (1,1) to (6,6).
WALLS = [0xff, 0x81, 0xbd, 0xa1, 0xaf, 0x81, 0x81, 0xff]

def maze():
    c=Code()
    pos,key,state=0x3000,0x3001,0x3002
    c.lines += ['; 2 up, 5 down, 4 left, 6 right. 0 restarts.',
                '; 3000h current cell; 3002h win flag; 3010h display rows.']
    c.mark('START');c.imm(9);c.store(pos);c.imm(1);c.store(key);c.imm(0);c.store(state)
    c.mark('LOOP');c.call('DRAW');c.emit('IN A,(86h)',0xdb,0x86);c.emit('BIT 5,A',0xcb,0x6f);c.jnz('PRESSED');c.imm(0);c.store(key);c.jp('LOOP')
    c.mark('PRESSED');c.emit('AND 0Fh',0xe6,15);c.emit('LD D,A',0x57);c.load(key);c.emit('OR A',0xb7);c.jnz('LOOP');c.imm(1);c.store(key);c.emit('LD A,D',0x7a);c.cp(0);c.jz('START');c.emit('LD D,A',0x57);c.load(state);c.emit('OR A',0xb7);c.jnz('LOOP')
    c.emit('LD A,D',0x7a);c.cp(2);c.jnz('DOWN');c.load(pos);c.emit('SUB 8',0xd6,8);c.jump('TRY')
    c.mark('DOWN');c.cp(5);c.jnz('LEFT');c.load(pos);c.emit('ADD A,8',0xc6,8);c.jump('TRY')
    c.mark('LEFT');c.cp(4);c.jnz('RIGHT');c.load(pos);c.emit('DEC A',0x3d);c.jump('TRY')
    c.mark('RIGHT');c.cp(6);c.jnz('LOOP');c.load(pos);c.emit('INC A',0x3c)
    c.mark('TRY');c.cp(64);c.jr('JR NC,LOOP',0x30,'LOOP');c.emit('LD E,A',0x5f);c.emit('LD D,0',0x16,0);c.addr('LD HL,OPEN',0x21,'OPEN');c.emit('ADD HL,DE',0x19);c.emit('LD A,(HL)',0x7e);c.emit('OR A',0xb7);c.jz('LOOP');c.emit('LD A,E',0x7b);c.store(pos);c.cp(54);c.jnz('LOOP');c.imm(1);c.store(state);c.jp('LOOP')
    c.mark('DRAW');c.addr('LD HL,WALLS',0x21,'WALLS');c.addr('LD DE,3010h',0x11,0x3010);c.emit('LD BC,8',0x01,8,0);c.emit('LDIR',0xed,0xb0)
    c.load(pos);c.emit('AND 7',0xe6,7);c.emit('LD E,A',0x5f);c.emit('LD D,0',0x16,0);c.addr('LD HL,MASKS',0x21,'MASKS');c.emit('ADD HL,DE',0x19);c.emit('LD C,(HL)',0x4e)
    c.load(pos);c.emit('SRL A',0xcb,0x3f);c.emit('SRL A',0xcb,0x3f);c.emit('SRL A',0xcb,0x3f);c.emit('LD E,A',0x5f);c.addr('LD HL,3010h',0x21,0x3010);c.emit('ADD HL,DE',0x19);c.emit('LD A,(HL)',0x7e);c.emit('OR C',0xb1);c.emit('LD (HL),A',0x77)
    c.load(state);c.emit('OR A',0xb7);c.jz('SHOW');c.addr('LD HL,WIN',0x21,'WIN');c.jp('SCAN')
    c.mark('SHOW');c.addr('LD HL,3010h',0x21,0x3010);c.jp('SCAN');c.scan()
    c.mark('WALLS');c.db(WALLS);c.mark('MASKS');c.db([128>>i for i in range(8)]);c.mark('OPEN');c.db([int(not WALLS[i//8]&(128>>(i%8))) for i in range(64)]);c.mark('WIN');c.db([0x3c,0x42,0xa5,0x81,0xa5,0x99,0x42,0x3c]);return c

def life():
    c=Code();c.lines += ['; Conway B3/S23, finite 8x8, dead edges.', '; 3000-303F current, 3040 dead sentinel, 3050-308F next, 3100-3107 rows.', '; Starts with a blinker and a glider. Every generation computed by Z80.']
    c.addr('LD HL,SEED',0x21,'SEED');c.addr('LD DE,3000h',0x11,0x3000);c.emit('LD BC,65',0x01,65,0);c.emit('LDIR',0xed,0xb0)
    c.mark('GEN');c.call('PACK');c.emit('LD B,230',0x06,230);c.mark('REFRESH');c.emit('PUSH BC',0xc5);c.addr('LD HL,3100h',0x21,0x3100);c.call('SCAN');c.emit('POP BC',0xc1);c.jr('DJNZ REFRESH',0x10,'REFRESH')
    c.emit('LD IX,NEIGHBORS',0xdd,0x21,0,0);c.fix.append((len(c.data)-2,'NEIGHBORS',False))
    c.emit('LD IY,3050h',0xfd,0x21,0x50,0x30);c.imm(0);c.store(0x3090)
    c.mark('CELL');c.emit('LD C,0',0x0e,0);c.emit('LD B,8',0x06,8);c.mark('NEIGHBOR');c.emit('LD E,(IX+0)',0xdd,0x5e,0);c.emit('INC IX',0xdd,0x23);c.emit('LD D,0',0x16,0);c.addr('LD HL,3000h',0x21,0x3000);c.emit('ADD HL,DE',0x19);c.emit('LD A,(HL)',0x7e);c.emit('ADD A,C',0x81);c.emit('LD C,A',0x4f);c.jr('DJNZ NEIGHBOR',0x10,'NEIGHBOR')
    c.emit('LD A,C',0x79);c.cp(3);c.jz('ALIVE');c.cp(2);c.jnz('DEAD');c.load(0x3090);c.emit('LD E,A',0x5f);c.emit('LD D,0',0x16,0);c.addr('LD HL,3000h',0x21,0x3000);c.emit('ADD HL,DE',0x19);c.emit('LD A,(HL)',0x7e);c.jump('SAVE')
    c.mark('ALIVE');c.imm(1);c.jump('SAVE');c.mark('DEAD');c.imm(0);c.mark('SAVE');c.emit('LD (IY+0),A',0xfd,0x77,0);c.emit('INC IY',0xfd,0x23);c.load(0x3090);c.emit('INC A',0x3c);c.store(0x3090);c.cp(64);c.jnz('CELL')
    c.addr('LD HL,3050h',0x21,0x3050);c.addr('LD DE,3000h',0x11,0x3000);c.emit('LD BC,64',0x01,64,0);c.emit('LDIR',0xed,0xb0);c.jp('GEN')
    c.mark('PACK');c.addr('LD HL,3000h',0x21,0x3000);c.addr('LD DE,3100h',0x11,0x3100);c.emit('LD B,8',0x06,8);c.mark('PACKROW');c.emit('LD C,8',0x0e,8);c.emit('XOR A',0xaf);c.mark('PACKBIT');c.emit('ADD A,A',0x87);c.emit('OR (HL)',0xb6);c.emit('INC HL',0x23);c.emit('DEC C',0x0d);c.jnz('PACKBIT');c.emit('LD (DE),A',0x12);c.emit('INC DE',0x13);c.jr('DJNZ PACKROW',0x10,'PACKROW');c.emit('RET',0xc9);c.scan()
    seed={(1,1),(2,1),(3,1),(5,4),(6,5),(4,6),(5,6),(6,6)}
    c.mark('SEED');c.db([int((i%8,i//8) in seed) for i in range(64)]+[0]);c.mark('NEIGHBORS');c.db([ny*8+nx if 0<=nx<8 and 0<=ny<8 else 64 for y in range(8) for x in range(8) for dy in (-1,0,1) for dx in (-1,0,1) if dx or dy for nx,ny in [(x+dx,y+dy)]]);return c

def main():
    base=ROOT/'SD_CARD/SouthernCross/PROGRAMS';hdr=['#pragma once','#include <stdint.h>','// Generated by build_academy981.py.']
    for name,file,c in [('ledMaze','SC_LED_MAZE',maze()),('ledLife','SC_LED_LIFE',life())]:
        data=c.finish();hdr.append(f'static constexpr uint8_t {name}[] = {{')
        for i in range(0,len(data),12):hdr.append('    '+', '.join(f'0x{x:02X}' for x in data[i:i+12])+',')
        hdr.append('};');(base/'ASM'/f'{file}.asm').write_text('\n'.join(c.lines)+'\n');(base/'BIN'/f'{file}.bin').write_bytes(data)
        lines=[]
        for i in range(0,len(data),16):
            chunk=data[i:i+16];record=bytes([len(chunk)])+(ORIGIN+i).to_bytes(2,'big')+b'\0'+chunk;lines.append(':'+(record+bytes([-sum(record)&255])).hex().upper())
        (base/'HEX'/f'{file}.hex').write_text('\n'.join(lines+[':00000001FF'])+'\n')
    (ROOT/'Firmware/SouthernCross/AcademyDemos.h').write_text('\n'.join(hdr)+'\n')
if __name__=='__main__':main()
