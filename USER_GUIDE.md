# Arkabotics GCS-01 · 0.16.0-research.1

Use this offline research application with disposable local video and simulated telemetry. Keep the original files separately. The system has no aircraft connection or control functions. Use finalized local clips. Known truncation, interruption and unsupported open-ended layouts produce errors. Keep the device powered and mounted during Finalizing and Verifying. A recovery warning means that the recording folder contains files needing manual review or the scan could not complete. Preserve originals and backups. Refresh the library after restoring access. A partial or unowned file is never proof of a successful save. Heavy load can stop the writer early. Longer files can take several seconds to verify.

## Ubuntu 24.04 x64 evaluation package

Use a trusted download. In its directory run the following commands.

```sh
pkg=arkabotics-gcs-0.16.0-research.1-ubuntu-24.04-amd64.deb
sha256sum -c "$pkg.sha256"
sudo apt install --no-remove "./$pkg"
arkabotics-gcs --desktop
```

Use the desktop launcher for normal use. For a standalone directory, verify and extract the matching tar.gz and run its arkabotics-gcs launcher. The archive requires the system libraries and GStreamer plugins listed in the included ubuntu.control file. The deb resolves these automatically. Both ship their own Qt. Use an X11 or XWayland session. Uninstall with `sudo apt remove arkabotics-gcs` or remove the extracted directory. Retain your recordings and user settings separately.

For a controller preview use `arkabotics-gcs --preview 800x480`. In desktop mode Ctrl+1 through Ctrl+6 change workspaces. F11 toggles fullscreen outside fixed previews. The Inputs page shows a simulated stick using arrow keys. For the examples below replace `gcs` with `arkabotics-gcs` on Ubuntu or the path to gcs.exe on Windows.

## Debian 13 ARM64

The package targets a 64-bit Debian 13 desktop with Qt 6.8.2, GStreamer, touch or pointer input, and a landscape display. APT resolves the declared dependencies. Internet access to the configured Debian repositories or a populated local mirror is needed for missing packages. Physical UNO Q compatibility and power consumption remain unverified. Do not install on a different Debian release by forcing dependencies.

### Install from a local computer

Download the Debian package, its matching .sha256 file and deploy-uno.sh into one directory. On the machine where your SSH login works, open a terminal there and run the following.

```sh
sh deploy-uno.sh
```

The helper uses arduino@Arka-UNOQ, verifies both copies, checks the OS and architecture, and requests a normal interactive APT installation using sudo. Review the change list. It then runs an isolated offscreen smoke check and reports the result. A failed smoke check leaves the package installed for diagnosis. SSH host verification must already be configured. Never send keys or passwords to a third party. The helper cannot verify physical touch or open a window on an unrelated display session.

If the short name fails, try `ssh arduino@Arka-UNOQ.local hostname` from the same computer. If that returns the correct board name, run `UNO_HOST=Arka-UNOQ.local sh deploy-uno.sh`. You can also set `UNO_HOST` to the board’s verified IPv4 address. Keep SSH host-key verification enabled.

### Install directly on the board

Alternatively, copy the package and checksum file to a directory on the device. Run these commands there.

```sh
dpkg --print-architecture
cat /etc/os-release
deb=arkabotics-gcs_0.16.0~research.1-1_arm64.deb
sha256sum -c "$deb.sha256"
sudo apt install --no-remove "./$deb"
```

Confirm arm64 and Debian 13 before installation. A checksum checks integrity only. Use a trusted download. Start **Arkabotics GCS-01** from the desktop menu or run the following as the desktop user from a graphical terminal.

```sh
gcs --fullscreen
```

The desktop entry opens the paced test pattern and respects the saved profile. The default launch without the fullscreen flag opens maximized. Use the fullscreen toggle to restore window controls. Stop any capture and wait for verification before closing the window or disconnecting storage. On a touch-only panel ensure the compositor offers a close action.

### Local video and recording

From a graphical terminal, select an existing trusted file. Substitute your actual file path. Use a new recording folder on writable local storage.

```sh
store="$(mktemp -d "$HOME/gcs-trial.XXXXXXXX")"
gcs --fullscreen --video-dir "$store" --video-file "$HOME/Videos/Alpine.webm"
```

The separate demonstration kit includes Alpine.webm for playback and short recording trials. Motion.mp4 is a 1080p stress fixture with a known writer overload risk. Use one source per launch. Omit the file option for a test pattern, or replace it with `--video-camera 0` for a supported local raw V4L2 camera with permission. The file selector rejects URLs. HEVC and audio recording are unsupported.

## Network video in the M17 development build

Use a trusted, isolated network with a known anonymous H.264 RTSP server. No encryption, passwords, query parameters or token-bearing paths. Never put credentials into the editor or launch arguments. Open the Live View source label and choose **Network video**. Enter an address like `rtsp://camera.local:8554/main`. The editor uses the platform input method. Tap Buffer or Retries to cycle values before connecting. Start with 200 ms and two retries. The buffer is a jitter limit, not a latency measurement.

