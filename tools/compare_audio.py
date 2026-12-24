#!/usr/bin/env python3
"""Compare two PCM WAV captures for Reface DX reference-vs-emulator testing.

The tool deliberately does not align or normalize the recordings automatically:
use the same note, velocity, MIDI channel, sample rate, effect settings and
capture gain, then supply explicit start offsets if the takes have leading
silence or different trigger latency.
"""
import argparse
import json
import math
import struct
import sys
import wave


def read_wav(path):
    try:
        with wave.open(path, "rb") as wav:
            channels = wav.getnchannels()
            rate = wav.getframerate()
            width = wav.getsampwidth()
            frames = wav.getnframes()
            compression = wav.getcomptype()
            raw = wav.readframes(frames)
    except (OSError, wave.Error) as exc:
        raise ValueError("{}: {}".format(path, exc))

    if compression != "NONE" or width != 2:
        raise ValueError("{}: expected uncompressed 16-bit PCM WAV".format(path))
    if channels not in (1, 2):
        raise ValueError("{}: expected mono or stereo WAV".format(path))

    count = frames * channels
    values = struct.unpack("<{}h".format(count), raw)
    data = [[] for _ in range(channels)]
    for frame in range(frames):
        base = frame * channels
        for channel in range(channels):
            data[channel].append(values[base + channel] / 32768.0)
    return rate, channels, frames, data


