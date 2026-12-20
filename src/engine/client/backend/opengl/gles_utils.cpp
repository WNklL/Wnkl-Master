#include "gles_utils.h"

#include <base/str.h>
#include <engine/client/graphics_threaded.h>

#include <algorithm>

bool ParseGlesVersionString(const char *pStr, int &VersionMajor, int &VersionMinor, int &VersionPatch)
{
	VersionMajor = 0;
	VersionMinor = 0;
	VersionPatch = 0;
	if(!pStr)
		return false;

	const char *pCursor = pStr;
	static constexpr const char *PREFIX_ES = "OpenGL ES ";
	static constexpr const char *PREFIX_ES_CM = "OpenGL ES-CM ";
	static constexpr const char *PREFIX_ES_CL = "OpenGL ES-CL ";
	if(str_comp_num(pCursor, PREFIX_ES, str_length(PREFIX_ES)) == 0)
		pCursor += str_length(PREFIX_ES);
	else if(str_comp_num(pCursor, PREFIX_ES_CM, str_length(PREFIX_ES_CM)) == 0)
		pCursor += str_length(PREFIX_ES_CM);
	else if(str_comp_num(pCursor, PREFIX_ES_CL, str_length(PREFIX_ES_CL)) == 0)
		pCursor += str_length(PREFIX_ES_CL);

	char aCurNumberStr[32];
	size_t CurNumberStrLen = 0;
	size_t TotalNumbersPassed = 0;
	int aNumbers[3] = {0, 0, 0};
	bool LastWasNumber = false;
	while(*pCursor && TotalNumbersPassed < 3)
	{
		if(str_isnum(*pCursor))
		{
			if(CurNumberStrLen + 1 < sizeof(aCurNumberStr))
				aCurNumberStr[CurNumberStrLen++] = *pCursor;
			LastWasNumber = true;
		}
		else if(LastWasNumber && (*pCursor == '.' || *pCursor == ' ' || *pCursor == '-'))
		{
			if(CurNumberStrLen > 0)
			{
				aCurNumberStr[CurNumberStrLen] = '\0';
				aNumbers[TotalNumbersPassed++] = str_toint(aCurNumberStr);
				CurNumberStrLen = 0;
			}
			LastWasNumber = false;
			if(*pCursor == ' ' || *pCursor == '-')
				break;
		}
		else if(TotalNumbersPassed == 0 && !LastWasNumber)
		{
			// Skip leading non-digit tokens if driver returned non-standard prefix
		}
		else if(LastWasNumber)
		{
			break;
		}
		++pCursor;
	}

	if(CurNumberStrLen > 0 && TotalNumbersPassed < 3)
	{
		aCurNumberStr[CurNumberStrLen] = '\0';
		aNumbers[TotalNumbersPassed++] = str_toint(aCurNumberStr);
	}

	if(TotalNumbersPassed < 2 || aNumbers[0] <= 0)
		return false;

	VersionMajor = aNumbers[0];
	VersionMinor = TotalNumbersPassed >= 2 ? aNumbers[1] : 0;
	VersionPatch = TotalNumbersPassed >= 3 ? aNumbers[2] : 0;
	return true;
}

bool IsGlesVersionSupported(int RequestedMajor, int RequestedMinor, int ActualMajor, int ActualMinor)
{
	if(ActualMajor > RequestedMajor)
		return true;
	if(ActualMajor < RequestedMajor)
		return false;
	return ActualMinor >= RequestedMinor;
}

bool ShouldDownscaleTextureForQuality(int Width, int Height, int TextureQuality, int Flags, bool IsAlphaOnly)
{
	if(IsAlphaOnly)
		return false;
	if(TextureQuality >= 2)
		return false;
	// Preserve small UI icons/cursors intact; downscale larger tilesets, skins, and custom backgrounds
	const int MaxDim = std::max(Width, Height);
	const int QualityCap = (TextureQuality <= 0) ? 512 : 1024;
	if((Flags & TextureFlag::NO_MIPMAPS) != 0 && MaxDim <= 512)
		return false;
	return MaxDim > QualityCap;
}

bool ComputeDownsampledTextureSize(int Width, int Height, int TextureQuality, int MaxTexSize, int &OutWidth, int &OutHeight, int &OutRescaleCount)
{
	OutWidth = Width;
	OutHeight = Height;
	OutRescaleCount = 0;
	if(Width <= 0 || Height <= 0)
		return false;

	int EffectiveLimit = MaxTexSize > 0 ? MaxTexSize : 4096;
	if(TextureQuality <= 0)
		EffectiveLimit = std::min(EffectiveLimit, 512);
	else if(TextureQuality == 1)
		EffectiveLimit = std::min(EffectiveLimit, 1024);

	while((OutWidth > EffectiveLimit || OutHeight > EffectiveLimit) && OutWidth > 2 && OutHeight > 2)
	{
		OutWidth = std::max(1, OutWidth >> 1);
		OutHeight = std::max(1, OutHeight >> 1);
		++OutRescaleCount;
	}
	return OutRescaleCount > 0;
}

void ClampGlesDriverVersion(bool HasEs3Support, int &Major, int &Minor, int &Patch, int &QuadAsTriangle)
{
	if(HasEs3Support)
	{
		// Default GfxGLMajor starts at 1 in config_variables.h; promote initial default to GLES 3.0
		// while preserving an explicit/fallback GLES 2.0 configuration.
		if(Major == 2)
		{
			Major = 2;
			Minor = 0;
			Patch = 0;
			QuadAsTriangle = 1;
		}
		else if(Major < 1 || Major >= 3 || Major == 1)
		{
			Major = 3;
			Minor = 0;
			Patch = 0;
		}
	}
	else
	{
		if(Major >= 2)
		{
			Major = 2;
			Minor = 0;
			Patch = 0;
			QuadAsTriangle = 1;
		}
		else
		{
			Major = 1;
			Minor = 0;
			Patch = 0;
			QuadAsTriangle = 1;
		}
	}
}

bool NextFallbackGlesVersion(bool HasEs3Support, int &Major, int &Minor, int &Patch)
{
	if(HasEs3Support && Major >= 3)
	{
		Major = 2;
		Minor = 0;
		Patch = 0;
		return true;
	}
	return false;
}