Tap **Connect**. Wait for Live, resolution and nominal fps. Reopen Network video for the decoder and format or open Engineering for local arrival age, measured rates and errors. Stale clears the image. If the feed is lost, wait for bounded reconnect or select Disconnect. A manual Reconnect starts a fresh budget. A failing feed never substitutes the test pattern. The address is held only in process memory. It must be entered again after restart.

Recording still requires consent for lossy WebM/VP8 transcoding. Stop recording and wait for settlement before switching or disconnecting. Loss can leave an incomplete file for [manual review](docs/FAILURE_RECOVERY_GUIDE.md). Reconnect never resumes capture. For unsupported streams check TCP interleaving, H.264 and the [plugin inventory](docs/M17_NETWORK_VIDEO.md). The earlier 0.16 packages do not include this development change.

1. Check the source, format and free space in Live View. Tap to restore hidden overlays. Record starts only after you confirm the lossy WebM/VP8 conversion.
2. Check the timer. Use the ARKABOTICS menu to change workspace. Press Stop from the current workspace and wait for publication. Leave the volume connected during finalization.
3. Open the library, select the clip, seek and check the start and end. Export before deleting. Only confirm deletion of a clip you own. An incomplete or missing result needs investigation even if preview continued.
4. Open Engineering for session counters. A dash means unavailable. For offline map and health data launch with `--scenario normal --seed 42`. The `--recording` argument reads telemetry CSV and does not start video capture.

Default recordings go to Arkabotics under the Qt Movies folder. Prefer ext4 with at least 2 GiB free for trials. The writer checks a 512 MiB free floor, closing reserve and 16 GiB quota. A clip seals at 18,000 frames without automatic restart. Preserve incomplete files after a fault. Do not rename a partial file as a completed clip.

## Performance profiles and restart check

In **Setup → Performance & graphics**, choose a profile and press **Apply changes**. Check the active selection. Close normally, reopen without a profile argument, then confirm that selection again. Restore the previous choice when done. Manual launch overrides such as `--profile efficiency` apply to that run. A renderer change requires a restart. Check the actual renderer under Device.

| Profile | Intended use |
| --- | --- |
| Auto | Default. Selects a recommendation at startup. |
| Efficiency | Try first on the handheld. Reduces effects and uses manual device readings. |
| Balanced | Retains selected resources and refreshes readings every five seconds. |
| High Performance | Retains more UI resources in memory across navigation. |
| Custom | Adjust individual rendering, retention and sampling choices. |

Profiles do not change recording fidelity. On Linux the default preferences file is `~/.config/ARKABOTICS/ARKABOTICS GCS-01/performance.json`. Per-user data can be redirected through XDG settings.

## Windows x64 evaluation builds

Windows binaries have not yet been validated. For a trusted desktop build, run the per-user setup executable or extract the complete desktop ZIP to a local folder. Keep the DLLs and plugin subdirectories together. Launch via Start or run `.\gcs.exe --desktop`. Use local NTFS media and allow desktop camera access in Windows privacy settings. Library deletion and export are unavailable on Windows. The separate telemetry ZIP has no multimedia engine. Remove the installed build from Apps in Windows Settings or delete the portable folder. User files are separate.

## Troubleshooting and removal

- **Missing window over SSH** — Launch from the signed-in graphical session. For a headless check run `QT_QPA_PLATFORM=offscreen QT_QUICK_BACKEND=software gcs --fullscreen --media-smoke-test`. A successful exit requires a video texture and clean shutdown. It does not test the panel.
- **Plugin or startup error** — Check `ldd /usr/bin/gcs`, then run `QT_DEBUG_PLUGINS=1 gcs` locally. Use matching Debian Qt packages. Remove development environment overrides. Check `QSG_INFO=1 gcs` for renderer discovery. Avoid sharing private paths in logs.
- **Video unavailable** — Check the file and access rights. VP8/WebM and H.264/MP4 require matching GStreamer plugins including vp8dec or openh264dec. If the optional inspection tool is installed try `gst-inspect-1.0 openh264dec`. A camera also requires a compatible device and OS permissions.
- **Recording error** — Check disk space, directory permissions and writer status. Try a short low-resolution source and close competing workloads. Do not trust a failed or truncated capture. A visible preview cannot guarantee a saved recording.
- **Windows missing DLL** — Re-extract the complete verified archive. Avoid downloading individual DLLs. If it still fails, report the missing file and Windows build.

Close the application, back up media and settings, then run `sudo apt remove arkabotics-gcs` on Debian. Removal keeps personal recordings, settings, library metadata and logs. Never delete a shared recording directory as part of uninstall.
