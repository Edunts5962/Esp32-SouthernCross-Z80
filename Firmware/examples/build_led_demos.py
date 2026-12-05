"""Build original educational Z80 code and matching ASM/BIN/HEX files."""
from pathlib import Path
ROOT = Path(__file__).resolve().parents[2]
ORIGIN = 0x2100
class Code:
    def __init__(self):
        self.data = bytearray()
        self.labels = {}
        self.fix = []
        self.lines = ['; New educational program for Southern Cross, not historical software.', '        ORG 2100h']
    def mark(self,n):
        self.labels[n] = ORIGIN + len(self.data)
        self.lines.append(n+':')
    def emit(self,s,*b):
        self.lines.append('        '+s)
        self.data.extend(b)
    def addr(self,s,op,a):
        if isinstance(a,str):
            self.fix.append((len(self.data)+1,a,False)); lo=hi=0
        else:lo=a&255;hi=a>>8
        self.emit(s,op,lo,hi)
    def jr(self,s,op,a):
        self.fix.append((len(self.data)+1,a,True));self.emit(s,op,0)
    def finish(self):
        for p,n,rel in self.fix:
            a=self.labels[n]
            if rel:
                d=a-(ORIGIN+p+1);assert -128<=d<=127,(n,d);self.data[p]=d&255
            else:self.data[p:p+2]=a.to_bytes(2,'little')
        return bytes(self.data)
    def db(self,b):
        for i in range(0,len(b),12):self.emit('DB '+','.join(f'0{x:02X}h' for x in b[i:i+12]),*b[i:i+12])
    def load(self,a):self.addr(f'LD A,({a:04X}h)',0x3A,a)
    def store(self,a):self.addr(f'LD ({a:04X}h),A',0x32,a)
    def imm(self,n):self.emit(f'LD A,0{n:02X}h',0x3E,n)
    def cp(self,n):self.emit(f'CP 0{n:02X}h',0xFE,n)
    def jp(self,n):self.addr('JP '+n,0xC3,n)
    def call(self,n):self.addr('CALL '+n,0xCD,n)
    def jz(self,n):self.jr('JR Z,'+n,0x28,n)
    def jnz(self,n):self.jr('JR NZ,'+n,0x20,n)
    def jump(self,n):self.jr('JR '+n,0x18,n)
    def scan(self):
        # HL points at eight row bytes; safe blanking and persistence model.
        self.mark('SCAN');self.emit('LD B,8',0x06,8);self.emit('LD C,80h',0x0E,0x80)
        self.mark('ROW');self.emit('XOR A',0xAF);self.emit('OUT (82h),A',0xD3,0x82)
        self.emit('LD A,(HL)',0x7E);self.emit('OUT (80h),A',0xD3,0x80)
        self.emit('LD A,C',0x79);self.emit('OUT (82h),A',0xD3,0x82)
        self.emit('PUSH BC',0xC5)
        self.emit('LD B,2',0x06,2);self.mark('ROW_ON');self.jr('DJNZ ROW_ON',0x10,'ROW_ON')
        self.emit('XOR A',0xAF);self.emit('OUT (82h),A',0xD3,0x82)
        self.emit('OUT (80h),A',0xD3,0x80)
        self.emit('LD B,24',0x06,24);self.mark('ROW_OFF');self.jr('DJNZ ROW_OFF',0x10,'ROW_OFF')
        self.emit('POP BC',0xC1)
        self.emit('INC HL',0x23);self.emit('RRC C',0xCB,0x09);self.jr('DJNZ ROW',0x10,'ROW');self.emit('RET',0xC9)

