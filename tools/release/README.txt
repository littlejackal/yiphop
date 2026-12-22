yiphop VERSION - tester build for SGI IRIX 6.5
==============================================

Thank you for testing yiphop. This is an early build: expect bugs, and
back up any project before you open it here.

yiphop is a music tracker built from the source of the Polyend Tracker
Community Edition, aiming for parity with the original Tracker in sound
and workflow. It is not affiliated with Polyend. Run "yiphop --about" for
more on the goal and the current state.


What you need
-------------
- IRIX 6.5 with a MIPS IV processor (R5000, R8000, R10000 or later).
  Built and tested on a Tezro with 6.5.30; the Octane, the O2 and older
  6.5 releases are untested, so tell us how it goes.
- A 24-bit X display (the console, or a remote X server).
- Nothing else: no SGUG or freeware packages are needed.


Installing
----------
There are two packages with the same program. Use one of them.

The .tardist, for Software Manager or inst, as root:
       inst -f yiphop-*.tardist
   puts the program in /usr/bin/yiphop, this file in /usr/share/yiphop/ and
   an icon on the MediaTools page of the Icon Catalog (log out and in again
   to see it). Start it from there, or type yiphop. "versions remove yiphop" (as root) removes it;
   your projects and settings stay.

The .tar.gz, to run from any folder without root:
1. Unpack the package:
       gzip -dc yiphop-*.tar.gz | tar xf -
2. Allow core files, so a crash leaves something we can debug (csh/tcsh):
       limit coredumpsize unlimited
3. Start it:
       cd yiphop-*-irix-n32
       ./yiphop

The first start creates ~/Documents/Y/ with Projects, Samples, Exports
(rendered WAVs) and MOD (MOD and IT files), and ~/.yiphop, a hidden data
folder for settings and the Tracker's System files. Copy Tracker
projects into ~/Documents/Y/Projects/ (straight from a Tracker SD card
is fine). To use other folders, edit the folders. lines in
~/.yiphop/.config.set and restart yiphop.

A demo project may come beside the package (yiphop-demo-*.tar.gz). To
install it (before or after the first start):
       mkdir -p ~/Documents/Y/Projects && cd ~/Documents/Y/Projects
       gzip -dc PATH/yiphop-demo-*.tar.gz | tar xf -
Then open it in yiphop with File > Open.

Useful options: --help lists them all. --audio-latency 80 queues more
sound if you hear dropouts. --version shows exactly which build you have.


Using it
--------
The screen and the panel of buttons under it work like the Tracker's
front panel: click the controls, or use the keyboard (the panel prints
each key on its control). Quit with Ctrl+Q; the project is saved on quit.

Keys
  Pads (four rows of 12):  1 2 3 4 5 6 7 8 9 0 - =
                           q w e r t y u i o p [ ]
                           a s d f g h j k l ; ' \
                           z x c v b n m , . /  Home End
  F1-F8        the eight buttons under the screen (or click the bar)
  arrows       Left, Right, Up, Down
  Shift        Shift            Space     Play
  Return       Rec              Tab       Insert
  Backspace    Delete           Ctrl+C    Copy
  F9, F10      Fx1, Fx2
  Encoder      mouse wheel, Page Up / Page Down, or Alt+Up / Alt+Down
  Shift+Copy pastes, Shift+Insert is Home, Shift+Delete is Backspace.

  Mode buttons, with Alt:
  Alt+P Pattern   Alt+S Song      Alt+N Note      Alt+I Instr
  Alt+1 Fx1       Alt+2 Fx2       Alt+A Params    Alt+O Performance
  Alt+F File      Alt+C Config    Alt+M Master    Alt+L Sample load
  Alt+Y Sample play  Alt+E Sample edit  Alt+R Sample rec

The file browsers also show a folder "Home": your home directory, so
projects and samples anywhere under it can be reached.


What to try
-----------
- Open your own Tracker projects, play them, and compare with how they
  sound on a Tracker if you have one.
- Edit patterns, instruments and the song; save; reopen.
- Export (File > Export) and listen to the WAV files, in
  ~/Documents/Y/Exports/.
- Anything you would do on a Tracker. Tell us where it behaves differently.
- Leave it playing for a while and listen for dropouts (clicks or gaps).


When something goes wrong
-------------------------
yiphop writes a log in ~/.yiphop/Logs/:
  yiphop.log       this run (yiphop.log.1 is the run before)
  crash-*.txt      a short report for each crash

After a crash, the system also writes a file called "core" in the folder
you started yiphop from (if core files are allowed, see step 2).

To send a report, make one archive of the logs, any crash reports and the
core, and send it with a few lines on what you were doing:
    cd ~/.yiphop
    tar cf - Logs | gzip > yiphop-report.tar.gz
If there is a core file, add it (it can be large; compress it):
    gzip -c core > core.gz

Please include the output of "yiphop --version" ("./yiphop --version" from
the .tar.gz) and the machine you
used (for example "hinv | head -20").


Files in this package
---------------------
  yiphop        the program (it carries the System files it needs)
  README.txt    this file
  LICENSE       the license (MIT)
  NOTICE.md     credits and notices
