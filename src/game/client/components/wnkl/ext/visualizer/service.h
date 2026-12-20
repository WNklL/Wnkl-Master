/* Copyright © 2026 WNKL Team */
#ifndef GAME_CLIENT_COMPONENTS_WNKL_EXT_VISUALIZER_SERVICE_H
#define GAME_CLIENT_COMPONENTS_WNKL_EXT_VISUALIZER_SERVICE_H

#include "types.h"

#include <memory>

namespace WnklVisualizer
{

class IVisualizerSource;

class CRealtimeMusicVisualizer
{
	std::unique_ptr<IVisualizerSource> m_pSource;
	SVisualizerConfig m_Config;
	bool m_ConfigInitialized = false;

	void RefreshConfig();

public:
	CRealtimeMusicVisualizer();
	~CRealtimeMusicVisualizer();

	void SetPlaybackHint(const SVisualizerPlaybackHint &Hint);
	bool PollFrame(SVisualizerFrame &OutFrame);
};

} // namespace WnklVisualizer

#endif // GAME_CLIENT_COMPONENTS_WNKL_EXT_VISUALIZER_SERVICE_H