def pong():
    c=Code(); X,Y,DX,DY,P,S,KEY=range(0x3000,0x3007); BUF=0x3010
    for a,v in [(X,3),(Y,1),(DX,1),(DY,1),(P,2),(S,0),(KEY,0)]:c.imm(v);c.store(a)
    c.mark('FRAME');c.emit('LD B,220',0x06,220)
    c.mark('REFRESH');c.emit('PUSH BC',0xC5);c.call('READKEY');c.call('DRAW');c.emit('POP BC',0xC1);c.jr('DJNZ REFRESH',0x10,'REFRESH')
    # Reverse horizontal direction at screen limits.
    c.load(X);c.cp(0);c.jnz('RIGHT_EDGE');c.imm(1);c.store(DX);c.jump('MOVE_X')
    c.mark('RIGHT_EDGE');c.cp(7);c.jnz('MOVE_X');c.imm(255);c.store(DX)
    c.mark('MOVE_X');c.load(X);c.emit('LD B,A',0x47);c.load(DX);c.emit('ADD A,B',0x80);c.store(X)
    c.load(Y);c.cp(0);c.jnz('BOTTOM');c.imm(1);c.store(DY);c.jump('MOVE_Y')
    c.mark('BOTTOM');c.cp(6);c.jnz('MOVE_Y');c.load(DY);c.cp(1);c.jnz('MOVE_Y')
    # Check intersection between next ball X and three-pixel paddle.
    c.load(P);c.emit('LD B,A',0x47);c.load(X);c.emit('SUB B',0x90);c.cp(3);c.jr('JR NC,MISS',0x30,'MISS')
    c.load(S);c.emit('INC A',0x3C);c.store(S);c.imm(255);c.store(DY);c.jump('MOVE_Y')
    c.mark('MISS');c.imm(0);c.store(S);c.imm(3);c.store(X);c.imm(1);c.store(DY);c.store(Y);c.jp('FRAME')
    c.mark('MOVE_Y');c.load(Y);c.emit('LD B,A',0x47);c.load(DY);c.emit('ADD A,B',0x80);c.store(Y);c.jp('FRAME')
    c.mark('READKEY');c.emit('IN A,(86h)',0xDB,0x86);c.emit('BIT 5,A',0xCB,0x6F);c.jnz('DOWN');c.emit('XOR A',0xAF);c.store(KEY);c.emit('RET',0xC9)
    c.mark('DOWN');c.emit('AND 0Fh',0xE6,15);c.emit('LD D,A',0x57);c.load(KEY);c.emit('OR A',0xB7);c.emit('RET NZ',0xC0);c.imm(1);c.store(KEY);c.emit('LD A,D',0x7A);c.cp(4);c.jnz('TRY_RIGHT');c.load(P);c.emit('OR A',0xB7);c.emit('RET Z',0xC8);c.emit('DEC A',0x3D);c.store(P);c.emit('RET',0xC9)
    c.mark('TRY_RIGHT');c.cp(6);c.emit('RET NZ',0xC0);c.load(P);c.cp(5);c.emit('RET Z',0xC8);c.emit('INC A',0x3C);c.store(P);c.emit('RET',0xC9)
    c.mark('DRAW');c.addr('LD HL,3010h',0x21,BUF);c.emit('LD B,8',0x06,8);c.mark('CLEAR');c.emit('LD (HL),0',0x36,0);c.emit('INC HL',0x23);c.jr('DJNZ CLEAR',0x10,'CLEAR')
    c.load(P);c.emit('LD E,A',0x5F);c.emit('LD D,0',0x16,0);c.addr('LD HL,PADDLES',0x21,'PADDLES');c.emit('ADD HL,DE',0x19);c.emit('LD A,(HL)',0x7E);c.store(BUF+7)
    c.load(X);c.emit('LD E,A',0x5F);c.addr('LD HL,BALLS',0x21,'BALLS');c.emit('ADD HL,DE',0x19);c.emit('LD C,(HL)',0x4E);c.load(Y);c.emit('LD E,A',0x5F);c.addr('LD HL,3010h',0x21,BUF);c.emit('ADD HL,DE',0x19);c.emit('LD (HL),C',0x71);c.addr('LD HL,3010h',0x21,BUF);c.jp('SCAN')
    c.scan();c.mark('PADDLES');c.db([0xE0>>i for i in range(6)]);c.mark('BALLS');c.db([0x80>>i for i in range(8)]);return c

