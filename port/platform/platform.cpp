// The base of the port: the game's memory, and the PS2's small library functions.
#include "platform.h"

#ifdef __ANDROID__
#include <dlfcn.h>
#include <unwind.h>
#else
#include <execinfo.h>
#endif
#include <signal.h>
#include <unistd.h>

#include <cctype>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>

#ifdef __ANDROID__
// Android has these from version 13 on
static int backtrace(void **frames, int most)
{
    struct List { void **at, **end; } list{frames, frames + most};
    _Unwind_Backtrace([](_Unwind_Context *c, void *p) {
        List &l = *(List *)p;
        if (l.at == l.end)
            return _URC_END_OF_STACK;
        *l.at++ = (void *)_Unwind_GetIP(c);
        return _URC_NO_REASON;
    }, &list);
    return int(list.at - frames);
}
static void backtrace_symbols_fd(void *const *frames, int n, int file)
{
    for (int i = 0; i < n; i++) {
        Dl_info d{};
        dladdr(frames[i], &d);                  // the library and the place in it, for llvm-addr2line; the names stay out of the app
        dprintf(file, "%-3d %s %#lx %s\n", i, d.dli_fname ? d.dli_fname : "?", (unsigned long)((char *)frames[i] - (char *)d.dli_fbase), d.dli_sname ? d.dli_sname : "");
    }
}
#endif

// The game's 4-byte pointers (FILE_POINTER in src/ptrint.h) count from here. Everything the game points to is part of the program: its variables, the data from
// the executable, its heap. So the start of the program serves: nothing points to the header there, and 0 means "no pointer". (Not a place before it: Apple's
// linker cannot write that down, and says nothing.)
#ifdef __APPLE__
#include <mach-o/ldsyms.h>
char *gameMemory = (char *)&_mh_execute_header;
#define PREFIX "_"
#else
extern "C" char __executable_start[];
char *gameMemory = __executable_start;
#define PREFIX ""
#endif

extern "C" void missingFunction(const char *name)
{
    fflush(stdout);
    fprintf(stderr, "the game called %s, which is not there yet\n", name);
    exit(70);
}

// The PS2 has memory at address 0, and nothing but zeros there. The original reads from it now and then, through a pointer that is 0 because something was not found, and goes on. Here such a
// read is an error; this finishes it as the PS2 does, with zeros, and says once where it was, so that the place can be put right. Writes there are lost.
#if defined(__aarch64__)
#ifdef __APPLE__
static uint64_t &programCounter(ucontext_t *c) { return c->uc_mcontext->__ss.__pc; }
static uint64_t &stackPointer(ucontext_t *c) { return c->uc_mcontext->__ss.__sp; }
static uint64_t &number(ucontext_t *c, uint32_t n) { auto &s = c->uc_mcontext->__ss; return n < 29 ? s.__x[n] : n == 29 ? s.__fp : s.__lr; }
static void *vectorAt(ucontext_t *c, uint32_t n) { return &c->uc_mcontext->__ns.__v[n]; }
#else
typedef __typeof__(((ucontext_t *)0)->uc_mcontext.pc) Register;
static Register &programCounter(ucontext_t *c) { return c->uc_mcontext.pc; }
static Register &stackPointer(ucontext_t *c) { return c->uc_mcontext.sp; }
static Register &number(ucontext_t *c, uint32_t n) { return c->uc_mcontext.regs[n]; }
static void *vectorAt(ucontext_t *c, uint32_t n)
{
    auto *h = (_aarch64_ctx *)c->uc_mcontext.__reserved;
    while (h->magic != FPSIMD_MAGIC)            // it is always there
        h = (_aarch64_ctx *)((char *)h + h->size);
    return &((fpsimd_context *)h)->vregs[n];
}
#endif
static bool readZero(siginfo_t *info, ucontext_t *context)
{
    if ((uintptr_t)info->si_addr >= 0x10000 || (programCounter(context) & 3))
        return false;
    auto &pc = programCounter(context);
    const uint32_t op = *(const uint32_t *)pc;
    auto whole = [&](uint32_t n, uint64_t v) {
        if (n < 31) number(context, n) = v;
    };
    auto base = [&](int64_t by) {
        const uint32_t n = op >> 5 & 31;
        (n < 31 ? number(context, n) : stackPointer(context)) += uint64_t(by);
    };
    auto vector = [&](uint32_t n) { memset(vectorAt(context, n), 0, 16); };
    const bool floats = op >> 26 & 1;
    if ((op >> 27 & 7) == 7) {                          // one register
        const uint32_t kind = op >> 22 & 3;
        if (kind) {
            if (floats) {
                if (kind & 1) vector(op & 31);
            } else
                whole(op & 31, 0);
        }
        if (!(op >> 24 & 1) && !(op >> 21 & 1) && (op >> 10 & 1))       // the address moves on
            base(int64_t(int32_t(op << 11) >> 23));
    } else if ((op >> 27 & 7) == 5) {                   // two
        if (op >> 22 & 1) {
            if (floats) vector(op & 31), vector(op >> 10 & 31);
            else whole(op & 31, 0), whole(op >> 10 & 31, 0);
        }
        if (op >> 23 & 1)
            base(int64_t(int32_t(op << 10) >> 25) * (floats ? 4 << (op >> 30) : op >> 31 ? 8 : 4));
    } else
        return false;
    static uint64_t told[64];
    static int n = 0;
    bool known = n == 64;
    for (int i = 0; i < n; i++)
        known |= told[i] == pc;
    if (!known) {
        told[n++] = pc;
        void *place[2] = {(void *)pc, (void *)number(context, 30)};
        dprintf(2, "through a null pointer (address %p):\n", info->si_addr);
        backtrace_symbols_fd(place, 2, 2);
    }
    pc += 4;
    return true;
}
#endif

