# Lists the game's vector unit programs. Run with -I from the root of the repository:
#   vudis.py FROM TO [PROGRAM]        instructions FROM up to TO (addresses in units of 8 bytes, as in the listing); leave both out for the whole program
# PROGRAM: vu0 (the default), vu1 (the program that is always there), or one of the three that are loaded to the end of the VU1's memory: floor, map, swoosh.
# Upper half first, then the lower half. [E] ends the program after one more instruction; [I] puts the lower half into I, for the instructions behind it. `D` at the end of a line: the instruction behind a jump, which still runs. Names of places are those of config/symbol_addrs.txt.
import os,re,struct,sys
args=[x for x in sys.argv[1:] if x[0].isdigit()]; name=next((x for x in sys.argv[1:] if not x[0].isdigit()),"vu0")
E=open("iso/SLUS_205.65","rb").read(); ph,n=struct.unpack_from("<I",E,0x1c)[0],struct.unpack_from("<H",E,0x2c)[0]
def off(a):
    for i in range(n):
        t,o,v,_,f,*_r=struct.unpack_from("<8I",E,ph+32*i)
        if t==1 and v<=a<v+f: return o+a-v
word=lambda a:struct.unpack_from("<I",E,off(a))[0]
code={}         # instruction address -> address in the executable
def transfer(a,end=None):
    """Follows the VIF codes from `a`: every MPG (0x4A) is a block of the program."""
    while end is None or a<end:
        w=word(a); a+=4
        if w>>24&0x7f==0x4A:
            num=(w>>16&0xff) or 256; print("mpg at",hex(a-4),"num",num,"addr",hex(w&0xffff))
            for i in range(num): code[(w&0xffff)+i]=a+8*i
            a+=8*num
            if end is None: break
        elif w and end is not None: print("VIF code at",hex(a-4),f"{w:08x}")