def channel_metrics(reference, candidate):
    count = len(reference)
    if count == 0:
        raise ValueError("no samples remain after applying start offsets")

    mean_ref = sum(reference) / count
    mean_cand = sum(candidate) / count
    energy_ref = 0.0
    energy_cand = 0.0
    error_energy = 0.0
    absolute_error = 0.0
    peak_ref = 0.0
    peak_cand = 0.0
    clipped_ref = 0
    clipped_cand = 0
    covariance = 0.0
    variance_ref = 0.0
    variance_cand = 0.0

    for ref, cand in zip(reference, candidate):
        ar = abs(ref)
        ac = abs(cand)
        error = ref - cand
        energy_ref += ref * ref
        energy_cand += cand * cand
        error_energy += error * error
        absolute_error += abs(error)
        if ar > peak_ref:
            peak_ref = ar
        if ac > peak_cand:
            peak_cand = ac
        if ar >= 0.999:
            clipped_ref += 1
        if ac >= 0.999:
            clipped_cand += 1
        dr = ref - mean_ref
        dc = cand - mean_cand
        covariance += dr * dc
        variance_ref += dr * dr
        variance_cand += dc * dc

    rms_ref = math.sqrt(energy_ref / count)
    rms_cand = math.sqrt(energy_cand / count)
    rmse = math.sqrt(error_energy / count)
    correlation_denominator = math.sqrt(variance_ref * variance_cand)
    correlation = (covariance / correlation_denominator
                   if correlation_denominator > 0.0 else None)
    snr_infinite = rmse == 0.0 and rms_ref > 0.0
    snr = (20.0 * math.log10(rms_ref / rmse)
           if rmse > 0.0 and rms_ref > 0.0 else None)

    return {
        "samples": count,
        "reference_dc": mean_ref,
        "candidate_dc": mean_cand,
        "reference_rms": rms_ref,
        "candidate_rms": rms_cand,
        "rms_level_difference_db": (
            20.0 * math.log10(rms_cand / rms_ref)
            if rms_ref > 0.0 and rms_cand > 0.0 else None
        ),
        "reference_peak": peak_ref,
        "candidate_peak": peak_cand,
        "rmse": rmse,
        "mae": absolute_error / count,
        "snr_db": snr,
        "snr_is_infinite": snr_infinite,
        "correlation": correlation,
        "reference_clipped_fraction": clipped_ref / count,
        "candidate_clipped_fraction": clipped_cand / count,
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("reference", help="Reface DX hardware capture (16-bit PCM WAV)")
    parser.add_argument("candidate", help="MiniRefaceDX emulator capture (16-bit PCM WAV)")
    parser.add_argument("--reference-start", type=float, default=0.0,
                        help="seconds to skip at the start of the reference")
    parser.add_argument("--candidate-start", type=float, default=0.0,
                        help="seconds to skip at the start of the candidate")
    parser.add_argument("--duration", type=float, default=None,
                        help="maximum comparison duration in seconds")
    parser.add_argument("--json", dest="json_path",
                        help="also write the full report to this JSON file")
    parser.add_argument("--max-rmse", type=float, default=None,
                        help="optional maximum acceptable normalized RMSE")
    parser.add_argument("--min-correlation", type=float, default=None,
                        help="optional minimum acceptable correlation")
    args = parser.parse_args()

    if args.reference_start < 0 or args.candidate_start < 0:
        parser.error("start offsets must be non-negative")
    if args.duration is not None and args.duration <= 0:
        parser.error("duration must be positive")

    try:
        ref_rate, ref_channels, ref_frames, ref_data = read_wav(args.reference)
        cand_rate, cand_channels, cand_frames, cand_data = read_wav(args.candidate)
        if ref_rate != cand_rate:
            raise ValueError("sample rates differ: {} vs {}".format(ref_rate, cand_rate))
        if ref_channels != cand_channels:
            raise ValueError("channel counts differ: {} vs {}".format(ref_channels, cand_channels))

        rate = ref_rate
        ref_start = int(round(args.reference_start * rate))
        cand_start = int(round(args.candidate_start * rate))
        available = min(ref_frames - ref_start, cand_frames - cand_start)
        if available <= 0:
            raise ValueError("start offsets leave no overlapping audio")
        count = available
        if args.duration is not None:
            count = min(count, int(round(args.duration * rate)))
        if count <= 0:
            raise ValueError("no samples selected")

        channels = []
        for channel in range(ref_channels):
            ref = ref_data[channel][ref_start:ref_start + count]
            cand = cand_data[channel][cand_start:cand_start + count]
            channels.append(channel_metrics(ref, cand))

        report = {
            "reference": args.reference,
            "candidate": args.candidate,
            "sample_rate": rate,
            "channels": ref_channels,
            "frames_compared": count,
            "duration_seconds": count / float(rate),
            "reference_start_seconds": args.reference_start,
            "candidate_start_seconds": args.candidate_start,
            "per_channel": channels,
        }

        print("Compared {} frames ({:.3f} s) at {} Hz, {} channel(s)".format(
            count, report["duration_seconds"], rate, ref_channels))
        failed = False
        for index, metrics in enumerate(channels):
            print("Channel {}: RMSE={:.6f}  SNR={} dB  corr={}  level delta={} dB  DC(ref/cand)={:.5f}/{:.5f}".format(
                index + 1,
                metrics["rmse"],
                "infinite" if metrics["snr_is_infinite"] else
                    ("n/a" if metrics["snr_db"] is None else "{:.2f}".format(metrics["snr_db"])),
                "n/a" if metrics["correlation"] is None else "{:.6f}".format(metrics["correlation"]),
                "n/a" if metrics["rms_level_difference_db"] is None else "{:.2f}".format(metrics["rms_level_difference_db"]),
                metrics["reference_dc"], metrics["candidate_dc"]))
            if args.max_rmse is not None and metrics["rmse"] > args.max_rmse:
                failed = True
            if (args.min_correlation is not None and
                    (metrics["correlation"] is None or
                     metrics["correlation"] < args.min_correlation)):
                failed = True

        if args.json_path:
            with open(args.json_path, "w", encoding="utf-8") as output:
                json.dump(report, output, indent=2, allow_nan=False)
                output.write("\n")
        return 1 if failed else 0
    except (ValueError, OSError, struct.error) as exc:
        print("error: {}".format(exc), file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())
