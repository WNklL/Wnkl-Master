/* Copyright © 2026 WNKL Team */
#ifndef GAME_CLIENT_COMPONENTS_WNKL_EXT_VISUALIZER_SOURCE_H
#define GAME_CLIENT_COMPONENTS_WNKL_EXT_VISUALIZER_SOURCE_H

#include "types.h"

#include <memory>

namespace WnklVisualizer
{

class IVisualizerSource
{
public:
	virtual ~IVisualizerSource() = default;

	virtual void SetPlaybackHint(const SVisualizerPlaybackHint &Hint) = 0;
	virtual void SetConfig(const SVisualizerConfig &Config) = 0;
	virtual bool PollFrame(SVisualizerFrame &OutFrame) = 0;
};

std::unique_ptr<IVisualizerSource> CreatePulseVisualizerSource();
std::unique_ptr<IVisualizerSource> CreateWasapiVisualizerSource();
std::unique_ptr<IVisualizerSource> CreatePassiveVisualizerSource();

} // namespace WnklVisualizer

#endif // GAME_CLIENT_COMPONENTS_WNKL_EXT_VISUALIZER_SOURCE_H