if name=="vu0": print("start:",[hex(x) for x in struct.unpack_from("<8I",E,off(0x31B510))]); transfer(0x31B510)
elif name=="vu1": transfer(0x31B798,0x31F248)
else:           # copied by the game's loadProgram (mapdraw.cpp, floordraw.cpp) so that they end where the micro memory ends
    a,b={"floor":(0x333DF0,0x334120),"map":(0x334120,0x334450),"swoosh":(0x334450,0x334760)}[name]
    first=(0x4000-((b-a+15)>>4<<4))>>3; print(name,"at",hex(first))
    for i in range((b-a)//8): code[first+i]=a+8*i
label={}
if os.path.exists("config/symbol_addrs.txt"):
    for m in re.finditer(r"^// 0x([0-9A-F]{8}) also named: (.*)$",open("config/symbol_addrs.txt").read(),re.M): label[int(m[1],16)]=m[2].replace("_$","")
XY="xyzw"; D=lambda x:"".join(c for c,b in zip(XY,(24,23,22,21)) if x>>b&1)
up={0x1c:"mulq",0x1d:"maxi",0x1e:"muli",0x1f:"minii",0x20:"addq",0x21:"maddq",0x22:"addi",0x23:"maddi",0x24:"subq",0x25:"msubq",0x26:"subi",0x27:"msubi",0x28:"add",0x29:"madd",0x2a:"mul",0x2b:"max",0x2c:"sub",0x2d:"msub",0x2e:"opmsub",0x2f:"mini"}
bc=["add","sub","madd","msub","max","mini","mul"]
turn={0x10:"itof0",0x11:"itof4",0x12:"itof12",0x13:"itof15",0x14:"ftoi0",0x15:"ftoi4",0x16:"ftoi12",0x17:"ftoi15",0x1d:"abs"}
acc={0x1c:"mulaq",0x1e:"mulai",0x20:"addaq",0x21:"maddaq",0x22:"addai",0x23:"maddai",0x24:"subaq",0x25:"msubaq",0x26:"subai",0x27:"msubai",0x28:"adda",0x29:"madda",0x2a:"mula",0x2c:"suba",0x2d:"msuba",0x2e:"opmula"}
QI=(0x1c,0x1d,0x1e,0x1f,*range(0x20,0x28))      # these take Q or I instead of ft
def U(x):
    d,ft,fs,fd,k=D(x),x>>16&31,x>>11&31,x>>6&31,x&63; fl="".join(c for c,b in zip("IEMDT",(31,30,29,28,27)) if x>>b&1); fl=f"[{fl}]" if fl else ""
    if k<0x1c: return f"{bc[k>>2]}{XY[k&3]}.{d} f{fd},f{fs},f{ft}{XY[k&3]}{fl}"
    if k in up: return f"{up[k]}.{d} f{fd},f{fs}"+("" if k in QI else f",f{ft}")+fl
    if k<0x3c: return f"?{x:08x}"
    k=(x&3)|(x>>4&0x7c)
    if k==0x2f: return "nop"+fl
    if k==0x1f: return f"clip f{fs}xyz,f{ft}w{fl}"
    if k in turn: return f"{turn[k]}.{d} f{ft},f{fs}{fl}"
    if k in acc: return f"{acc[k]}.{d} ACC,f{fs}"+("" if k in QI else f",f{ft}")+fl
    if k<0x1c: return f"{bc[k>>2]}a{XY[k&3]}.{d} ACC,f{fs},f{ft}{XY[k&3]}{fl}"
    return f"?{x:08x}"
def L(x,pc):
    o=x>>25; d,it,is_,id_=D(x),x>>16&31,x>>11&31,x>>6&31; im=((x&0x7ff)^0x400)-0x400; to=(pc+1+im)&0x7ff
    if o==0: return f"lq.{d} f{it},{im}(vi{is_})"
    if o==1: return f"sq.{d} f{is_},{im}(vi{it})"
    if o in(4,5): return f"{'ilw' if o==4 else 'isw'}.{d} vi{it},{im}(vi{is_})"
    if o in(8,9): return f"{'iaddiu' if o==8 else 'isubiu'} vi{it},vi{is_},{(x&0x7ff)|(x>>10&0x7800):#x}"
    flag={0x10:"fceq",0x11:"fcset",0x12:"fcand",0x13:"fcor"}
    if o in flag: return f"{flag[o]} {'' if o==0x11 else 'vi1,'}{x&0xffffff:#08x}"
    flag={0x14:"fseq",0x15:"fsset",0x16:"fsand",0x17:"fsor"}
    if o in flag: return f"{flag[o]} vi{it},{(x&0x7ff)|(x>>10&0x800):#x}"
    if o in(0x18,0x1a,0x1b): return {0x18:"fmeq",0x1a:"fmand",0x1b:"fmor"}[o]+f" vi{it},vi{is_}"
    if o==0x1c: return f"fcget vi{it}"
    if o==0x20: return f"b -> {to:#x}"
    if o==0x21: return f"bal vi{it} -> {to:#x}"
    if o==0x24: return f"jr vi{is_}"
    if o==0x25: return f"jalr vi{it},vi{is_}"
    if o in(0x28,0x29): return f"{'ibeq' if o==0x28 else 'ibne'} vi{it},vi{is_} -> {to:#x}"
    one={0x2c:"ibltz",0x2d:"ibgtz",0x2e:"iblez",0x2f:"ibgez"}
    if o in one: return f"{one[o]} vi{is_} -> {to:#x}"
    if o==0x40:
        k=x&63; sf,tf=XY[x>>21&3],XY[x>>23&3]
        if k==0x32: return f"iaddi vi{it},vi{is_},{(id_^16)-16}"
        if k in(0x30,0x31,0x34,0x35): return {0x30:"iadd",0x31:"isub",0x34:"iand",0x35:"ior"}[k]+f" vi{id_},vi{is_},vi{it}"
        if k<0x3c: return f"?{x:08x}"
        k=(x&3)|(x>>4&0x7c)
        if k==0x30: return f"move.{d} f{it},f{is_}" if x>>21&15 else "nop"
        if k==0x31: return f"mr32.{d} f{it},f{is_}"
        if k==0x34: return f"lqi.{d} f{it},(vi{is_}++)"
        if k==0x35: return f"sqi.{d} f{is_},(vi{it}++)"
        if k==0x36: return f"lqd.{d} f{it},(--vi{is_})"
        if k==0x37: return f"sqd.{d} f{is_},(--vi{it})"
        if k==0x38: return f"div Q,f{is_}{sf},f{it}{tf}"
        if k==0x39: return f"sqrt Q,f{it}{tf}"
        if k==0x3a: return f"rsqrt Q,f{is_}{sf},f{it}{tf}"
        if k==0x3b: return "waitq"
        if k==0x3c: return f"mtir vi{it},f{is_}{sf}"
        if k==0x3d: return f"mfir.{d} f{it},vi{is_}"
        if k in(0x3e,0x3f): return f"{'ilwr' if k==0x3e else 'iswr'}.{d} vi{it},(vi{is_})"
        if k in(0x40,0x41): return f"{'rnext' if k==0x40 else 'rget'}.{d} f{it},R"
        if k in(0x42,0x43): return f"{'rinit' if k==0x42 else 'rxor'} R,f{is_}{sf}"
        if k==0x64: return f"mfp.{d} f{it},P"
        if k in(0x68,0x69): return f"{'xtop' if k==0x68 else 'xitop'} vi{it}"
        if k==0x6c: return f"xgkick vi{is_}"
        long={0x70:"esadd",0x71:"ersadd",0x72:"eleng",0x73:"erleng",0x74:"eatanxy",0x75:"eatanxz",0x76:"esum"}
        if k in long: return f"{long[k]} P,f{is_}"
        long={0x78:"esqrt",0x79:"ersqrt",0x7a:"ercpr",0x7c:"esin",0x7d:"eatan",0x7e:"eexp"}
        if k in long: return f"{long[k]} P,f{is_}{sf}"
        if k==0x7b: return "waitp"
    return f"?{x:08x}"
a0,b0=(int(x,0) for x in args[:2]) if len(args)>1 else (min(code),max(code)+1)
behind=False
for pc in sorted(code):
    if not a0<=pc<b0: continue
    l,u=struct.unpack_from("<2I",E,off(code[pc])); low=f"I={struct.unpack('<f',struct.pack('<I',l))[0]:.9g} ({l:#010x})" if u>>31 else L(l,pc)
    if code[pc] in label: print(label[code[pc]]+":")
    print(f"{pc:3x} ({8*pc:#x})  {U(u):36s} {low}{'   D' if behind else ''}")
    behind=not u>>31 and 0x20<=l>>25<0x30
