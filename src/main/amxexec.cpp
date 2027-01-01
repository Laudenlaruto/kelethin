// amx_Exec (unit main/amx_BrowseRelocate), on its own.
#include "../ptrint.h"
#include "amx.h"
#include "../stdarg.h"

extern int amx_LittleEndian;
extern "C" void *memcpy(void *to, const void *from, __SIZE_TYPE__ size);
extern "C" int memcmp(const void *a, const void *b, __SIZE_TYPE__ size);

// A cell of the data, by its offset.
#define CELL(at) *(int *)(data + (at))
#define LOCAL(at) *(int *)(data + frm + (at))
#define PARAM(v) (v) = *cip++
#define PUSH(v) stk -= sizeof(int), CELL(stk) = (v)
#define POP(v) (v) = CELL(stk), stk += sizeof(int)
#ifndef FAYDARK_PC
#define JUMP(at) (int *)*(at)
#define NEXT() goto *(void *)*cip++
#else       // the code holds the numbers of the instructions, and offsets from its start
#define JUMP(at) (int *)(code + *(at))
#define NEXT() goto *labels[*cip++]
#endif
#define ABORT(error) { amx->stk = startStk; return (error); }
// The heap and the stack grow towards each other: 16 cells have to stay between them.
#define CHECK_MARGIN() if (hea + 16 * (int)sizeof(int) > stk) return 3
#define CHECK_STACK() if (stk > hdr->stp) return 7
#define CHECK_HEAP() if (hea < 0) return 8
// Not between the heap and the stack, and not behind the stack.
#define CHECK_ADDRESS(at) if ((at) >= hea && (at) < stk || (at) >= amx->stp) ABORT(5)

