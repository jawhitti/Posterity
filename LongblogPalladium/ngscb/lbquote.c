/* lbquote.dll: VerifyQuote from the NGSCB SDK's verifyquote.lib, exported so the
   web server's managed code can call it. */
#include <windows.h>
typedef LONG STATUS;   /* attest.h expects the nexus headers' STATUS */
#include "attest.h"
#include "verifyquote.h"

__declspec(dllexport) int __stdcall LbVerifyQuote(BYTE *quote, DWORD quoteLen, BYTE *agentDigest, DWORD agentDigestLen)
{
    if (quoteLen != sizeof(QUOTE_MESSAGE))
        return ERROR_BAD_ATTESTATION;
    return (int)VerifyQuote((QUOTE_MESSAGE *)quote, quoteLen, agentDigest, agentDigestLen);
}

/* verifyquote.lib's big-number code takes its memory from the program it is linked into. */
void *bignum_alloc(const size_t size)
{
    return HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, size);
}

void bignum_free(void *memory)
{
    HeapFree(GetProcessHeap(), 0, memory);
}
