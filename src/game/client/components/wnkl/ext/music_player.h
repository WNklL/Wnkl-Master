/* Copyright © 2026 WNKL Team */
#ifndef GAME_CLIENT_COMPONENTS_WNKL_EXT_MUSIC_PLAYER_H
#define GAME_CLIENT_COMPONENTS_WNKL_EXT_MUSIC_PLAYER_H

#include <base/color.h>
#include <base/vmath.h>
#include <engine/console.h>
#include <engine/graphics.h>
#include <game/client/component.h>
#include <game/client/ui_rect.h>

#include "music_player_lyrics.h"
#include "visualizer/analyzer.h"
#include "visualizer/service.h"
#include "visualizer/types.h"

#include <array>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

class CHttpRequest;

class CMusicPlayer : public CComponent
{
public:
	static constexpr int MAX_VISUALIZER_BARS = 12;

	struct STrackInfo
	{
		std::string m_Title;
		std::string m_Artist;
		std::string m_Album;
		std::string m_Source;
		bool m_Playing = false;
		bool m_Valid = false;
		int64_t m_PositionMs = 0;
		int64_t m_DurationMs = 0;
	};

	CMusicPlayer();
	~CMusicPlayer() override;

	int Sizeof() const override { return sizeof(*this); }

	void OnReset() override;
	void OnShutdown() override;
	void OnRender() override;
	void OnConsoleInit() override;

	void PlayPause();
	void Next();
	void Previous();

	const STrackInfo &TrackInfo() const { return m_Track; }
	bool IsPlaying() const { return m_Track.m_Playing; }

private:
	STrackInfo m_Track;
	int64_t m_LastPollTick = 0;
	float m_VisualProgress = 0.0f;
	float m_ScrollOffset = 0.0f;
	float m_ScrollWaitTimer = 0.0f;
	std::string m_LastScrollTitle;
	float m_HoverAnimation = 0.0f;

	// Real-time WASAPI FFT Visualizer
	std::unique_ptr<WnklVisualizer::CRealtimeMusicVisualizer> m_pRealtimeVisualizer;
	WnklVisualizer::SVisualizerFrame m_VisualizerFrame;
	std::array<float, MAX_VISUALIZER_BARS> m_aVisualizerLevels{};

	// Lyrics system
	CMusicPlayerLyrics m_Lyrics;

	// Album cover art texture & download
	IGraphics::CTextureHandle m_ArtTexture;
	IGraphics::CTextureHandle m_LogoTexture;
	bool m_LogoLoadAttempted = false;
	std::shared_ptr<CHttpRequest> m_pArtSearchRequest;
	std::shared_ptr<CHttpRequest> m_pArtImageRequest;
	std::string m_LoadedArtTrackKey;
	std::string m_PendingArtUrl;
	int m_ArtSearchStage = 0;
	bool m_SmtcThumbConsumed = false;
	bool m_HasCoverBarPalette = false;
	std::vector<uint8_t> m_vPendingThumbBytes;
	std::string m_CleanTrackTitle;
	std::string m_CleanTrackArtist;
	ColorRGBA m_CoverDominantColor{0.62f, 0.52f, 0.92f, 1.0f};
	std::array<ColorRGBA, MAX_VISUALIZER_BARS> m_aCoverBarTopColors{};
	std::array<ColorRGBA, MAX_VISUALIZER_BARS> m_aCoverBarBottomColors{};

#if defined(CONF_FAMILY_WINDOWS)
	class CSmtcMonitor;
	std::unique_ptr<CSmtcMonitor> m_pSmtcMonitor;
#endif

	void PollMediaStatus();
	void UpdateVisualizer(float Delta);
	void UpdateAlbumArt();
	void StartArtSearchRequest(const std::string &Query, int Stage);
	void StartArtImageDownload(const char *pUrl);
	bool ApplyCoverImageBytes(const uint8_t *pData, size_t DataSize);
	void EnsureLogoTexture(IGraphics *pGraphics);
	void RenderHud();

	static void ConPlayPause(IConsole::IResult *pResult, void *pUserData);
	static void ConNext(IConsole::IResult *pResult, void *pUserData);
	static void ConPrev(IConsole::IResult *pResult, void *pUserData);
};

#endif // GAME_CLIENT_COMPONENTS_WNKL_EXT_MUSIC_PLAYER_H