// When the program crashes it says where: signal, address, and the functions on the way there.
#if defined(__linux__) && defined(__x86_64__)
#include <elf.h>
#include <fcntl.h>
#include <sys/auxv.h>
#include <sys/mman.h>
#include <sys/stat.h>

#include <atomic>
#include <cerrno>

// backtrace_symbols_fd knows only what the program shows to libraries. This looks into the program's own list of names. The first `exact` are instructions,
// the others places to return to: a call may be the last thing in its function.
extern "C" char _end[];
static void writeFrames(void *const *frames, int n, int exact)
{
    struct stat s {};
    const int f = open("/proc/self/exe", O_RDONLY | O_CLOEXEC);
    void *m = f < 0 || fstat(f, &s) ? MAP_FAILED : mmap(nullptr, size_t(s.st_size), PROT_READ, MAP_PRIVATE, f, 0);
    if (f >= 0)
        close(f);
    const char *file = m == MAP_FAILED ? nullptr : (const char *)m;
    const Elf64_Ehdr *head = (const Elf64_Ehdr *)file;
    const Elf64_Shdr *parts = head && head->e_shoff ? (const Elf64_Shdr *)(file + head->e_shoff) : nullptr, *names = nullptr;
    for (int i = 0; parts && i < head->e_shnum; i++)
        if (parts[i].sh_type == SHT_SYMTAB)
            names = &parts[i];
    for (int i = 0; i < n; i++) {
        const uintptr_t at = (uintptr_t)frames[i];
        if (at < (uintptr_t)__executable_start || at >= (uintptr_t)_end || !head) {
            if (at)
                backtrace_symbols_fd(frames + i, 1, 2);
            else
                dprintf(2, "(nil)\n");
            continue;
        }
        const uintptr_t here = at - (head->e_type == ET_DYN ? (uintptr_t)__executable_start : 0);      // as in the file, for addr2line
        const uintptr_t inside = here - (i >= exact);
        const Elf64_Sym *best = nullptr;
        if (names)
            for (const Elf64_Sym *y = (const Elf64_Sym *)(file + names->sh_offset), *end = y + names->sh_size / sizeof *y; y < end; y++)
                if (ELF64_ST_TYPE(y->st_info) == STT_FUNC && y->st_shndx && y->st_value <= inside && (!y->st_size || inside < y->st_value + y->st_size) && (!best || y->st_value > best->st_value))
                    best = y;
        if (best)
            dprintf(2, "%p %s + %lu (%#lx in the program)\n", frames[i], file + parts[names->sh_link].sh_offset + best->st_name, (unsigned long)(here - best->st_value), (unsigned long)here);
        else
            dprintf(2, "%p (%#lx in the program)\n", frames[i], (unsigned long)here);
    }
    if (file)
        munmap(m, size_t(s.st_size));
}