def breakout():
    # 8x8, two rows of bricks, three lives. All physics runs on the Z80.
    c = Code()
    X,Y,DX,DY,P,S,KEY,LIVES,STATE,B0,B1 = range(0x3000,0x300B)
    BUF = 0x3010
    c.lines += ['; Breakout reimplementation: 16 bricks, 3 lives.',
                '; 3000/01 X/Y, 3002/03 DX/DY, 3004 paddle, 3005 score.',
                '; 3006 key latch, 3007 lives, 3008 state (0/1/2), 3009/0A bricks.',
                '; 3010-3017 framebuffer. Ports 80/82 matrix, 86 keyboard, 84/85 digits.']
    c.mark('START')
    for a,v in [(X,3),(Y,4),(DX,1),(DY,255),(P,2),(S,0),(KEY,1),(LIVES,3),(STATE,0),(B0,255),(B1,255)]:
        c.imm(v); c.store(a)
    c.mark('FRAME')
    c.emit('LD B,160',0x06,160)
    c.mark('REFRESH')
    c.emit('PUSH BC',0xC5); c.call('READKEY'); c.call('DRAW'); c.call('DISPLAY'); c.emit('POP BC',0xC1)
    c.jr('DJNZ REFRESH',0x10,'REFRESH')
    c.load(STATE); c.emit('OR A',0xB7); c.jnz('FRAME')
    # Horizontal walls.
    c.lines.append("; Bounce at the horizontal walls and advance X.")
    c.load(X); c.cp(0); c.jnz('RIGHT_EDGE'); c.imm(1); c.store(DX); c.jump('MOVE_X')
    c.mark('RIGHT_EDGE'); c.cp(7); c.jnz('MOVE_X'); c.imm(255); c.store(DX)
    c.mark('MOVE_X'); c.load(X); c.emit('LD B,A',0x47); c.load(DX); c.emit('ADD A,B',0x80); c.store(X)
    # Top wall and paddle.
    c.lines.append("; Top wall, paddle hit or missed ball (lose a life).")
    c.load(Y); c.cp(0); c.jnz('BOTTOM'); c.imm(1); c.store(DY); c.jump('MOVE_Y')
    c.mark('BOTTOM'); c.cp(6); c.jnz('MOVE_Y'); c.load(DY); c.cp(1); c.jnz('MOVE_Y')
    c.load(P); c.emit('LD B,A',0x47); c.load(X); c.emit('SUB B',0x90); c.cp(3); c.jr('JR NC,MISS',0x30,'MISS')
    c.imm(255); c.store(DY); c.jump('MOVE_Y')
    c.mark('MISS'); c.load(LIVES); c.emit('DEC A',0x3D); c.store(LIVES); c.jnz('SERVE')
    c.imm(2); c.store(STATE); c.jp('FRAME')
    c.mark('SERVE'); c.imm(3); c.store(X); c.imm(4); c.store(Y); c.imm(255); c.store(DY); c.jp('FRAME')
    # Candidate row in B. If a brick is present, remove exactly that bit.
    c.lines.append("; Candidate Y in B: test brick bit, clear it, increment score and bounce.")
    c.mark('MOVE_Y'); c.load(Y); c.emit('LD B,A',0x47); c.load(DY); c.emit('ADD A,B',0x80); c.emit('LD B,A',0x47)
    c.cp(2); c.jr('JR NC,COMMIT_Y',0x30,'COMMIT_Y')
    c.load(X); c.emit('LD E,A',0x5F); c.emit('LD D,0',0x16,0); c.addr('LD HL,BALLS',0x21,'BALLS'); c.emit('ADD HL,DE',0x19); c.emit('LD C,(HL)',0x4E)
    c.emit('LD E,B',0x58); c.addr('LD HL,3009h',0x21,B0); c.emit('ADD HL,DE',0x19)
    c.emit('LD A,(HL)',0x7E); c.emit('AND C',0xA1); c.jz('COMMIT_Y')
    c.emit('LD A,(HL)',0x7E); c.emit('XOR C',0xA9); c.emit('LD (HL),A',0x77)
    c.load(S); c.emit('INC A',0x3C); c.store(S); c.cp(16); c.jnz('BOUNCE')
    c.imm(1); c.store(STATE); c.jp('FRAME')
    c.mark('BOUNCE'); c.load(DY); c.emit('NEG',0xED,0x44); c.store(DY); c.jp('FRAME')
    c.mark('COMMIT_Y'); c.emit('LD A,B',0x78); c.store(Y); c.jp('FRAME')
    c.mark('READKEY');c.emit('IN A,(86h)',0xDB,0x86);c.emit('BIT 5,A',0xCB,0x6F);c.jnz('DOWN');c.emit('XOR A',0xAF);c.store(KEY);c.emit('RET',0xC9)
    c.mark('DOWN');c.emit('AND 0Fh',0xE6,15);c.emit('LD D,A',0x57);c.load(KEY);c.emit('OR A',0xB7);c.emit('RET NZ',0xC0);c.imm(1);c.store(KEY);c.emit('LD A,D',0x7A);c.cp(0);c.jnz('NOT_RESTART');c.load(STATE);c.emit('OR A',0xB7);c.emit('RET Z',0xC8);c.emit('LD SP,3F00h',0x31,0x00,0x3F);c.jp('START');c.mark('NOT_RESTART');c.cp(4);c.jnz('TRY_RIGHT');c.load(P);c.emit('OR A',0xB7);c.emit('RET Z',0xC8);c.emit('DEC A',0x3D);c.store(P);c.emit('RET',0xC9)
    c.mark('TRY_RIGHT');c.cp(6);c.emit('RET NZ',0xC0);c.load(P);c.cp(5);c.emit('RET Z',0xC8);c.emit('INC A',0x3C);c.store(P);c.emit('RET',0xC9)
    c.mark('DRAW')
    c.addr('LD HL,3010h',0x21,BUF); c.emit('LD B,8',0x06,8)
    c.mark('CLEAR'); c.emit('LD (HL),0',0x36,0); c.emit('INC HL',0x23); c.jr('DJNZ CLEAR',0x10,'CLEAR')
    c.load(B0); c.store(BUF); c.load(B1); c.store(BUF+1)
    c.load(P); c.emit('LD E,A',0x5F); c.emit('LD D,0',0x16,0); c.addr('LD HL,PADDLES',0x21,'PADDLES'); c.emit('ADD HL,DE',0x19); c.emit('LD A,(HL)',0x7E); c.store(BUF+7)
    c.load(X); c.emit('LD E,A',0x5F); c.addr('LD HL,BALLS',0x21,'BALLS'); c.emit('ADD HL,DE',0x19); c.emit('LD C,(HL)',0x4E)
    c.load(Y); c.emit('LD E,A',0x5F); c.addr('LD HL,3010h',0x21,BUF); c.emit('ADD HL,DE',0x19); c.emit('LD A,(HL)',0x7E); c.emit('OR C',0xB1); c.emit('LD (HL),A',0x77)
    c.addr('LD HL,3010h',0x21,BUF); c.jp('SCAN')
    # Real motherboard display: lives at left, decimal score at right.
    c.lines.append("; Multiplex the motherboard display: lives at left, decimal score at right.")
    c.mark('DISPLAY'); c.load(LIVES); c.emit('LD C,20h',0x0E,0x20); c.call('DIGIT')
    c.load(S); c.cp(10); c.jr('JR C,UNITS',0x38,'UNITS'); c.emit('SUB 10',0xD6,10); c.emit('PUSH AF',0xF5); c.imm(1); c.jump('TENS')
    c.mark('UNITS'); c.emit('PUSH AF',0xF5); c.emit('XOR A',0xAF)
    c.mark('TENS'); c.emit('LD C,02h',0x0E,2); c.call('DIGIT'); c.emit('POP AF',0xF1); c.emit('LD C,01h',0x0E,1); c.call('DIGIT'); c.emit('RET',0xC9)
    c.mark('DIGIT'); c.emit('LD E,A',0x5F); c.emit('LD D,0',0x16,0); c.addr('LD HL,SEGMENTS',0x21,'SEGMENTS'); c.emit('ADD HL,DE',0x19)
    c.emit('XOR A',0xAF); c.emit('OUT (85h),A',0xD3,0x85); c.emit('LD A,(HL)',0x7E); c.emit('OUT (84h),A',0xD3,0x84); c.emit('LD A,C',0x79); c.emit('OUT (85h),A',0xD3,0x85); c.emit('NOP',0); c.emit('XOR A',0xAF); c.emit('OUT (85h),A',0xD3,0x85); c.emit('RET',0xC9)
    c.scan()
    c.mark('PADDLES'); c.db([0xE0>>i for i in range(6)])
    c.mark('BALLS'); c.db([0x80>>i for i in range(8)])
    c.mark('SEGMENTS'); c.db([0x3F,0x06,0x5B,0x4F,0x66,0x6D,0x7D,0x07,0x7F,0x6F])
    return c


