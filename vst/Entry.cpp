// SPDX-License-Identifier: AGPL-3.0-or-later
#include "PluginProcessor.h"
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){
 auto path=juce::SystemStats::getEnvironmentVariable("TROLLFX_VORTEX_ROM",{});
 auto f=path.isNotEmpty()?juce::File(path):juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("TROLLfx/MorphLab/vortex.bin");
 juce::MemoryBlock rom; f.loadFileAsData(rom);
 return new vortex::VortexProcessor(&rom);
}
