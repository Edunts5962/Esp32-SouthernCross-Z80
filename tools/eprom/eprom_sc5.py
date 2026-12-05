"""SC5/SC6-inspired image preparation. No physical port or 8748 emulation."""
import argparse
from pathlib import Path
import zlib

SIZES = (8192, 16384, 32768)
DEMO = bytes.fromhex('3E 2A 32 00 22 76')


def make_image(data, kind, size, fill=255, base=0):
    """Return a fixed-size EPROM image, rejecting invalid or overlapping records."""
    if size not in SIZES or not 0 <= fill <= 255 or base < 0:
        raise ValueError('Taille, remplissage ou base invalide')
    out = bytearray([fill]) * size
    if kind == 'bin':
        if not data or len(data) > size:
            raise ValueError('BIN vide ou trop grand')
        out[:len(data)] = data
        return bytes(out)
    if kind != 'hex':
        raise ValueError('Format inconnu')
    written = set()
    offset = 0
    eof = False
    for number, line in enumerate(data.decode('ascii').splitlines(), 1):
        line = line.strip()
        if not line:
            continue
        if eof or not line.startswith(':') or len(line) % 2 != 1:
            raise ValueError(f'Ligne {number}: syntaxe ou données après EOF')
        if any(c not in '0123456789abcdefABCDEF' for c in line[1:]):
            raise ValueError(f'Ligne {number}: caractère non hexadécimal')
        rec = bytes.fromhex(line[1:])
        if len(rec) < 5 or rec[0] + 5 != len(rec) or sum(rec) & 255:
            raise ValueError(f'Ligne {number}: longueur/checksum invalide')
        addr, typ, payload = int.from_bytes(rec[1:3], 'big'), rec[3], rec[4:-1]
        if typ == 0:
            start = offset + addr - base
            if not payload or start < 0 or start + len(payload) > size:
                raise ValueError(f'Ligne {number}: adresse hors image')
            for i, v in enumerate(payload, start):
                if i in written:
                    raise ValueError(f'Ligne {number}: chevauchement')
                written.add(i)
                out[i] = v
        elif typ == 1 and not payload and addr == 0:
            eof = True
        elif typ in (2, 4) and len(payload) == 2 and addr == 0:
            offset = int.from_bytes(payload, 'big') << (4 if typ == 2 else 16)
        else:
            raise ValueError(f'Ligne {number}: type non pris en charge')
    if not eof or not written:
        raise ValueError('EOF ou données manquants')
    return bytes(out)


def to_hex(image, base=0):
    if not 0 <= base <= 65536-len(image):
        raise ValueError('Export HEX 16 bits : base hors limite')
    lines = []
    for i in range(0, len(image), 16):
        chunk = image[i:i+16]
        row = bytes([len(chunk)])+(base+i).to_bytes(2, 'big')+b'\0'+chunk
        lines.append(':'+(row+bytes([-sum(row)&255])).hex().upper())
    return '\n'.join(lines+[':00000001FF'])+'\n'


def summary(image):
    return f'{len(image)} octets | CRC32 {zlib.crc32(image):08X}'


def write_new(path, data):
    with open(path, 'xb') as f:
        f.write(data)
    if Path(path).read_bytes() != data:
        raise OSError('Vérification de la copie échouée')


