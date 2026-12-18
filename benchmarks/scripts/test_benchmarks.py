"""Fast checks on benchmark boundaries without a camera or video SDK."""

import tempfile
import unittest
from pathlib import Path

from observe import observe
from suite import passed
from trace_summary import gst, qml


class Benchmarks(unittest.TestCase):
    def test_preserve_failure_and_require_independent_evidence(self):
        row = {"capture": True, "workload": "avc.mp4", "exit": 0, "timeout": False,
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
        row = {"exit": 0, "timeout": False, "workload": "engineering", "result": data}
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
