# Longblog

A minimal blog engine (a blog, entries with an optional image, comments) built on WinFS in Windows Longhorn build 4051,
the PDC 2003 preview. The schema (`Longblog.xml`), the ObjectSpaces mapping file (`WinFS_API_Mapping.xml`) and the item
classes (`Longblog.cs`) are written by hand; the build has no generator for them. `web/` holds the pages and a small
ASP.NET host.

## Running

On Windows Longhorn build 4051 (PDC 2003), as Administrator, from this folder:

```
RUN.BAT
```

The blog is at http://localhost:8080/.

Write-up: [Where did WinFS go?](https://strangequery.com/jasonw/winfs2003/)
