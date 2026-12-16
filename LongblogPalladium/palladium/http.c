/* HTTP to the Longblog web server from inside the nexus: an agent has sockets
   (the Expo calls) but no C runtime, so the request is put together by hand. */
#include <nca.h>
#include <expo.h>
#include "http.h"

#define LB_PORT 8080

STATUS HttpInit(void)
{
    WSADATA data;
    return ExpoWSAStartup(MAKEWORD(2, 2), &data) == 0 ? STATUS_SUCCESS : STATUS_FAILURE;
}

static ULONG Append(char *dst, ULONG at, const char *s)
{
    while (*s)
        dst[at++] = *s++;
    return at;
}

static ULONG AppendNumber(char *dst, ULONG at, ULONG n)
{
    char digits[10];
    int count = 0;
    do { digits[count++] = (char)('0' + n % 10); n /= 10; } while (n);
    while (count)
        dst[at++] = digits[--count];
    return at;
}

static BOOL SendAll(SOCKET s, char *data, ULONG len)
{
    while (len) {
        int n = Exposend(s, data, (int)len, 0);
        if (n == SOCKET_ERROR || n == 0)
            return FALSE;
        data += n;
        len -= n;
    }
    return TRUE;
}

SOCKET HttpOpen(const char *Verb, const char *Path, BYTE *Body, ULONG BodyLen)
{
    SOCKET s;
    SOCKADDR_IN address;
    char head[256];
    ULONG at = 0;

    s = Exposocket(AF_INET, SOCK_STREAM, 0);
    if (s == INVALID_SOCKET)
        return INVALID_SOCKET;

    memset(&address, 0, sizeof(address));
    address.sin_family = AF_INET;
    address.sin_port = htons(LB_PORT);
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (Expoconnect(s, (SOCKADDR *)&address, sizeof(address)) == SOCKET_ERROR)
        goto fail;

    at = Append(head, at, Verb);
    at = Append(head, at, " ");
    at = Append(head, at, Path);
    at = Append(head, at, " HTTP/1.0\r\nContent-Type: application/octet-stream\r\nContent-Length: ");
    at = AppendNumber(head, at, BodyLen);
    at = Append(head, at, "\r\n\r\n");
    if (SendAll(s, head, at) && (BodyLen == 0 || SendAll(s, (char *)Body, BodyLen)))
        return s;

fail:
    Expoclosesocket(s);
    return INVALID_SOCKET;
}

STATUS HttpRequest(const char *Verb, const char *Path, BYTE *Body, ULONG BodyLen,
                   BYTE *Reply, ULONG ReplyMax, ULONG *HttpStatus, BYTE **Content, ULONG *ContentLen)
{
    STATUS status = STATUS_FAILURE;
    SOCKET s;
    ULONG got = 0, i;

    *HttpStatus = 0;
    *Content = Reply;
    *ContentLen = 0;

    s = HttpOpen(Verb, Path, Body, BodyLen);
    if (s == INVALID_SOCKET)
        return STATUS_FAILURE;

    /* The server closes the connection after its reply. */
    while (got < ReplyMax) {
        int n = Exporecv(s, (char *)Reply + got, (int)(ReplyMax - got), 0);
        if (n == SOCKET_ERROR || n == 0)
            break;
        got += n;
    }

    /* "HTTP/1.0 200 OK": the status is the three digits after the first space. */
    if (got < 12)
        goto done;
    *HttpStatus = (Reply[9] - '0') * 100 + (Reply[10] - '0') * 10 + (Reply[11] - '0');
    for (i = 0; i + 4 <= got; i++) {
        if (Reply[i] == '\r' && Reply[i + 1] == '\n' && Reply[i + 2] == '\r' && Reply[i + 3] == '\n') {
            *Content = Reply + i + 4;
            *ContentLen = got - (i + 4);
            status = STATUS_SUCCESS;
            break;
        }
    }

done:
    Expoclosesocket(s);
    return status;
}

STATUS QuoteOver(BYTE *Data, ULONG DataLen, BYTE *Out, ULONG *OutLen)
{
    BYTE digest[A_SHA_DIGEST_LEN];
    ULONG digestLen = sizeof(digest);
    QUOTE_MESSAGE quote;
    ULONG quoteLen = sizeof(quote);
    STATUS status;

    if (TrustComputeDigest(CALG_SHA1, Data, DataLen, digest, &digestLen) != 0)
        return STATUS_FAILURE;
    status = TrustQuote(digestLen, digest, &quoteLen, &quote);
    if (!SUCCESS(status))
        return status;

    memcpy(Out, &quoteLen, sizeof(ULONG));
    memcpy(Out + sizeof(ULONG), &quote, quoteLen);
    *OutLen = sizeof(ULONG) + quoteLen;
    return STATUS_SUCCESS;
}

VOID ShowReply(NX_UI_HANDLE Window, CONST WCHAR *Caption, BYTE *Content, ULONG ContentLen)
{
    WCHAR text[256];
    ULONG i;

    for (i = 0; i < ContentLen && i < 255; i++)
        text[i] = (WCHAR)Content[i];
    text[i] = 0;
    NxRendMessageBox(Window, L"Longblog", i ? text : L"The Longblog server did not answer.", Caption, MB_OK);
}
