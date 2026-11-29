# Wumpus

I wrote a Hunt the Wumpus game in about 1993. Some of the very first C/C++ code I ever wrote, using Turbo C++ for Windows. For a short period of time this game had a devoted fan base of… one. My friend Sally used to come by and play it in the evenings. So in 1993 there were more people playing Wumpus than Wordle. Take that, NYT.

Recently I found remnants of the game on an old hard drive. Clearly I needed to get it running again so I could reclaim my title. But it didn't look straightforward. Turbo C++ in 1993 was a little… weird. C++ wasn't really standardized yet. The code relies on an early version of Borland OWL. And somehow I had lost all the .rc files; all I had was a .cpp and a .hpp file (hah! That fad didn't last long!). Bottom line, I wasn't going to just load this into VS Code and throw it at cl or gcc. This would take a bit of effort.

I fired up DOSBox on my Mac and installed Windows 95 and then Turbo C++. Which was kind of funny, because for various reasons Turbo C++ took about the same amount of time to install as it did from floppies in 1993. Claude volunteered to recreate the .rc files and got most of them right the first time.

And then it just worked. Apparently I saved an early build, because this version doesn't fail you for traversing a slime pit or the Wumpus, and I know I had multiple difficulty levels at some point.
