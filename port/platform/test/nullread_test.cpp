// Tries reads and writes at address 0 on x86-64 Linux (../nullread.cpp), the PS2's numbers and the reports of crashes.
//
//     clang++ -std=c++20 -O2 -g -Wall -fwrapv -I. port/platform/test/nullread_test.cpp port/platform/platform.cpp -o build/nullread_test && build/nullread_test
//
// (nullread.cpp is included here, for its decoder.) With -O0 as well. A number as argument: that many rounds of the table. `objdump -dw LIBRARY |
// nullread_test lengths` instead compares the lengths of all instructions in LIBRARY that have an operand in memory.
#include "../nullread.cpp"
#if defined(__linux__) && defined(__x86_64__)
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <random>
#include <sched.h>
#include <string>
#include <sys/time.h>
#include <sys/wait.h>
#include <thread>
#include <vector>
#include <xmmintrin.h>

// ---------------------------------------------------------------- the table: every form with its operand in `room` and then at 0, from the same registers. All of them must come out the same.
// "#" stands for the operand; rax, rbx, rbp, rdi, r12, r13 hold small numbers, rcx and r9 smaller ones, the others anything.
extern char *gameMemory;
struct Form {
    void (*code)();
    const char *text;
    void (*reference)();
};
extern "C" {
alignas(4096) char room[4096];                  // zeros before each try
extern const Form forms[], formsEnd[];
}
#define ENTRY(name, before, after, operand) \
    "77: " before operand after "\n ret\n .pushsection .rodata\n 78: .asciz \"" name "\"\n .popsection\n .pushsection .data.forms,\"aw\"\n .quad 77b, 78b, 76b\n .popsection\n"
#define TWO(a, b, operand) ENTRY(a " " operand b, a " ", b, operand)
#define FORM(a, b) __asm__(".text\n 76: " a " room(%rip)" b "\n ret\n" \
    TWO(a, b, "(%rdi)") TWO(a, b, "(%rax)") TWO(a, b, "(%r12)") TWO(a, b, "(%r13)") TWO(a, b, "16(%rbp)") TWO(a, b, "0x1230(%r12)") TWO(a, b, "-16(%rbx,%rcx,8)") TWO(a, b, "0x7f0(%r13,%r9,4)") \
    TWO(a, b, "(%rax,%rax)") TWO(a, b, "(,%rcx,8)") TWO(a, b, "0x40") TWO(a, b, "16(%edi)") TWO(a, b, "(%rcx,%r12,2)"));
// ah and dh go only with the first eight registers
#define HIGH(a, b) __asm__(".text\n 76: " a " room(%rip)" b "\n ret\n" TWO(a, b, "(%rdi)") TWO(a, b, "(%rax)") TWO(a, b, "16(%rbp)") TWO(a, b, "-16(%rbx,%rcx,8)") TWO(a, b, "0x40"));
// the operand in the middle of several instructions, or another text for the reference
#define PAIR(text, reference) __asm__(".text\n 76: " reference "\n ret\n" ENTRY(text, text, "", ""));
#define SIZES(name, b, w, l, q) FORM(name "b", b) FORM(name "w", w) FORM(name "l", l) FORM(name "q", q)
#define LOADS(name) SIZES(name, ",%al", ",%ax", ",%eax", ",%rax") SIZES(name, ",%dl", ",%r10w", ",%r8d", ",%r15") HIGH(name "b", ",%ah") FORM(name "w", ",%di") FORM(name "l", ",%r12d") FORM(name "q", ",%rdi") FORM(name "b", ",%r11b") FORM(name "b", ",%dil")
#define STORE(name) FORM(name "b %al,", "") HIGH(name "b %dh,", "") FORM(name "b %r11b,", "") FORM(name "w %dx,", "") FORM(name "w %r14w,", "") FORM(name "l %esi,", "") FORM(name "l %r8d,", "") FORM(name "q %rdx,", "") FORM(name "q %r15,", "") FORM(name "q %rdi,", "")
#define CONSTANTS(name) FORM(name "b $0x5a,", "") FORM(name "w $0x1234,", "") FORM(name "l $0x12345678,", "") FORM(name "q $-0x12345678,", "")
#define SHORTS(name) FORM(name "w $-3,", "") FORM(name "l $5,", "") FORM(name "q $-7,", "")
#define ONE(name) SIZES(name, "", "", "", "")
#define SSE(name) FORM(name, ",%xmm0") FORM(name, ",%xmm9")
#define LOCKED(name) FORM("lock " name "b %dl,", "") FORM("lock " name "w %dx,", "") FORM("lock " name "l %edx,", "") FORM("lock " name "q %r14,", "")

