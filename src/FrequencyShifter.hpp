#pragma once
#include <algorithm>
#include <cmath>
#include <cstring>

// Rack-free frequency shifter for SGS 309 (design §8).
//
// Deviation recorded at build time: the design allows either a
// six-stage allpass Hilbert chain with build-time-chosen
// coefficients or an equivalent quadrature network documented in
// code. This implementation uses a 127-tap windowed FIR Hilbert
// transformer (Kaiser beta 5) with the direct path delayed by the
// FIR group delay (63 samples) for alignment. It gives a flat 90
// degree shift across the audio band (away from DC/Nyquist) with
// deterministic behaviour at any sample rate, and is unit-tested
// by sine-frequency measurement. A gentle one-pole highpass at
// 15 Hz guards the quadrature side path only, as designed.

struct FrequencyShifter {
	static constexpr int TAP = 127;
	static constexpr int MID = (TAP - 1) / 2;

	float coeffs[TAP];
	float buf[TAP];
	int writePos = 0;
	float hpLpState = 0.f;
	float carrierPhase = 0.f;

	FrequencyShifter() {
		reset();
		const float beta = 5.f;
		// Kaiser window via Bessel I0 series (beta=5, 8 terms is ample).
		auto i0fun = [](float x) {
			float sum = 1.f;
			float term = 1.f;
			for (int k = 1; k <= 8; k++) {
				term *= (x * x / 4.f) / (float)(k * k);
				sum += term;
			}
			return sum;
		};
		float denom = i0fun(beta);
		for (int n = 0; n < TAP; n++) {
			int m = n - MID;
			float h = 0.f;
			if (m != 0 && (m & 1))
				h = 2.f / ((float)M_PI * (float)m);
			float arg = beta * std::sqrt(std::max(0.f, 1.f - (float)(m * m) / (float)(MID * MID)));
			float w = i0fun(arg) / denom;
			coeffs[n] = h * w;
		}
	}

	void reset() {
		std::memset(buf, 0, sizeof(buf));
		writePos = 0;
		hpLpState = 0.f;
		carrierPhase = 0.f;
	}

	float processHilbert(float x) {
		buf[writePos] = x;
		float y = 0.f;
		for (int n = 0; n < TAP; n++) {
			int idx = writePos - n;
			idx %= TAP;
			if (idx < 0)
				idx += TAP;
			y += coeffs[n] * buf[idx];
		}
		writePos = (writePos + 1) % TAP;
		return y;
	}

	float delayedDirect() {
		int idx = writePos - MID - 1;
		idx %= TAP;
		if (idx < 0)
			idx += TAP;
		return buf[idx];
	}

	// Advances the shifter by one sample with a supplied quadrature
	// carrier pair (cosRef, sinRef). The direct path is delayed by
	// the FIR group delay inside processHilbert/delayedDirect.
	void processWithCarrier(float dt, float input, float cosRef, float sinRef, float& upOut, float& downOut) {
		if (!std::isfinite(dt) || dt < 0.f)
			dt = 0.f;
		float x = std::isfinite(input) ? input : 0.f;
		x = x < -10.f ? -10.f : (x > 10.f ? 10.f : x);
		// 15 Hz one-pole highpass guard on the side path only.
		float coeff = 1.f - std::exp(-2.f * (float)M_PI * 15.f * dt);
		hpLpState += coeff * (x - hpLpState);
		float side = x - hpLpState;
		float h = processHilbert(side);
		float xd = delayedDirect();
		upOut = xd * cosRef - h * sinRef;
		downOut = xd * cosRef + h * sinRef;
	}

	// Advances with the internal carrier oscillator at refFreqHz.
	void process(float dt, float input, float refFreqHz, float& upOut, float& downOut) {
		if (!std::isfinite(dt) || dt < 0.f)
			dt = 0.f;
		carrierPhase += refFreqHz * dt;
		carrierPhase -= std::floor(carrierPhase);
		float c = std::cos(2.f * (float)M_PI * carrierPhase);
		float s = std::sin(2.f * (float)M_PI * carrierPhase);
		processWithCarrier(dt, input, c, s, upOut, downOut);
	}
};
