# Wumpus

Hunt the Wumpus for Windows 3.1, written in Turbo C++ 3.0 with OWL 1.0 shortly after Serial.cpp. The cave is a 10x10 grid of 32x32-pixel cells joined by tunnels that twist left or right; the hero starts near the centre, blood spots warn of the wumpus nearby, and green cells warn of slime pits. Arrow keys move and F2 starts a new game.

Only `WUMPUS.CPP` and `WUMPUS.HPP` survived. `WUMPUS.RC` (menu, accelerators and bitmap names) is recreated from the identifiers in the code, and `makebmp.py` draws the 16-colour tile bitmaps it names. The history in `Wumpus/` starts with the two original files as found.

To build it, open `WUMPUS.PRJ` in Turbo C++ for Windows 3.0 and choose Compile > Build All. The project file expects Turbo C++ to be installed in `C:\TCWIN`.