__asm__(".pushsection .data.forms,\"aw\"\n .balign 8\n .globl forms\n forms:\n .popsection");
LOADS("mov") STORE("mov") CONSTANTS("mov")
FORM("movzbw", ",%dx") FORM("movzbl", ",%eax") FORM("movzbl", ",%edi") FORM("movzbl", ",%r9d") FORM("movzbq", ",%rdx") FORM("movzwl", ",%ecx") FORM("movzwq", ",%r13")
FORM("movsbw", ",%dx") FORM("movsbl", ",%eax") FORM("movsbl", ",%edi") FORM("movsbq", ",%rdx") FORM("movswl", ",%ecx") FORM("movswq", ",%r13") FORM("movslq", ",%rax") FORM("movslq", ",%r12")
LOADS("add") STORE("add") CONSTANTS("add") SHORTS("add") LOADS("sub") STORE("sub") CONSTANTS("sub") SHORTS("sub") LOADS("and") STORE("and") CONSTANTS("and") SHORTS("and")
LOADS("or") STORE("or") CONSTANTS("or") SHORTS("or") LOADS("xor") STORE("xor") CONSTANTS("xor") SHORTS("xor") LOADS("adc") STORE("adc") CONSTANTS("adc") SHORTS("adc")
LOADS("sbb") STORE("sbb") CONSTANTS("sbb") SHORTS("sbb") LOADS("cmp") STORE("cmp") CONSTANTS("cmp") SHORTS("cmp") STORE("test") CONSTANTS("test")
ONE("inc") ONE("dec") ONE("neg") ONE("not") ONE("mul") ONE("imul") STORE("xchg") STORE("xadd") STORE("cmpxchg") LOCKED("add") LOCKED("xadd") LOCKED("cmpxchg") LOCKED("or") LOCKED("and")
FORM("lock incl", "") FORM("lock decq", "") FORM("cmpxchg8b", "") FORM("cmpxchg16b", "") FORM("lock cmpxchg16b", "")
FORM("imulw", ",%dx") FORM("imull", ",%eax") FORM("imulq", ",%rdi") FORM("imulw $300,", ",%dx") FORM("imull $300,", ",%eax") FORM("imulq $300,", ",%rdi") FORM("imull $3,", ",%eax") FORM("imulq $3,", ",%r12")
#define SHIFT(name) ONE(name) FORM(name "b %cl,", "") FORM(name "w $3,", "") FORM(name "l $3,", "") FORM(name "l %cl,", "") FORM(name "q $5,", "") FORM(name "q %cl,", "")
SHIFT("shl") SHIFT("shr") SHIFT("sar") SHIFT("rol") SHIFT("ror") SHIFT("rcl") SHIFT("rcr")
FORM("shldl $3,%edx,", "") FORM("shldq %cl,%rdx,", "") FORM("shrdl $3,%edx,", "") FORM("shrdq %cl,%r14,", "")
FORM("btw $3,", "") FORM("btl $3,", "") FORM("btsq $33,", "") FORM("btrl $3,", "") FORM("btcl $3,", "") FORM("btl %ecx,", "") FORM("btsl %r9d,", "") FORM("lock btsq $3,", "")
FORM("bsfl", ",%edx") FORM("bsrq", ",%rdx") FORM("bswapl %edx; movl", ",%edx")
#define CONDITIONS(a) FORM("set" a, "") FORM("cmov" a "w", ",%dx") FORM("cmov" a "l", ",%eax") FORM("cmov" a "q", ",%rdi")
CONDITIONS("o") CONDITIONS("no") CONDITIONS("b") CONDITIONS("ae") CONDITIONS("e") CONDITIONS("ne") CONDITIONS("be") CONDITIONS("a")
CONDITIONS("s") CONDITIONS("ns") CONDITIONS("p") CONDITIONS("np") CONDITIONS("l") CONDITIONS("ge") CONDITIONS("le") CONDITIONS("g")
FORM("pushq", "; popq %rdx") FORM("pushq", "; popq %rdi") FORM("pushw", "; popw %dx") FORM("pushq %rdx; popq", "") FORM("pushw %dx; popw", "")
PAIR("movabs 0x40,%al", "movb room(%rip),%al") PAIR("movabs 0x40,%ax", "movw room(%rip),%ax") PAIR("movabs 0x40,%eax", "movl room(%rip),%eax") PAIR("movabs 0x40,%rax", "movq room(%rip),%rax")
PAIR("movabs %al,0x40", "movb %al,room(%rip)") PAIR("movabs %ax,0x40", "movw %ax,room(%rip)") PAIR("movabs %eax,0x40", "movl %eax,room(%rip)") PAIR("movabs %rax,0x40", "movq %rax,room(%rip)")
PAIR("movl (%rdi),%edi; movl 8(%rdi),%edx; addl %edx,16(%rax)", "movl room(%rip),%edi; movl room(%rip),%edx; addl %edx,room(%rip)")
// SSE
SSE("movss") SSE("movsd") SSE("movaps") SSE("movapd") SSE("movups") SSE("movupd") SSE("movdqa") SSE("movdqu") SSE("movd") SSE("movq") SSE("movhps") SSE("movlps") SSE("movhpd") SSE("movlpd") SSE("lddqu") SSE("movddup")
FORM("movss %xmm1,", "") FORM("movsd %xmm9,", "") FORM("movaps %xmm1,", "") FORM("movapd %xmm1,", "") FORM("movups %xmm1,", "") FORM("movupd %xmm1,", "") FORM("movdqa %xmm1,", "") FORM("movdqu %xmm12,", "")
FORM("movd %xmm1,", "") FORM("movq %xmm1,", "") FORM("movhps %xmm1,", "") FORM("movlps %xmm1,", "") FORM("movntps %xmm1,", "") FORM("movntdq %xmm1,", "") FORM("movntil %edx,", "") FORM("movntiq %rdx,", "")
SSE("addss") SSE("addsd") SSE("addps") SSE("addpd") SSE("subss") SSE("subsd") SSE("subps") SSE("mulss") SSE("mulsd") SSE("mulps") SSE("divss") SSE("divsd") SSE("divps") SSE("sqrtss") SSE("sqrtsd") SSE("sqrtps")
SSE("minss") SSE("maxss") SSE("minps") SSE("maxps") SSE("minsd") SSE("maxsd") SSE("rcpss") SSE("rsqrtss") SSE("rcpps") SSE("andps") SSE("andpd") SSE("andnps") SSE("orps") SSE("xorps") SSE("pand") SSE("pandn") SSE("por") SSE("pxor")
SSE("ucomiss") SSE("ucomisd") SSE("comiss") SSE("comisd") SSE("cmpltss") SSE("cmpeqps") SSE("cmpneqsd") SSE("cmpleps")
SSE("cvtss2sd") SSE("cvtsd2ss") SSE("cvtdq2ps") SSE("cvtdq2pd") SSE("cvtps2pd") SSE("cvttps2dq") SSE("cvtps2dq") SSE("cvtsi2ssl") SSE("cvtsi2sdl") SSE("cvtsi2ssq") SSE("cvtsi2sdq")
FORM("cvttss2si", ",%eax") FORM("cvttss2si", ",%rdi") FORM("cvttsd2si", ",%edx") FORM("cvtss2si", ",%eax") FORM("cvtsd2si", ",%rdx")
SSE("unpcklps") SSE("unpckhps") SSE("unpcklpd") SSE("shufps $0x1b,") SSE("shufpd $1,") SSE("pshufd $0x1b,") SSE("pshuflw $0x1b,") SSE("pshufhw $0x1b,") SSE("pinsrw $3,")
SSE("paddb") SSE("paddw") SSE("paddd") SSE("paddq") SSE("psubb") SSE("psubd") SSE("pmuludq") SSE("pmullw") SSE("pmulhw") SSE("pmaddwd") SSE("pcmpeqb") SSE("pcmpeqd") SSE("pcmpgtb") SSE("pcmpgtd") SSE("pminub") SSE("pmaxsw") SSE("psadbw")
SSE("punpcklbw") SSE("punpcklwd") SSE("punpckldq") SSE("punpcklqdq") SSE("punpckhbw") SSE("packssdw") SSE("packuswb") SSE("pslld") SSE("psrlq") SSE("psraw")
SSE("pshufb") SSE("pabsd") SSE("phaddd") SSE("palignr $3,") SSE("pmulld") SSE("pminsd") SSE("pblendw $3,") SSE("blendps $3,") SSE("roundss $3,") SSE("insertps $0x10,") SSE("pinsrd $1,") SSE("pinsrb $1,") SSE("pmovzxbw") SSE("pmovsxdq") SSE("ptest") SSE("pcmpestri $3,") SSE("dpps $3,")
FORM("pextrd $1,%xmm1,", "") FORM("pextrb $1,%xmm1,", "") FORM("extractps $1,%xmm1,", "") FORM("crc32l", ",%edx") FORM("popcntl", ",%edx") FORM("lzcntq", ",%rdx") FORM("tzcntl", ",%edx") FORM("movbel", ",%edx") FORM("movbeq %rdx,", "")
FORM("andnl", ",%edx,%eax") FORM("shlxl %ecx,", ",%edx") FORM("mulxq", ",%rdx,%rax") FORM("rorxl $3,", ",%edx") FORM("bzhil %ecx,", ",%edx") FORM("blsrl", ",%edx")
// the old floating point unit (long double)
#define OLD(a) FORM(a, "; fstpl -32(%rsp); movq -32(%rsp),%rdx")
OLD("flds") OLD("fldl") OLD("fldt") OLD("filds") OLD("fildl") OLD("fildll") OLD("fld1; fadds") OLD("fld1; faddl") OLD("fld1; fmuls") OLD("fld1; fsubrl") OLD("fld1; fidivrl") OLD("fld1; ficoml")
FORM("fld1; fstps", "") FORM("fld1; fstpl", "") FORM("fld1; fstpt", "") FORM("fld1; fistpl", "") FORM("fld1; fistpll", "") FORM("fnstcw", "") FORM("stmxcsr", "") FORM("fld1; fisttpl", "") FORM("fnstsw", "")
// AVX, as the C library has it
#define AVX(name) FORM(name, ",%ymm0") FORM(name, ",%ymm9") FORM(name, ",%xmm3")
#define AVX3(name) FORM(name, ",%ymm1,%ymm0") FORM(name, ",%ymm9,%ymm12") FORM(name, ",%xmm3,%xmm3")
AVX("vmovdqu") AVX("vmovdqa") AVX("vmovups") AVX("vmovaps") AVX("vpbroadcastb") AVX("vpbroadcastd") AVX("vbroadcastss") AVX("vptest") AVX("vpshufd $3,") AVX("vlddqu") AVX("vsqrtps")
AVX3("vpcmpeqb") AVX3("vpcmpeqd") AVX3("vpminub") AVX3("vpor") AVX3("vpand") AVX3("vpxor") AVX3("vpsubb") AVX3("vpcmpgtb") AVX3("vaddps") AVX3("vmulps") AVX3("vpshufb") AVX3("vpalignr $3,") AVX3("vcmpltps") FORM("vblendvps %ymm2,", ",%ymm1,%ymm0")
FORM("vmovdqu %ymm1,", "") FORM("vmovdqa %ymm1,", "") FORM("vmovups %ymm9,", "") FORM("vmovdqu %xmm1,", "") FORM("vmovntdq %ymm1,", "") FORM("vmovd", ",%xmm2") FORM("vmovq", ",%xmm2") FORM("vmovq %xmm2,", "") FORM("vmovd %xmm2,", "")
FORM("vmovss", ",%xmm2") FORM("vmovsd %xmm2,", "") FORM("vaddss", ",%xmm1,%xmm2") FORM("vbroadcasti128", ",%ymm2") FORM("vinserti128 $1,", ",%ymm1,%ymm2") FORM("vextracti128 $1,%ymm1,", "") FORM("vpmaskmovd", ",%ymm1,%ymm2") FORM("vmaskmovps %ymm1,%ymm2,", "")
FORM("vfmadd231ps", ",%ymm1,%ymm2") FORM("vpinsrd $1,", ",%xmm1,%xmm2") FORM("vpextrd $1,%xmm1,", "") FORM("vcvtph2ps", ",%xmm2")
__asm__(".pushsection .data.forms,\"aw\"\n .globl formsEnd\n formsEnd:\n .popsection");

