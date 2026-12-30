# Install and run NETRA - 1

## Downloads

**Linux prerelease 0.16.0-research.2** · [All Linux versions](release/linux/README.md) · [Release notes](release/linux/0.16.0-research.2/README.md)

On the computer that will run NETRA, open Terminal and run `dpkg --print-architecture` and `cat /etc/os-release`. Match **both** the architecture and the operating system below.

| Your system | Download | Verify | Instructions |
| --- | --- | --- | --- |
| Ubuntu 24.04 · `amd64` (Intel or AMD) | [Ubuntu installer .deb](https://github.com/arkabotics/ARKABOTICS-GCS-01/releases/download/v0.16.0-research.2/netra-1-0.16.0-research.2-ubuntu-24.04-amd64.deb) | [SHA-256](https://github.com/arkabotics/ARKABOTICS-GCS-01/releases/download/v0.16.0-research.2/netra-1-0.16.0-research.2-ubuntu-24.04-amd64.deb.sha256) | [Ubuntu](#ubuntu) |
| Debian 13 · `arm64` (including Arduino UNO Q) | [Debian installer .deb](https://github.com/arkabotics/ARKABOTICS-GCS-01/releases/download/v0.16.0-research.2/netra-1-0.16.0-research.2-debian-13-arm64.deb) | [SHA-256](https://github.com/arkabotics/ARKABOTICS-GCS-01/releases/download/v0.16.0-research.2/netra-1-0.16.0-research.2-debian-13-arm64.deb.sha256) | [ARM64](#debian-arm64--arduino-uno-q) |
| Linux x86-64 · OpenFreeMap with an external runtime | [Native map archive .tar.gz](https://raw.githubusercontent.com/arkabotics/ARKABOTICS-GCS-01/0046948d96b052b2797f36c784ef783dc1701e23/docs/release/linux/0.16.0-research.2/arkabotics-gcs-0.16.0-research.2-linux-x86_64-native-map.tar.gz) | [SHA-256](https://raw.githubusercontent.com/arkabotics/ARKABOTICS-GCS-01/0046948d96b052b2797f36c784ef783dc1701e23/docs/release/linux/0.16.0-research.2/arkabotics-gcs-0.16.0-research.2-linux-x86_64-native-map.tar.gz.sha256) | [Native map](#native-map-archive) |

**For the standard app**, choose a `.deb`. Both installers use a training map and include Live View, recording, a media library and telemetry. **For OpenFreeMap Liberty**, use the separate x86-64 archive. It requires additional software.

1. Click the download and **SHA-256** links in the same row. Save both files in one folder with their original names. If the checksum opens as text, use **Save page as** and retain the `.sha256` extension.
2. Open that folder in the file manager and choose **Open in Terminal**. Close any running copy of NETRA after recording has finished.
3. Run only the commands for your system. The checksum must print **OK**. If it fails, stop and download both files again. APT needs access to the distribution repositories for missing dependencies.

[Windows x64](#windows) has a separate, earlier telemetry-only ZIP. For other platforms, see [building from source](../BUILD_GUIDE.md).

## Ubuntu

Use an Ubuntu 24.04 desktop with X11 or XWayland. Run the following in the download folder.

```sh
pkg=netra-1-0.16.0-research.2-ubuntu-24.04-amd64.deb
sha256sum -c "$pkg.sha256" &&
  sudo apt update &&
  sudo apt install --no-remove "./$pkg" &&
  arkabotics-gcs --desktop
```

Next time, open **Arkabotics GCS-01** in the applications menu or run `arkabotics-gcs --desktop`. Press **F11** to toggle fullscreen. The installed command and menu still use the original project name.

## Debian ARM64 · Arduino UNO Q

Use a graphical Debian 13 ARM64 session on the board. If you downloaded on a laptop, copy **both** files to the board first. Run these commands from the board’s download folder.

```sh
pkg=netra-1-0.16.0-research.2-debian-13-arm64.deb
sha256sum -c "$pkg.sha256" &&
  sudo apt update &&
  sudo apt install --no-remove "./$pkg" &&
  gcs --fullscreen
```

Next time, choose **Arkabotics GCS-01** on the board’s desktop or run `gcs --fullscreen`. For remote installation, see the [SSH instructions](../USER_GUIDE.md#install-from-a-local-computer). The package passed an [ARM64 runner startup check](https://github.com/arkabotics/ARKABOTICS-GCS-01/actions/runs/52575471203/job/162678367223). Physical UNO Q display, camera and touch testing remains open.

## Native map archive

This archive is for developers on Linux x86-64. Before starting, provide Qt 6.8 with its QML, SQL and OpenGL plugins, GStreamer, and a matching QMapLibre Core **3.0.0** runtime. Follow the [runtime setup](MAP_07.md#reproduce-the-desktop-deployment) and [pinned SDK build](MAP_01.md#reproduce-the-dependency-and-test-result). The archive does not bundle these dependencies. Use an OpenGL 3+ desktop and internet access for the first map load.

From the download folder, extract into a new directory and check the provider.

```sh
folder=arkabotics-gcs-0.16.0-research.2-linux-x86_64-native-map
sha256sum -c "$folder.tar.gz.sha256" &&
  mkdir "$folder" &&
  tar -xzf "$folder.tar.gz" &&
  cd "$folder" &&
  ./bin/gcs --map-backend-info
```

Look for `"status":"loaded"` and `"sdkVersion":"3.0.0"`. From the extracted folder run the following each time.

```sh
./bin/gcs --desktop
```

Open **Map** to view Liberty. The provider check confirms loading only. Missing tiles can indicate network or cache limits. If you see a video plugin error when using a custom runtime, check that GStreamer can find the system plugin directory and its scanner. See the [Linux runtime requirements](release/README.md#runtime-contract). [Offline behavior](MAP_05.md) · [Known recording and deployment limits](MAP_07_READINESS.md)

## Windows

1. Download [windows-x64-telemetry](https://github.com/arkabotics/ARKABOTICS-GCS-01/actions/runs/51893856091/artifacts/17891490155) (GitHub sign-in required, artifact may expire) and choose **Extract All**.
2. Inside, extract `arkabotics-gcs-0.16.0-research.1-windows-x64-telemetry.zip`.
3. Open the extracted application folder and double-click **gcs.exe**.
4. Choose **Start simulation** to explore the interface.

Keep the DLLs, `qml` and `plugins` folders beside the executable. The ZIP includes its Qt runtime. A compiler or Qt development installation is unnecessary.

The telemetry ZIP passed build, tests and extracted-package startup on Windows Server 2022. Windows 10/11 client qualification remains pending. The separate Windows multimedia packaging job failed, so this download provides simulation and telemetry workspaces. Video and recording require a future qualified multimedia package.

## Check your installation

In the desktop terminal, run `arkabotics-gcs --version` on Ubuntu or `gcs --version` on Debian ARM64. Both should print `ARKABOTICS GCS-01 0.16.0-research.2`. The name is retained for compatibility.

On first launch, open **View** and check that the test pattern moves. You can do this without connecting a camera or aircraft. For recording tests, use disposable footage and wait for verification to finish before closing the app.

## Using the application

- **View** opens the video workspace in a multimedia build. Choose a source from the top-left source menu.
- **Record** opens the recording options. A recording can continue while you move between workspaces.
- **Library** opens recordings for browsing, playback and export.
- **Map** shows the training sheet in the installers and Liberty in the native map build. Linux users can also configure a [read-only position gateway](MAP_03.md).
- **Setup** contains appearance and performance preferences. Start with **Auto**.

For fullscreen viewing on Ubuntu, run `arkabotics-gcs --fullscreen`. The [user guide](../USER_GUIDE.md) covers additional controls and supported formats.

## Troubleshooting and removal

| Situation | Action |
| --- | --- |
| apt reports the wrong architecture | Use amd64 for an Intel/AMD laptop and arm64 for the UNO Q. |
| APT reports missing dependencies | Check the OS release, architecture and repository access. Avoid forcing installation. |
| A Windows DLL is missing | Extract the entire ZIP again and keep its folders together. |
| Video is unavailable | Check the source, supported format and runtime plugins in the [compatibility guide](../PLATFORM_COMPATIBILITY.md). |
| A map looks fictional | The installers use training terrain. For OpenFreeMap, follow the [native map instructions](#native-map-archive). |

To uninstall on Ubuntu or Debian, run `sudo apt remove arkabotics-gcs`. For the native map archive or the Windows portable edition, close the application and delete its extracted folder. Keep your recordings and personal settings if you intend to reinstall.
