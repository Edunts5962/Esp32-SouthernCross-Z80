"""Original educational Z80 Mandelbrot: signed Q4.4, 48x32, 16 iterations."""
from build_led_demos import Code, ROOT, ORIGIN

c=Code()
c.lines += ['; Q4.4: c = [-2, 0.9375] x [-1, 0.9375].', '; CALL 082Bh: TXDATA of original SCBUG 1.8. HALT at end.', '; Scratch RAM 3100h-310Bh.']
CX,CY,X,Y,IT,XX,YY,NEW=0x3100,0x3101,0x3102,0x3103,0x3104,0x3105,0x3107,0x3109

def ldhl(a):c.addr(f'LD HL,({a:04X}h)',0x2A,a)
def sthl(a):c.addr(f'LD ({a:04X}h),HL',0x22,a)
def ldde(a):c.emit(f'LD DE,({a:04X}h)',0xED,0x5B,a&255,a>>8)
def jcond(cond,op,label):c.addr('JP '+cond+','+label,op,label)
def tx():c.addr('CALL 082Bh',0xCD,0x082B)

c.emit('DI',0xF3);c.imm(240);c.store(CY)
c.mark('ROW');c.imm(224);c.store(CX)
c.mark('PIXEL');c.emit('XOR A',0xAF);c.store(X);c.store(Y);c.store(IT)
c.mark('ITER')
for src,dst in [(X,XX),(Y,YY)]:
    c.load(src);c.emit('LD B,A',0x47);c.call('MUL');sthl(dst)
ldhl(XX);ldde(YY);c.emit('ADD HL,DE',0x19)
c.emit('LD DE,1025',0x11,1,4);c.emit('OR A',0xB7);c.emit('SBC HL,DE',0xED,0x52);jcond('NC',0xD2,'ESCAPED')
ldhl(XX);ldde(YY);c.emit('OR A',0xB7);c.emit('SBC HL,DE',0xED,0x52)
for _ in range(4):c.emit('SRA H',0xCB,0x2C);c.emit('RR L',0xCB,0x1D)
c.load(CX);c.emit('ADD A,L',0x85);c.store(NEW)
c.load(Y);c.emit('LD B,A',0x47);c.load(X);c.call('MUL')
for _ in range(3):c.emit('SRA H',0xCB,0x2C);c.emit('RR L',0xCB,0x1D)
c.load(CY);c.emit('ADD A,L',0x85);c.store(Y);c.load(NEW);c.store(X)
c.load(IT);c.emit('INC A',0x3C);c.store(IT);c.cp(16);jcond('NZ',0xC2,'ITER');c.imm(32);c.jump('PRINT')
c.mark('ESCAPED');c.load(IT);c.emit('AND 0Fh',0xE6,15);c.emit('LD E,A',0x5F);c.emit('LD D,0',0x16,0);c.addr('LD HL,PALETTE',0x21,'PALETTE');c.emit('ADD HL,DE',0x19);c.emit('LD A,(HL)',0x7E)
c.mark('PRINT');tx();c.load(CX);c.emit('INC A',0x3C);c.store(CX);c.cp(16);jcond('NZ',0xC2,'PIXEL');c.imm(13);tx();c.imm(10);tx();c.load(CY);c.emit('INC A',0x3C);c.store(CY);c.cp(16);jcond('NZ',0xC2,'ROW');c.emit('HALT',0x76)
# signed multiply A*B -> HL. Bounded repeated addition; no host calculation.
c.mark('MUL');c.emit('LD C,A',0x4F);c.emit('XOR B',0xA8);c.emit('PUSH AF',0xF5);c.emit('LD A,C',0x79);c.emit('OR A',0xB7)
c.addr('JP P,ABS_A',0xF2,'ABS_A');c.emit('NEG',0xED,0x44);c.mark('ABS_A');c.emit('LD E,A',0x5F);c.emit('LD D,0',0x16,0);c.emit('LD A,B',0x78);c.emit('OR A',0xB7);c.addr('JP P,ABS_B',0xF2,'ABS_B');c.emit('NEG',0xED,0x44);c.mark('ABS_B');c.emit('LD B,A',0x47);c.emit('LD HL,0',0x21,0,0);c.emit('OR A',0xB7);c.jz('SIGN');c.mark('ADD_LOOP');c.emit('ADD HL,DE',0x19);c.jr('DJNZ ADD_LOOP',0x10,'ADD_LOOP');c.mark('SIGN');c.emit('POP AF',0xF1);c.emit('RET P',0xF0);c.emit('EX DE,HL',0xEB);c.emit('LD HL,0',0x21,0,0);c.emit('OR A',0xB7);c.emit('SBC HL,DE',0xED,0x52);c.emit('RET',0xC9)
c.mark('PALETTE');c.db(b".,:;irsXA253hMH#")
data=c.finish();base=ROOT/'SD_CARD/SouthernCross/PROGRAMS';name='SC_MANDELBROT'
(base/'ASM'/f'{name}.asm').write_text('\n'.join(c.lines)+'\n');(base/'BIN'/f'{name}.bin').write_bytes(data)
lines=[]
for i in range(0,len(data),16):
    chunk=data[i:i+16];r=bytes([len(chunk)])+(ORIGIN+i).to_bytes(2,'big')+b'\0'+chunk;lines.append(':'+(r+bytes([-sum(r)&255])).hex().upper())
(base/'HEX'/f'{name}.hex').write_text('\n'.join(lines+[':00000001FF'])+'\n')
(ROOT/'Firmware/SouthernCross/Mandelbrot.h').write_text('#pragma once\n#include <stdint.h>\nstatic constexpr uint8_t mandelbrotCode[]={\n'+''.join('    '+', '.join(f'0x{x:02X}' for x in data[i:i+12])+',\n' for i in range(0,len(data),12))+'};\n')