struct State {
    uint64_t r[16];                             // in the processor's order; [4] is the distance of rsp from where it was
    uint64_t flags;
    alignas(32) uint8_t v[16][32];
};
extern "C" void with(void (*code)(), const State *before, State *after);
__asm__(R"(
    .text
with:
    push %rbx; push %rbp; push %r12; push %r13; push %r14; push %r15
    sub $40, %rsp
    mov %rdx, 8(%rsp)
    mov %rdi, (%rsp)
    .irp n,0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15
    vmovdqu 160+32*\n(%rsi), %ymm\n
    .endr
    mov 8(%rsi), %rcx; mov 16(%rsi), %rdx; mov 24(%rsi), %rbx; mov 40(%rsi), %rbp; mov 56(%rsi), %rdi
    mov 64(%rsi), %r8; mov 72(%rsi), %r9; mov 80(%rsi), %r10; mov 88(%rsi), %r11; mov 96(%rsi), %r12; mov 104(%rsi), %r13; mov 112(%rsi), %r14; mov 120(%rsi), %r15
    fninit
    push 128(%rsi)
    mov (%rsi), %rax
    mov 48(%rsi), %rsi
    popf
    call *(%rsp)
    mov %rax, 16(%rsp)                          # no flags
    mov 8(%rsp), %rax
    mov %rcx, 8(%rax); mov %rdx, 16(%rax); mov %rbx, 24(%rax); mov %rbp, 40(%rax); mov %rsi, 48(%rax); mov %rdi, 56(%rax)
    mov %r8, 64(%rax); mov %r9, 72(%rax); mov %r10, 80(%rax); mov %r11, 88(%rax); mov %r12, 96(%rax); mov %r13, 104(%rax); mov %r14, 112(%rax); mov %r15, 120(%rax)
    pushf
    pop 128(%rax)
    mov 16(%rsp), %rcx
    mov %rcx, (%rax)
    cld
    .irp n,0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15
    vmovdqu %ymm\n, 160+32*\n(%rax)
    .endr
    vzeroupper
    fninit
    add $40, %rsp
    pop %r15; pop %r14; pop %r13; pop %r12; pop %rbp; pop %rbx
    ret
)");
static_assert(offsetof(State, flags) == 128 && offsetof(State, v) == 160);

