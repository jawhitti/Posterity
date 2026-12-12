/* The two 64-bit arithmetic helpers verifyquote.lib calls, which Longhorn
   4051's msvcrt.dll doesn't export. Both take their operands on the stack and
   pop them (ret 16), returning the result in edx:eax. */

/* a * b, low 64 bits. */
__declspec(naked) void __cdecl _allmul(void)
{
    __asm {
        mov     eax, [esp+8]        ; high(a)
        mov     ecx, [esp+16]       ; high(b)
        or      ecx, eax
        mov     ecx, [esp+12]       ; low(b)
        jnz     hard
        mov     eax, [esp+4]        ; low(a)
        mul     ecx
        ret     16
    hard:
        push    ebx
        mul     ecx                 ; high(a) * low(b)
        mov     ebx, eax
        mov     eax, [esp+8]        ; low(a)
        mul     dword ptr [esp+20]  ; low(a) * high(b)
        add     ebx, eax
        mov     eax, [esp+8]        ; low(a)
        mul     ecx                 ; low(a) * low(b)
        add     edx, ebx
        pop     ebx
        ret     16
    }
}

/* Unsigned 64-bit division by shift and subtract, so it needs no helper itself. */
static unsigned __int64 __cdecl udiv64(unsigned __int64 n, unsigned __int64 d)
{
    unsigned __int64 q = 0, r = 0;
    int i;
    for (i = 63; i >= 0; i--) {
        r = (r << 1) | ((n >> i) & 1);
        if (r >= d) { r -= d; q |= (unsigned __int64)1 << i; }
    }
    return q;
}

/* a / b, unsigned. */
__declspec(naked) void __cdecl _aulldiv(void)
{
    __asm {
        push    [esp+16]            ; high(b)
        push    [esp+16]            ; low(b)
        push    [esp+16]            ; high(a)
        push    [esp+16]            ; low(a)
        call    udiv64
        add     esp, 16
        ret     16
    }
}
