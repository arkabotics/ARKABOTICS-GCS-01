"""Fast checks on benchmark boundaries without a camera or video SDK."""

import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

from device import counters, sample, write_screen
from display import check_display, environment_for
from long_run import completed
from observe import observe
from suite import passed, stop_within_deadline
from trace_summary import gst, qml


class Benchmarks(unittest.TestCase):
    def test_display_modes_do_not_mask_fallback(self):
        with patch.dict("os.environ", {"QT_QUICK_BACKEND": "software", "QMLSCENE_DEVICE": "software",
                                       "TMPDIR": tempfile.gettempdir()}):
            env = environment_for("/example", "wayland")
            self.assertNotIn("QT_QUICK_BACKEND", env)
            self.assertNotIn("QMLSCENE_DEVICE", env)
            self.assertEqual(environment_for("/example", None)["QT_QUICK_BACKEND"], "software")
        result = {"platform": "wayland", "renderer": "OpenGL", "fullscreen": True}
        for change in ({}, {"platform": "offscreen"}, {"fullscreen": False}, {"renderer": "Null"}):
            row = {"result": result | change}
            check_display(row, env)
            self.assertEqual(row["displayMatched"], not change)
        check_display(row, environment_for("/example", None))
        self.assertFalse(row["displayMatched"])
        virtual = {"result": {"platform": "offscreen", "renderer": "Software", "fullscreen": True}}
        check_display(virtual, dict(env, QT_QPA_PLATFORM="offscreen:configfile=/example/screen.json"))
        self.assertTrue(virtual["displayMatched"])
        with patch.dict("os.environ", {"TMPDIR": ""}):
            with self.assertRaises(ValueError):
                environment_for("/example", "eglfs")

    def test_sensor_units_and_unavailable_readings(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            self.assertEqual(counters(root), {})
            zone = root / "class/thermal/thermal_zone0"
            zone.mkdir(parents=True)
            (zone / "type").write_text("cpu")
            (zone / "temp").write_text("63000")
            gpu = root / "class/drm/card0/device/gpu_busy_percent"
            gpu.parent.mkdir(parents=True)
            gpu.write_text("0")
            paths = counters(root)
            self.assertEqual(sample(paths), {"thermal_zone0.cpu.mC": 63000, "card0.deviceBusyPct": 0})
            (zone / "temp").unlink()
            gpu.write_text("101")
            self.assertEqual(list(sample(paths).values()), [None, None])

    def test_storage_reserve_and_failed_sync(self):
        with tempfile.TemporaryDirectory() as directory, patch("device.shutil.disk_usage") as usage:
            usage.return_value.free = 0
            with self.assertRaises(OSError):
                write_screen(directory)
            usage.return_value.free = 3 * 1024**3
            with patch("device.os.fdatasync", side_effect=OSError("failed sync")):
                with self.assertRaisesRegex(OSError, "failed sync"):
                    write_screen(directory)
            self.assertFalse(list(Path(directory).iterdir()))

    def test_sustained_run_needs_the_timer_and_clean_shutdown(self):
        result = {"error": "none", "source": "camera", "phase": "idle", "durationReached": True,
                  "cleanupFailed": False, "displayFailed": False, "overdue": False,
                  "textures": 12, "delivered": 14}
        row = {"workload": "camera", "exit": 0, "timeout": False, "displayMatched": True,
               "result": result}
        self.assertTrue(completed(row))
        for change in ({"source": "synthetic"}, {"overdue": True}, {"durationReached": False},
                       {"cleanupFailed": True}, {"textures": 0}):
            self.assertFalse(completed(row | {"result": result | change}))
        result.update(source="synthetic", recording={"libraryNotifications": 1, "overdue": False,
                      "cleanupFailed": False, "frameLimitReached": False})
        row.update(workload="extended", verification={"match": True}, partialFiles=0,
                   plan={"recordSeconds": 120})
        result["recording"].update(phase="saved", frames=3600, durationMs=120000)
        self.assertTrue(completed(row))
        for change in ({"frames": 1}, {"durationMs": 33}, {"phase": "incomplete"}):
            short = result["recording"] | change
            self.assertFalse(completed(row | {"result": result | {"recording": short}}))
        self.assertFalse(completed(row | {"partialFiles": 1}))
        result["recording"]["overdue"] = True
        self.assertFalse(completed(row))

    def test_preserve_failure_and_require_independent_evidence(self):
        row = {"capture": True, "workload": "avc.mp4", "exit": 0, "timeout": False,
               "displayMatched": True,
               "result": {"delivered": 30, "textures": 30, "phase": "ended",
                          "recording": {"libraryNotifications": 1, "overdue": False,
                                        "phase": "saved", "cleanupFailed": False}},
               "verification": {"match": True}, "partialFiles": 0}
        self.assertTrue(passed(row))
        for change in ({"exit": 1}, {"timeout": True}, {"partialFiles": 1},
                       {"verification": {"match": False}}):
            self.assertFalse(passed(row | change))
        row["result"]["recording"]["overdue"] = True
        self.assertFalse(passed(row))

    def test_require_rendering_and_expected_diagnostics(self):
        data = {"delivered": 30, "textures": 30, "diagnosticPoints": 8}
        row = {"exit": 0, "timeout": False, "workload": "engineering", "result": data,
               "displayMatched": True}
        self.assertTrue(passed(row))
        self.assertFalse(passed(row | {"workload": "off"}))
        for key in ("delivered", "textures", "diagnosticPoints"):
            self.assertFalse(passed(row | {"result": data | {key: 0}}))
        self.assertFalse(passed(row | {"workload": "library"}))
        self.assertFalse(passed(row | {"workload": "capture", "decodedFrames": 5,
                                       "publishedFiles": 1}))

    def test_nonzero_exit_and_bad_json(self):
        row = observe(["/bin/false"], {}, 2)
        self.assertNotEqual(row["exit"], 0)
        self.assertFalse(passed(row))
        self.assertIn("error", row["result"])
        with self.assertRaises(ValueError):
            observe(["/bin/true"], {}, 10, 0)

    def test_require_complete_tour_and_no_partial_file(self):
        result = {"delivered": 12, "textures": 8, "publications": 1,
                  "completedSteps": 12, "lastPage": 0, "acceptedFrames": 182, "activeMs": 6000}
        row = {"workload": "workspaces", "result": result, "exit": 0, "timeout": False,
               "requestedSeconds": 6, "decodedFrames": 182, "publishedFiles": 1, "partialFiles": 0, "displayMatched": True}
        self.assertTrue(passed(row))
        self.assertFalse(passed(row | {"partialFiles": 1}))
        self.assertFalse(passed(row | {"decodedFrames": 1}))
        self.assertFalse(passed(row | {"decodedFrames": 1, "result": result | {"acceptedFrames": 1}}))
        self.assertFalse(passed(row | {"result": result | {"activeMs": 1000}}))
        self.assertFalse(passed(row | {"displayMatched": False}))
        for change in ({"completedSteps": 0}, {"lastPage": 1}):
            self.assertFalse(passed(row | {"result": result | change}))

    def test_deadline_is_independent_of_publication(self):
        self.assertTrue(stop_within_deadline({"stopToLibraryMs": 3000}))
        self.assertFalse(stop_within_deadline({}))
        self.assertFalse(stop_within_deadline({"stopToLibraryMs": 25000}))
        self.assertFalse(stop_within_deadline({"stopToLibraryMs": 2000, "recordingOverdue": True}))

    def test_qml_warmup_and_duration_units(self):
        with tempfile.TemporaryDirectory() as directory:
            trace = Path(directory) / "fixture.qtd"
            trace.write_text("""<trace traceStart="1" traceEnd="3000000001">
            <event index="2"><displayname>Chart.qml:2</displayname><type>Binding</type></event>
            <range startTime="2000000000" duration="500000" eventIndex="2"/>
            <range startTime="2000000001" duration="1250000" eventIndex="2"/>
            <event index="3"><type>SceneGraph</type></event>
            <range startTime="2000000001" eventIndex="3"/>
            </trace>""")
            data = qml(trace)
            self.assertEqual(data["counts"], {"Binding": 1, "SceneGraph": 1})
            self.assertNotIn("SceneGraph", data["inclusiveMs"])
            self.assertEqual(data["inclusiveMs"]["Binding"], 1.25)
            self.assertEqual(data["observedMs"], 1000)

    def test_gst_does_not_count_format_descriptions(self):
        with tempfile.TemporaryDirectory() as directory:
            trace = Path(directory) / "stats.log"
            trace.write_text("""new format string: buffer, element-ix=(uint)%u
            :0:: new-element, ix=(uint)4, type=(string)GstVideoConvert,
            :0:: buffer, element-ix=(uint)4, buffer-size=(uint)32,
            :0:: proc-rusage, process-id=(guint64)42""")
            self.assertEqual(gst(trace)["buffersByEmitter"],
                             [{"element": "GstVideoConvert", "buffers": 1, "bytes": 32}])
            trace.write_text("")
            with self.assertRaises(ValueError):
                gst(trace)


if __name__ == "__main__":
    unittest.main()