static int wrong, tried;
#define CHECK(what, ...) do { __atomic_add_fetch(&tried, 1, 5); if (!(what)) { if (__atomic_add_fetch(&wrong, 1, 5) < 40) printf("wrong, line %d: %s ", __LINE__, #what), printf(__VA_ARGS__), puts(""); } } while (0)

static void table(int rounds)
{
    // on one processor: a calculation leaves some flags undefined, and two kinds of cores in one machine do not agree on them
    cpu_set_t one;
    CPU_ZERO(&one);
    CPU_SET(sched_getcpu(), &one);
    sched_setaffinity(0, sizeof one, &one);
    std::mt19937_64 any(7);
    const char *names[16] = {"rax", "rcx", "rdx", "rbx", "rsp", "rbp", "rsi", "rdi", "r8", "r9", "r10", "r11", "r12", "r13", "r14", "r15"};
    int count = 0;
    for (const Form *f = forms; f < formsEnd; f++) {
        count++;
        for (int k = 0; k < rounds; k++) {
            State in {}, here {}, there {};
            for (auto &r : in.r)
                r = any();
            for (int r : {0, 3, 5, 7, 12, 13})
                in.r[r] = k ? 16 * (any() % 256) : 0;       // a multiple of 16: some of the SSE forms want it
            in.r[3] += 16;                                  // for -16(%rbx...)
            for (int r : {1, 9})
                in.r[r] = k ? any() % 8 * 4 : 0;
            in.r[4] = 0;
            in.flags = 0x202 | (any() & 0x8D5);
            for (auto &v : in.v)
                for (int i = 0; i < 8; i++) {
                    const float x = float(int(any() % 20001) - 10000) / 16;
                    memcpy(v + 4 * i, &x, 4);
                }
            memset(room, 0, sizeof room);
            with(f->reference, &in, &here);
            with(f->code, &in, &there);
            const bool same = !memcmp(&here, &there, sizeof here);
            CHECK(same, "%s", f->text);
            if (!same && wrong < 40) {
                for (int i = 0; i < 16; i++)
                    if (here.r[i] != there.r[i])
                        printf("    %s was %lx, should be %lx, is %lx\n", names[i], in.r[i], here.r[i], there.r[i]);
                if (here.flags != there.flags)
                    printf("    flags should be %lx, are %lx\n", here.flags, there.flags);
                if (memcmp(here.v, there.v, sizeof here.v))
                    printf("    a vector register\n");
            }
            uint64_t left = 0;                              // what was written is lost
            for (uint64_t at = 0; at < 64; at += 8) {
                uint64_t x;
                __asm__ volatile("mov (%1), %0" : "=r"(x) : "r"(at));
                left |= x;
            }
            CHECK(!left, "%s left something at 0", f->text);
        }
    }
    printf("table: %d forms, %d rounds\n", count, rounds);
}

