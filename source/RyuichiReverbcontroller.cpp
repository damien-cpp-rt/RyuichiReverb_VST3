//------------------------------------------------------------------------
// Copyright(c) 2025 damien.
//------------------------------------------------------------------------

#include "RyuichiReverbcontroller.h"
#include "RyuichiReverbcids.h"
//#include "vstgui/plugin-bindings/vst3editor.h"

using namespace Steinberg;

namespace damienlab {

//------------------------------------------------------------------------
// RyuichiReverbController Implementation
//------------------------------------------------------------------------
tresult PLUGIN_API RyuichiReverbController::initialize (FUnknown* context)
{
	// Here the Plug-in will be instantiated

	//---do not forget to call parent ------
	tresult result = EditControllerEx1::initialize (context);
	if (result != kResultOk)
	{
		return result;
	}

	// Here you could register some parameters

	return kResultOk;
}

//------------------------------------------------------------------------
tresult PLUGIN_API RyuichiReverbController::terminate ()
{
	// Here the Plug-in will be de-instantiated, last possibility to remove some memory!

	//---do not forget to call parent ------
	return EditControllerEx1::terminate ();
}

//------------------------------------------------------------------------
tresult PLUGIN_API RyuichiReverbController::setComponentState (IBStream* state)
{
	// Here you get the state of the component (Processor part)
	/*if (!state)
		return kResultFalse;*/

	return kResultOk;
}

//------------------------------------------------------------------------
tresult PLUGIN_API RyuichiReverbController::setState (IBStream* state)
{
	// Here you get the state of the controller

	return kResultOk;
}

//------------------------------------------------------------------------
tresult PLUGIN_API RyuichiReverbController::getState (IBStream* state)
{
	// Here you are asked to deliver the state of the controller (if needed)
	// Note: the real state of your plug-in is saved in the processor

	return kResultOk;
}

//------------------------------------------------------------------------
IPlugView* PLUGIN_API RyuichiReverbController::createView (FIDString name)
{
	// Here the Host wants to open your editor (if you have one)
	//if (FIDStringsEqual (name, Vst::ViewType::kEditor))
	//{
	//	// create your editor here and return a IPlugView ptr of it
	//	auto* view = new VSTGUI::VST3Editor (this, "view", "RyuichiReverbeditor.uidesc");
	//	return view;
	//}
	return nullptr;
}

//------------------------------------------------------------------------
} // namespace damienlab
