#include "plugin.hpp"
#include "FrequencyShifter.hpp"
#include <algorithm>
#include <cmath>

static inline float clampf(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }
static inline float sanitizef(float v) { return std::isfinite(v) ? v : 0.f; }
static inline float clamp01(float v) { return v < 0.f ? 0.f : (v > 1.f ? 1.f : v); }

struct SGS309 : Module {
	enum ParamId {
		SH_SOURCE, SH_FREQ, SH_CV_ATTEN, SH_FM_AMT,
		BAL_SOURCE, BAL_FREQ, BAL_CV_ATTEN, AMT, AMT_ATTEN,
		BYPASS_PARAM,
		PARAMS_LEN
	};
	enum InputId { SH_SIGNAL, SH_REF_IN, SH_REF_CV, SH_REF_FM, BAL_CARRIER, BAL_MOD, BAL_REF_CV, AMT_CV, INPUTS_LEN };
	enum OutputId { UP1, UP2, DOWN1, DOWN2, VAR1, VAR2, RING1, RING2, OUTPUTS_LEN };
	enum LightId { LIGHTS_LEN };

	FrequencyShifter shifter;
	FrequencyShifter extAnalyzer;
	float balPhase = 0.f;
	float effShifterFreq = 0.f;
	float effBalFreq = 110.f;
	float effAmount = 0.f;

	struct RefFreqQuantity : ParamQuantity {
		float baseHz() {
			float v = clampf(sanitizef(getValue()), 0.f, 1.f);
			return std::exp(v * std::log(1001.f)) - 1.f;
		}
		float effHz() {
			auto* m = dynamic_cast<SGS309*>(module);
			if (!m)
				return baseHz();
			if (paramId == SH_FREQ)
				return m->effShifterFreq;
			return m->effBalFreq;
		}
		bool cvActive() {
			auto* m = dynamic_cast<SGS309*>(module);
			if (!m)
				return false;
			if (paramId == SH_FREQ)
				return m->inputs[SH_REF_CV].isConnected() || m->inputs[SH_REF_FM].isConnected();
			return m->inputs[BAL_REF_CV].isConnected();
		}
		std::string getDisplayValueString() override {
			float hz = cvActive() ? effHz() : baseHz();
			return string::f("%.3g Hz", (double)hz);
		}
		float getDisplayValue() override { return cvActive() ? effHz() : baseHz(); }
		void setDisplayValue(float hz) override {
			float h = clampf(sanitizef(hz), 0.f, 1000.f);
			setValue(clampf(std::log(h + 1.f) / std::log(1001.f), 0.f, 1.f));
		}
	};

	struct AmountQuantity : ParamQuantity {
		float eff() {
			auto* m = dynamic_cast<SGS309*>(module);
			return m ? m->effAmount : clampf(sanitizef(getValue()), 0.f, 1.f);
		}
		std::string getDisplayValueString() override {
			float a = clampf(sanitizef(eff()), 0.f, 1.f);
			const char* zone = (a <= 0.001f) ? "Clean signal" : (a >= 0.999f ? "Ring modulation" : "Amplitude modulation");
			return string::f("%d%% %s", (int)std::round(a * 100.f), zone);
		}
		float getDisplayValue() override { return clampf(sanitizef(eff()), 0.f, 1.f); }
		void setDisplayValue(float v) override { setValue(clampf(sanitizef(v), 0.f, 1.f)); }
	};

	float intParam(int id, int lo, int hi) {
		return clamp((int)std::round(sanitizef(params[id].getValue())), lo, hi);
	}
	float knobHz(int id) {
		float v = clampf(sanitizef(params[id].getValue()), 0.f, 1.f);
		return std::exp(v * std::log(1001.f)) - 1.f;
	}
	float bipolarParam(int id) { return clampf(sanitizef(params[id].getValue()), -1.f, 1.f); }

	SGS309() {
		config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);
		configSwitch(SH_SOURCE, 0.f, 1.f, 0.f, "Frequency shifter reference source", {"Internal", "External"});
		configParam<RefFreqQuantity>(SH_FREQ, 0.f, 1.f, 0.f, "Frequency shifter reference frequency");
		configParam(SH_CV_ATTEN, -1.f, 1.f, 1.f, "Frequency shifter reference CV attenuverter", "%", -100.f, 100.f);
		configParam(SH_FM_AMT, -1.f, 1.f, 0.f, "Frequency shifter reference FM amount", "%", -100.f, 100.f);
		paramQuantities[SH_SOURCE]->randomizeEnabled = false;

		configSwitch(BAL_SOURCE, 0.f, 1.f, 0.f, "Balanced modulator reference source", {"Internal", "External"});
		configParam<RefFreqQuantity>(BAL_FREQ, 0.f, 1.f, 0.677f, "Balanced modulator reference frequency");
		configParam(BAL_CV_ATTEN, -1.f, 1.f, 1.f, "Balanced modulator reference CV attenuverter", "%", -100.f, 100.f);
		configParam<AmountQuantity>(AMT, 0.f, 1.f, 0.f, "Modulation amount");
		configParam(AMT_ATTEN, -1.f, 1.f, 1.f, "Modulation CV attenuverter", "%", -100.f, 100.f);
		paramQuantities[BAL_SOURCE]->randomizeEnabled = false;
		configSwitch(BYPASS_PARAM, 0.f, 1.f, 0.f, "Bypass", {"Off", "On"});