def relay_walk():
    c = Code()
    c.mark('START'); c.imm(1); c.emit('LD C,A',0x4F)
    c.mark('NEXT'); c.emit('LD A,C',0x79); c.emit('OUT (81h),A',0xD3,0x81)
    c.emit('LD DE,0FFFFh',0x11,255,255)
    c.mark('WAIT'); c.emit('DEC DE',0x1B); c.emit('LD A,D',0x7A); c.emit('OR E',0xB3); c.jnz('WAIT')
    c.emit('RLC C',0xCB,0x01); c.jump('NEXT')
    return c

def animation(frames,hold):
    c=Code();c.mark('START');c.addr('LD HL,FRAMES',0x21,'FRAMES');c.emit(f'LD D,{len(frames)}',0x16,len(frames));c.mark('NEXT_FRAME');c.emit(f'LD E,{hold}',0x1E,hold);c.mark('REPEAT');c.emit('PUSH HL',0xE5);c.call('SCAN');c.emit('POP HL',0xE1);c.emit('DEC E',0x1D);c.jnz('REPEAT');c.emit('LD BC,8',0x01,8,0);c.emit('ADD HL,BC',0x09);c.emit('DEC D',0x15);c.jnz('NEXT_FRAME');c.jp('START');c.scan();c.mark('FRAMES');c.db(sum(frames,[]));return c

