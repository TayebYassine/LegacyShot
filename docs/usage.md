# How to use

## The tray icon

The camera icon near the clock is the tray icon.

| Action            | Result                       |
|-------------------|------------------------------|
| Right-click       | Open the menu                |
| Double-click      | Open the Preferences window  |

If the icon is hidden, click the small arrow on the left of the clock.

## Capture a picture

1. Right-click the tray icon.
2. Pick **Capture**.
3. Pick one of these:

| Item          | What it captures                     |
|---------------|--------------------------------------|
| Full screen   | The whole screen                     |
| Window        | One window that you click            |
| Region        | A box that you drag with the mouse   |

After the capture, the program saves the file and shows a short message.

## Record a video

1. Right-click the tray icon.
2. Pick **Record**.
3. Pick **Start**.
4. To stop, right-click the icon and pick **Record > Stop**.

The video is saved as an AVI file. The recorder uses Video for Windows, so
it can use any installed VfW codec, or no compression.

## Delay

The Preferences window has two delay fields:

- **Capture delay** on the Capture tab.
- **Delay** on the Record tab.

Both take a number of seconds from 0 to 10. When the delay is more than zero,
a small window shows the countdown in the middle of the screen. The capture or
the recording starts half a second after that window closes.

## Preferences

Double-click the tray icon.

| Tab      | Settings                                                  |
|----------|-----------------------------------------------------------|
| Capture  | Folder, file type, color depth, quality, delay, hotkeys    |
| Record   | Folder, codec, frame rate, delay                          |
| General  | Start with Windows, tray messages                         |

Click **OK** to keep the changes. Click **Cancel** to drop them.

## Hotkeys

1. Open the Preferences window.
2. Go to the Capture tab.
3. Click a hotkey field and press the keys you want.
4. Click **OK**.

The hotkeys work while any program is in front.

## Open a picture or a video

Right-click a file, pick **Open With...**, then **LegacyShot**.

- A picture opens in the picture viewer.
- An AVI file opens in the video player.
- Another file type shows "Unsupported file format, cannot open the file."

Each file opens in its own window, so you can look at many files at once.

## The picture viewer

| Key or control | Result              |
|----------------|---------------------|
| Scroll bars    | Move a large picture|
| Mouse wheel    | Zoom                |
| **Fit**        | Show the whole picture |
| **100%**       | Show the real size  |

## The video player

| Control        | Result                                  |
|----------------|-----------------------------------------|
| **Play**       | Start or continue the video             |
| **Pause**      | Stop the picture and the sound          |
| **Stop**       | Go back to the start                    |
| **Loop**       | Play again at the end                   |
| **Vol** slider | Set the sound level                     |

The player plays sound only from AVI files that hold PCM sound. For other
files the volume slider is greyed out.

Files that LegacyShot records have no sound track. So the slider stays greyed
out for them.

## Output files

The default folder is the Desktop. The name pattern is:

```
LegacyShot_YYYY-MM-DD_HH-MM-SS.png
```

You can change the folder on each tab of the Preferences window.

## Settings

Settings are in `HKCU\Software\LegacyShot`. To start again from the defaults,
close the program and delete that key with `regedit`.