// ---------------------------------------------------------------- rep movs and its like
template <class T> static T hidden(T x) { __asm__ volatile("" : "+r"(x)); return x; }

static void strings()
{
    alignas(16) static uint8_t memory[0x30000];
    auto fill = [&] { for (size_t i = 0; i < sizeof memory; i++) memory[i] = uint8_t(i * 7 + 1) | 1; };
    auto zeros = [&](size_t from, size_t to) {  // exactly these
        for (size_t i = 0; i < sizeof memory; i++)
            if ((memory[i] == 0) != (i >= from && i < to))
                return false;
        return true;
    };
#define STRING(text, count, from, to, a) \
    uint64_t c = count, s = uint64_t(from), d = uint64_t(to), x = a, flags; \
    __asm__ volatile("stc\n " text "\n pushfq\n pop %4\n cld" : "+c"(c), "+S"(s), "+D"(d), "+a"(x), "=&r"(flags) : : "memory", "cc"); \
    CHECK((flags & 1) == 1, "%s: flags", text)
#define MOVE(text, size) \
    for (uint64_t n : {0, 1, 2, 7, 100, 4096, 0x10000 / size}) for (uint64_t start : {0, size, 64}) { \
        if (start + n * size > 0x10000) continue; \
        { fill(); STRING("rep " text, n, start, memory + 0x1000, 0x1122334455667788); \
          CHECK(!c && s == start + n * size && d == uint64_t(memory + 0x1000 + n * size) && x == 0x1122334455667788 && zeros(0x1000, 0x1000 + n * size), text " from 0, %lu", n); } \
        { fill(); STRING("rep " text, n, memory + 0x1000, start, 0x1122334455667788); \
          CHECK(!c && d == start + n * size && s == uint64_t(memory + 0x1000 + n * size) && x == 0x1122334455667788 && zeros(0, 0), text " to 0, %lu", n); } \
        { STRING("rep " text, n, start, 0, 5); CHECK(!c && s == start + n * size && d == n * size && x == 5, text " from 0 to 0, %lu", n); } \
    } \
    { fill(); STRING(text, 77, 16, memory + 0x1000, 5); CHECK(c == 77 && s == 16 + size && d == uint64_t(memory + 0x1000 + size) && x == 5 && zeros(0x1000, 0x1000 + size), text); } \
    { fill(); STRING(text, 77, memory + 0x1000, 16, 5); CHECK(c == 77 && d == 16 + size && s == uint64_t(memory + 0x1000 + size) && x == 5 && zeros(0, 0), text); } \
    { fill(); STRING("std; rep " text, 10, 9 * size, memory + 0x1000, 5); CHECK(!c && s == uint64_t(-size) && d == uint64_t(memory + 0x1000 - 10 * size) && x == 5 && zeros(0x1000 - 9 * size, 0x1000 + size), text " down"); } \
    { fill(); STRING("std; rep " text, 10, memory + 0x1000, 9 * size, 5); CHECK(!c && d == uint64_t(-size) && s == uint64_t(memory + 0x1000 - 10 * size) && x == 5 && zeros(0, 0), text " down"); }
    MOVE("movsb", 1) MOVE("movsw", 2) MOVE("movsl", 4) MOVE("movsq", 8)
#define FILL(text, size) \
    { STRING("rep " text, 0x1C00, 3, 16, 5); CHECK(!c && s == 3 && d == 16 + 0x1C00 * size && x == 5, text); } { STRING(text, 9, 3, 16, 5); CHECK(c == 9 && s == 3 && d == 16 + size && x == 5, text); }
    FILL("stosb", 1) FILL("stosw", 2) FILL("stosl", 4) FILL("stosq", 8)
    { STRING("lodsb", 9, 16, 3, 0x1122334455667788); CHECK(c == 9 && s == 17 && x == 0x1122334455667700, "lodsb"); }
    { STRING("lodsw", 9, 16, 3, 0x1122334455667788); CHECK(s == 18 && x == 0x1122334455660000, "lodsw"); }
    { STRING("lodsl", 9, 16, 3, 0x1122334455667788); CHECK(s == 20 && x == 0, "lodsl"); }
    { STRING("lodsq", 9, 16, 3, 0x1122334455667788); CHECK(s == 24 && x == 0, "lodsq"); }
    puts("rep movs, stos, lods: done");
}

