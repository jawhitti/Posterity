/* Longblog's streaming agent: a nexus agent that plays the newest subscriber-only entry
   in a trusted window, one word at a time, as the server sends it, when the Play
   button is pressed. Like the reader it
   gets a one-time nonce, returns a quote from the nexus over it

       quote length (4) | quote | nonce (20)

   and the server answers with the entry's words as UTF-16 text, each followed by a
   space, about four a second.

   The window is the nexus's, but the socket is not: ngshadow makes the Winsock calls
   for the agent, so the words cross Windows as plain text on their way in. Keeping
   them from Windows would take encryption inside the agent, which the SDK leaves to
   the agent to supply. */
#include <nca.h>
#include <expo.h>
#include "http.h"

#define LB_WORD_MAX 64

static VOID *Alloc(ULONG size)
{
    STATUS status;
    return TrustHeapAlloc(TrustGetProcessHeap(), NHEAP_ZERO_MEMORY, size, &status);
}

static const WCHAR Dialog[] =
    L"<FlowPanel Padding=\"4\" Background=\"#ECE9D8\" FontFamily=\"Verdana\" FontSize=\"10pt\">\n"
    L"    <DockPanel>\n"
    L"        <FlowPanel Margin=\"2\" Dock=\"Top\">\n"
    L"            <Text Margin=\"5,10,5,5\" Width=\"400\">Longblog: streaming for subscribers</Text>\n"
    L"        </FlowPanel>\n"
    L"        <TextBox Margin=\"5\" ID=\"Word\" Width=\"480\" Height=\"60\" FontSize=\"28pt\" Dock=\"Top\"/>\n"
    L"        <TextBox Margin=\"5\" ID=\"Entries\" Width=\"480\" Height=\"240\" Dock=\"Top\"/>\n"
    L"        <FlowPanel Margin=\"2\" Dock=\"Top\">\n"
    L"            <Button Margin=\"3\" ID=\"Play\">Play</Button>\n"
    L"            <Button Margin=\"3\" ID=\"Close\">Close</Button>\n"
    L"        </FlowPanel>\n"
    L"    </DockPanel>\n"
    L"</FlowPanel>";

static VOID Show(NX_UI_HANDLE Window, CONST WCHAR *Word, CONST WCHAR *Text)
{
    NxRendSetProperty(Window, L"Word", NULL, Word);
    NxRendSetProperty(Window, L"Entries", NULL, Text);
    NxRendDraw(Window, FALSE);
}

/* Shows a refusal, which comes as a line of ASCII. */
static VOID ShowAscii(NX_UI_HANDLE Window, BYTE *Content, ULONG ContentLen, WCHAR *Text, ULONG TextMax)
{
    ULONG i;

    for (i = 0; i < ContentLen && i < TextMax - 1; i++)
        Text[i] = (WCHAR)Content[i];
    Text[i] = 0;
    Show(Window, L"", Text);
}

