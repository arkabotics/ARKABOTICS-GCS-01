# Windows x64 evaluation builds

The telemetry ZIP omits GStreamer. The desktop build dynamically links the GStreamer MSVC runtime and selected plugins including VP8/WebM. Review the actual DLL inventory, GStreamer and plugin licenses, libvpx, any OpenH264 terms and applicable codec obligations before redistribution. See https://gstreamer.freedesktop.org/documentation/frequently-asked-questions/licensing.html.

The Qt Base and Qt Declarative runtime DLLs, QPA plugins, QML modules and QSQLITE driver are distributed as replaceable shared components. Refer to the corresponding kit's licensing terms, the LGPL v3 and GPL v3 texts supplied with this build, and https://doc.qt.io/qt-6/licensing.html. SQLite is public domain. Qt and embedded third-party components have additional notices at https://doc.qt.io/qt-6/licenses-used-in-qt.html. Microsoft VC143 runtime files are subject to Microsoft's Visual Studio redistributable terms.

Before redistribution verify actual deployed files, obtain the matching Qt and component source, notices and any applicable redistribution permissions, and provide the source access required by the licenses. Preserve the ability to replace shared DLLs and debug modified LGPL components. The repository does not assign a public project license. Build outputs are for private testing pending distribution review.