// ---------------------------------------------------------------- the C library, and what this compiler makes of plain code
struct Thing {
    virtual ~Thing() {}
    char c; short s; int i; long l; float f; double d; void *p; Thing *next;
    struct { float v[16]; } matrix;
    unsigned bits : 5, more : 11;
    char name[300];
};
__attribute__((noinline)) static float reads(const Thing *t, int i) { return t->c + t->s * 2 + t->i / 3 + t->l + t->f + float(t->d) + t->matrix.v[i] + float(t->bits) + (t->next ? 5 : 0) + (t->name[i] == 'x') + float((unsigned char)t->name[2]); }
__attribute__((noinline)) static void writes(Thing *t, int i) { t->c = 1, t->s += 2, t->i++, t->l |= 8, t->f *= 2, t->d = 3, t->bits = 7, t->more++, t->matrix.v[i] = 1, t->next = t, t->name[i] ^= 1; }
__attribute__((noinline)) static void copies(Thing *a, const Thing *b) { a->matrix = b->matrix; memcpy(a->name, b->name, sizeof a->name); }

static void library()
{
    std::vector<char> v(0x12000, 'x'), x(0x12000, 'x');
    const char *null = hidden((const char *)nullptr);
    void *(*copy)(void *, const void *, size_t) = hidden(&memcpy), *(*move)(void *, const void *, size_t) = hidden(&memmove), *(*set)(void *, int, size_t) = hidden(&memset);
    size_t (*length)(const char *) = hidden(&strlen);
    int (*compare)(const char *, const char *) = hidden(&strcmp), (*compareN)(const void *, const void *, size_t) = hidden(&memcmp), (*some)(const char *, const char *, size_t) = hidden(&strncmp);
    for (size_t n = 0; n <= 0xFF00; n += n < 300 ? 1 : n / 9)
        for (size_t at : {0, 1, 24}) {
            std::fill(v.begin(), v.end(), 'x');
            (at ? copy : move)(v.data() + at, null + at, n);
            bool right = true;
            for (size_t i = 0; i < v.size(); i++)
                right &= v[i] == (i >= at && i < at + n ? 0 : 'x');
            CHECK(right, "a copy of %zu from %zu", n, at);
            std::fill(v.begin(), v.end(), 'x');
            (at ? copy : move)((void *)(null + at), v.data() + at, n);
            set((void *)(null + at), 5, n);
            CHECK(v == x, "a copy of %zu to %zu", n, at);
            CHECK(compareN(null + at, v.data(), n) == 0 ? !n : compareN(null + at, v.data(), n) < 0, "memcmp %zu", n);
        }
    for (size_t at : {0, 1, 15, 31, 33, 4095}) {
        char word[40] = "word", nothing[40] = "";
        CHECK(length(null + at) == 0 && compare(null + at, word) < 0 && compare(word, null + at) > 0 && compare(nothing, null + at) == 0 && some(null + at, word, 3) < 0, "texts at %zu", at);
        CHECK(hidden(&strnlen)(null + at, 9) == 0 && hidden((const char *(*)(const char *, int))strchr)(null + at, 'x') == nullptr && hidden((const char *(*)(const char *, int))strrchr)(null + at, 'x') == nullptr, "texts at %zu", at);
        CHECK(!*hidden(&strcpy)(word, null + at) && !word[0] && word[1] == 'o' && !*hidden(&strncpy)(word, null + at, 9) && !word[8], "strcpy at %zu", at);
        hidden(&strcpy)((char *)null + at, "lost");
        CHECK(!*hidden(&strcat)(word, null + at) && atoi(null + at) == 0 && !hidden((const char *(*)(const char *, const char *))strstr)(null + at, "x"), "strcat at %zu", at);
    }
    Thing *t = hidden((Thing *)nullptr);
    for (int i = 0; i < 9; i++) {
        CHECK(reads(t, i) == 0, "reads");
        writes(t, i);
        CHECK(reads(t, i) == 0, "reads after writes");
    }
    Thing *real = new Thing;
    memset(real->name, 'x', sizeof real->name);
    real->matrix.v[3] = 5;
    copies(t, real);
    CHECK(real->matrix.v[3] == 5 && real->name[299] == 'x', "copies to 0");
    copies(real, t);
    CHECK(real->matrix.v[3] == 0 && real->name[299] == 0 && real->name[0] == 0, "copies from 0");
    delete real;
    puts("C library and plain code: done");
}

// ---------------------------------------------------------------- many of them
static void used(int &maps, long &kilobytes)
{
    FILE *f = fopen("/proc/self/maps", "r");
    maps = 0;
    for (int c; (c = getc(f)) != EOF;)
        maps += c == '\n';
    fclose(f);
    f = fopen("/proc/self/statm", "r");
    long all = 0;
    kilobytes = 0;
    if (fscanf(f, "%ld %ld", &all, &kilobytes) != 2)
        kilobytes = 0;
    kilobytes *= 4;
    fclose(f);
}

static double now()
{
    timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return double(t.tv_sec) + double(t.tv_nsec) / 1e9;
}

static void many(uint64_t seed, int n)
{
    PS2Numbers numbers;
    const unsigned control = _mm_getcsr() & ~0x3Fu;
    uint64_t bad = 0;
    errno = int(seed);
    for (int i = 0; i < n; i++) {
        uint64_t a = seed + i, b = i % 4096 & ~7, c = a;
        __asm__ volatile("add %1, (%2)\n mov (%2), %0\n" : "=&r"(c) : "r"(a), "r"(b) : "cc");      // both threads write here and must find nothing
        bad |= c;
        __asm__ volatile("lock xadd %0, 8(%1)" : "+r"(a) : "r"(b) : "cc");
        bad |= a;
    }
    CHECK(!bad, "thread %lu", seed);
    CHECK((_mm_getcsr() & ~0x3Fu) == control && errno == int(seed), "mxcsr and errno");
}

