/* Longblog's reader agent: a nexus agent that shows the subscriber-only entries
   in a trusted window. The server gives them only to this agent: it hands out a
   one-time nonce, the agent returns a quote from the nexus over it

       quote length (4) | quote | nonce (20)

   and the server answers with the entries as UTF-16 text.

   It also keeps an offline copy of the last entries it was given, for when the
   server can't be reached. The copy sits on the Windows disk in the user's profile,
   %USERPROFILE%\Application Data\Longblog\lbreader.dat (build 4051 doesn't set
   APPDATA), encrypted with a fresh AES key that is sealed to this agent:

       sealed key length (4) | sealed key | text length (4) | encrypted text

   SealNx takes at most 1024 bytes, so it seals the key rather than the text. */
#include <nca.h>
#include <expo.h>
#include "http.h"

#define LB_KEY_LEN   AES_KEYSIZE_128
#define LB_PATH_MAX  260

/* Two ncastub.lib functions the SDK headers don't declare: its random number
   generator, and a call that reads an environment variable of the agent's ngshadow
   process (an Expo request, answered by ngshadow with GetEnvironmentVariableW). */
STATUS TrustGenRandom(ULONG Length, BYTE *Buffer);
DWORD LxpGetEnvironmentVariableW(WCHAR *Name, WCHAR *Buffer, DWORD Size);

/* Puts %USERPROFILE%\Application Data\Longblog in Folder and the copy's path in File. The agent knows the
   user only through ngshadow's environment, which Windows sets. */
static BOOL CopyPaths(WCHAR *Folder, WCHAR *File)
{
    DWORD len = LxpGetEnvironmentVariableW(L"USERPROFILE", Folder, LB_PATH_MAX);

    if (len == 0 || len >= LB_PATH_MAX
        || !SUCCESS(StringCchCatW(Folder, LB_PATH_MAX, L"\\Application Data\\Longblog"))
        || !SUCCESS(StringCchCopyW(File, LB_PATH_MAX, Folder))
        || !SUCCESS(StringCchCatW(File, LB_PATH_MAX, L"\\lbreader.dat")))
        return FALSE;
    return TRUE;
}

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

