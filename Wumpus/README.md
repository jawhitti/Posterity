# Wumpus

![Hunt the Wumpus running in Windows 3.11 under DOSBox-X](wumpus.png)

I wrote a Hunt the Wumpus game in about 1993. Some of the very first C/C++ code I ever wrote, using Turbo C++ for Windows. For a short period of time this game had a devoted fan base of… one. My friend Sally used to come by and play it in the evenings. So in 1993 there were more people playing Wumpus than Wordle. Take that, NYT.

Recently I found remnants of the game on an old hard drive. Clearly I needed to get it running again so I could reclaim my title. But it didn't look straightforward. Turbo C++ in 1993 was a little… weird. C++ wasn't really standardized yet. The code relies on an early version of Borland OWL. And somehow I had lost all the .rc files; all I had was a .cpp and a .hpp file (hah! That fad didn't last long!). Bottom line, I wasn't going to just load this into VS Code and throw it at cl or gcc. This would take a bit of effort.

I fired up DOSBox on my Mac and installed Windows 3.11 and then Turbo C++. Which was kind of funny, because for various reasons Turbo C++ took about the same amount of time to install as it did from floppies in 1993. Claude volunteered to recreate the .rc files and got most of them right the first time.

And then it just worked. Apparently I saved an early build, because this version doesn't fail you for traversing a slime pit or the Wumpus, and I know I had multiple difficulty levels at some point.

## Running it in DOSBox-X

1. Install [DOSBox-X](https://dosbox-x.com/) (on a Mac: `brew install dosbox-x`).
2. From WinWorld, download [Windows 3.11](https://winworldpc.com/product/windows-3/311) (the "Microsoft Windows 3.11 (IBM OEM) (3.5-1.44mb)" floppy set) and [Borland Turbo C++ for Windows](https://winworldpc.com/product/turbo-c/1x-win) (the "Borland Turbo CPP For Windows 3.1 (3.5)" floppy set).
3. In this folder, extract the files from every disk image of each set into one folder per product, `install/WIN311` and `install/TCW`, and create an empty `dosbox/c` for the hard disk. `7zz` is 7-Zip (`brew install sevenzip`):

   ```
   mkdir -p install/WIN311 install/TCW dosbox/c
   for f in path/to/windows-3.11/*.img; do 7zz x -y -oinstall/WIN311 "$f"; done
   for f in path/to/turbo-c/*.ima;      do 7zz x -y -oinstall/TCW "$f"; done
   ```

4. Start DOSBox-X with `dosbox-x -conf wumpus.conf`. It mounts `dosbox/c` as C:, `install` as D:, the Turbo C++ files as floppy A:, and this folder as E:.
5. At the `C:\>` prompt, run `D:\WIN311\SETUP` and choose Express Setup. When it finishes, restart DOSBox-X; from then on it starts Windows automatically.
6. In Windows, choose File > Run in Program Manager and run `A:\INSTALL`. Install Turbo C++ to the default `C:\TCWIN`.

## Building

1. Start Turbo C++ for Windows from its Program Manager group.
2. Choose Project > Open Project and open `E:\WUMPUS.PRJ`. The project file expects Turbo C++ in `C:\TCWIN`.
3. Choose Compile > Build All.
4. Run `E:\WUMPUS.EXE` from Program Manager's File > Run. Arrow keys move; F2 starts a new game.
