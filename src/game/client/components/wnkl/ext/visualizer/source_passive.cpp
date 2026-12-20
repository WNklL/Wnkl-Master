/* Copyright © 2026 WNKL Team */
#include "source.h"

namespace WnklVisualizer
{

namespace
{
class CPassiveVisualizerSource final : public IVisualizerSource
{
public:
	void SetPlaybackHint(const SVisualizerPlaybackHint &Hint) override
	{
		(void)Hint;
	}

	void SetConfig(const SVisualizerConfig &Config) override
	{
		(void)Config;
	}

	bool PollFrame(SVisualizerFrame &OutFrame) override
	{
		OutFrame = SVisualizerFrame();
		OutFrame.m_IsPassiveFallback = true;
		OutFrame.m_BackendStatus = EVisualizerBackendStatus::FALLBACK;
		return false;
	}
};
} // namespace

std::unique_ptr<IVisualizerSource> CreatePassiveVisualizerSource()
{
	return std::make_unique<CPassiveVisualizerSource>();
}

} // namespace WnklVisualizer
