# Download and run Arkabotics GCS-01

Choose the package for your computer. For earlier generated Linux packages and newer same-version CI artifacts, see the [Linux and Ubuntu version table](release/linux/README.md). Linux multimedia builds include video, recording and telemetry. The Windows portable build includes telemetry and simulation.

## Downloads

| Platform | Download | Source snapshot |
| --- | --- | --- |
| Ubuntu x86-64 | [Ubuntu package artifact](https://github.com/arkabotics/ARKABOTICS-GCS-01/actions/runs/50964626016/artifacts/17508845745) | M17 · 675d191 |
| Debian 13 ARM64 | [Debian ARM64 package artifact](https://github.com/arkabotics/ARKABOTICS-GCS-01/actions/runs/51891550116/artifacts/17890491401) | MAP-01 · cd961ad |
| Windows x64 | [Windows telemetry artifact](https://github.com/arkabotics/ARKABOTICS-GCS-01/actions/runs/51893856091/artifacts/17891490155) | MAP-01 · cd961ad |

GitHub Actions downloads require a GitHub login and expire according to repository retention settings. Each link downloads an outer ZIP containing the package and checksum. Extract it first. If an artifact has expired, see [build instructions](../BUILD_GUIDE.md) and the [build runs](https://github.com/arkabotics/ARKABOTICS-GCS-01/actions). There are currently no permanent GitHub Release assets.

The packages share application version 0.16.0-research.1. The hosted Ubuntu file uses an earlier source snapshot than the MAP-01 package distributed separately. MAP-01 adds an optional native-map foundation. Both snapshots display the existing synthetic training map.

## Ubuntu

For an x86-64 laptop or desktop, extract the downloaded ZIP into a folder. Open Terminal in that folder and run these commands for the hosted package.

```sh
sudo apt update
sudo apt install --reinstall ./arkabotics-gcs-0.16.0-research.1-ubuntu-24.04-amd64.deb
arkabotics-gcs --desktop
```

If your download is named `arkabotics-ubuntu-amd64.deb`, use this install command instead.

```sh
sudo apt install --reinstall ./arkabotics-ubuntu-amd64.deb
arkabotics-gcs --desktop
```

The MAP-01 package installed and passed a multimedia startup check in a clean Ubuntu 26.04.1 container. Its filename differs from the hosted M17 package. Physical graphics and camera compatibility vary with the driver. Newer Ubuntu versions require their own check.

## Debian ARM64 · Arduino UNO Q

Use a board running **Debian 13, ARM64**, with a graphical desktop. Extract the ARM64 artifact and open Terminal in that folder on the board.

```sh
sudo apt update
sudo apt install --reinstall './arkabotics-gcs_0.16.0~research.1-1_arm64.deb'
gcs --fullscreen
```

You can also launch **Arkabotics GCS-01** from the board's applications menu.

For the simplified package distributed separately, copy it from your laptop to the board and install through SSH.

```sh
scp ~/Downloads/arkabotics-unoq-arm64.deb arduino@Arka-UNOQ:~/
ssh -t arduino@Arka-UNOQ 'sudo apt update && sudo apt install --reinstall ./arkabotics-unoq-arm64.deb'
```

Then launch it from the board's own desktop. The board name above matches the project owner's setup. Other users should substitute their own SSH address. ARM64 packaging and emulated startup have been tested. Physical UNO Q display, camera and touchscreen verification is pending.

## Windows

1. Download **windows-x64-telemetry** and choose **Extract All**.
2. Inside, extract `arkabotics-gcs-0.16.0-research.1-windows-x64-telemetry.zip`.
3. Open the extracted application folder and double-click **gcs.exe**.
4. Choose **Start simulation** to explore the interface.

Keep the DLLs, `qml` and `plugins` folders beside the executable. The ZIP includes its Qt runtime. A compiler or Qt development installation is unnecessary.

The telemetry ZIP passed build, tests and extracted-package startup on Windows Server 2022. Windows 10/11 client qualification remains pending. The separate Windows multimedia packaging job failed, so this download provides simulation and telemetry workspaces. Video and recording require a future qualified multimedia package.

## Using the application

- **View** opens the video workspace in a multimedia build. Choose a source from the top-left source menu. The default test pattern is useful for checking the display.
- **Record** opens the recording options. A recording can continue while you move between workspaces.
- **Library** opens recordings for browsing, playback and export.
- **Map** shows simulated or recorded positions on synthetic terrain.
- **Setup** contains appearance and performance preferences. Start with **Auto**.

For fullscreen viewing on Ubuntu, run `arkabotics-gcs --fullscreen`. The [user guide](../USER_GUIDE.md) covers additional controls and supported formats.

## Troubleshooting and removal

| Situation | Action |
| --- | --- |
| apt reports the wrong architecture | Use amd64 for an Intel/AMD laptop and arm64 for the UNO Q. |
| An older same-version package is already installed | Use the `--reinstall` commands above to replace it with the downloaded snapshot. |
| A Windows DLL is missing | Extract the entire ZIP again and keep its folders together. |
| Video is unavailable | Check the source, supported format and runtime plugins in the [compatibility guide](../PLATFORM_COMPATIBILITY.md). |
| A map looks fictional | The installed map uses synthetic training terrain. OpenFreeMap Liberty is available in the [optional MAP-02 source build](MAP_02.md). |

To uninstall on Ubuntu or Debian, run `sudo apt remove arkabotics-gcs`. For the Windows portable edition, close the application and delete its extracted folder. Keep your recordings and personal settings if you intend to reinstall.
