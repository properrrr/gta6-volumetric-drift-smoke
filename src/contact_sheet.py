import sys,zlib,struct
# contact_sheet.py output.png columns scale images.ppm...
out,cols,red=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]);ims=[]
for f in sys.argv[4:]:
    d=open(f,'rb').read();a=d.split(b'\n',3);w,h=map(int,a[1].split());px=a[3];W,H=w//red,h//red;rows=[]
    for y in range(H):
        r=px[y*red*w*3:(y*red+1)*w*3];b=bytearray(W*3)
        for k in range(3):b[k::3]=r[k::3*red][:W]
        rows.append(bytes(b))
    ims.append((W,H,rows))
W,H=ims[0][:2];L=(len(ims)+cols-1)//cols;raw=b''
for l in range(L):
    for y in range(H):
        raw+=b'\0'+b''.join(ims[l*cols+c][2][y] if l*cols+c<len(ims) else bytes(W*3) for c in range(cols))
ch=lambda t,d:struct.pack('>I',len(d))+t+d+struct.pack('>I',zlib.crc32(t+d))
open(out,'wb').write(b'\x89PNG\r\n\x1a\n'+ch(b'IHDR',struct.pack('>IIBBBBB',W*cols,H*L,8,2,0,0,0))+ch(b'IDAT',zlib.compress(raw,6))+ch(b'IEND',b''))