// Runs a script: its main program (index -1) or one of its public functions, with `count` parameters. The code holds the addresses of the labels below
// (amx_BrowseRelocate puts them there), so each part jumps to the next by itself. Without a script it gives the table of the addresses.
// The errors: 3 the heap and the stack met, 4 out of an array's bounds, 5 a wrong address, 6 a wrong instruction, 7 no stack left, 8 no heap left, 9 no
// callback, 11 a division by zero, 20 no such function, 22 not prepared.
#if defined(__aarch64__) && !defined(__APPLE__)
extern "C" int amx_Exec(__amx *amx, int *result, int index, int count, void *params)
#else
extern "C" int amx_Exec(__amx *amx, int *result, int index, int count, va_list params)
#endif
{
    static void *labels[] = {
        &&op_none, &&op_load_pri, &&op_load_alt, &&op_load_s_pri, &&op_load_s_alt, &&op_lref_pri, &&op_lref_alt, &&op_lref_s_pri, &&op_lref_s_alt,
        &&op_load_i, &&op_lodb_i, &&op_const_pri, &&op_const_alt, &&op_addr_pri, &&op_addr_alt, &&op_stor_pri, &&op_stor_alt, &&op_stor_s_pri,
        &&op_stor_s_alt, &&op_sref_pri, &&op_sref_alt, &&op_sref_s_pri, &&op_sref_s_alt, &&op_stor_i, &&op_strb_i, &&op_lidx, &&op_lidx_b,
        &&op_idxaddr, &&op_idxaddr_b, &&op_align_pri, &&op_align_alt, &&op_lctrl, &&op_sctrl, &&op_move_pri, &&op_move_alt, &&op_xchg, &&op_push_pri,
        &&op_push_alt, &&op_push_r, &&op_push_c, &&op_push, &&op_push_s, &&op_pop_pri, &&op_pop_alt, &&op_stack, &&op_heap, &&op_proc, &&op_ret,
        &&op_retn, &&op_call, &&op_call_pri, &&op_jump, &&op_jrel, &&op_jzer, &&op_jnz, &&op_jeq, &&op_jneq, &&op_jless, &&op_jleq, &&op_jgrtr,
        &&op_jgeq, &&op_jsless, &&op_jsleq, &&op_jsgrtr, &&op_jsgeq, &&op_shl, &&op_shr, &&op_sshr, &&op_shl_c_pri, &&op_shl_c_alt, &&op_shr_c_pri,
        &&op_shr_c_alt, &&op_smul, &&op_sdiv, &&op_sdiv_alt, &&op_umul, &&op_udiv, &&op_udiv_alt, &&op_add, &&op_sub, &&op_sub_alt, &&op_and, &&op_or,
        &&op_xor, &&op_not, &&op_neg, &&op_invert, &&op_add_c, &&op_smul_c, &&op_zero_pri, &&op_zero_alt, &&op_zero, &&op_zero_s, &&op_sign_pri,
        &&op_sign_alt, &&op_eq, &&op_neq, &&op_less, &&op_leq, &&op_grtr, &&op_geq, &&op_sless, &&op_sleq, &&op_sgrtr, &&op_sgeq, &&op_eq_c_pri,
        &&op_eq_c_alt, &&op_inc_pri, &&op_inc_alt, &&op_inc, &&op_inc_s, &&op_inc_i, &&op_dec_pri, &&op_dec_alt, &&op_dec, &&op_dec_s, &&op_dec_i,
        &&op_movs, &&op_cmps, &&op_fill, &&op_halt, &&op_bounds, &&op_sysreq_pri, &&op_sysreq_c, &&op_file, &&op_line, &&op_symbol, &&op_srange,
        &&op_jump_pri, &&op_switch, &&op_casetbl,
    };
    AmxHeader *hdr;
    unsigned char *code;
    unsigned char *data;
    int pri, stk, frm, hea;
    int alt = 0;
    int startStk;
    int *cip;
    int offs;
    int error;
    int i;

    if (!amx) {
#ifndef FAYDARK_PC               // nobody asks: the table stays in here
        *result = (ptrint)labels;
#endif
        return 0;
    }
    if (!amx->callback)
        return 9;
    amx->flags &= ~0x4000;
    if (!(amx->flags & 0x8000))
        return 22;
    hdr = amx->base;
    code = (unsigned char *)hdr + hdr->cod;
    data = (unsigned char *)hdr + hdr->dat;
    hea = amx->hea;
    stk = amx->stk;
    startStk = stk;
    CHECK_STACK();
    CHECK_HEAP();
    if (index == -1) {
        if (hdr->cip < 0)
            return 20;
        cip = (int *)(code + hdr->cip);
    } else {
        if (index < 0 && index != -2)
            return 20;
        if (index >= hdr->numPublics)
            return 20;
        AmxEntry *entry = (AmxEntry *)((unsigned char *)hdr + hdr->publics + index * sizeof(AmxEntry));
        cip = (int *)(code + entry->value);
    }
    stk -= count * sizeof(int);
#ifdef FAYDARK_PC
    va_list *next = &VA_LIST_OF(params);
#else
    va_list *next = &params;    // retail keeps the list in memory (0x00135E1C, 0x00135F28, 0x00135F4C)
#endif
    for (i = 0; i < count; i++)
        *(int *)(data + stk + i * sizeof(int)) = va_arg(*next, int);
    PUSH(count * sizeof(int));
    PUSH(0);
    CHECK_MARGIN();
    frm = 0;
    NEXT();

op_none:
    ABORT(6);
op_load_pri:
    PARAM(offs);
    pri = CELL(offs);
    NEXT();
op_load_alt:
    PARAM(offs);
    alt = CELL(offs);
    NEXT();
op_load_s_pri:
    PARAM(offs);
    pri = LOCAL(offs);
    NEXT();
op_load_s_alt:
    PARAM(offs);
    alt = LOCAL(offs);
    NEXT();
op_lref_pri:
    PARAM(offs);
    offs = CELL(offs);
    pri = CELL(offs);
    NEXT();
op_lref_alt:
    PARAM(offs);
    offs = CELL(offs);
    alt = CELL(offs);
    NEXT();
op_lref_s_pri:
    PARAM(offs);
    offs = LOCAL(offs);
    pri = CELL(offs);
    NEXT();
op_lref_s_alt:
    PARAM(offs);
    offs = LOCAL(offs);
    alt = CELL(offs);
    NEXT();
op_load_i:
    CHECK_ADDRESS(pri);
    pri = CELL(pri);
    NEXT();
op_lodb_i:
    PARAM(offs);
    CHECK_ADDRESS(pri);
    switch (offs) {
    case 1:
        pri = *(data + pri);
        break;
    case 2:
        pri = *(unsigned short *)(data + pri);
        break;
    case 4:
        pri = CELL(pri);
        break;
    }
    NEXT();
op_const_pri:
    PARAM(pri);
    NEXT();
op_const_alt:
    PARAM(alt);
    NEXT();
op_addr_pri:
    PARAM(pri);
    pri += frm;
    NEXT();
op_addr_alt:
    PARAM(alt);
    alt += frm;
    NEXT();
op_stor_pri:
    PARAM(offs);
    CELL(offs) = pri;
    NEXT();
op_stor_alt:
    PARAM(offs);
    CELL(offs) = alt;
    NEXT();
op_stor_s_pri:
    PARAM(offs);
    LOCAL(offs) = pri;
    NEXT();
op_stor_s_alt:
    PARAM(offs);
    LOCAL(offs) = alt;
    NEXT();
op_sref_pri:
    PARAM(offs);
    offs = CELL(offs);
    CELL(offs) = pri;
    NEXT();
op_sref_alt:
    PARAM(offs);
    offs = CELL(offs);
    CELL(offs) = alt;
    NEXT();
op_sref_s_pri:
    PARAM(offs);
    offs = LOCAL(offs);
    CELL(offs) = pri;
    NEXT();
op_sref_s_alt:
    PARAM(offs);
    offs = LOCAL(offs);
    CELL(offs) = alt;
    NEXT();
op_stor_i:
    CHECK_ADDRESS(alt);
    CELL(alt) = pri;
    NEXT();
op_strb_i:
    PARAM(offs);
    CHECK_ADDRESS(alt);
    switch (offs) {
    case 1:
        *(data + alt) = (unsigned char)pri;
        break;
    case 2:
        *(unsigned short *)(data + alt) = (unsigned short)pri;
        break;
    case 4:
        CELL(alt) = pri;
        break;
    }
    NEXT();
op_lidx:
    offs = pri * sizeof(int) + alt;
    CHECK_ADDRESS(offs);
    pri = CELL(offs);
    NEXT();
op_lidx_b:
    PARAM(offs);
    offs = (pri << offs) + alt;
    CHECK_ADDRESS(offs);
    pri = CELL(offs);
    NEXT();
op_idxaddr:
    pri = pri * sizeof(int) + alt;
    NEXT();
op_idxaddr_b:
    PARAM(offs);
    pri = (pri << offs) + alt;
    NEXT();
op_align_pri:
    PARAM(offs);
    if (amx_LittleEndian && offs < sizeof(int))
        pri ^= sizeof(int) - offs;
    NEXT();
op_align_alt:
    PARAM(offs);
    if (amx_LittleEndian && offs < sizeof(int))
        alt ^= sizeof(int) - offs;
    NEXT();
op_lctrl:
    PARAM(offs);
    switch (offs) {
    case 0:
        pri = hdr->cod;
        break;
    case 1:
        pri = hdr->dat;
        break;
    case 2:
        pri = hea;
        break;
    case 3:
        pri = amx->stp;
        break;
    case 4:
        pri = stk;
        break;
    case 5:
        pri = frm;
        break;
    case 6:
        pri = (unsigned char *)cip - code;
        break;
    }
    NEXT();
op_sctrl:
    PARAM(offs);
    switch (offs) {
    case 0:
    case 1:
    case 3:
        break;
    case 2:
        hea = pri;
        break;
    case 4:
        stk = pri;
        break;
    case 5:
        frm = pri;
        break;
    case 6:
        cip = (int *)(code + pri);
        break;
    }
    NEXT();
op_move_pri:
    pri = alt;
    NEXT();
op_move_alt:
    alt = pri;
    NEXT();
op_xchg:
    offs = pri;
    pri = alt;
    alt = offs;
    NEXT();
op_push_pri:
    PUSH(pri);
    NEXT();
op_push_alt:
    PUSH(alt);
    NEXT();
op_push_c:
    PARAM(offs);
    PUSH(offs);
    NEXT();
op_push_r:
    PARAM(offs);
    while (offs--)
        PUSH(pri);
    NEXT();
op_push:
    PARAM(offs);
    PUSH(CELL(offs));
    NEXT();
op_push_s:
    PARAM(offs);
    PUSH(LOCAL(offs));
    NEXT();
op_pop_pri:
    POP(pri);
    NEXT();
op_pop_alt:
    POP(alt);
    NEXT();
op_stack:
    PARAM(offs);
    alt = stk;
    stk += offs;
    CHECK_MARGIN();
    CHECK_STACK();
    NEXT();
op_heap:
    PARAM(offs);
    alt = hea;
    hea += offs;
    CHECK_MARGIN();
    CHECK_HEAP();
    NEXT();
op_proc:
    PUSH(frm);
    frm = stk;
    NEXT();
op_ret:
    POP(frm);
    POP(offs);
    cip = (int *)(code + offs);
    if (offs == 0) {
        if (result)
            *result = pri;
        amx->stk = startStk;
        return 0;
    }
    NEXT();
op_retn:
    POP(frm);
    POP(offs);
    cip = (int *)(code + offs);
    stk += CELL(stk) + sizeof(int);
    amx->stk = stk;
    if (offs == 0) {
        if (result)
            *result = pri;
        return 0;
    }
    NEXT();
op_call:
    PUSH((unsigned char *)cip - code + sizeof(int));
    cip = JUMP(cip);
    NEXT();
op_call_pri:
    PUSH((unsigned char *)cip - code);
    cip = (int *)(code + pri);
    NEXT();
op_jump:
    cip = JUMP(cip);
    NEXT();
op_jrel:
    offs = *cip;
    cip = (int *)((unsigned char *)cip + offs + sizeof(int));
    NEXT();
op_jzer:
    if (pri == 0)
        cip = JUMP(cip);
    else
        cip++;
    NEXT();
op_jnz:
    if (pri != 0)
        cip = JUMP(cip);
    else
        cip++;
    NEXT();
op_jeq:
    if (pri == alt)
        cip = JUMP(cip);
    else
        cip++;
    NEXT();
op_jneq:
    if (pri != alt)
        cip = JUMP(cip);
    else
        cip++;
    NEXT();
op_jless:
    if ((unsigned int)pri < (unsigned int)alt)
        cip = JUMP(cip);
    else
        cip++;
    NEXT();
op_jleq:
    if ((unsigned int)pri <= (unsigned int)alt)
        cip = JUMP(cip);
    else
        cip++;
    NEXT();
op_jgrtr:
    if ((unsigned int)pri > (unsigned int)alt)
        cip = JUMP(cip);
    else
        cip++;
    NEXT();
op_jgeq:
    if ((unsigned int)pri >= (unsigned int)alt)
        cip = JUMP(cip);
    else
        cip++;
    NEXT();
op_jsless:
    if (pri < alt)
        cip = JUMP(cip);
    else
        cip++;
    NEXT();
op_jsleq:
    if (pri <= alt)
        cip = JUMP(cip);
    else
        cip++;
    NEXT();
op_jsgrtr:
    if (pri > alt)
        cip = JUMP(cip);
    else
        cip++;
    NEXT();
op_jsgeq:
    if (pri >= alt)
        cip = JUMP(cip);
    else
        cip++;
    NEXT();
op_shl:
    pri <<= alt;
    NEXT();
op_shr:
    pri = (unsigned int)pri >> alt;
    NEXT();
op_sshr:
    pri >>= alt;
    NEXT();
op_shl_c_pri:
    PARAM(offs);
    pri <<= offs;
    NEXT();
op_shl_c_alt:
    PARAM(offs);
    alt <<= offs;
    NEXT();
op_shr_c_pri:
    PARAM(offs);
    pri = (unsigned int)pri >> offs;
    NEXT();
op_shr_c_alt:
    PARAM(offs);
    alt = (unsigned int)alt >> offs;
    NEXT();
op_smul:
    pri *= alt;
    NEXT();
op_sdiv:
    if (alt == 0)
        ABORT(11);
    offs = (pri % alt + alt) % alt;
    pri = (pri - offs) / alt;
    alt = offs;
    NEXT();
op_sdiv_alt:
    if (pri == 0)
        ABORT(11);
    offs = (alt % pri + pri) % pri;
    pri = (alt - offs) / pri;
    alt = offs;
    NEXT();
op_umul:
    pri *= alt;
    NEXT();
op_udiv:
    if (alt == 0)
        ABORT(11);
    offs = (unsigned int)pri % (unsigned int)alt;
    pri = (unsigned int)pri / (unsigned int)alt;
    alt = offs;
    NEXT();
op_udiv_alt:
    if (pri == 0)
        ABORT(11);
    offs = (unsigned int)alt % (unsigned int)pri;
    pri = (unsigned int)alt / (unsigned int)pri;
    alt = offs;
    NEXT();
op_add:
    pri += alt;
    NEXT();
op_sub:
    pri -= alt;
    NEXT();
op_sub_alt:
    pri = alt - pri;
    NEXT();
op_and:
    pri &= alt;
    NEXT();
op_or:
    pri |= alt;
    NEXT();
op_xor:
    pri ^= alt;
    NEXT();
op_not:
    pri = !pri;
    NEXT();
op_neg:
    pri = -pri;
    NEXT();
op_invert:
    pri = ~pri;
    NEXT();
op_add_c:
    PARAM(offs);
    pri += offs;
    NEXT();
op_smul_c:
    PARAM(offs);
    pri *= offs;
    NEXT();
op_zero_pri:
    pri = 0;
    NEXT();
op_zero_alt:
    alt = 0;
    NEXT();
op_zero:
    PARAM(offs);
    CELL(offs) = 0;
    NEXT();
op_zero_s:
    PARAM(offs);
    LOCAL(offs) = 0;
    NEXT();
op_sign_pri:
    if ((pri & 0xFF) >= 0x80)
        pri |= ~0xFF;
    NEXT();
op_sign_alt:
    if ((alt & 0xFF) >= 0x80)
        alt |= ~0xFF;
    NEXT();
op_eq:
    pri = pri == alt;
    NEXT();
op_neq:
    pri = pri != alt;
    NEXT();
op_less:
    pri = (unsigned int)pri < (unsigned int)alt;
    NEXT();
op_leq:
    pri = (unsigned int)pri <= (unsigned int)alt;
    NEXT();
op_grtr:
    pri = (unsigned int)pri > (unsigned int)alt;
    NEXT();
op_geq:
    pri = (unsigned int)pri >= (unsigned int)alt;
    NEXT();
op_sless:
    pri = pri < alt;
    NEXT();
op_sleq:
    pri = pri <= alt;
    NEXT();
op_sgrtr:
    pri = pri > alt;
    NEXT();
op_sgeq:
    pri = pri >= alt;
    NEXT();
op_eq_c_pri:
    PARAM(offs);
    pri = pri == offs;
    NEXT();
op_eq_c_alt:
    PARAM(offs);
    pri = alt == offs;
    NEXT();
op_inc_pri:
    pri++;
    NEXT();
op_inc_alt:
    alt++;
    NEXT();
op_inc:
    PARAM(offs);
    CELL(offs) += 1;
    NEXT();
op_inc_s:
    PARAM(offs);
    LOCAL(offs) += 1;
    NEXT();
op_inc_i:
    CELL(pri) += 1;
    NEXT();
op_dec_pri:
    pri--;
    NEXT();
op_dec_alt:
    alt--;
    NEXT();
op_dec:
    PARAM(offs);
    CELL(offs) -= 1;
    NEXT();
op_dec_s:
    PARAM(offs);
    LOCAL(offs) -= 1;
    NEXT();
op_dec_i:
    CELL(pri) -= 1;
    NEXT();
op_movs:
    PARAM(offs);
    memcpy(data + alt, data + pri, offs);
    NEXT();
op_cmps:
    PARAM(offs);
    pri = memcmp(data + alt, data + pri, offs);
    NEXT();
op_fill:
    PARAM(offs);
    for (i = alt; offs >= sizeof(int); i += sizeof(int), offs -= sizeof(int))
        CELL(i) = pri;
    NEXT();
op_halt:
    PARAM(offs);
    if (result)
        *result = pri;
    amx->stk = startStk;
    return offs;
op_bounds:
    PARAM(offs);
    if (pri > offs || pri < 0)
        ABORT(4);
    NEXT();
op_sysreq_pri:
    amx->cip = (unsigned char *)cip - code;
    amx->hea = hea;
    amx->frm = frm;
    amx->stk = stk;
    error = amx->callback(amx, pri, &pri, (int *)(data + stk));
    if (error)
        ABORT(error);
    NEXT();
op_sysreq_c:
    PARAM(offs);
    amx->cip = (unsigned char *)cip - code;
    amx->hea = hea;
    amx->frm = frm;
    amx->stk = stk;
    error = amx->callback(amx, offs, &pri, (int *)(data + stk));
    if (error)
        ABORT(error);
    NEXT();
op_file:
    PARAM(offs);
    cip = (int *)((unsigned char *)cip + offs);
    NEXT();
op_line:
    PARAM(amx->curline);
    PARAM(amx->curfile);
    NEXT();
op_symbol:
    PARAM(offs);
    PARAM(amx->dbgaddr);
    PARAM(amx->dbgparam);
    amx->dbgname = (char *)cip;
    cip = (int *)((unsigned char *)cip + offs - 2 * sizeof(int));
    NEXT();
op_srange:
    PARAM(amx->dbgaddr);
    PARAM(amx->dbgparam);
    NEXT();
op_jump_pri:
    cip = (int *)(code + pri);
    NEXT();
op_switch:
    {
        int *entry;
        int n;
        entry = JUMP(cip) + 1;
        cip = JUMP(entry + 1);
        for (n = *entry, entry += 2; n > 0 && *entry != pri; n--, entry += 2)
            ;
        if (n > 0)
            cip = JUMP(entry + 1);
    }
    NEXT();
op_casetbl:
    NEXT();
}
