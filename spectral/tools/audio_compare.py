#!/usr/bin/env python3
"""
Audio Comparison Tool for A/B Validation
Compares reference (Vital) vs test (Spectral) renders
"""

import numpy as np
import scipy.signal as signal
import scipy.fft as fft
import sys
import argparse

def load_wav(path):
    """Load WAV file, return (sample_rate, mono_float_array)"""
    import wave
    with wave.open(path, 'rb') as wf:
        sr = wf.getframerate()
        n_channels = wf.getnchannels()
        n_frames = wf.getnframes()
        dtype = np.int16 if wf.getsampwidth() == 2 else np.int32
        data = np.frombuffer(wf.readframes(n_frames), dtype=dtype)
        if n_channels == 2:
            data = data.reshape(-1, 2).mean(axis=1)  # stereo to mono
        return sr, data.astype(np.float32) / 32768.0

def rms(x):
    return np.sqrt(np.mean(x**2))

def db(x):
    return 20 * np.log10(max(x, 1e-10))

def spectral_centroid(y, sr):
    magnitude = np.abs(fft.rfft(y))
    freqs = fft.rfftfreq(len(y), 1/sr)
    return np.sum(freqs * magnitude) / np.sum(magnitude)

def zero_crossing_rate(y):
    return np.sum(np.diff(np.signbit(y))) / len(y)

def harmonic_match(ref, test, sr, fundamental=440.0, max_harmonics=10):
    """Check harmonic amplitudes match"""
    n = len(ref)
    ref_fft = np.abs(fft.rfft(ref))
    test_fft = np.abs(fft.rfft(test))
    freqs = fft.rfftfreq(n, 1/sr)
    
    matches = []
    for h in range(1, max_harmonics + 1):
        target_freq = fundamental * h
        idx = np.argmin(np.abs(freqs - target_freq))
        if idx < len(ref_fft):
            ref_amp = ref_fft[idx]
            test_amp = test_fft[idx]
            if ref_amp > 1e-6:
                diff_db = 20 * np.log10(test_amp / ref_amp)
                matches.append((h, target_freq, diff_db))
    return matches

def main():
    parser = argparse.ArgumentParser(description='A/B Audio Comparison')
    parser.add_argument('reference', help='Reference WAV (Vital original)')
    parser.add_argument('test', help='Test WAV (Spectral Engine)')
    parser.add_argument('--fundamental', type=float, default=440.0, help='Fundamental frequency (Hz)')
    args = parser.parse_args()

    sr_ref, ref = load_wav(args.reference)
    sr_test, test = load_wav(args.test)

    if sr_ref != sr_test:
        print(f"⚠️ Sample rate mismatch: ref={sr_ref}Hz, test={sr_test}Hz")
        return 1

    # Align lengths
    min_len = min(len(ref), len(test))
    ref = ref[:min_len]
    test = test[:min_len]

    print(f"\n=== A/B Comparison ===")
    print(f"Reference: {args.reference} ({len(ref)/sr_ref:.2f}s @ {sr_ref}Hz)")
    print(f"Test:      {args.test} ({len(test)/sr_test:.2f}s @ {sr_test}Hz)")
    print(f"Fundamental: {args.fundamental}Hz\n")

    # RMS
    ref_rms = rms(ref)
    test_rms = rms(test)
    rms_diff_db = db(test_rms) - db(ref_rms)
    print(f"RMS Reference: {ref_rms:.6f} ({db(ref_rms):.2f} dB)")
    print(f"RMS Test:      {test_rms:.6f} ({db(test_rms):.2f} dB)")
    print(f"RMS Diff:      {rms_diff_db:+.3f} dB {'✅ PASS' if abs(rms_diff_db) < 0.1 else '❌ FAIL'}")

    # Peak
    ref_peak = np.max(np.abs(ref))
    test_peak = np.max(np.abs(test))
    print(f"\nPeak Reference: {ref_peak:.6f}")
    print(f"Peak Test:      {test_peak:.6f}")

    # Zero Crossing Rate
    ref_zcr = zero_crossing_rate(ref)
    test_zcr = zero_crossing_rate(test)
    print(f"\nZero-Crossing Rate Ref: {ref_zcr:.4f}")
    print(f"Zero-Crossing Rate Test: {test_zcr:.4f}")

    # Spectral Centroid
    ref_sc = spectral_centroid(ref, sr_ref)
    test_sc = spectral_centroid(test, sr_test)
    print(f"\nSpectral Centroid Ref: {ref_sc:.1f} Hz")
    print(f"Spectral Centroid Test: {test_sc:.1f} Hz")

    # Harmonic Match
    print(f"\n--- Harmonic Analysis (fundamental={args.fundamental}Hz) ---")
    matches = harmonic_match(ref, test, sr_ref, args.fundamental)
    all_pass = True
    for h, freq, diff_db in matches:
        status = '✅' if abs(diff_db) < 0.5 else '⚠️' if abs(diff_db) < 1.0 else '❌'
        if abs(diff_db) >= 0.5: all_pass = False
        print(f"  H{h:2d} ({freq:7.1f} Hz): {diff_db:+.2f} dB {status}")

    # Correlation
    corr = np.corrcoef(ref, test)[0,1]
    print(f"\nWaveform Correlation: {corr:.6f} {'✅' if corr > 0.99 else '⚠️' if corr > 0.95 else '❌'}")

    # Summary
    print(f"\n=== SUMMARY ===")
    checks = [
        ("RMS < 0.1 dB", abs(rms_diff_db) < 0.1),
        ("Correlation > 0.99", corr > 0.99),
        ("Harmonics < 0.5 dB", all_pass),
    ]
    for name, passed in checks:
        print(f"  {name}: {'✅ PASS' if passed else '❌ FAIL'}")

    overall = all(p for _, p in checks)
    print(f"\nOVERALL: {'✅ MATCH' if overall else '❌ MISMATCH'}")
    return 0 if overall else 1

if __name__ == '__main__':
    sys.exit(main())