/* Attests to the server and shows the entry's words in the window as they arrive. */
static VOID Stream(NX_UI_HANDLE Window)
{
    BYTE message[sizeof(ULONG) + sizeof(QUOTE_MESSAGE) + LB_NONCE_LEN];
    BYTE *reply, *content;
    WCHAR *text, word[LB_WORD_MAX];
    ULONG textMax = LB_MAX_REPLY / sizeof(WCHAR);
    ULONG quoteLen = 0, httpStatus = 0, contentLen, got = 0, bodyAt = 0, chars = 0, wordAt = 0, i, n;
    SOCKET s;

    reply = Alloc(LB_MAX_REPLY);
    text = Alloc(LB_MAX_REPLY);
    if (reply == NULL || text == NULL)
        return;

    if (!SUCCESS(HttpRequest("GET", "/Stream.ashx", NULL, 0, reply, LB_MAX_REPLY, &httpStatus, &content, &contentLen))
        || httpStatus != 200 || contentLen != LB_NONCE_LEN) {
        Show(Window, L"", L"The Longblog server did not answer.");
        goto done;
    }
    if (!SUCCESS(QuoteOver(content, LB_NONCE_LEN, message, &quoteLen))
        || quoteLen != sizeof(ULONG) + sizeof(QUOTE_MESSAGE)) {
        Show(Window, L"", L"The nexus did not give a quote.");
        goto done;
    }
    memcpy(message + quoteLen, content, LB_NONCE_LEN);

    s = HttpOpen("POST", "/Stream.ashx", message, quoteLen + LB_NONCE_LEN);
    if (s == INVALID_SOCKET) {
        Show(Window, L"", L"The Longblog server did not answer.");
        goto done;
    }

    /* The server closes the connection after the last word. */
    httpStatus = 0;
    while (got < LB_MAX_REPLY) {
        int r = Exporecv(s, (char *)reply + got, (int)(LB_MAX_REPLY - got), 0);
        if (r == SOCKET_ERROR || r == 0)
            break;
        got += r;

        /* "HTTP/1.0 200 OK", headers, blank line, then the words. */
        if (bodyAt == 0) {
            for (i = 0; i + 4 <= got; i++) {
                if (reply[i] == '\r' && reply[i + 1] == '\n' && reply[i + 2] == '\r' && reply[i + 3] == '\n') {
                    bodyAt = i + 4;
                    break;
                }
            }
            if (bodyAt == 0 || got < 12)
                continue;
            httpStatus = (reply[9] - '0') * 100 + (reply[10] - '0') * 10 + (reply[11] - '0');
        }
        if (httpStatus != 200)
            continue;

        while (bodyAt + (chars + 1) * sizeof(WCHAR) <= got && chars < textMax - 1) {
            text[chars] = (WCHAR)(reply[bodyAt + chars * 2] | (reply[bodyAt + chars * 2 + 1] << 8));
            if (text[chars++] != L' ')
                continue;
            n = chars - 1 - wordAt;
            if (n > LB_WORD_MAX - 1)
                n = LB_WORD_MAX - 1;
            memcpy(word, text + wordAt, n * sizeof(WCHAR));
            word[n] = 0;
            wordAt = chars;
            text[chars] = 0;
            Show(Window, word, text);
        }
    }
    Expoclosesocket(s);

    if (bodyAt == 0)
        Show(Window, L"", L"The Longblog server did not answer.");
    else if (httpStatus != 200)
        ShowAscii(Window, reply + bodyAt, got - bodyAt, text, textMax);

done:
    if (reply)
        TrustHeapFree(TrustGetProcessHeap(), 0, reply);
    if (text)
        TrustHeapFree(TrustGetProcessHeap(), 0, text);
}

/* What the last button asked for. */
#define LB_PLAY  1
#define LB_CLOSE 2

static STATUS PlayHandler(IN NX_UI_HANDLE Document, IN NX_UI_HANDLE Dispatcher, IN CONST WCHAR *ID, IN VOID *Data)
{
    *(ULONG *)Data = LB_PLAY;
    return STATUS_SUCCESS;
}

static STATUS CloseHandler(IN NX_UI_HANDLE Document, IN NX_UI_HANDLE Dispatcher, IN CONST WCHAR *ID, IN VOID *Data)
{
    *(ULONG *)Data = LB_CLOSE;
    return STATUS_SUCCESS;
}

int _cdecl main()
{
    NX_UI_HANDLE window = NULL, dispatch = NULL;
    WCHAR *event = NULL;
    ULONG eventLen = 0;
    ULONG action = 0;
    STATUS status;

    if (!SUCCESS(NxUiInitialize()))
        return 1;
    HttpInit();

    status = NxRendDisplayXML(&window, Dialog, NULL);
    if (SUCCESS(status) && window != NULL)
        status = NxRendSetProperty(window, L"Entries", NULL, L"Press Play to stream the newest subscriber-only entry.");
    if (SUCCESS(status))
        status = NxRendInitDispatcher(window, &dispatch);
    if (SUCCESS(status))
        status = NxRendRegisterEvent(dispatch, L"Play", PlayHandler);
    if (SUCCESS(status))
        status = NxRendRegisterEvent(dispatch, L"Close", CloseHandler);
    if (SUCCESS(status))
        NxRendDraw(window, FALSE);

    while (SUCCESS(status) && action != LB_CLOSE) {
        status = NxRendGetEvent(window, &event, &eventLen);
        if (event) {
            if (SUCCESS(status))
                NxRendDispatchEvent(dispatch, event, &action);
            TrustHeapFree(TrustGetProcessHeap(), 0, event);
            event = NULL;
        }
        if (action == LB_PLAY) {
            action = 0;
            Show(window, L"", L"Connecting to the Longblog server...");
            Stream(window);
        }
    }

    if (dispatch)
        NxRendUninitDispatcher(dispatch);
    if (window)
        NxRendDestroy(window);
    NxUiUninitialize();
    return 0;
}
