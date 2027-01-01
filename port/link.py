#!/usr/bin/env python3
"""Build a program for this machine that has all of the game's code in it.

    port/link.py NAME SOURCE...        # port/link.py itemtest port/itemtest/main.cpp -> build/port/itemtest

Compiles what changed (build/port/obj), puts the game into a library, and links it with port/platform, port/data and the sources given. A name that nothing provides
yet gets a stand-in that stops the program and says so; build/port/NAME.missing lists them. Data that is missing is an error: a stand-in would be read."""
import fcntl
import os
import platform
import re
import shlex
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import cc  # noqa: E402
import check  # noqa: E402

ROOT = check.ROOT
ANDROID = "ANDROID" in os.environ        # for a phone: ANDROID=1, with Google's compiler (NDK) and SDL's package for Android in build/android (docs/android.md)
MAC = sys.platform == "darwin" and not ANDROID      # else Linux: clang and the GNU linker
TOOLS = str(next((ROOT / "build/android/sdk/ndk").glob("29*/toolchains/llvm/prebuilt/*/bin"), "")) + "/" if ANDROID else ""
CC, CXX = (TOOLS + "aarch64-linux-android29-" + x if ANDROID else x for x in ("clang", "clang++"))           # 29: Android 10
NM, AR = (TOOLS + "llvm-" + x if ANDROID else x for x in ("nm", "ar"))
ARM = ANDROID or platform.machine() in ("arm64", "aarch64")
SYSTEM = ["-mmacosx-version-min=" + platform.mac_ver()[0].split(".")[0] + ".0"] if MAC else []       # the oldest that the program runs on, as port/app/bundle.sh says it: SDL from Homebrew is made for this one
CHECKED = "SANITIZE" in os.environ       # with checks of every access to memory, in a folder of its own: SANITIZE=address
OUT = ROOT / "build" / ("port" + ("-android" if ANDROID else "") + ("-" + os.environ["SANITIZE"] if CHECKED else ""))
GAME = ["-DFAYDARK_PC", "-O1", "-g", "-fno-builtin", "-ffp-contract=off", "-fno-strict-aliasing", "-fwritable-strings", "-fwrapv", "-Wno-everything"]
PARTS = SYSTEM if MAC else [*(["-fPIC", "-fsigned-char"] if ANDROID else []), "-ffunction-sections", "-fdata-sections"]           # so that the linker can leave out what nothing uses, as the Mac's does by itself
# On Linux the compiler writes only one of a constructor's two names where both would be the same; files that see the class another way ask for the other.
OLD = ["-std=gnu++98"] if MAC else ["-std=gnu++98", "-Xclang", "-mno-constructor-aliases"]
# marks and data of the PS2's program that only code for its hardware reads
# Stand-in classes that make the old compiler write a destructor or a type's name where the PS2 executable has them. Here the real classes bring their own, and the
# linker could take the tables of virtual functions of these instead.
PS2_ONLY = re.compile(r"src/main/(dtorstub|typeinfo)\d\.cpp")
NOT_HERE = {"VIRInit", "VIBbInit", "VIRFan", "VIBbRender", "VIRMaterial", "VIRStrip", "VIRStrip2", "VIRStrip3", "VIRStrip4", "VIRStrip5", "VIRStrip6", "_gp", "_start", "_srsstart", "_srsend", "_srsctorsstart", "_srsctorsend", "D_8EC91C", "auth_dat", "qsort_translate_table"}


# the game's own C library for the math (newlib, two versions as in the original): another library differs in the last digit, and prices with it
N9, N10 = "src/lib/newlib-1.9.0", "src/lib/newlib-1.10.0"
MATH = ["-std=gnu89", "-O2", "-ffp-contract=off", "-fno-builtin", "-fno-strict-aliasing", "-D_IEEE_LIBM", "-D__IEEE_LITTLE_ENDIAN", "-D_FLT_LARGEST_EXPONENT_IS_NORMAL", "-D_FLT_NO_DENORMALS",
        "-nostdinc", f"-I{N9}/libc/include", f"-I{N9}/gccinc", "-w"]


def math_library():
    """its files, and the names that get ps2_ in front, so that this machine's own library stays what it is for everything else"""
    files = sorted(str(p.relative_to(ROOT)) for d in (N9, N10) for s in ("math", "common") for p in (ROOT / d / "libm" / s).glob("*.c") if not p.name.startswith("s_isnan"))
    names = set()
    for f in files:
        names |= set(re.findall(r"\b((?:__ieee754_|__kernel_|__)?(?:acos|asin|atan2|atan|sin|cos|tan|sqrt|floor|ceil|fabs|fmod|exp|log|log10|pow|scalbn|copysign|rem_pio2|finite|isinf|rint|modf|ldexp)f?)\b",
                                (ROOT / f).read_text(errors="replace")))
    return files, [f"-D{n}=ps2_{n}" for n in sorted(names) if n not in ("exp", "log")] + ["-Dexp=ps2_exp", "-Dlog=ps2_log"]