def relay(mode):
    c=Code();c.mark('LOOP');c.emit('IN A,(83h)',0xDB,0x83)
    if mode=='invert':c.emit('CPL',0x2F)
    if mode=='shift':c.emit('ADD A,A',0x87)
    c.emit('OUT (81h),A',0xD3,0x81);c.jump('LOOP');return c

def main():
    perimeter=[(x,0) for x in range(8)]+[(7,y) for y in range(1,8)]+[(x,7) for x in range(6,-1,-1)]+[(0,y) for y in range(6,0,-1)]
    chase=[[0x80>>x if y==r else 0 for r in range(8)] for x,y in perimeter]
    heart=[[0x66,0xFF,0xFF,0x7E,0x3C,0x18,0,0],[0,0x24,0x7E,0x7E,0x3C,0x18,0,0]]
    glyphs={'S':[14,17,16,14,1,17,14],'C':[14,17,16,16,16,17,14],'Z':[31,1,2,4,8,16,31],'8':[14,17,17,14,17,17,14],'0':[14,17,19,21,25,17,14],' ':[0]*7}
    rows=[[0]*8 for _ in range(7)]
    for char in 'SC Z80 ':
        for r in range(7):rows[r]+=[(glyphs[char][r]>>(4-x))&1 for x in range(5)]+[0]
    for row in rows:row.extend([0]*8)
    scroll=[[sum(v<<(7-x) for x,v in enumerate(row[i:i+8])) for row in rows]+[0] for i in range(len(rows[0])-7)]
    demos=[('ledPong','SC_LED_PONG',pong()),('ledChase','SC_LED_CHASE',animation(chase,100)),('ledHeart','SC_LED_HEART',animation(heart,245)),('ledScroll','SC_LED_SCROLL',animation(scroll,100)),('ledBreakout','SC_LED_BREAKOUT',breakout()),('ledTest64','SC_LED_TEST64',animation([frame for frame in ([[255]*8,[0]*8]+[[255 if r==i else 0 for r in range(8)] for i in range(8)]) for _ in range(3)],200)),('relayWalk','SC_RELAY_WALK',relay_walk()),('ioDirect','SC_IO_DIRECT',relay('direct')),('ioInvert','SC_IO_INVERT',relay('invert')),('ioShift','SC_IO_SHIFT',relay('shift'))]
    hdr=['#pragma once','#include <stdint.h>','// Generated by Firmware/examples/build_led_demos.py.']
    base=ROOT/'SD_CARD/SouthernCross/PROGRAMS'
    for name,file,c in demos:
        data=c.finish();hdr.append(f'static constexpr uint8_t {name}[] = {{')
        for i in range(0,len(data),12):hdr.append('    '+', '.join(f'0x{x:02X}' for x in data[i:i+12])+',')
        hdr.append('};');(base/'ASM'/f'{file}.asm').write_text('\n'.join(c.lines)+'\n');(base/'BIN'/f'{file}.bin').write_bytes(data)
        lines=[]
        for i in range(0,len(data),16):
            chunk=data[i:i+16];record=bytes([len(chunk)])+(ORIGIN+i).to_bytes(2,'big')+b'\0'+chunk;lines.append(':'+(record+bytes([-sum(record)&255])).hex().upper())
        (base/'HEX'/f'{file}.hex').write_text('\n'.join(lines+[':00000001FF'])+'\n')
    (ROOT/'Firmware/SouthernCross/LedLabDemos.h').write_text('\n'.join(hdr)+'\n')
if __name__=='__main__':main()
