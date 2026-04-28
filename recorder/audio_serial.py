"""
This script recieves raw 8-bit PCM samples over serial from the arduino and saves them as a 16-bit mono WAV.
Designed to test the quality of the microphone.
Usage:
  python record_audio.py 
  python record_audio.py COM3 10 my_clip.wav 4.0
  python record_audio.py /dev/ttyUSB0

Requirements:
  pip install pyserial
"""

import sys
import time
import wave
import struct
import serial  

PORT = "COM3" # for Linux: "/dev/ttyUSB0" worked
BAUD = 115200
SAMPLE_RATE = 8000
DURATION = 10 
OUTPUT_FILE = "recording.wav"
GAIN = 2.0

def record(port: str, duration: int, baud: int = BAUD) -> list[int]:
    total_samples = SAMPLE_RATE * duration

    print(f"Opening {port} at {baud} baud …")
    with serial.Serial(port, baud, timeout=2) as ser:
        time.sleep(2)
        ser.reset_input_buffer()

        print(f"Recording {duration} s  ({total_samples} samples, gain x{GAIN}) — speak now!")
        samples: list[int] = []

        while len(samples) < total_samples:
            chunk_size = min(1024, total_samples - len(samples))
            chunk = ser.read(chunk_size)
            if chunk:
                samples.extend(chunk)
                pct = 100 * len(samples) // total_samples
                bar = "#" * (pct // 5) + "-" * (20 - pct // 5)
                print(f"\r  [{bar}] {pct:3d}%  {len(samples)}/{total_samples}", end="", flush=True)

    print("\nRecording complete.")
    return samples

def apply_gain(samples: list[int], gain: float) -> list[int]:
    out: list[int] = []
    clipped = 0

    for s in samples:
        signed = (s - 128) * 256
        amplified = int(signed * gain)
        #clipped to 16b signed
        if amplified > 32767:
            amplified = 32767
            clipped += 1
        elif amplified < -32768:
            amplified = -32768
            clipped += 1

        out.append(amplified)

    if clipped:
        pct = 100 * clipped // len(samples)
        print(f"  Note: {clipped} samples clipped ({pct}%) — try a lower GAIN if audio sounds distorted.")

    return out


def save_wav(samples: list[int], filename: str) -> None:
    with wave.open(filename, "w") as wf:
        wf.setnchannels(1)
        wf.setsampwidth(2)
        wf.setframerate(SAMPLE_RATE)
        wf.writeframes(struct.pack(f"<{len(samples)}h", *samples))

    print(f"Saved to '{filename}'  ({len(samples)} samples, {SAMPLE_RATE} Hz, 16-bit mono)")


if __name__ == "__main__":
    port = sys.argv[1] if len(sys.argv) > 1 else PORT
    duration = int(sys.argv[2])   if len(sys.argv) > 2 else DURATION
    outfile = sys.argv[3]        if len(sys.argv) > 3 else OUTPUT_FILE
    gain = float(sys.argv[4]) if len(sys.argv) > 4 else GAIN
    raw = record(port, duration)
    boosted = apply_gain(raw, gain)
    save_wav(boosted, outfile)