static volatile int alarms;

static void speed()
{
    int maps[2];
    long memory[2];
    many(1, 1000);
    used(maps[0], memory[0]);
    double t = now();
    signal(SIGALRM, [](int) { alarms = alarms + 1; });             // other signals meanwhile
    const itimerval often{{0, 200}, {0, 200}}, never{};
    setitimer(ITIMER_REAL, &often, nullptr);
    many(1, 333334);
    setitimer(ITIMER_REAL, &never, nullptr);
    CHECK(alarms > 100, "%d alarms", alarms);
    t = now() - t;
    used(maps[1], memory[1]);
    printf("a million in %.2f s; maps %d -> %d, memory %ld -> %ld KB\n", t, maps[0], maps[1], memory[0], memory[1]);
    CHECK(maps[0] == maps[1] && memory[1] - memory[0] < 256, "something is left behind");
    t = now();
    std::thread a(many, 1000, 300000), b(many, 2000, 300000);
    std::thread c(table, 2);
    a.join(), b.join(), c.join();
    printf("two threads with 900000 each and the table in a third: %.2f s\n", now() - t);
    std::thread(many, 5, 10).join();
    used(maps[0], memory[0]);
    for (int i = 0; i < 3000; i++)              // more threads than places, one after the other
        std::thread(many, 5, 10).join();
    used(maps[1], memory[1]);
    printf("3000 short threads: maps %d -> %d, memory %ld -> %ld KB\n", maps[0], maps[1], memory[0], memory[1]);
    CHECK(maps[1] - maps[0] < 4 && memory[1] - memory[0] < 1024, "threads leave something behind");
}

static void numbers()
{
    for (unsigned before : {0x1F80u, 0x1FBFu, 0x0000u, 0x3F80u, 0xFFC0u, 0x1F00u}) {
        _mm_setcsr(before);
        unsigned inside;
        volatile float one = 1, three = 3, tiny = 1e-38f, minus = -1, zero = 0, r[5];
        volatile double ten = 10, third;
        {
            PS2Numbers n;
            inside = _mm_getcsr();
            r[0] = one / three * 2; r[1] = minus / three; r[2] = tiny / three; r[3] = one / zero; r[4] = tiny / three * 1e10f;
            third = 1 / ten;
        }
        const unsigned after = _mm_getcsr();
        _mm_setcsr(0x1F80);
        CHECK(after == before, "%x came back as %x", before, after);
        CHECK((inside & ~0x3Fu) == 0xFFC0, "inside: %x", inside);
        CHECK(r[0] == 0x1.555554p-1f && r[1] == -0x1.555554p-2f && r[2] == 0 && std::isinf(r[3]) && r[4] == 0 && third == 0x1.9999999999999p-4, "%a %a %a %g %a", r[0], r[1], r[2], r[3], third);
    }
    puts("PS2Numbers: done");
}

// ---------------------------------------------------------------- what has to stay a crash, each in a program of its own
namespace crash {
#define PART extern "C" __attribute__((noinline))
PART void crashWild() { *hidden((volatile int *)0x123456789000) = 1; __asm__(""); }
PART void crashCrooked() { *hidden((volatile int *)0xABCD000000000000) = 1; __asm__(""); }         // no address at all: the system says 0
PART void crashMinus() { *hidden((volatile int *)-8l) = 1; __asm__(""); }
PART void crashBehind() { *hidden((volatile int *)0x10000) = 1; __asm__(""); }
PART void crashCall() { hidden((void (*)())nullptr)(); __asm__(""); }
PART void crashVirtual() { __asm__ volatile("xor %%eax, %%eax\n call *16(%%rax)" : : : "rax"); }
PART void crashDivide() { int a = 5; __asm__ volatile("cltd\n idivl (%1)" : "+a"(a) : "r"(0l) : "rdx"); }
PART void crashCopy() { uint64_t c = 9, s = 0, d = 0x123456789000; __asm__ volatile("rep movsb" : "+c"(c), "+S"(s), "+D"(d) : : "memory"); }
PART void crashCopyFrom() { uint64_t c = 9, s = 0x123456789000, d = 0; __asm__ volatile("rep movsq" : "+c"(c), "+S"(s), "+D"(d) : : "memory"); }
PART void crashStack() { __asm__ volatile("mov %%rsp, %%rdx\n xor %%esp, %%esp\n push (%%rsp)\n mov %%rdx, %%rsp" : : : "rdx"); }
PART int crashDeep(int n) { volatile char a[500]; a[0] = char(n); return n < 0 ? 0 : crashDeep(n + 1) + a[0]; }
PART void crashAbort() { abort(); }
PART void crashTrap() { __builtin_trap(); }
PART void crashThread() { std::thread([] { PS2Numbers n; crashDeep(1); }).join(); }
PART void crashAfter() { for (int i = 0; i < 9; i++) CHECK(*hidden((volatile int *)8) == 0, "first"); crashWild(); __asm__(""); }
}

