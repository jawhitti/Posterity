/* Longblog's comment agent: a nexus agent that takes a comment in a trusted
   window and posts it to the Longblog server with a quote from the nexus.

   The server hands out a one-time nonce. The agent asks the nexus to quote the
   SHA-1 of nonce + author + comment, so the quote says which agent sent exactly
   this comment, and can't be used again. What goes to the server:

       quote length (4) | quote | nonce (20) | author length (4) | author | comment length (4) | comment

   Lengths are in bytes; the text is UTF-16. */
#include <nca.h>
#include <expo.h>
#include "http.h"

static VOID *Alloc(ULONG size)
{
    STATUS status;
    return TrustHeapAlloc(TrustGetProcessHeap(), NHEAP_ZERO_MEMORY, size, &status);
}

#define MAX_TEXT 2000    /* characters in a comment */
#define MAX_NAME 100

static const WCHAR Dialog[] =
    L"<FlowPanel Padding=\"4\" Background=\"#ECE9D8\" FontFamily=\"Verdana\" FontSize=\"10pt\">\n"
    L"    <DockPanel>\n"
    L"        <FlowPanel Margin=\"2\" Dock=\"Top\">\n"
    L"            <Text Margin=\"5,10,5,5\" Width=\"400\">Your name:</Text>\n"
    L"            <TextBox Margin=\"5\" ID=\"Author\" Width=\"250\"></TextBox>\n"
    L"        </FlowPanel>\n"
    L"        <FlowPanel Margin=\"2\" Dock=\"Top\">\n"
    L"            <Text Margin=\"5,10,5,5\" Width=\"400\">Comment:</Text>\n"
    L"            <TextBox Margin=\"5\" ID=\"Comment\" Width=\"400\" Height=\"120\"></TextBox>\n"
    L"        </FlowPanel>\n"
    L"        <FlowPanel Margin=\"2\" Dock=\"Top\">\n"
    L"            <Button Margin=\"3\" ID=\"Post\">Post comment</Button>\n"
    L"            <Button Margin=\"3\" ID=\"Cancel\">Cancel</Button>\n"
    L"        </FlowPanel>\n"
    L"    </DockPanel>\n"
    L"</FlowPanel>";

static ULONG PutText(BYTE *at, CONST WCHAR *text)
{
    ULONG bytes = (ULONG)wcslen(text) * sizeof(WCHAR);
    memcpy(at, &bytes, sizeof(ULONG));
    memcpy(at + sizeof(ULONG), text, bytes);
    return sizeof(ULONG) + bytes;
}

static STATUS Post(NX_UI_HANDLE Window, CONST WCHAR *Author, CONST WCHAR *Comment)
{
    STATUS status;
    BYTE *message = NULL, *reply = NULL, *content, *fields;
    ULONG messageMax, quoteLen = 0, fieldsLen, httpStatus, contentLen;

    messageMax = sizeof(ULONG) + sizeof(QUOTE_MESSAGE) + LB_NONCE_LEN
               + 2 * sizeof(ULONG) + (MAX_NAME + MAX_TEXT) * sizeof(WCHAR);
    message = Alloc(messageMax);
    reply = Alloc(LB_MAX_REPLY);
    if (message == NULL || reply == NULL) {
        status = STATUS_FAILURE;
        goto done;
    }

    status = HttpRequest("GET", "/Comment.ashx", NULL, 0, reply, LB_MAX_REPLY, &httpStatus, &content, &contentLen);
    if (!SUCCESS(status) || httpStatus != 200 || contentLen != LB_NONCE_LEN) {
        ShowReply(Window, L"Comment not posted", NULL, 0);
        status = STATUS_FAILURE;
        goto done;
    }

    /* The quote has a fixed size, so the fields can be laid out after it first. */
    fields = message + sizeof(ULONG) + sizeof(QUOTE_MESSAGE);
    memcpy(fields, content, LB_NONCE_LEN);
    fieldsLen = LB_NONCE_LEN;
    fieldsLen += PutText(fields + fieldsLen, Author);
    fieldsLen += PutText(fields + fieldsLen, Comment);

    status = QuoteOver(fields, fieldsLen, message, &quoteLen);
    if (!SUCCESS(status) || quoteLen != sizeof(ULONG) + sizeof(QUOTE_MESSAGE)) {
        NxRendMessageBox(Window, L"Longblog", L"The nexus did not give a quote.", L"Comment not posted", MB_OK);
        status = STATUS_FAILURE;
        goto done;
    }

    status = HttpRequest("POST", "/Comment.ashx", message, quoteLen + fieldsLen,
                         reply, LB_MAX_REPLY, &httpStatus, &content, &contentLen);
    if (!SUCCESS(status) || httpStatus != 200) {
        ShowReply(Window, L"Comment not posted", content, contentLen);
        status = STATUS_FAILURE;
        goto done;
    }
    NxRendMessageBox(Window, L"Longblog", L"Your comment was posted.", L"Longblog", MB_OK);

done:
    if (message)
        TrustHeapFree(TrustGetProcessHeap(), 0, message);
    if (reply)
        TrustHeapFree(TrustGetProcessHeap(), 0, reply);
    return status;
}

static STATUS PostHandler(IN NX_UI_HANDLE Document, IN NX_UI_HANDLE Dispatcher, IN CONST WCHAR *ID, IN VOID *Data)
{
    WCHAR *author = NULL, *comment = NULL;
    PBOOL done = (PBOOL)Data;

    NxRendDispatchGetProperty(Dispatcher, L"Author", NULL, &author);
    NxRendDispatchGetProperty(Dispatcher, L"Comment", NULL, &comment);

    if (author == NULL || wcslen(author) == 0 || wcslen(author) > MAX_NAME)
        NxRendMessageBox(Document, L"Longblog", L"Enter your name.", L"Longblog", MB_OK);
    else if (comment == NULL || wcslen(comment) == 0 || wcslen(comment) > MAX_TEXT)
        NxRendMessageBox(Document, L"Longblog", L"Enter a comment.", L"Longblog", MB_OK);
    else if (SUCCESS(Post(Document, author, comment)))
        *done = TRUE;

    if (author)
        TrustHeapFree(TrustGetProcessHeap(), 0, author);
    if (comment)
        TrustHeapFree(TrustGetProcessHeap(), 0, comment);
    return STATUS_SUCCESS;
}

static STATUS CancelHandler(IN NX_UI_HANDLE Document, IN NX_UI_HANDLE Dispatcher, IN CONST WCHAR *ID, IN VOID *Data)
{
    *(PBOOL)Data = TRUE;
    return STATUS_SUCCESS;
}

int _cdecl main()
{
    NX_UI_HANDLE window = NULL, dispatch = NULL;
    WCHAR *event = NULL;
    ULONG eventLen = 0;
    BOOL done = FALSE;
    STATUS status;

    if (!SUCCESS(NxUiInitialize()))
        return 1;
    HttpInit();

    status = NxRendDisplayXML(&window, Dialog, NULL);
    if (SUCCESS(status) && window != NULL)
        status = NxRendInitDispatcher(window, &dispatch);
    if (SUCCESS(status))
        status = NxRendRegisterEvent(dispatch, L"Post", PostHandler);
    if (SUCCESS(status))
        status = NxRendRegisterEvent(dispatch, L"Cancel", CancelHandler);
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
    NxUiUninitialize();
    return 0;
}