def game_files():
    """all of the game's source files"""
    names = check.listed("src/main", "src/engine", "src/runtime", new=True)
    return [f for f in names if f.endswith((".cpp", ".c")) and not check.service(f) and not f.startswith("src/runtime/ee_") and not PS2_ONLY.fullmatch(f)]


def function_names():
    return set(re.findall(r"(?m)^(\S+) = 0x\w+; // type:func", (ROOT / "config" / "symbol_addrs.txt").read_text(errors="replace")))


def link_mac(name, first, mine, library, stubs, last, libraries):
    link = ["clang++", *SYSTEM, first, *mine, str(library), str(stubs), last, "-lz", *libraries, "-o", str(OUT / name), "-Wl,-dead_strip", *(["-fsanitize=" + os.environ["SANITIZE"]] if CHECKED else [])]
    r = subprocess.run(link, capture_output=True, text=True)
    missing = re.findall(r'(?m)^  "(.+)", referenced from:', subprocess.run([*link, "-Wl,-no_warn_duplicate_libraries"], capture_output=True, text=True,
                                                                            env={**os.environ, "LD_NO_DEMANGLE": "1"}).stderr) if r.returncode else []
    if r.returncode and not missing:
        sys.exit(r.stderr[-3000:])
    if missing:
        # the linker prints the names in plain text; the objects have them as they are
        wanted = set(missing)
        raw = {x.split()[-1] for x in subprocess.run(["nm", "-gu", str(library), *mine], capture_output=True, text=True).stdout.splitlines() if x.strip() and not x.endswith(":")}
        raw = sorted(raw)
        plain = subprocess.run(["c++filt"], input="\n".join(raw), capture_output=True, text=True).stdout.split("\n")
        names = [a for a, b in zip(raw, plain) if b in wanted or a in wanted]
        # a name that the code gives itself with asm("x") has no underscore in front; elsewhere the same thing is called _x
        there = {x.split()[-1] for x in subprocess.run(["nm", "-gU", str(library), *mine], capture_output=True, text=True).stdout.splitlines() if len(x.split()) == 3}
        same = [(n.removeprefix("_"), n) for n in names if n.startswith("_") and n[1:] in there] + [("_" + n, n) for n in names if "_" + n in there]
        for a, b in same:
            link += ["-Wl,-u," + a, f"-Wl,-alias,{a},{b}"]
        names = [n for n in names if n not in {b for _, b in same}]
        functions = function_names()
        plainly = dict(zip(raw, plain))
        data = [n for n in names if (("(" not in plainly[n]) if n.startswith("__Z") else n.lstrip("_") not in {f.lstrip("_") for f in functions} and n.removeprefix("_") not in NOT_HERE and n not in NOT_HERE)]
        if data:
            (OUT / name).unlink(missing_ok=True)
            sys.exit("variables without a home: " + " ".join(data))
        stubs.write_text(".text\n" + "".join(f'.globl "{n}"\n.p2align 2\n"{n}":\n    adrp x0, name{i}@PAGE\n    add x0, x0, name{i}@PAGEOFF\n    b _missingFunction\n' for i, n in enumerate(names))
                         + ".cstring\n" + "".join(f'name{i}: .asciz "{b}"\n' for i, b in enumerate(x for x, y in zip(plain, raw) if y in names)))
        r = subprocess.run(link, capture_output=True, text=True)
        if r.returncode:
            sys.exit(r.stderr[-3000:])
    else:
        names = []
    return names


