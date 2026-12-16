#!/bin/sh
# Builds Longblog's Palladium pieces on macOS with clang and lld-link:
#   out/lbcomment.exe, out/lbreader.exe, out/lbstream.exe   nexus agents (ncastub.lib only, base 0x01000000)
#   out/lbquote.dll                       VerifyQuote for the web server
# Needs the NGSCB SDK and the Longhorn SDK's Win32 headers and libraries, which
# are Microsoft's and not in this repository:
#   NGSDK=<ngsdk>  with inc/ and lib/        (ncastub.lib, verifyquote.lib)
#   WINSDK=<sdk>   with include/, crt/, lib/
#   SHIM=<dir>     a clang-friendly interlock.h, in place of the SDK's
set -e
B="$(cd "$(dirname "$0")" && pwd)"
: "${NGSDK:?}" "${WINSDK:?}" "${SHIM:?}"
mkdir -p "$B/out" "$B/obj"
cd "$B/obj"

agent() {   # agent <name>: <name>.c + http.c
    rm -f ./*.obj
    clang --driver-mode=cl --target=i386-pc-windows-msvc /c /X \
        /I"$SHIM" /I"$NGSDK/inc" /DWIN32 /DNDEBUG /D_CONSOLE \
        /Gz /GS- /Od /W3 /Zl -Wno-incompatible-pointer-types -Wno-everything ../$1.c ../http.c
    lld-link /out:"$B/out/$1.exe" /machine:x86 /subsystem:console /nodefaultlib \
        /base:0x01000000 /fixed /libpath:"$NGSDK/lib" ncastub.lib ./*.obj
}
agent lbcomment
agent lbreader
agent lbstream

# lbquote.dll. verifyquote.lib needs two 64-bit arithmetic helpers that
# Longhorn 4051's msvcrt.dll doesn't export; helpers.c supplies them.
rm -f ./*.obj
mkdir -p inc
cp "$NGSDK/inc/verifyquote.h" "$NGSDK/inc/attest.h" inc/
clang --driver-mode=cl --target=i386-pc-windows-msvc /c \
    /Iinc /I"$WINSDK/include" /I"$WINSDK/crt" /DWIN32 /DNDEBUG \
    /D_interlockedbittestandset=lh_interlockedbittestandset \
    /D_interlockedbittestandreset=lh_interlockedbittestandreset \
    /Gz /GS- /Od /Zl -fms-extensions -fms-compatibility -Wno-everything ../lbquote.c ../helpers.c
printf 'LIBRARY msvcrt.dll\nEXPORTS\nmemcmp\nmemcpy\nmemset\n' > msvcrt.def
lld-link /lib /def:msvcrt.def /machine:x86 /out:msvcrt.lib
lld-link /dll /out:"$B/out/lbquote.dll" /machine:x86 /nodefaultlib /noentry \
    /libpath:"$WINSDK/lib" /libpath:"$NGSDK/lib" \
    kernel32.lib advapi32.lib verifyquote.lib msvcrt.lib ./*.obj
ls -la "$B/out"
