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

| Item               | What it captures                     |
|--------------------|--------------------------------------|
| Full screen        | The whole screen                     |
| Window             | One window that you click            |
| Region             | A box that you drag with the mouse   |
| Repeat last capture| The same region or window as last time|

After the capture, the program saves the file and shows a short message.

**Repeat last capture** takes the same region or the same window again. It
does not ask you to drag a box or pick a window. The capture delay still
applies. If the window is closed, the item is greyed out.

## Record a video

1. Right-click the tray icon.
2. Pick **Record**.
3. Pick **Start**.
4. To stop, right-click the icon and pick **Record > Stop**.

The video is saved as an AVI file. The recorder uses Video for Windows, so
it can use any installed VfW codec, or no compression.

### Sound

To record sound with the video, open the Preferences window, go to the
**Record** tab and tick **Capture sound**. Then click **OK**.

The recorder looks for an input named **Stereo Mix**, **What U Hear** or
**Wave Out**. These inputs take the sound that the computer plays, so they
record the system sound. If there is no such input, the recorder uses the
default recording device, for example a microphone.

The sound is saved in the AVI file as PCM sound. The video player and
other players can play it.

Some computers hide the Stereo Mix input. You can show it in the sound
settings of Windows. See [Problems](troubleshooting.md) if the recording
has no sound.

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
| Record   | Folder, codec, frame rate, delay, sound                   |
| General  | Start with Windows, tray messages                         |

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
| **Previous**, **Next** | Show the picture before or after |
| **Zoom out**, **Zoom in** | Make the picture smaller or bigger |
| **Reset zoom** | Show the whole picture |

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

Files that LegacyShot records have sound only when **Capture sound** was on.

## Output files

The default folder is the Desktop. The name pattern is:

```
LegacyShot_YYYY-MM-DD_HH-MM-SS.png
```

You can change the folder on each tab of the Preferences window.

## Settings

Settings are in `HKCU\Software\LegacyShot`. To start again from the defaults,
close the program and delete that key with `regedit`.