def link_linux(name, first, mine, library, stubs, last, libraries):
    """Links with the GNU linker, or Android's; the names that have a stand-in. Names have no underscore in front here, so one that the code gives with asm("x") is the same as x.

    A first try says which files of the library the program takes. The GNU linker puts them in the order in which it found them, the Mac's in that of the library, and the order decides when
    which constructor runs, and which of two equal functions counts. So they are then given to it one by one, in the library's order, between first.cpp and last.cpp.
    The names of the game and the port stay inside (hidden.map): the game has a time() and an fcntl() of its own, which the system's libraries would take for theirs."""
    hidden = OUT / "hidden.map"
    shared = name.endswith(".so")            # an app on Android is a library that SDL's Java code loads
    hidden.write_text("{ global: SDL_main; local: *; };\n" if shared else "{ local: *; };\n")
    options = ["-lz", *libraries, "-o", str(OUT / name), "-Wl,--no-demangle", "-Wl,--gc-sections", "-Wl,-z,muldefs", "-Wl,--wrap=memcpy",
               *(["-static-libstdc++", "-Wl,--no-undefined", "-Wl,--error-limit=0", "-Wl,-soname," + name] if ANDROID else []),
               *(["-fsanitize=" + os.environ["SANITIZE"]] if CHECKED else [f"-Wl,--version-script={hidden}"])]           # the checks have to be seen by the libraries
    (OUT / name).unlink(missing_ok=True)

    def run(files, *more):
        """what is missing, and what the linker said"""
        response = OUT / (name + ".link")
        response.write_text("\n".join(shlex.quote(x) for x in [first, *mine, *files, str(stubs), last, *options, *more]))
        r = subprocess.run([CXX, "-shared" if shared else "-pie", "@" + str(response)], capture_output=True, text=True, errors="replace", env={**os.environ, "LC_ALL": "C"})
        missing = sorted(set(re.findall(r"undefined (?:references? to `|symbol: )([^'\n]+)", r.stderr)))
        if r.returncode and not missing:
            sys.exit(r.stderr[-3000:])
        return missing, r.stdout

    quick = "-Wl,--strip-debug"
    names, said = run([str(library)], quick, "-Wl,-t,-t")
    if any(n.startswith("_") for n in names):
        # a name written for the Mac, with the underscore that its compiler puts in front
        there = {x.split()[-1] for x in subprocess.run([NM, "-g", "--defined-only", str(library), *mine], capture_output=True, text=True).stdout.splitlines() if len(x.split()) == 3}
        if same := [n for n in names if n.startswith("_") and n[1:] in there]:
            options += [f"-Wl,-u,{n[1:]},--defsym={n}={n[1:]}" for n in same]
            names, said = run([str(library)], quick, "-Wl,-t,-t")
    taken = set(re.findall(re.escape(library.name) + r"\)?\(?([^()\s]+\.o)\b", said))
    files = [f for f in (OUT / "game.list").read_text().split("\n") if os.path.basename(f) in taken]

    def stand_in(names):
        if not names:
            return
        plain = subprocess.run(["c++filt"], input="\n".join(names), capture_output=True, text=True, check=True).stdout.split("\n")
        functions = function_names() | NOT_HERE
        data = [n for n, p in zip(names, plain) if (("(" not in p) if n.startswith("_Z") else n not in functions)]
        if data:
            sys.exit("variables without a home: " + " ".join(data))
        call = "adrp x0, {0}\n    add x0, x0, :lo12:{0}\n    b missingFunction" if ARM else "leaq {0}(%rip), %rdi\n    jmp missingFunction"
        stubs.write_text("    .text\n" + "".join(f'    .globl "{n}"\n    .type "{n}", %function\n    .p2align 4\n"{n}":\n    {call.format(f".Lname{i}")}\n' for i, n in enumerate(names))
                         + '    .section .rodata.str1.1, "aMS", %progbits, 1\n' + "".join(f'.Lname{i}: .asciz "{p}"\n' for i, p in enumerate(plain[:len(names)])) + '    .section .note.GNU-stack, "", %progbits\n')

    stand_in(names)
    # File by file the linker may meet names that it did not miss in the library. Without the notes for the debugger it says which ones the program itself wants: they get a stand-in, too
    while more := sorted(set(run(files, quick)[0]) - set(names)):
        names = sorted(names + more)
        stand_in(names)
    # what only the notes for the debugger still mention, from functions that were left out
    only = run(files)[0]
    if only:
        options += [f"-Wl,--defsym={n}=0" for n in only]
        if run(files)[0]:
            sys.exit("names that come and go: " + " ".join(only))
    return names


def fresh(obj: Path, game: bool, command: str) -> bool:
    dep = obj.with_suffix(".d")
    made = obj.with_suffix(".cmd")             # the command that made it
    if not obj.exists() or not dep.exists() or not made.exists() or made.read_text() != command:
        return False
    t = obj.stat().st_mtime
    if game and max(Path(m.__file__).stat().st_mtime for m in (cc, cc.oldfold)) > t:
        return False
    files = dep.read_text().replace("\\\n", " ").split(":", 1)[1].split()
    return all(os.path.exists(ROOT / f) and os.stat(ROOT / f).st_mtime <= t for f in files)


def compile_one(job):
    f, args = job
    game = not f.startswith("port/") or f.endswith("_game.cpp")
    obj = OUT / "obj" / (f.replace("/", "__") + ".o")
    command = [*args, *PARTS, *(["-fsanitize=" + os.environ["SANITIZE"], "-fno-sanitize-recover=all"] if CHECKED else []), "-MMD", "-MF", str(obj.with_suffix(".d")), "-c", f, "-o", str(obj)]
    if fresh(obj, game, " ".join(command)):
        return obj, False, ""
    if game:                            # with the original's constants
        code, messages = cc.compile(command, ROOT)
    else:
        r = subprocess.run(command, cwd=ROOT, capture_output=True, text=True, errors="replace")
        code, messages = r.returncode, r.stderr
    if not code:
        obj.with_suffix(".cmd").write_text(" ".join(command))
    return obj, True, messages if code else ""


