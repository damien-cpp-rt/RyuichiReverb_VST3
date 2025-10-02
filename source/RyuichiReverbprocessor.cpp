//------------------------------------------------------------------------
// Copyright(c) 2025 damien.
//------------------------------------------------------------------------

#include "RyuichiReverbprocessor.h"
#include "RyuichiReverbcids.h"

#include "base/source/fstreamer.h"
#include "pluginterfaces/vst/ivstparameterchanges.h"

using namespace Steinberg;

namespace damienlab {
//------------------------------------------------------------------------
// RyuichiReverbProcessor
//------------------------------------------------------------------------
RyuichiReverbProcessor::RyuichiReverbProcessor ()
{
	//--- set the wanted controller for our processor
	setControllerClass (kRyuichiReverbControllerUID);
}

void RyuichiReverbProcessor::resetDSP()
{
	const float combMs[4] = { 29.7f, 37.1f, 41.1f, 43.7f };
	const float combMsR[4] = { 30.3f, 36.1f, 40.1f, 45.1f };
	const float apMs[2] = { 5.0f, 1.7f };
	const float apMsR[2] = { 4.7f, 1.9f };

	const int predelaySmp = std::max(1, (int)std::round(predelayMs_ * 0.001 * sampleRate));
	preDL_.assign(predelaySmp, 0.0f);
	preDR_.assign(predelaySmp, 0.0f);
	wPreL_ = wPreR_ = 0;

	for (int i = 0; i < 4; ++i) {
		int dL = std::max(1, (int)std::round(combMs[i] * 0.001 * sampleRate));
		int dR = std::max(1, (int)std::round(combMsR[i] * 0.001 * sampleRate));
		combL_[i].assign(dL, 0.0f);
		combR_[i].assign(dR, 0.0f);
		wCombL_[i] = wCombR_[i] = 0;
		fbLP_zL_[i] = fbLP_zR_[i] = 0.0f;
	}
	for (int i = 0; i < 2; ++i) {
		int dL = std::max(1, (int)std::round(apMs[i] * 0.001 * sampleRate));
		int dR = std::max(1, (int)std::round(apMsR[i] * 0.001 * sampleRate));
		apL_[i].assign(dL, 0.0f);
		apR_[i].assign(dR, 0.0f);
		wApL_[i] = wApR_[i] = 0;
	}
	tmpL_.assign(std::max(1, maxBlock_), 0.0f);
	tmpR_.assign(std::max(1, maxBlock_), 0.0f);
}

void RyuichiReverbProcessor::processBlockFloat(float* outL, float* outR, const float* inL, const float* inR, int nSamples, int inCh, int outCh)
{
	// 인플레이스 대비: 드라이 복사
	if (inL && outL && inL != outL) std::memcpy(outL, inL, sizeof(float) * nSamples);
	if (inR && outR && inR != outR) std::memcpy(outR, inR, sizeof(float) * nSamples);
	if (!inR && outR) std::memset(outR, 0, sizeof(float) * nSamples);

	const float dry = 1.0f - mix_;
	const float wet = mix_;
	const float fb = std::clamp(decay_, 0.0f, 0.95f);

	auto combTick = [&](std::vector<float>& dl, int& w, float& zLP, float xin)->float {
		float y = dl[w];
		zLP = zLP + fbLP_a_ * (y - zLP);
		dl[w] = xin + fb * zLP;
		if (++w >= (int)dl.size()) w = 0;
		return y;
		};
	auto apTick = [&](std::vector<float>& dl, int& w, float g, float x)->float {
		float dly = dl[w];
		float y = -g * x + dly;
		dl[w] = x + g * y;
		if (++w >= (int)dl.size()) w = 0;
		return y;
		};

	for (int n = 0; n < nSamples; ++n)
	{
		float xL = outL ? outL[n] : 0.0f;
		float xR = outR ? outR[n] : 0.0f;

		float pdL = xL, pdR = xR;
		if (!preDL_.empty()) { pdL = preDL_[wPreL_]; preDL_[wPreL_] = xL; if (++wPreL_ >= (int)preDL_.size()) wPreL_ = 0; }
		if (outR && !preDR_.empty()) { pdR = preDR_[wPreR_]; preDR_[wPreR_] = xR; if (++wPreR_ >= (int)preDR_.size()) wPreR_ = 0; }

		float sumL = 0.0f, sumR = 0.0f;
		for (int i = 0; i < 4; ++i) {
			sumL += combTick(combL_[i], wCombL_[i], fbLP_zL_[i], pdL);
			sumR += combTick(combR_[i], wCombR_[i], fbLP_zR_[i], outR ? pdR : pdL);
		}
		sumL *= 0.25f; sumR *= 0.25f;

		float yL = apTick(apL_[0], wApL_[0], apG_[0], sumL);
		yL = apTick(apL_[1], wApL_[1], apG_[1], yL);
		float yR = apTick(apR_[0], wApR_[0], apG_[0], sumR);
		yR = apTick(apR_[1], wApR_[1], apG_[1], yR);

		if (outL) outL[n] = dry * xL + wet * yL;
		if (outR) outR[n] = dry * xR + wet * yR;
	}
}

//------------------------------------------------------------------------
RyuichiReverbProcessor::~RyuichiReverbProcessor ()
{}

//------------------------------------------------------------------------
tresult PLUGIN_API RyuichiReverbProcessor::initialize (FUnknown* context)
{
	// Here the Plug-in will be instantiated
	
	//---always initialize the parent-------
	tresult result = AudioEffect::initialize (context); // Use host context (FUnknown*) to init base and get host interfaces.
	// if everything Ok, continue
	if (result != kResultOk)
	{
		return result;
	}

	//--- create Audio IO ------
	addAudioInput (STR16 ("Stereo In"), Steinberg::Vst::SpeakerArr::kStereo);
	addAudioOutput (STR16 ("Stereo Out"), Steinberg::Vst::SpeakerArr::kStereo);

	/* If you don't need an event bus, you can remove the next line */
	/*addEventInput (STR16 ("Event In"), 1);*/

	return kResultOk;
}

//------------------------------------------------------------------------
tresult PLUGIN_API RyuichiReverbProcessor::terminate ()
{
	// Here the Plug-in will be de-instantiated, last possibility to remove some memory!
	
	//---do not forget to call parent ------
	return AudioEffect::terminate ();
}

//------------------------------------------------------------------------
tresult PLUGIN_API RyuichiReverbProcessor::setActive (TBool state)
{
	auto r = AudioEffect::setActive(state);
	if (r != kResultOk) return r;
	if (state) resetDSP();
	return kResultOk;
}

//------------------------------------------------------------------------
tresult PLUGIN_API RyuichiReverbProcessor::process (Vst::ProcessData& data)
{
	using namespace Vst;

	if ((int)tmpL_.size() < data.numSamples) tmpL_.assign(data.numSamples, 0.0f);
	if ((int)tmpR_.size() < data.numSamples) tmpR_.assign(data.numSamples, 0.0f);

	if (data.numOutputs == 0 || data.outputs[0].numChannels == 0 || data.numSamples <= 0)
		return kResultOk;

	const int inCh = (data.numInputs > 0) ? data.inputs[0].numChannels : 0;
	const int outCh = data.outputs[0].numChannels;

	// 입력 없음/무음이면 출력 클리어
	if (inCh == 0 || (data.inputs[0].silenceFlags == (((uint64)1 << inCh) - 1))) {
		if (data.symbolicSampleSize == kSample64) {
			for (int c = 0; c < outCh; ++c)
				std::memset(data.outputs[0].channelBuffers64[c], 0, sizeof(Sample64) * data.numSamples);
		}
		else {
			for (int c = 0; c < outCh; ++c)
				std::memset(data.outputs[0].channelBuffers32[c], 0, sizeof(Sample32) * data.numSamples);
		}
		data.outputs[0].silenceFlags = ((uint64)1 << outCh) - 1;
		return kResultOk;
	}

	if (data.symbolicSampleSize == kSample64)
	{
		// 64-bit: double → float → DSP → double
		const Sample64* inL64 = data.inputs[0].channelBuffers64[0];
		const Sample64* inR64 = (inCh > 1) ? data.inputs[0].channelBuffers64[1] : nullptr;
		Sample64* outL64 = data.outputs[0].channelBuffers64[0];
		Sample64* outR64 = (outCh > 1) ? data.outputs[0].channelBuffers64[1] : nullptr;

		// 다운컨버트
		for (int n = 0; n < data.numSamples; ++n) tmpL_[n] = (float)inL64[n];
		if (outR64) {
			if (inR64) for (int n = 0; n < data.numSamples; ++n) tmpR_[n] = (float)inR64[n];
			else       std::fill_n(tmpR_.data(), data.numSamples, 0.0f);   // ← 이거
		}

		// float DSP
		float* outLf = tmpL_.data();
		float* outRf = outR64 ? tmpR_.data() : nullptr;
		const float* inLf = tmpL_.data();
		const float* inRf = outR64 ? tmpR_.data() : nullptr;

		processBlockFloat(outLf, outRf, inLf, inRf, data.numSamples, inCh, outCh);

		// 업컨버트
		for (int n = 0; n < data.numSamples; ++n) outL64[n] = (Sample64)outLf[n];
		if (outR64) for (int n = 0; n < data.numSamples; ++n) outR64[n] = (Sample64)outRf[n];

		data.outputs[0].silenceFlags = 0;
		return kResultOk;
	}
	else
	{
		// 32-bit: 그대로 처리
		float* outL = data.outputs[0].channelBuffers32[0];
		float* outR = (outCh > 1) ? data.outputs[0].channelBuffers32[1] : nullptr;
		const float* inL = data.inputs[0].channelBuffers32[0];
		const float* inR = (inCh > 1) ? data.inputs[0].channelBuffers32[1] : nullptr;

		processBlockFloat(outL, outR, inL, inR, data.numSamples, inCh, outCh);

		data.outputs[0].silenceFlags = 0;
		return kResultOk;
	}
}

//------------------------------------------------------------------------
tresult PLUGIN_API RyuichiReverbProcessor::setupProcessing (Vst::ProcessSetup& newSetup)
{
	auto r = AudioEffect::setupProcessing(newSetup);
	if (r != kResultOk) return r;

	sampleRate = newSetup.sampleRate;
	maxBlock_ = static_cast<int>(newSetup.maxSamplesPerBlock);
	resetDSP();
	//--- called before any processing ----
	return kResultOk;
}

//------------------------------------------------------------------------
tresult PLUGIN_API RyuichiReverbProcessor::canProcessSampleSize (int32 symbolicSampleSize)
{
	// by default kSample32 is supported
	if (symbolicSampleSize == Vst::kSample32) return kResultTrue;
	if (symbolicSampleSize == Vst::kSample64) return kResultTrue;

	// disable the following comment if your processing support kSample64
	/* if (symbolicSampleSize == Vst::kSample64)
		return kResultTrue; */

	return kResultFalse;
}

//------------------------------------------------------------------------
tresult PLUGIN_API RyuichiReverbProcessor::setState (IBStream* state)
{
	// called when we load a preset, the model has to be reloaded
	IBStreamer streamer (state, kLittleEndian);
	
	return kResultOk;
}

//------------------------------------------------------------------------
tresult PLUGIN_API RyuichiReverbProcessor::getState (IBStream* state)
{
	// here we need to save the model
	IBStreamer streamer (state, kLittleEndian);

	return kResultOk;
}

//------------------------------------------------------------------------
} // namespace damienlab