// The functions on the way to where the signal came, without the handler's own.
static int framesFrom(uint64_t pc, void **frames, int most)
{
    int n = backtrace(frames, most), k = 0;
    while (k < n && frames[k] != (void *)pc)
        k++;
    if (k == n)
        return 0;
    memmove(frames, frames + k, (n - k) * sizeof *frames);
    return n - k;
}

static bool readZero(siginfo_t *info, ucontext_t *context)
{
    greg_t &pc = context->uc_mcontext.gregs[REG_RIP];
    const greg_t was = pc;
    if (!finishAtZero(info, context))
        return false;
    static std::atomic<greg_t> told[64];
    for (auto &t : told) {
        greg_t known = t;
        if (!known && t.compare_exchange_strong(known, was)) {
            const greg_t next = pc;
            pc = was;                           // for backtrace()
            void *place[40];
            const int n = framesFrom(uint64_t(was), place, 40);
            place[0] = (void *)was;
            dprintf(2, "through a null pointer (address %p):\n", info->si_addr);
            writeFrames(place, n > 1 ? 2 : 1, 1);
            pc = next;
            break;
        }
        if (known == was)
            break;
    }
    return true;
}

// The handler needs a stack of its own, or nobody hears of a stack that is full. Every thread has to ask for one: PS2Numbers does, which every thread with the game's code in it begins with.
static void ownStack()
{
    struct Stack {
        const size_t size = (size_t(getauxval(AT_MINSIGSTKSZ)) + 0x3FFFF) & ~size_t(0xFFFF);
        void *at;
        Stack() : at(mmap(nullptr, size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0))
        {
            const stack_t s{at, 0, size};
            if (at != MAP_FAILED)
                sigaltstack(&s, nullptr);
        }
        ~Stack()
        {
            const stack_t none{nullptr, SS_DISABLE, 0};
            if (at != MAP_FAILED && !sigaltstack(&none, nullptr))
                munmap(at, size);
        }
    };
    static thread_local Stack stack;
    __asm__ volatile("" : : "r"(&stack));
}

static void crashed(int signal, siginfo_t *info, void *context)
{
    const int error = errno;
    static thread_local bool already;           // the report itself failed: what there is of it has been written
    if (already)
        _exit(128 + signal);
    if ((signal == SIGSEGV || signal == SIGBUS) && readZero(info, (ucontext_t *)context)) {
        errno = error;
        return;
    }
    greg_t *r = ((ucontext_t *)context)->uc_mcontext.gregs;
    already = true;
    sigset_t these;
    sigemptyset(&these);
    for (int s : {SIGSEGV, SIGBUS})
        sigaddset(&these, s);
    pthread_sigmask(SIG_UNBLOCK, &these, nullptr);
    void *frames[41];
    int shown = 1;
    dprintf(2, "crashed: signal %d (%s) at address %p\n", signal, strsignal(signal), (void *)instructionOf(uint64_t(info->si_addr)));
    r[REG_RIP] = greg_t(instructionOf(uint64_t(r[REG_RIP])));
    frames[0] = (void *)r[REG_RIP];
    writeFrames(frames, 1, 1);                   // before anything that may fail when the stack is not in order
    if (signal == SIGSEGV && r[REG_RIP] == greg_t(info->si_addr) && (r[REG_ERR] & 16)) {        // a jump to where nothing is: go on with where it returns to
        r[REG_RIP] = *(greg_t *)r[REG_RSP];
        r[REG_RSP] += 8;
        shown = 0;
    }
    const int n = framesFrom(uint64_t(r[REG_RIP]), frames, 41);
    if (n > shown)
        writeFrames(frames + shown, n - shown, 0);
    _exit(128 + signal);
}
#else
static void crashed(int signal, siginfo_t *info, void *context)
{
#if defined(__aarch64__)
    if ((signal == SIGSEGV || signal == SIGBUS) && readZero(info, (ucontext_t *)context))
        return;
#endif
    void *frames[41];
    int n = 1 + backtrace(frames + 1, 40);
    frames[0] = nullptr;
#if defined(__aarch64__)
    frames[0] = (void *)programCounter((ucontext_t *)context);            // the very instruction; the list below it starts with where it returns to
#endif
    dprintf(2, "crashed: signal %d (%s) at address %p\n", signal, strsignal(signal), info->si_addr);
    backtrace_symbols_fd(frames, n, 2);
#ifdef __ANDROID__
    ::signal(signal, SIG_DFL);                  // the instruction runs once more, and Android writes its own report
    return;
#endif
    _exit(128 + signal);
}
#endif