def main():
    name, *own = sys.argv[1:]
    (OUT / "obj").mkdir(parents=True, exist_ok=True)
    alone = open(OUT / "lock", "w")
    fcntl.flock(alone, fcntl.LOCK_EX)     # another build at the same time would take the library away from this one: it waits
    game = game_files()
    math, renamed = math_library()
    plain = [x for x in renamed if re.fullmatch(r"-D(acos|asin|atan2|atan|sin|cos|tan|floor|ceil|fmod|exp|pow|sqrt|log|log10)f?=.*", x)]
    # and what else of the C library gives another result here: other random numbers, another order of equals, numbers in texts (platform/library.cpp)
    plain += [f"-D{n}=ps2_{n}" for n in ("rand", "srand", "qsort", "strtod", "atof", "sscanf", "sprintf", "snprintf", "vsprintf")]
    math.append(f"{N9}/libc/stdlib/qsort.c")
    jobs = [(f, [CC, *MATH, f"-I{os.path.dirname(os.path.dirname(f))}/common", *renamed, "-Dqsort=ps2_qsort"]) for f in math]
    jobs += [(f, [*([CXX, *OLD] if f.endswith(".cpp") else [CC, "-std=gnu89"]), *GAME, *plain, *check.flags(f), "-I" + os.path.dirname(f)]) for f in game]
    parts = [str(p.relative_to(ROOT)) for d in ("platform", "ee") for p in sorted((ROOT / "port" / d).glob("*.cpp"))] + ["port/data/functions.cpp", *own, "port/platform/constructors/middle.cpp", "port/data/data.cpp", "port/platform/constructors/first.cpp", "port/platform/constructors/last.cpp"]
    # what draws with the graphics card needs SDL 3
    sdl = ([], [])
    if any("render/gpu" in f for f in own):
        aar = ROOT / "build/android/sdl/aar/prefab/modules"
        sdl = ([f"-I{aar}/SDL3-Headers/include"], [f"{aar}/SDL3-shared/libs/android.arm64-v8a/libSDL3.so", "-llog", "-landroid"]) if ANDROID else [
            subprocess.run(["pkg-config", x, "sdl3"], capture_output=True, text=True, check=True).stdout.split() for x in ("--cflags", "--libs")]
    # a test's own files that see the game's headers end in _game.cpp and are compiled like the game
    jobs += [(f, [CXX, *OLD, *GAME, *plain, "-I."]) if f.endswith("_game.cpp") else (f, [CXX, "-std=c++20", "-O2", "-g", "-Wall", "-fwrapv", "-I.", *sdl[0]]) for f in parts]
    with ThreadPoolExecutor(os.cpu_count()) as pool:
        done = list(pool.map(compile_one, jobs))
    errors = [e for _, _, e in done if e]
    if errors:
        sys.exit("\n".join(errors[:5])[:4000])
    built = sum(n for _, n, _ in done)
    library, objects = OUT / "libgame.a", [o for o, _, _ in done]
    contents = "\n".join(str(o) for o in objects[:len(math) + len(game)])
    if built or not library.exists() or (OUT / "game.list").read_text() != contents:
        library.unlink(missing_ok=True)
        (OUT / "game.list").write_text(contents)
        if MAC:
            subprocess.run(["libtool", "-static", "-o", str(library), "-filelist", str(OUT / "game.list")], capture_output=True, check=True)
        else:
            (OUT / "game.ar").write_text("\n".join(shlex.quote(str(o)) for o in objects[:len(math) + len(game)]))
            subprocess.run([AR, "rcs", str(library), "@" + str(OUT / "game.ar")], check=True)
    stubs = OUT / (name + "_missing.s")
    stubs.write_text("")
    mine = [str(o) for o in objects[len(math) + len(game):]]
    *mine, first, last = mine            # the constructors run in this order; behind middle.cpp there is only the game's (platform/keep.cpp)
    names = (link_mac if MAC else link_linux)(name, first, mine, library, stubs, last, sdl[1])
    (OUT / (name + ".missing")).write_text("".join(n + "\n" for n in names))
    print(f"{OUT.relative_to(ROOT)}/{name}: {built} of {len(jobs)} files compiled, {len(names)} names have a stand-in, {(OUT / name).stat().st_size >> 20} MB")


if __name__ == "__main__":
    main()
