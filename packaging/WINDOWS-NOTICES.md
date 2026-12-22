# Windows x64 telemetry evaluation build

This edition uses the Windows Qt 6.8.2 MSVC kit. It supports the offline telemetry shell. The GStreamer file, device, writer and library implementations depend on Linux APIs. No video backend or codecs are included in this edition.

The Qt Base and Qt Declarative runtime DLLs, QPA plugins, QML modules and QSQLITE driver are distributed as replaceable shared components. Refer to the corresponding kit's licensing terms, the LGPL v3 and GPL v3 texts supplied with this build, and https://doc.qt.io/qt-6/licensing.html. SQLite is public domain. Qt and embedded third-party components have additional notices at https://doc.qt.io/qt-6/licenses-used-in-qt.html. Microsoft VC143 runtime files are subject to Microsoft's Visual Studio redistributable terms.

Before redistribution verify actual deployed files, obtain the matching Qt and component source, notices and any applicable redistribution permissions, and provide the source access required by the licenses. Preserve the ability to replace shared DLLs and debug modified LGPL components. The repository does not assign a public project license. Build outputs are for private testing pending distribution review.
