# Serial.cpp

A Windows 3.1 modem terminal written in Turbo C++ 3.0 with OWL 1.0, circa 1992. See the [top-level README](../README.md) for its story.

## Running it again

![Two copies of Serial.cpp connected through emulated modems](all-your-base.png)

The posted copy did not compile (`SerData` called `TextOut` with a window handle and no position), and its resource file was lost. With the resources recreated, three lines separate it from a working call, and a fourth makes it able to hang up:

```diff
-		TextOut(HWindow,(LPSTR)Outstring,j);
+		TextOut(hDC,10,y,(LPSTR)Outstring,j);
-		FlushComm(CPort,1);
+			WriteComm(CPort,"\r",1);
-	WriteComm(CPort,"+++ ",4);
+	WriteComm(CPort,"+++",3);
```

`FlushComm(CPort,1)` emptied the receive queue after every read, discarding anything that arrived a moment later, such as a modem's `OK` or `CONNECT`. On a slow line most text arrived before the flush, so it mostly worked. Send wrote typed text without a carriage return, so modem commands such as `ATA` never ran. During a call the modem passes everything through as data, including `ATH`; it returns to command mode only for `+++` followed by a pause, and the space after `+++` in `SendCommand` cancelled the escape, so Modem > Command could not hang up.

The remaining bugs are left in place: the init string writes its terminating NUL to the modem (so the first command after startup is ignored), "The telephone is ringing." is posted with a pointer to a stack buffer, and text is drawn outside `WM_PAINT`, so it runs off the window and vanishes on repaint.

The DOSBox-X log shows each command as the emulated modem received it. The empty `-><-` after each `ATE1 S12=10` is the init string's NUL swallowing the next command, and text sent before the call connects reaches the modem as commands and gets `ERROR`:

![DOSBox-X modem logs for both machines](modem-log.png)

To run it, put a Windows 3.1 installation with Turbo C++ 3.0 for Windows (in `C:\TCWIN`) in `dosbox/a` and a copy in `dosbox/b`, then start both machines from this folder:

```
dosbox-x -conf serial-a.conf
dosbox-x -conf serial-b.conf
```

Each machine has a DOSBox-X emulated modem on COM2. `phonebook.txt` maps 555-1001 to machine A and 555-1002 to machine B. Both configs mount this folder as drive E:. Build `SERIAL.PRJ` in Turbo C++ for Windows on machine A (Compile > Build All); machine B starts `SERIAL.EXE` from E: when Windows loads. Choose COM2 in both, use Send to issue `at` until each modem answers `OK`, Send `atdt5551002` from A (Dial sends `ATDT ` with a space, which the emulated modem's phonebook does not match), and Send `ata` on B when it rings. To hang up, use Modem > Command and click OK on `AT H`.
