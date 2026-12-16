/* HTTP to the Longblog web server from inside the nexus. */
#ifndef LB_HTTP_H
#define LB_HTTP_H

#define LB_NONCE_LEN 20
#define LB_MAX_REPLY 16384

STATUS HttpInit(void);

/* Sends one request to localhost:8080 and reads the whole reply into Reply.
   Content points at the reply's body inside Reply. */
STATUS HttpRequest(const char *Verb, const char *Path, BYTE *Body, ULONG BodyLen,
                   BYTE *Reply, ULONG ReplyMax, ULONG *HttpStatus, BYTE **Content, ULONG *ContentLen);

/* Connects to localhost:8080 and sends one request. The caller reads the reply from the
   socket as it arrives and closes it. */
SOCKET HttpOpen(const char *Verb, const char *Path, BYTE *Body, ULONG BodyLen);

/* A quote from the nexus over SHA-1(Data), ready to send: quote length, quote. */
STATUS QuoteOver(BYTE *Data, ULONG DataLen, BYTE *Out, ULONG *OutLen);

/* Shows a reply's body (ASCII) in a trusted message box. */
VOID ShowReply(NX_UI_HANDLE Window, CONST WCHAR *Caption, BYTE *Content, ULONG ContentLen);

#endif
