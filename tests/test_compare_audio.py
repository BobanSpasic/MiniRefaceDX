import importlib.util
import json
import os
import struct
import subprocess
import sys
import tempfile
import unittest
import wave

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SCRIPT = os.path.join(ROOT, "tools", "compare_audio.py")
SPEC = importlib.util.spec_from_file_location("compare_audio", SCRIPT)
COMPARE = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(COMPARE)


def write_wav(path, samples, rate=44100, channels=1):
    with wave.open(path, "wb") as wav:
        wav.setnchannels(channels)
        wav.setsampwidth(2)
        wav.setframerate(rate)
        wav.writeframes(struct.pack("<{}h".format(len(samples)), *samples))


class AudioComparisonTests(unittest.TestCase):
    def test_identical_audio_has_zero_error_and_infinite_snr(self):
        values = [0.0, 0.25, -0.25, 0.5, -0.5]
        result = COMPARE.channel_metrics(values, values)
        self.assertEqual(result["rmse"], 0.0)
        self.assertTrue(result["snr_is_infinite"])
        self.assertIsNone(result["snr_db"])
        self.assertAlmostEqual(result["correlation"], 1.0)

    def test_level_difference_is_reported_without_normalization(self):
        reference = [0.1, -0.2, 0.3, -0.4]
        candidate = [value * 0.5 for value in reference]
        result = COMPARE.channel_metrics(reference, candidate)
        self.assertAlmostEqual(result["correlation"], 1.0, places=12)
        self.assertAlmostEqual(result["rms_level_difference_db"],
                               -6.020599913, places=5)
        self.assertGreater(result["rmse"], 0.0)

    def test_cli_writes_standard_json_report(self):
        with tempfile.TemporaryDirectory() as directory:
            reference = os.path.join(directory, "reference.wav")
            candidate = os.path.join(directory, "candidate.wav")
            report = os.path.join(directory, "report.json")
            samples = [0, 8192, -8192, 16384, -16384]
            write_wav(reference, samples)
            write_wav(candidate, samples)

            result = subprocess.run(
                [sys.executable, SCRIPT, reference, candidate,
                 "--json", report],
                check=False, capture_output=True, text=True)
            self.assertEqual(result.returncode, 0, result.stderr)
            with open(report, "r", encoding="utf-8") as source:
                data = json.load(source)
            self.assertEqual(data["frames_compared"], len(samples))
            self.assertTrue(data["per_channel"][0]["snr_is_infinite"])

    def test_rejects_sample_rate_mismatch(self):
        with tempfile.TemporaryDirectory() as directory:
            reference = os.path.join(directory, "reference.wav")
            candidate = os.path.join(directory, "candidate.wav")
            write_wav(reference, [0, 1, -1], rate=44100)
            write_wav(candidate, [0, 1, -1], rate=48000)
            result = subprocess.run(
                [sys.executable, SCRIPT, reference, candidate],
                check=False, capture_output=True, text=True)
            self.assertEqual(result.returncode, 2)
            self.assertIn("sample rates differ", result.stderr)


if __name__ == "__main__":
    unittest.main()
