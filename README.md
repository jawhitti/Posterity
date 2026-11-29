# Posterity
Old bits of code and whatnot.

###Serial.cpp###
Circa 1992 I was a budding C++ developer wanted to write a game that you could play remotely with your friends and of course to do that you needed a **modem**. Serial.cpp was my foray into that world using the Borland OWL framework. It performed basic RS232 communication with the modem. I did eventually write a little "tank" game that never worked very well all while managing to get bad grades in class.  Serial.cpp is how I met some of my friends though - I wandered down the hall and said "hey, do you have a modem?  Can I put this floppy into your computer and run it?"

I forgot all about this but recently I found it archived online at some random website.  At the moment this is the oldest bit of code of mine in my possession.  I wish I still had the code to COMSpy which I wrote in '99 while listening to Santana - Smooth.  If anyone has a copy I would appreciate it.


#### Running Serial.cpp again

![Two copies of Serial.cpp connected through emulated modems](all-your-base.png)

The posted copy did not compile (`SerData` called `TextOut` with a window handle and no position), and its resource file was lost. With the resources recreated, three lines separate it from a working call:

```diff
-		TextOut(HWindow,(LPSTR)Outstring,j);
+		TextOut(hDC,10,y,(LPSTR)Outstring,j);
-		FlushComm(CPort,1);
+			WriteComm(CPort,"\r",1);
```

`FlushComm(CPort,1)` emptied the receive queue after every read, discarding anything that arrived a moment later, such as a modem's `OK` or `CONNECT`. On a slow line most text arrived before the flush, so it mostly worked. Send wrote typed text without a carriage return, so modem commands such as `ATA` never ran.

The remaining bugs are left in place: the init string writes its terminating NUL to the modem (so the first command after startup is ignored), `SendCommand` sends `"+++ "` with a trailing space (so it never escapes to command mode), "The telephone is ringing." is posted with a pointer to a stack buffer, and text is drawn outside `WM_PAINT`, so it runs off the window and vanishes on repaint.

The DOSBox-X log shows each command as the emulated modem received it. The empty `-><-` after each `ATE1 S12=10` is the init string's NUL swallowing the next command, and text sent before the call connects reaches the modem as commands and gets `ERROR`:

![DOSBox-X modem logs for both machines](modem-log.png)

To run it, put a Windows 3.1 installation with Turbo C++ 3.0 for Windows (in `C:\TCWIN`) in `dosbox/a` and a copy in `dosbox/b`, then start both machines from this folder:

```
dosbox-x -conf serial-a.conf
dosbox-x -conf serial-b.conf
```

Each machine has a DOSBox-X emulated modem on COM2. `phonebook.txt` maps 555-1001 to machine A and 555-1002 to machine B. Both configs mount this folder as drive E:. Build `SERIAL.PRJ` in Turbo C++ for Windows on machine A (Compile > Build All); machine B starts `SERIAL.EXE` from E: when Windows loads. Choose COM2 in both, use Send to issue `at` until each modem answers `OK`, Send `atdt5551002` from A (Dial sends `ATDT ` with a space, which the emulated modem's phonebook does not match), and Send `ata` on B when it rings.

### Wumpus

Hunt the Wumpus for Windows 3.1, written in Turbo C++ 3.0 with OWL 1.0 shortly after Serial.cpp. The cave is a 10x10 grid of 32x32-pixel cells joined by tunnels that twist left or right; the hero starts near the centre, blood spots warn of the wumpus nearby, and green cells warn of slime pits. Arrow keys move and F2 starts a new game.

Only `WUMPUS.CPP` and `WUMPUS.HPP` survived. `WUMPUS.RC` (menu, accelerators and bitmap names) is recreated from the identifiers in the code, and `makebmp.py` draws the 16-colour tile bitmaps it names. The history in `Wumpus/` starts with the two original files as found.

To build it, open `WUMPUS.PRJ` in Turbo C++ for Windows 3.0 and choose Compile > Build All. The project file expects Turbo C++ to be installed in `C:\TCWIN`.