		configInput(SH_SIGNAL, "Frequency shifter signal input");
		configInput(SH_REF_IN, "Frequency shifter reference input");
		configInput(SH_REF_CV, "Frequency shifter reference CV input");
		configInput(SH_REF_FM, "Frequency shifter reference FM input");
		configInput(BAL_CARRIER, "Balanced modulator carrier input");
		configInput(BAL_MOD, "Balanced modulator modulator input");
		configInput(BAL_REF_CV, "Balanced modulator reference CV input");
		configInput(AMT_CV, "Modulation CV input");

		configOutput(UP1, "Up shifted output 1");
		configOutput(UP2, "Up shifted output 2");
		configOutput(DOWN1, "Down shifted output 1");
		configOutput(DOWN2, "Down shifted output 2");
		configOutput(VAR1, "Variable output 1");
		configOutput(VAR2, "Variable output 2");
		configOutput(RING1, "Ring output 1");
		configOutput(RING2, "Ring output 2");
	}

	void onReset(const Module::ResetEvent& e) override {
		Module::onReset(e);
		shifter.reset();
		extAnalyzer.reset();
		balPhase = 0.f;
		effShifterFreq = 0.f;
		effBalFreq = 110.f;
		effAmount = 0.f;
	}

	void process(const ProcessArgs& args) override {
		float dt = sanitizef(args.sampleTime);
		if (dt < 0.f)
			dt = 0.f;

		// Effective reference frequencies (snapshots for quantities).
		float shCv = inputs[SH_REF_CV].isConnected() ? clampf(sanitizef(inputs[SH_REF_CV].getVoltage()), -10.f, 10.f) / 10.f : 0.f;
		float shFm = inputs[SH_REF_FM].isConnected() ? clampf(sanitizef(inputs[SH_REF_FM].getVoltage()), -10.f, 10.f) / 10.f : 0.f;
		effShifterFreq = clampf(knobHz(SH_FREQ) + bipolarParam(SH_CV_ATTEN) * shCv * 1000.f + bipolarParam(SH_FM_AMT) * shFm * 1000.f, 0.f, 1000.f);
		float balCv = inputs[BAL_REF_CV].isConnected() ? clampf(sanitizef(inputs[BAL_REF_CV].getVoltage()), -10.f, 10.f) / 10.f : 0.f;
		effBalFreq = clampf(knobHz(BAL_FREQ) + bipolarParam(BAL_CV_ATTEN) * balCv * 1000.f, 0.f, 1000.f);

		float shIn = clampf(sanitizef(inputs[SH_SIGNAL].getVoltage()), -10.f, 10.f);
		bool bypass = params[BYPASS_PARAM].getValue() > 0.5f;
		if (bypass) {
			// Global dry-through bypass: pass original unaffected signals through.
			outputs[UP1].setVoltage(shIn);
			outputs[UP2].setVoltage(shIn);
			outputs[DOWN1].setVoltage(shIn);
			outputs[DOWN2].setVoltage(shIn);
			float carrier = clampf(sanitizef(inputs[BAL_CARRIER].getVoltage()), -10.f, 10.f);
			outputs[VAR1].setVoltage(carrier);
			outputs[VAR2].setVoltage(carrier);
			outputs[RING1].setVoltage(carrier);
			outputs[RING2].setVoltage(carrier);
			// Keep modulator phase advancing so re-enable is smooth.
			balPhase += effBalFreq * dt;
			balPhase -= std::floor(balPhase);
			effAmount = clamp01(sanitizef(params[AMT].getValue()) +
				(inputs[AMT_CV].isConnected() ? bipolarParam(AMT_ATTEN) * clampf(sanitizef(inputs[AMT_CV].getVoltage()), -10.f, 10.f) / 10.f : 0.f));
			return;
		}

		float up, down;
		if (intParam(SH_SOURCE, 0, 1) == 1) {
			// External quadrature pair derived from the reference signal.
			float extNorm = clampf(sanitizef(inputs[SH_REF_IN].getVoltage()) / 5.f, -1.5f, 1.5f);
			float extHilbert = extAnalyzer.processHilbert(extNorm);
			float extDirect = extAnalyzer.delayedDirect();
			shifter.processWithCarrier(dt, shIn, extDirect, extHilbert, up, down);
		} else {
			shifter.process(dt, shIn, effShifterFreq, up, down);
			extAnalyzer.processHilbert(0.f); // keep the external analyser advancing
		}
		outputs[UP1].setVoltage(clampf(up, -10.f, 10.f));
		outputs[UP2].setVoltage(clampf(up, -10.f, 10.f));
		outputs[DOWN1].setVoltage(clampf(down, -10.f, 10.f));
		outputs[DOWN2].setVoltage(clampf(down, -10.f, 10.f));

		// Balanced modulator.
		effAmount = clamp01(sanitizef(params[AMT].getValue()) +
			(inputs[AMT_CV].isConnected() ? bipolarParam(AMT_ATTEN) * clampf(sanitizef(inputs[AMT_CV].getVoltage()), -10.f, 10.f) / 10.f : 0.f));

		balPhase += effBalFreq * dt;
		balPhase -= std::floor(balPhase);
		float modNorm;
		if (intParam(BAL_SOURCE, 0, 1) == 1)
			modNorm = clampf(sanitizef(inputs[BAL_MOD].getVoltage()) / 5.f, -2.f, 2.f);
		else
			modNorm = std::sin(2.f * (float)M_PI * balPhase);
		float carrier = clampf(sanitizef(inputs[BAL_CARRIER].getVoltage()), -10.f, 10.f);
		float ring = carrier * modNorm;
		float variable = (1.f - effAmount) * carrier + effAmount * ring;
		outputs[VAR1].setVoltage(clampf(variable, -10.f, 10.f));
		outputs[VAR2].setVoltage(clampf(variable, -10.f, 10.f));
		outputs[RING1].setVoltage(clampf(ring, -10.f, 10.f));
		outputs[RING2].setVoltage(clampf(ring, -10.f, 10.f));
	}
};

