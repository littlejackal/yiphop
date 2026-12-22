# Desktop keys

How the keyboard and mouse stand in for the Tracker's panel in the desktop
build (src/platforms/posix/HostInput.cpp). The tables below are the default
keys; [Changing the keys](#changing-the-keys) says how to change them.

## Pads

The four letter rows of the keyboard are the four rows of 12 pads:

| Keys | Pads |
|---|---|
| `1 2 3 4 5 6 7 8 9 0 - =` | top row (0-11) |
| `q w e r t y u i o p [ ]` | second row (12-23) |
| `a s d f g h j k l ; ' \` | third row (24-35) |
| `z x c v b n m , . /` Home End | bottom row (36-47) |

Home and End play the last two pads, which the bottom letter row has no
keys for (Fn+Left, Fn+Right on a Mac laptop).

## Buttons

| Key | Button |
|---|---|
| F1-F8 | the eight buttons under the screen (or click the bar under the screen) |
| arrows | Left, Right, Up, Down |
| Shift | Shift |
| Space | Play |
| Return | Rec |
| Tab | Insert |
| Backspace, Delete | Delete |
| Ctrl+C | Copy |
| F9, F10 | Fx1, Fx2 |

Mode buttons, with Alt. **On the Mac, Alt is the Option (⌥) key**, and the
key panel says Option:

| Key | Button | Key | Button |
|---|---|---|---|
| Alt+P | Pattern | Alt+A | Params |
| Alt+S | Song | Alt+O | Performance |
| Alt+N | Note | Alt+F | File |
| Alt+I | Instr | Alt+C | Config |
| Alt+1 | Fx1 | Alt+M | Master |
| Alt+2 | Fx2 | Alt+L | Sample load |
| Alt+G | Game | Alt+Y | Sample play |
| | | Alt+E | Sample edit |
| | | Alt+R | Sample rec |

As on the Tracker, Shift+Copy pastes, Shift+Insert is Home and Shift+Delete
is Backspace. On the Mac, Command works as Ctrl.

The window shows a panel laid out like the Tracker's front with each key
printed on its control; controls light while held and can be clicked
(the left/right half of the encoder turns it down/up). `--no-panel` hides it.

## Encoder

Mouse wheel (or two-finger scrolling), Page Up / Page Down (Fn+Up /
Fn+Down on a Mac laptop), or Alt+Up / Alt+Down (Option on the Mac).

## Changing the keys

The keys come from `.config.kbd` in the data folder (`--keys FILE` names
another file). yiphop writes it with the default keys the first time it
starts; edit it and start yiphop again. One line per control:

```
button.master = alt+x
button.delete = backspace, delete
pad.1 = f11
quit = ctrl+w
```

A line gives that control exactly the keys listed, or `none`. A control
left out keeps its default keys, except any a line gives to another
control. Delete the file to get the defaults back.

- Controls: `pad.1` to `pad.48` (left to right, top row first),
  `button.NAME` for each button (the file lists them all), `encoder.up`,
  `encoder.down` and `quit`.
- Keys: a character as typed (`a`, `1`, `-`, `[`; `comma` for a comma),
  or `space`, `return`, `tab`, `backspace`, `delete`, `escape`, `left`,
  `right`, `up`, `down`, `shift`, `home`, `end`, `pageup`, `pagedown`, `f1`
  to `f12`. Put `alt+` or `ctrl+` in front for Alt (Option on the Mac;
  `option+` means the same) or Ctrl (Command on the Mac works as Ctrl).
- The key panel prints the first key of each control.
- Problems in the file (unknown controls or keys, a key given twice) are
  logged on start and the line or key is skipped.

## Files

The data folder plays the Tracker's SD card. Its root also shows a folder
**Home**, which is your home directory, so the file browsers can reach
projects and samples anywhere under it (Open Project starts in Projects;
go up one level to see Home). **Projects**, **Samples**, **Export**
(rendered WAVs) and **Mod** (MOD and IT files) are `Projects`, `Samples`,
`Exports` and `MOD` in `~/Documents/Y/`, created at start, unless
`folders.projects`, `folders.samples`, `folders.export` and
`folders.mod` in the settings file (`.config.set` in the data folder)
name others: `~` or `~/...` for the home folder, an absolute path, or
empty for the data folder's own Projects and Samples, and for Export and
Mod inside the Projects folder. With `--data-dir` they default to the data folder's own. The
settings file is read at start, so restart yiphop after changing them.
Config > System > Folders shows the folders in use and the settings
file's path.
Home, Projects, Samples, Export and Mod themselves cannot be renamed
or deleted; what is inside them can, as on the card. A project is never
saved over a folder that is not a project (one without `project.mt`).

## Sound

The SDL build plays through the default output, keeping 40 ms queued;
Config > System > Audio latency changes that (10–200 ms, applied at once and saved); `--audio-latency MS` overrides it for one run, `--no-audio` turns sound off. On IRIX
the X11 build plays through the dmedia Audio Library (`src/platforms/dmedia`) and sets the default output
to 44.1 kHz (as apanel would); the macOS X11 build and headless builds are
silent.

Recording uses the Mac's default input. It is opened only while the
Sample Recorder is open (or when you leave it with monitoring kept on),
so the mic indicator shows only then; macOS asks once for permission for
the app yiphop runs from (Terminal, for example). Some apps' terminals cannot
ask (some terminals built into other apps, for one): macOS then gives silence
with no prompt and no indicator, and yiphop says so after 3 s. Run it from
Terminal.app, or allow the app under System Settings > Privacy & Security >
Microphone. `YIPHOP_AUDIO_DEBUG=1` prints the input level once a second. Line-in mixed from
Master is silent outside the recorder.

## Quitting

Close the window, or Ctrl+Q (the `quit` line of the key map). In the SDL
build on the Mac, Command+Q too.

## X11 (IRIX, XQuartz)

`--video x11` opens an Xlib window (the default on IRIX). Alt, Meta and
XQuartz's Option (Mode_switch) all work as Alt; Super (XQuartz's Command,
when XQuartz passes it on) works as Ctrl. Command+Q quits XQuartz itself, so
use Ctrl+Q. The window has a fixed size; `--scale 2` (or 3) opens it larger.
MIT-SHM is used on a local display; `YIPHOP_NO_SHM=1` turns it off.
