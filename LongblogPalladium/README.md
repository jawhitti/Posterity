# Longblog on Palladium

[Longblog](../Longblog/), the WinFS blog engine for Windows Longhorn build 4051 (PDC 2003), with features built
on Palladium, the Next-Generation Secure Computing Base preview in the same build:

- **Attested comments.** A comment agent, `lbcomment.exe`, runs in the nexus and takes the comment in a trusted window.
  It sends the comment with a quote from the nexus. The server accepts it only if the quote names the agent it
  trusts, covers the comment as sent, and carries a one-time number the server issued. The page marks such comments
  "(attested)".
- **Subscriber-only entries.** An entry marked for subscribers shows only its title in the browser. A reader agent,
  `lbreader.exe`, sends a quote over a one-time number, and the server answers with the entries' text, which the agent
  shows in a trusted window.
- **Offline copy.** The reader keeps the last entries it was given in `lbreader.dat`, in the user's profile
  (`%USERPROFILE%\Application Data\Longblog`), and shows them when the server doesn't answer. The file is
  encrypted with an AES key sealed to the reader with `SealNx`, so only the same `lbreader.exe` can open it. In build 4051 sealing happens inside `ncastub.lib` with a key compiled
  into the library, so the protection is nominal.
- **Streaming.** A third agent, `lbstream.exe`, attests the same way and plays the newest subscriber-only entry in a
  trusted window one word at a time. `Stream.ashx` sends about four words a second, flushing after each, as plain
  UTF-16 over HTTP; the agent's socket calls are made by `ngshadow.exe` in Windows, so the words cross Windows
  unencrypted.

Schema 1.3 adds `Comment.Agent` (the digest of the agent that sent a comment) and `Entry.Audience`.

## Layout

| Path | What it is |
|---|---|
| `Longblog.xml`, `Longblog.cs`, `WinFS_API_Mapping.xml` | Schema, item classes and ObjectSpaces mapping |
| `web/` | The ASP.NET pages and host. `Attestation.cs` checks quotes; `Comment.ashx`, `Subscriber.ashx` and `Stream.ashx` serve the agents. `lbweb.cs` is the web host, which can send a reply in pieces |
| `palladium/lbcomment.c`, `palladium/lbreader.c`, `palladium/lbstream.c` | The three agents, in C against the nexus API only (`ncastub.lib`) |
| `palladium/http.c` | HTTP and quote helpers shared by the agents |
| `palladium/lbquote.c`, `palladium/helpers.c` | `lbquote.dll`, which exports Microsoft's `VerifyQuote` to the C# server |
| `palladium/build.sh` | Builds the agents and the DLL with clang and lld-link |
| `palladium/AGENT.BAT`, `palladium/LINK.BAT` | Start an agent in the nexus; `LINK.BAT` handles `longblog:` links |
| `install/` | `MAKEMSI.BAT` and `makemsi.vbs` build `LongblogAgents.msi` on Longhorn 4051 with Windows Installer's database API and `makecab`; the package installs the agents in Program Files\Longblog and registers `longblog:` links, and installs only on build 4051 with Palladium set up |

## Building the agents

`palladium/build.sh` needs the NGSCB SDK and the Longhorn SDK's Win32 headers, which are Microsoft's and not in this
repository. See the comments at the top of the script.

## Running

On Windows Longhorn build 4051 with Palladium configured (`ngconfig /config`), USB keyboard and mouse, and the display at
1024x768 in 32-bit colour, as Administrator, from this folder:

```
RUN.BAT
```

`RUN.BAT` installs schema 1.3 (which wipes the store), copies the agents and `lbquote.dll` from `palladium/out/`, and
registers the `longblog:` link type. The blog is at http://localhost:8080/.

Write-up: [Palladium](https://strangequery.com/jasonw/palladium/)
