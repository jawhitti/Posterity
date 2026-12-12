/* Longblog's reader agent: a nexus agent that shows the subscriber-only entries
   in a trusted window. The server gives them only to this agent: it hands out a
   one-time nonce, the agent returns a quote from the nexus over it

       quote length (4) | quote | nonce (20)

   and the server answers with the entries as UTF-16 text. */
#include <nca.h>
#include <expo.h>
#include "http.h"

static VOID *Alloc(ULONG size)
{
    STATUS status;
    return TrustHeapAlloc(TrustGetProcessHeap(), NHEAP_ZERO_MEMORY, size, &status);
}

static const WCHAR Dialog[] =
    L"<FlowPanel Padding=\"4\" Background=\"#ECE9D8\" FontFamily=\"Verdana\" FontSize=\"10pt\">\n"
    L"    <DockPanel>\n"
    L"        <FlowPanel Margin=\"2\" Dock=\"Top\">\n"
    L"            <Text Margin=\"5,10,5,5\" Width=\"400\">Longblog: for subscribers only</Text>\n"
    L"        </FlowPanel>\n"
    L"        <TextBox Margin=\"5\" ID=\"Entries\" Width=\"480\" Height=\"300\" Dock=\"Top\"/>\n"
    L"        <FlowPanel Margin=\"2\" Dock=\"Top\">\n"
    L"            <Button Margin=\"3\" ID=\"Close\">Close</Button>\n"
    L"        </FlowPanel>\n"
    L"    </DockPanel>\n"
    L"</FlowPanel>";

/* Fetches the entries into Text (zero-terminated UTF-16). On failure Text says why. */
static VOID Fetch(WCHAR *Text, ULONG TextMax)
{
    BYTE message[sizeof(ULONG) + sizeof(QUOTE_MESSAGE) + LB_NONCE_LEN];
    BYTE *reply, *content;
    ULONG quoteLen = 0, httpStatus, contentLen, i, chars;

    StringCchCopyW(Text, TextMax, L"The Longblog server did not answer.");
    reply = Alloc(LB_MAX_REPLY);
    if (reply == NULL)
        return;

    if (!SUCCESS(HttpRequest("GET", "/Subscriber.ashx", NULL, 0, reply, LB_MAX_REPLY, &httpStatus, &content, &contentLen))
        || httpStatus != 200 || contentLen != LB_NONCE_LEN)
        goto done;

    if (!SUCCESS(QuoteOver(content, LB_NONCE_LEN, message, &quoteLen))
        || quoteLen != sizeof(ULONG) + sizeof(QUOTE_MESSAGE)) {
        StringCchCopyW(Text, TextMax, L"The nexus did not give a quote.");
        goto done;
    }
    memcpy(message + quoteLen, content, LB_NONCE_LEN);

    if (!SUCCESS(HttpRequest("POST", "/Subscriber.ashx", message, quoteLen + LB_NONCE_LEN,
                             reply, LB_MAX_REPLY, &httpStatus, &content, &contentLen)))
        goto done;

    if (httpStatus == 200) {
        chars = contentLen / sizeof(WCHAR);
        if (chars > TextMax - 1)
            chars = TextMax - 1;
        memcpy(Text, content, chars * sizeof(WCHAR));
        Text[chars] = 0;
    } else {
        /* a refusal comes as a line of ASCII */
        for (i = 0; i < contentLen && i < TextMax - 1; i++)
            Text[i] = (WCHAR)content[i];
        Text[i] = 0;
    }

done:
    TrustHeapFree(TrustGetProcessHeap(), 0, reply);
}

static STATUS CloseHandler(IN NX_UI_HANDLE Document, IN NX_UI_HANDLE Dispatcher, IN CONST WCHAR *ID, IN VOID *Data)
{
    *(PBOOL)Data = TRUE;
    return STATUS_SUCCESS;
}

int _cdecl main()
{
    NX_UI_HANDLE window = NULL, dispatch = NULL;
    WCHAR *event = NULL, *text;
    ULONG eventLen = 0, textMax = LB_MAX_REPLY / sizeof(WCHAR);
    BOOL done = FALSE;
    STATUS status;

    if (!SUCCESS(NxUiInitialize()))
        return 1;
    HttpInit();

    text = Alloc(textMax * sizeof(WCHAR));
    if (text == NULL)
        return 1;
    Fetch(text, textMax);

    status = NxRendDisplayXML(&window, Dialog, NULL);
    if (SUCCESS(status) && window != NULL)
        status = NxRendSetProperty(window, L"Entries", NULL, text);
    if (SUCCESS(status))
        status = NxRendInitDispatcher(window, &dispatch);
    if (SUCCESS(status))
        status = NxRendRegisterEvent(dispatch, L"Close", CloseHandler);
    if (SUCCESS(status))
        NxRendDraw(window, FALSE);

    while (SUCCESS(status) && !done) {
        status = NxRendGetEvent(window, &event, &eventLen);
        if (event) {
            if (SUCCESS(status))
                NxRendDispatchEvent(dispatch, event, &done);
            TrustHeapFree(TrustGetProcessHeap(), 0, event);
            event = NULL;
        }
    }

    if (dispatch)
        NxRendUninitDispatcher(dispatch);
    if (window)
        NxRendDestroy(window);
    TrustHeapFree(TrustGetProcessHeap(), 0, text);
    NxUiUninitialize();
    return 0;
}
