#!/usr/bin/env python3
"""The hand alphabet -> the two C tables in hand.inc. Edit GLYPHS, run: python3 make_hand.py, paste over the tables.
The pen draws a smooth curve THROUGH the points. Repeat a point to make a sharp corner.
Each point is two characters: x (hex 0..e) then y (hex 0..c, m = -1, n = -2, o = -3).
Cap height is 12 units, baseline is 0. Strokes are split by ';' (pen up).
"""
GLYPHS = {
'A':'00 25 5c 5c 76 90;14 45 75','B':'0c 05 00;0b 3c 6a 58 26;26 65 83 60 20 00','C':'8a 5c 2b 05 21 50 82',
'D':'0c 05 00;0c 4b 86 62 20 00','E':'7c 3c 0b 05 01 30 71;06 57','F':'8c 4c 0b 05 00;06 66',
'G':'8b 5c 2b 05 21 60 84 86;46 86','H':'0c 06 00;8c 86 80;06 86','I':'0c 06 00','J':'6c 65 40 10 03',
'K':'0c 05 00;7c 47 05;26 52 90','L':'0c 04 10 40 71','M':'00 1b 2c 45 7c 8b a0',
'N':'00 0b 1c 45 80 8c','O':'5c 29 04 30 71 97 7b 4c 2a','P':'0c 05 00;0b 4c 79 66 25 05',
'Q':'4c 19 04 30 71 97 7b 3c 1a;53 81 am','R':'0c 05 00;0b 4c 79 66 25 05;45 62 90','S':'8a 5c 2c 09 27 65 83 60 30 01',
'T':'0b 4c 9c;5c 46 40','U':'0c 04 30 61 85 8c','V':'0c 23 40 63 8c','W':'0c 22 41 58 71 92 cc',
'X':'0c 46 90;8c 45 00','Y':'0c 28 46;9c 56 30','Z':'0b 4c 8c 8c 00 00 41 80',
'0':'4c 19 04 30 61 77 5b 2b','1':'0a 2c 2c 26 20','2':'0a 3c 7a 56 00 00 31 80','3':'0b 4c 79 36 36 74 60 20 02',
'4':'5c 25 04 04 44 84;69 54 50','5':'7c 1c 1c 07 07 47 74 50 11','6':'6c 27 03 30 63 56 15','7':'0b 4c 8c 8c 46 20',
'8':'6b 3c 19 46 73 40 03 36 79 6b','9':'7a 4c 09 26 67 7a 7a 65 40',
'.':'00 00','?':'0a 3c 7a 57 34;30 30',',':'11 0n',':':'12 12;19 19','-':'05 36 65','+':'06 46 76;4a 36 32','/':'00 36 7c','%':'00 46 8c;0c 1a 2c 0c;70 61 82 70',
'!':'1c 04;00 00',"'":'0c 09','(':'3c 06 30',')':'0c 36 00','=':'08 49 78;04 35 74','<':'6a 06 62','>':'0a 66 02',
'#':'2c 10;6c 50;08 78;04 74','&':'80 2a 4c 59 04 20 50 85','_':'00 41 80','*':'3a 32;08 64;04 68',
# small letters: x-height 8, they are what makes it friendly
'a':'77 48 16 03 30 62 75;78 72 90','b':'0c 06 00;05 28 58 74 61 30 02','c':'67 38 16 03 30 71','d':'67 38 16 03 30 62 75;7c 76 72 90',
'e':'04 45 76 58 28 04 20 50 71','f':'6b 4c 2a 25 20;07 58','g':'77 48 16 03 30 62 75;78 73 6n 3o 0n','h':'0c 06 00;05 38 67 74 70',
'i':'08 04 00;0b 0b','j':'48 43 3n 1o 0n;4b 4b','k':'0c 06 00;67 34 13;35 70','l':'0c 04 10 30','m':'08 04 00;05 27 47 54 50;55 77 97 a4 a0',
'n':'08 04 00;05 38 67 74 70','o':'48 16 03 30 62 75 58 28','p':'08 03 0o;05 28 58 74 61 30 02','q':'67 38 16 03 30 62 75;78 72 7o',
'r':'08 04 00;05 38 57','s':'67 38 06 25 54 61 30 01','t':'2c 25 21 40 61;08 58','u':'08 03 20 50 73;78 73 80','v':'08 23 30 43 78',
'w':'08 21 41 55 71 91 a8','x':'08 34 70;78 34 00','y':'08 24 41;78 44 1o','z':'08 78 78 00 00 71',
}
Y={**{c:int(c,16) for c in '0123456789abc'},'m':-1,'n':-2,'o':-3}
def main():
    data=[];tab=[None]*95;SP=(0,0,4,[(15,15)]*6)
    for i in range(95):
        ch=chr(32+i)
        if ch not in GLYPHS: tab[i]=SP; continue
        strokes=[[(int(p[0],16),Y[p[1]]) for p in s.split()] for s in GLYPHS[ch].split(';')]
        w=max(x for s in strokes for x,_ in s)
        off=len(data)
        for k,s in enumerate(strokes):
            if k: data.append(0xff)
            data+= [x<<4|(y+3) for x,y in s]
        L=[15]*6;R=[15]*6                      # empty space each side, in 6 height bands
        for s in strokes:
            for (x0,y0),(x1,y1) in zip(s,s[1:]):
                for t in range(33):
                    x=x0+(x1-x0)*t/32;y=y0+(y1-y0)*t/32
                    for b in {min(5,max(0,int((y-.4)//2))),min(5,max(0,int((y+.4)//2)))}:
                        L[b]=min(L[b],round(x));R[b]=min(R[b],round(w-x))
        tab[i]=(off,len(data)-off,w,list(zip(L,R)))
    row=lambda v,n: ',\n'.join('    '+','.join(v[i:i+n]) for i in range(0,len(v),n))
    print('static const uint8_t hw_pts[%d] = {\n%s};'%(len(data),row([str(d) for d in data],32)))
    print('static const hw_glyph_t hw_glyph[95] = {\n%s};'%row(['{%d,%d,%d,{%s}}'%(o,n,w,','.join(str(l<<4|r) for l,r in e)) for o,n,w,e in tab],4))
main()
