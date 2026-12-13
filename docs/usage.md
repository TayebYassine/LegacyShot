# How to use

## First start

After the setup, the first start shows a small window:

> **Let's finish the remaining setup for LegacyShot.**
> Select your best preference option for your system:

| Option     | What it sets                                            |
|------------|---------------------------------------------------------|
| Minimized  | Low quality pictures and small, slow videos             |
| Default    | Good quality for Windows 95 up to XP                    |
| Maximized  | The best quality: 30 FPS video and JPEG quality 100     |
| Let LegacyShot choose | The program reads the memory, the CPU and the colours of the screen, then picks a profile |

The default choice is **Default**. A label under the list says what the
choice does. Click **Done** to save it. The program then shows a balloon
message.

On Windows 95, 98, ME and NT 4.0 the **Maximized** choice shows a warning.
You can still pick it.

## The tray icon

The camera icon near the clock is the tray icon.

| Action            | Result                       |
|-------------------|------------------------------|
| Right-click       | Open the menu                |
| Double-click      | Open the Preferences window  |

If the icon is hidden, click the small arrow on the left of the clock.

## Capture a picture

1. Right-click the tray icon.
2. Pick one of these items:

| Item                  | What it captures                      |
|-----------------------|---------------------------------------|
| Capture full screen   | The whole screen                      |
| Capture window        | One window from a list                |
| Capture region        | A box that you drag with the mouse    |
| Repeat last capture   | The same region or window as last time|

After the capture, the program saves the file and shows a balloon message:

> Screenshot saved at: C:\...\2004-05-06_07-08-09.png

Click the balloon to open the folder and select the file.

**Repeat last capture** takes the same region or the same window again. It
does not ask you to drag a box or pick a window. The capture delay still
applies. If the window is closed, the item is greyed out.

Tick **Open folder after saving** on the **Screenshot** tab to open the
folder after each screenshot.

## Record a video

1. Right-click the tray icon.
2. Pick **Record** to start.
3. To stop, right-click the icon and pick **Stop**. **Pause** stops the
   recording for a while, and **Resume** continues it.

The video is saved as an AVI file. The recorder uses Video for Windows, so
it can use any installed VfW codec, or no compression.

When the recording stops, a balloon message shows the file:

> Video saved at: C:\...\2004-05-06_07-08-09.avi

Click the balloon to open the folder and select the file.

### Clipboard

The **Record** tab has two check boxes:

- **Copy video to clipboard** puts the AVI file on the clipboard, so you can
  paste it into a folder.
- **Copy video path to clipboard** puts the full path as text on the
  clipboard.

**Copy video to clipboard** wins when both are on.

Tick **Open folder after saving** to open the record folder when the
recording stops.

### Sound

To record sound with the video, open the Preferences window, go to the
**Record** tab and tick **Capture sound**. Then click **Apply**.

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

- **Delay 0-10 s** on the Screenshot tab.
- **Delay 0-10 s** on the Record tab.

Both take a number of seconds from 0 to 10. When the delay is more than zero,
a small window shows the countdown in the middle of the screen. The capture or
the recording starts half a second after that window closes.

## Preferences

Double-click the tray icon.

| Tab        | Settings                                                  |
|------------|-----------------------------------------------------------|
| General    | Start with Windows, hotkeys, status text                   |
| Screenshot | Folder, format, colors, quality, delay, clipboard, cursor, open folder |
| Record     | Folder, codec, quality, frame rate, scale, delay, sound, clipboard, open folder |

If a number is outside its range, for example a delay of 20 seconds or a
JPEG quality of 300, **Apply** shows a warning. The program then uses the
nearest allowed value.

## Hotkeys

1. Open the Preferences window.
2. Go to the General tab.
3. Click a hotkey field and press the keys you want.
4. Click **Apply**.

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
| Left, Right arrow | Show the picture before or after |
| Up, Down arrow | Zoom in or out      |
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

The default folder is the Desktop. Every file gets the date and the time of
the moment it is made, in this fixed form:

```
screenshot: YYYY-MM-DD_HH-MM-SS.png
video:      YYYY-MM-DD_HH-MM-SS.avi
```

The extension follows the picture format in the Preferences window. When two
files would get the same name, the program adds a count:

```
2004-05-06_07-08-09-1.png
```

You can change the folder on each tab of the Preferences window.

## Balloon messages

LegacyShot shows three balloon messages:

| When              | Text                                                    |
|-------------------|---------------------------------------------------------|
| After the setup   | Thank you for using LegacyShot! To get started, right-click on this camera icon. |
| Screenshot saved  | Screenshot saved at: ...                           |
| Video saved       | Video saved at: ...                                |

Click a save message to open the folder and select the file. Windows 95 and
NT 4.0 have no balloons, so nothing shows on those systems. Windows 98, ME,
2000 and XP show them.

## Settings

Settings are in `HKCU\Software\LegacyShot`. To start again from the defaults,
close the program and delete that key with `regedit`.