struct SGS309Widget : ModuleWidget {
	SGS309Widget(SGS309* module) {
		setModule(module);
		setPanel(createPanel(asset::plugin(pluginInstance, "res/SGS309.svg")));

		addChild(createWidget<ScrewSilver>(Vec(RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ScrewSilver>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ScrewSilver>(Vec(RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));
		addChild(createWidget<ScrewSilver>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));

		// Frequency shifter section (locked tab order).
		addInput(createInputCentered<PJ301MPort>(Vec(38.f, 64.f), module, SGS309::SH_SIGNAL));
		addParam(createParamCentered<CKSS>(Vec(108.f, 64.f), module, SGS309::SH_SOURCE));
		addInput(createInputCentered<PJ301MPort>(Vec(178.f, 64.f), module, SGS309::SH_REF_IN));
		addParam(createParamCentered<RoundBlackKnob>(Vec(248.f, 64.f), module, SGS309::SH_FREQ));
		addInput(createInputCentered<PJ301MPort>(Vec(318.f, 64.f), module, SGS309::SH_REF_CV));
		addParam(createParamCentered<RoundBlackKnob>(Vec(378.f, 64.f), module, SGS309::SH_CV_ATTEN));
		addInput(createInputCentered<PJ301MPort>(Vec(38.f, 116.f), module, SGS309::SH_REF_FM));
		addParam(createParamCentered<RoundBlackKnob>(Vec(108.f, 116.f), module, SGS309::SH_FM_AMT));
		addOutput(createOutputCentered<PJ301MPort>(Vec(178.f, 116.f), module, SGS309::UP1));
		addOutput(createOutputCentered<PJ301MPort>(Vec(248.f, 116.f), module, SGS309::UP2));
		addOutput(createOutputCentered<PJ301MPort>(Vec(318.f, 116.f), module, SGS309::DOWN1));
		addOutput(createOutputCentered<PJ301MPort>(Vec(378.f, 116.f), module, SGS309::DOWN2));

		// Balanced modulator section (Chunk 9 rebalance: 7 + 6 rows, gap compressed).
		addInput(createInputCentered<PJ301MPort>(Vec(28.f, 208.f), module, SGS309::BAL_CARRIER));
		addInput(createInputCentered<PJ301MPort>(Vec(84.f, 208.f), module, SGS309::BAL_MOD));
		addParam(createParamCentered<CKSS>(Vec(140.f, 208.f), module, SGS309::BAL_SOURCE));
		addParam(createParamCentered<RoundBlackKnob>(Vec(196.f, 208.f), module, SGS309::BAL_FREQ));
		addInput(createInputCentered<PJ301MPort>(Vec(252.f, 208.f), module, SGS309::BAL_REF_CV));
		addParam(createParamCentered<RoundBlackKnob>(Vec(308.f, 208.f), module, SGS309::BAL_CV_ATTEN));
		addParam(createParamCentered<RoundBlackKnob>(Vec(364.f, 208.f), module, SGS309::AMT));
		addInput(createInputCentered<PJ301MPort>(Vec(28.f, 264.f), module, SGS309::AMT_CV));
		addParam(createParamCentered<RoundBlackKnob>(Vec(84.f, 264.f), module, SGS309::AMT_ATTEN));
		addOutput(createOutputCentered<PJ301MPort>(Vec(140.f, 264.f), module, SGS309::VAR1));
		addOutput(createOutputCentered<PJ301MPort>(Vec(196.f, 264.f), module, SGS309::VAR2));
		addOutput(createOutputCentered<PJ301MPort>(Vec(252.f, 264.f), module, SGS309::RING1));
		addOutput(createOutputCentered<PJ301MPort>(Vec(308.f, 264.f), module, SGS309::RING2));
		addParam(createParamCentered<CKSS>(Vec(364.f, 264.f), module, SGS309::BYPASS_PARAM));
	}
};

Model* modelSGS309 = createModel<SGS309, SGS309Widget>("SGS309");