def gui():
    import tkinter as tk
    from tkinter import ttk, filedialog, messagebox
    root = tk.Tk()
    root.title('Southern Cross — SC5/SC6')
    root.geometry('780x620')
    frame=ttk.Frame(root,padding=18);frame.pack(fill='both',expand=True)
    ttk.Label(frame,text='Laboratoire EPROM externe',font=('Segoe UI',18,'bold')).pack(anchor='w')
    ttk.Label(frame,text='Préparation d’image hors ligne — aucun accès à la carte réelle').pack(anchor='w',pady=(0,12))
    controls=ttk.Frame(frame);controls.pack(fill='x')
    size=tk.StringVar(value='8');fill=tk.StringVar(value='FF');base=tk.StringVar(value='0000')
    for name,var in [('Kio',size),('Remplissage HEX',fill),('Base HEX source',base)]:
        ttk.Label(controls,text=name).pack(side='left',padx=4)
        widget=ttk.Combobox(controls,textvariable=var,values=['8','16','32'],state='readonly',width=5) if var is size else ttk.Entry(controls,textvariable=var,width=7)
        widget.pack(side='left')
    status=tk.StringVar(value='Importer BIN/HEX ou ouvrir la démo Z80.')
    source=tk.StringVar(value='Aucun fichier')
    image=None
    raw=None;kind=None
    def refresh():
        nonlocal image
        image=None
        if raw is None: return
        try:
            image=make_image(raw,kind,int(size.get())*1024,int(fill.get(),16),int(base.get(),16))
            status.set(summary(image))
            render()
        except Exception as e:
            status.set(str(e));render()
    def importer():
        nonlocal raw,kind
        p=filedialog.askopenfilename(filetypes=[('Images EPROM','*.bin *.hex *.ihx'),('Tous','*.*')])
        if p:
            try:
                if Path(p).stat().st_size>2_000_000:raise ValueError('Fichier trop grand')
                raw=Path(p).read_bytes();kind='bin' if Path(p).suffix.lower()=='.bin' else 'hex';source.set(Path(p).name);refresh()
            except Exception as e:messagebox.showerror('Import',str(e))
    def demo():
        nonlocal raw,kind
        raw=DEMO;kind='bin';source.set('Z80 : LD A,2Ah / LD (2200h),A / HALT');refresh()
    def save(kind):
        refresh()
        if image is None:return
        p=filedialog.asksaveasfilename(defaultextension='.'+kind,filetypes=[(kind.upper(),'*.'+kind)])
        if not p:return
        try:
            data=image if kind=='bin' else to_hex(image).encode('ascii')
            write_new(p,data);messagebox.showinfo('Export',summary(image)+'\nCopie vérifiée ; aucun écrasement.')
        except Exception as e:messagebox.showerror('Export',str(e))
    buttons=ttk.Frame(frame);buttons.pack(fill='x',pady=12)
    for name,cmd in [('Importer',importer),('Démo Z80',demo),('Recalculer',refresh),('Exporter BIN',lambda:save('bin')),('Exporter HEX',lambda:save('hex'))]:ttk.Button(buttons,text=name,command=cmd).pack(side='left',padx=3)
    ttk.Label(frame,textvariable=source).pack(anchor='w');ttk.Label(frame,textvariable=status).pack(anchor='w',pady=8)
    addr=tk.StringVar(value='0000');nav=ttk.Frame(frame);nav.pack(fill='x');ttk.Label(nav,text='Adresse dans image (HEX)').pack(side='left');ttk.Entry(nav,textvariable=addr,width=10).pack(side='left',padx=6)
    text=tk.Text(frame,font=('Consolas',11),height=18,wrap='none');text.pack(fill='both',expand=True,pady=8)
    def render():
        text.configure(state='normal');text.delete('1.0','end')
        if image is not None:
            try:
                a=int(addr.get(),16)
                if not 0<=a<len(image):raise ValueError('Adresse hors image')
                a-=a%16
                for i in range(a,min(a+256,len(image)),16):
                    row=image[i:i+16];text.insert('end',f'{i:04X}  '+row.hex(' ').upper()+'  '+''.join(chr(x) if 32<=x<127 else '.' for x in row)+'\n')
            except ValueError as e:text.insert('end',str(e))
        text.configure(state='disabled')
    ttk.Button(nav,text='Voir',command=render).pack(side='left');demo();root.mainloop()


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('input',nargs='?');parser.add_argument('output',nargs='?')
    parser.add_argument('--size',type=int,choices=[8,16,32],default=8)
    parser.add_argument('--fill',default='FF');parser.add_argument('--base',default='0')
    args=parser.parse_args()
    if not args.input and not args.output:gui();return
    if not args.input or not args.output:parser.error('Préciser entrée et sortie')
    p=Path(args.input)
    image=make_image(p.read_bytes(),'bin' if p.suffix.lower()=='.bin' else 'hex',args.size*1024,int(args.fill,16),int(args.base,16))
    write_new(args.output,to_hex(image).encode('ascii') if Path(args.output).suffix.lower()=='.hex' else image)
    print(summary(image))

if __name__=='__main__':main()