static void crashes()
{
    using namespace crash;
    struct { const char *name; void (*run)(); int signal; const char *also; } all[] = {
        {"crashWild", crashWild, SIGSEGV, "0x123456789000"}, {"crashCrooked", crashCrooked, SIGSEGV, ""}, {"crashMinus", crashMinus, SIGSEGV, ""}, {"crashBehind", crashBehind, SIGSEGV, "address 0x10000\n"},
        {"crashCall", crashCall, SIGSEGV, "(nil)\n"}, {"crashVirtual", crashVirtual, SIGSEGV, ""}, {"crashDivide", crashDivide, SIGFPE, ""}, {"crashCopy", crashCopy, SIGSEGV, "0x123456789000"},
        {"crashCopyFrom", crashCopyFrom, SIGSEGV, "0x123456789000"}, {"crashStack", crashStack, SIGSEGV, ""}, {"crashDeep", [] { crashDeep(1); }, SIGSEGV, ""}, {"crashAbort", crashAbort, SIGABRT, ""},
        {"crashTrap", crashTrap, SIGILL, ""}, {"crashDeep", crashThread, SIGSEGV, ""}, {"crashAfter", crashAfter, SIGSEGV, "through a null pointer (address 0x8):\n"}};
    for (auto &c : all) {
        int ends[2];
        fflush(stdout);
        if (pipe(ends))
            exit(1);
        const pid_t child = fork();
        if (!child) {
            dup2(ends[1], 2);
            close(ends[0]);
            c.run();
            _exit(0);
        }
        close(ends[1]);
        std::string text;
        char b[4096];
        for (ssize_t n; (n = read(ends[0], b, sizeof b)) > 0;)
            text.append(b, size_t(n));
        close(ends[0]);
        int status;
        waitpid(child, &status, 0);
        const size_t at = text.find("crashed: signal " + std::to_string(c.signal));
        // the name of the function in the first lines behind it, and main further down where there is a way to it
        size_t second = at;
        for (int i = 0; i < 4 && second != std::string::npos; i++)
            second = text.find('\n', second + 1);
        if (!strcmp(c.name, "crashAfter"))
            CHECK(text.find("through") == text.rfind("through") && text.find("crashAfter") < at, "told once: %s", text.c_str());
        const bool deep = !strcmp(c.name, "crashDeep") || !strcmp(c.name, "crashStack");
        CHECK(WIFEXITED(status) && WEXITSTATUS(status) == 128 + c.signal && at != std::string::npos && text.find(c.name, at) < (strcmp(c.name, "crashAbort") ? second : text.size()) && text.find(c.also) != std::string::npos
              && (deep || text.find(" main + ", at) != std::string::npos), "%s, status %x:\n%s", c.name, status, text.c_str());
        if (getenv("SHOW"))
            printf("--- %s\n%s", c.name, text.substr(0, 1200).c_str());
    }
    puts("crashes: done");
}

// ---------------------------------------------------------------- "objdump -dw" on the input: does the decoder find the same lengths?
static int lengths()
{
    char line[1000];
    long all = 0, memory = 0, refused = 0, bad = 0;
    std::string kinds;
    while (fgets(line, sizeof line, stdin)) {
        char *t = strchr(line, '\t'), *u = t ? strchr(t + 1, '\t') : nullptr;
        if (!u)
            continue;
        uint8_t b[40] {};
        int n = 0;
        for (char *c = t + 1; c < u && n < 20;) {
            char *end;
            const long v = strtol(c, &end, 16);
            if (end == c || end > u)
                break;
            b[n++] = uint8_t(v), c = end;
        }
        all++;
        char *comment = strchr(u, '#');
        if (comment)
            *comment = 0;
        const bool operand = strchr(u, '(') && !strstr(u, "%st(") && !strstr(u, "(bad)") && !strstr(u, "nop") && !strstr(u, "lea ") && !strstr(u, "%fs:") && !strstr(u, "%gs:");
        Instruction i;
        const bool known = decode(b, i);
        if (operand && !i.string) {
            memory++;
            if (!known) {
                refused++;
                char name[40] {};
                sscanf(u, "%39s", name);
                if (kinds.find(std::string(" ") + name + " ") == std::string::npos && kinds.size() < 3000)
                    kinds += std::string(" ") + name + " ";
            }
        }
        if (known && i.length != n && !strstr(u, "(bad)") && bad++ < 20)
            printf("%d, not %d: %s", i.length, n, line);
    }
    printf("%ld instructions, %ld with an operand in memory, %ld of another length, %ld left out:%s\n", all, memory, bad, refused, kinds.c_str());
    return bad != 0;
}

int main(int n, char **arguments)
{
    if (n > 1 && !strcmp(arguments[1], "lengths"))
        return lengths();
    const int rounds = n > 1 ? atoi(arguments[1]) : 20;
    setvbuf(stdout, nullptr, _IOLBF, 0);
    if (!getenv("SHOW") && !freopen("/dev/null", "w", stderr))
        return 1;
    if (!__builtin_cpu_supports("avx2"))
        return puts("this test needs a processor with AVX2"), 1;
    crashes();                                  // first: only 64 places are told
    const char *own = (const char *)&wrong;
    CHECK(own > gameMemory && own - gameMemory < 1l << 32 && !memcmp(gameMemory, "\177ELF", 4), "gameMemory");
    std::thread(table, rounds).join();
    strings();
    library();
    numbers();
    speed();
    printf("%d checks, %d wrong\n", tried, wrong);
    return wrong != 0;
}
#else
int main() {}
#endif
