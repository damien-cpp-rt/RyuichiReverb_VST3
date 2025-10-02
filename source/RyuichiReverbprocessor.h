//------------------------------------------------------------------------
// Copyright(c) 2025 damien.
//------------------------------------------------------------------------

#pragma once

#include "public.sdk/source/vst/vstaudioeffect.h"

#include <vector>
#include <cmath>
#include <algorithm>
#include <cstring>

namespace damienlab {

//------------------------------------------------------------------------
//  RyuichiReverbProcessor
//------------------------------------------------------------------------
class RyuichiReverbProcessor : public Steinberg::Vst::AudioEffect
{
public:
	RyuichiReverbProcessor ();
	~RyuichiReverbProcessor () SMTG_OVERRIDE;

    // Create function
	static Steinberg::FUnknown* createInstance (void* /*context*/) 
	{ 
		return (Steinberg::Vst::IAudioProcessor*)new RyuichiReverbProcessor; 
	}

	//--- ---------------------------------------------------------------------
	// AudioEffect overrides:
	//--- ---------------------------------------------------------------------
	/** Called at first after constructor */
	Steinberg::tresult PLUGIN_API initialize (Steinberg::FUnknown* context) SMTG_OVERRIDE;
	
	/** Called at the end before destructor */
	Steinberg::tresult PLUGIN_API terminate () SMTG_OVERRIDE;
	
	/** Switch the Plug-in on/off */
	Steinberg::tresult PLUGIN_API setActive (Steinberg::TBool state) SMTG_OVERRIDE;

	/** Will be called before any process call */
	Steinberg::tresult PLUGIN_API setupProcessing (Steinberg::Vst::ProcessSetup& newSetup) SMTG_OVERRIDE;
	
	/** Asks if a given sample size is supported see SymbolicSampleSizes. */
	Steinberg::tresult PLUGIN_API canProcessSampleSize (Steinberg::int32 symbolicSampleSize) SMTG_OVERRIDE;

	/** Here we go...the process call */
	Steinberg::tresult PLUGIN_API process (Steinberg::Vst::ProcessData& data) SMTG_OVERRIDE;
		
	/** For persistence */
	Steinberg::tresult PLUGIN_API setState (Steinberg::IBStream* state) SMTG_OVERRIDE;
	Steinberg::tresult PLUGIN_API getState (Steinberg::IBStream* state) SMTG_OVERRIDE;
	Steinberg::uint32 PLUGIN_API getTailSamples() SMTG_OVERRIDE { return 0xFFFFFFFF; }

//------------------------------------------------------------------------
protected:
	void resetDSP();
	double sampleRate = 44100.0;
	int    maxBlock_ = 0;

	float mix_ = 0.80f;       // Ÿ‡
	float decay_ = 0.70f;     // ÇÇµå¹é °¨¼è
	float predelayMs_ = 10.0f;

	std::vector<float> combL_[4], combR_[4];
	std::vector<float> apL_[2], apR_[2];
	std::vector<float> preDL_, preDR_;
	int wCombL_[4] = { 0 }, wCombR_[4] = { 0 };
	int wApL_[2] = { 0 }, wApR_[2] = { 0 };
	int wPreL_ = 0, wPreR_ = 0;
	float apG_[2] = { 0.7f, 0.7f };
	float fbLP_zL_[4] = { 0 }, fbLP_zR_[4] = { 0 };
	float fbLP_a_ = 0.25f;    // Åæ ¾îµÓ°Ô
	std::vector<float> tmpL_;
	std::vector<float> tmpR_;

	void processBlockFloat(float* outL, float* outR,
		const float* inL, const float* inR,
		int nSamples, int inCh, int outCh);
};

//------------------------------------------------------------------------
} // namespace damienlab