/* Writes Len bytes of Text to the copy's file, encrypted, with the key sealed to this agent. */
static VOID SaveCopy(WCHAR *Text, ULONG Len)
{
    BYTE key[LB_KEY_LEN], *file;
    ULONG sealedLen = 0, cipherLen = (Len / AES_BLOCKLEN + 1) * AES_BLOCKLEN, at;
    WCHAR folder[LB_PATH_MAX], path[LB_PATH_MAX];
    DWORD written;
    EXPO_HANDLE h;

    if (!CopyPaths(folder, path))
        return;
    ExpoCreateDirectoryW(folder, NULL);   /* fails harmlessly if it's already there */
    if (TrustGenRandom(sizeof(key), key) < 0
        || SealNx(sizeof(key), key, 0, NULL, &sealedLen, NULL) != STATUS_BUFFER_TOO_SMALL)
        return;
    file = Alloc(2 * sizeof(ULONG) + sealedLen + cipherLen);
    if (file == NULL)
        return;

    at = sizeof(ULONG);
    if (SUCCESS(SealNx(sizeof(key), key, 0, NULL, &sealedLen, file + at))) {
        memcpy(file, &sealedLen, sizeof(ULONG));
        at += sealedLen;
        memcpy(file + at, &Len, sizeof(ULONG));
        at += sizeof(ULONG);
        if (SUCCESS(AESEncrypt(sizeof(key), key, Len, (BYTE *)Text, &cipherLen, file + at))) {
            h = ExpoCreateFileW(path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
            if (h != INVALID_HANDLE_VALUE) {
                ExpoWriteFile(h, file, at + cipherLen, &written, NULL);
                ExpoCloseHandle(h);
            }
        }
    }
    memset(key, 0, sizeof(key));
    TrustHeapFree(TrustGetProcessHeap(), 0, file);
}

/* Reads the copy's file back into Text (zero-terminated UTF-16). Fails if there is no
   copy, or if it was sealed to some other agent. */
static STATUS LoadCopy(WCHAR *Text, ULONG TextMax)
{
    BYTE key[LB_KEY_LEN], digest[MAX_DIGEST_LEN], *file = NULL, *plain = NULL;
    ULONG fileLen, sealedLen, textLen, keyLen = sizeof(key), digestLen = sizeof(digest), plainLen;
    WCHAR folder[LB_PATH_MAX], path[LB_PATH_MAX];
    DWORD read;
    EXPO_HANDLE h;
    STATUS status = STATUS_FAILURE;

    if (!CopyPaths(folder, path))
        return status;
    h = ExpoCreateFileW(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE)
        return status;
    fileLen = ExpoGetFileSize(h, NULL);
    if (fileLen > 2 * sizeof(ULONG) && fileLen < 2 * LB_MAX_REPLY)
        file = Alloc(fileLen);
    if (file == NULL || !ExpoReadFile(h, file, fileLen, &read, NULL) || read != fileLen)
        goto done;

    memcpy(&sealedLen, file, sizeof(ULONG));
    if (sealedLen > fileLen - 2 * sizeof(ULONG))
        goto done;
    memcpy(&textLen, file + sizeof(ULONG) + sealedLen, sizeof(ULONG));
    status = UnSealNx(sealedLen, file + sizeof(ULONG), &keyLen, key, &digestLen, digest);
    if (!SUCCESS(status))
        goto done;

    plainLen = fileLen - 2 * sizeof(ULONG) - sealedLen;
    plain = Alloc(plainLen);
    status = STATUS_FAILURE;
    if (plain == NULL || textLen > plainLen)
        goto done;
    status = AESDecrypt(keyLen, key, plainLen, file + 2 * sizeof(ULONG) + sealedLen, &plainLen, plain);
    if (SUCCESS(status)) {
        textLen /= sizeof(WCHAR);
        if (textLen > TextMax - 1)
            textLen = TextMax - 1;
        memcpy(Text, plain, textLen * sizeof(WCHAR));
        Text[textLen] = 0;
    }

done:
    memset(key, 0, sizeof(key));
    if (plain)
        TrustHeapFree(TrustGetProcessHeap(), 0, plain);
    if (file)
        TrustHeapFree(TrustGetProcessHeap(), 0, file);
    ExpoCloseHandle(h);
    return status;
}

/* Puts the offline copy in Text, after a note saying it is one (the trusted text box
   shows line breaks as boxes, so the note shares the first line). Leaves Text alone if
   there is no copy this agent can open. */
static VOID ShowCopy(WCHAR *Text, ULONG TextMax)
{
    static const WCHAR Note[] = L"[Offline copy: the Longblog server did not answer.]  ";
    ULONG at = sizeof(Note) / sizeof(WCHAR) - 1;

    if (TextMax > at && SUCCESS(LoadCopy(Text + at, TextMax - at)))
        memcpy(Text, Note, at * sizeof(WCHAR));
}

/* Fetches the entries into Text (zero-terminated UTF-16) and saves an offline copy.
   If the server doesn't answer, Text gets the offline copy instead. On failure Text says why. */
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
        || httpStatus != 200 || contentLen != LB_NONCE_LEN) {
        ShowCopy(Text, TextMax);
        goto done;
    }

    if (!SUCCESS(QuoteOver(content, LB_NONCE_LEN, message, &quoteLen))
        || quoteLen != sizeof(ULONG) + sizeof(QUOTE_MESSAGE)) {
        StringCchCopyW(Text, TextMax, L"The nexus did not give a quote.");
        goto done;
    }
    memcpy(message + quoteLen, content, LB_NONCE_LEN);

    if (!SUCCESS(HttpRequest("POST", "/Subscriber.ashx", message, quoteLen + LB_NONCE_LEN,
                             reply, LB_MAX_REPLY, &httpStatus, &content, &contentLen))) {
        ShowCopy(Text, TextMax);
        goto done;
    }

    if (httpStatus == 200) {
        chars = contentLen / sizeof(WCHAR);
        if (chars > TextMax - 1)
            chars = TextMax - 1;
        memcpy(Text, content, chars * sizeof(WCHAR));
        Text[chars] = 0;
        SaveCopy(Text, chars * sizeof(WCHAR));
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