__attribute__((constructor)) static void watch()
{
    struct sigaction a {};
    a.sa_sigaction = crashed;
    a.sa_flags = SA_SIGINFO;
#ifdef __ANDROID__
    a.sa_flags |= SA_ONSTACK;                   // every thread has such a stack there
#endif
#if defined(__linux__) && defined(__x86_64__)
    a.sa_flags |= SA_ONSTACK;
    ownStack();
    void *first[1];
    backtrace(first, 1);                        // loads a library the first time; not in the handler
#endif
    for (int s : {SIGSEGV, SIGBUS, SIGILL, SIGFPE, SIGABRT})
        sigaction(s, &a, nullptr);
}

extern "C" int scePrintf(const char *format, ...)
{
    va_list arguments;
    va_start(arguments, format);
    int n = vprintf(format, arguments);
    va_end(arguments);
    return n;
}

// The kinds of the characters, for the PS2's isupper() and the like: 1 capital, 2 small letter, 4 digit, 8 space, 16 punctuation, 32 control, 64 hexadecimal, 128 blank.
// The entry for a character stands one behind its number (the first is for -1).
#define EIGHT(x) x, x, x, x, x, x, x, x
extern "C" const char kinds[257] __asm__(PREFIX "_ctype_");        // (Android has something else of that name)
extern "C" const char kinds[257] = {
    0,
    EIGHT(32), 32, 40, 40, 40, 40, 40, 32, 32, EIGHT(32), EIGHT(32),
    char(136), 16, 16, 16, 16, 16, 16, 16, EIGHT(16), EIGHT(4), 4, 4, 16, 16, 16, 16, 16, 16,
    16, 65, 65, 65, 65, 65, 65, 1, EIGHT(1), EIGHT(1), 1, 1, 1, 16, 16, 16, 16, 16,
    16, 66, 66, 66, 66, 66, 66, 2, EIGHT(2), EIGHT(2), 2, 2, 2, 16, 16, 16, 16, 32,
};
#undef EIGHT

extern "C" char *strlwr(char *text)
{
    for (char *c = text; *c; c++)
        *c = char(tolower((unsigned char)*c));
    return text;
}

extern "C" char *strupr(char *text)
{
    for (char *c = text; *c; c++)
        *c = char(toupper((unsigned char)*c));
    return text;
}

// A few files declare these without extern "C": the old compiler took them for its own all the same.
#define PLAIN(result, name, mangled, parameters, call) \
    result plain_##name parameters __asm__(PREFIX mangled); \
    result plain_##name parameters { return call; }
PLAIN(int, memcmp, "_Z6memcmpPKvS0_m", (const void *a, const void *b, unsigned long n), memcmp(a, b, n))
PLAIN(void *, memcpy, "_Z6memcpyPvPKvm", (void *a, const void *b, unsigned long n), memcpy(a, b, n))
PLAIN(void *, memset, "_Z6memsetPvim", (void *a, int b, unsigned long n), memset(a, b, n))
PLAIN(int, strcmp, "_Z6strcmpPKcS0_", (const char *a, const char *b), strcmp(a, b))
PLAIN(char *, strcpy, "_Z6strcpyPcPKc", (char *a, const char *b), strcpy(a, b))

#if defined(__aarch64__)
PS2Numbers::PS2Numbers()
{
    __asm__ volatile("mrs %0, fpcr" : "=r"(before));
    unsigned long long now = before | 3ull << 22 | 1ull << 24;      // towards zero, flush to zero
    __asm__ volatile("msr fpcr, %0" : : "r"(now));
}
PS2Numbers::~PS2Numbers() { __asm__ volatile("msr fpcr, %0" : : "r"(before)); }
#elif defined(__SSE__)
#include <xmmintrin.h>
PS2Numbers::PS2Numbers() : before(_mm_getcsr())
{
#if defined(__linux__) && defined(__x86_64__)
    ownStack();
#endif
    _mm_setcsr(unsigned(before) | 0x6000u | 0x8040u | 0x1F80u);     // towards zero; flush to zero, results and what is read; no exceptions
}
PS2Numbers::~PS2Numbers() { _mm_setcsr(unsigned(before)); }
#endif
