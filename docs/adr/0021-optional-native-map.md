# ADR 0021 · Optional native vector maps

**Accepted for MAP-01 development.** Use the direct QMapLibre Core API behind an optional Qt module. Keep the existing training sheet as the baseline for every kit. The positive compatibility result covers the Debian amd64 development kit and software GL. Promotion to the operator interface depends on the [platform and media gates](../MAP_01.md).

| Approach | Compatibility and ownership | Decision |
| --- | --- | --- |
| Qt Location with the MapLibre geoservices plugin | Geographic QML items, gestures and coordinate conversion would reduce UI code. The v3 plugin links Qt LocationPrivate. A Qt 6.7 plugin binary is a poor fit for the 6.8 kit. Build against matching Location private headers and ship the geoservices and QML plugins. The current local kit lacks Location. | Reconsider if a matching plugin on the target substantially reduces maintenance or outperforms the direct integration. |
| Direct MapLibre Native Qt | Core exposes a native camera, WGS84 projection, style loading, framebuffer and render lifecycle. Fits the existing scene graph with one new SDK at the boundary. We own gesture mapping, attribution, context invalidation and texture lifetime. | Select stable v3.0.0. Use the GL path only when the existing window actually uses OpenGL and the context supports the required features. |
| MapLibre GL JS in Qt WebEngine | Adds Chromium, WebGL, helper processes, network and sandbox deployment, JS bridging and separate GPU resource management. ARM64 support depends on the precise QtWebEngine kit. There are no measured comparative CPU or RSS numbers for these three approaches. | Fallback for a separately measured deployment if native integration proves infeasible. |

The composition root locates a fixed module in the executable's maps directory. A missing SDK fails an explicitly enabled configure. Runtime load failure belongs to the optional capability. Ordinary startup, map navigation and recorder shutdown have no dependency on loading the module. No QML import forces the plugin into the shell. Treat the install directory as trusted.

The v3 native API exposes an OpenGL framebuffer. A future render adapter should own an FBO and expose its texture to Qt Quick on the scene-graph thread, with explicit state restoration and DPR-aware sizing. No global QSG backend switch, CPU readback per frame, new video surface, QWidget window embedding or additional event loop is required. Keep Qt's existing software and Windows D3D paths useful with the training sheet. Re-evaluate if the pinned branch ceases to satisfy security or graphics requirements.

[Qt Location](https://doc.qt.io/qt-6/qtlocation-index.html) · [Pinned MapLibre implementation](https://github.com/maplibre/maplibre-native-qt/tree/d929c783737120787b43417d9ef05da88da75dfd) · [Upstream release](https://github.com/maplibre/maplibre-native-qt/releases/tag/v3.0.0)
