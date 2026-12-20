#ifndef ENGINE_CLIENT_BACKEND_OPENGL_GLES_UTILS_H
#define ENGINE_CLIENT_BACKEND_OPENGL_GLES_UTILS_H

// Parses a GL/GLES version string (e.g. "OpenGL ES 3.2 v1.r32", "OpenGL ES 2.0", "OpenGL ES-CM 1.1")
// into Major, Minor, and Patch integers. Returns true if at least major.minor were parsed.
bool ParseGlesVersionString(const char *pStr, int &VersionMajor, int &VersionMinor, int &VersionPatch);

// Returns true if the detected driver GLES version satisfies the requested version.
bool IsGlesVersionSupported(int RequestedMajor, int RequestedMinor, int ActualMajor, int ActualMinor);

// Determines whether a texture should be considered for quality-based downscaling before GPU upload.
// Small UI textures and no-mipmap glyph textures are preserved at native resolution to avoid blurry text.
bool ShouldDownscaleTextureForQuality(int Width, int Height, int TextureQuality, int Flags, bool IsAlphaOnly);

// Computes downsampled dimensions respecting TextureQuality (0=Low max 512, 1=Medium max 1024, 2=High native)
// and GPU MaxTexSize. Returns true if dimensions were reduced.
bool ComputeDownsampledTextureSize(int Width, int Height, int TextureQuality, int MaxTexSize, int &OutWidth, int &OutHeight, int &OutRescaleCount);

// Clamps requested GLES major/minor/patch version cleanly while allowing both ES 3.0 (default)
// and ES 2.0 fallback when ES3 support is compiled in.
void ClampGlesDriverVersion(bool HasEs3Support, int &Major, int &Minor, int &Patch, int &QuadAsTriangle);

// Computes the next fallback GLES version to try after a context/version failure.
// Returns true if a lower version is available.
bool NextFallbackGlesVersion(bool HasEs3Support, int &Major, int &Minor, int &Patch);

#endif // ENGINE_CLIENT_BACKEND_OPENGL_GLES_UTILS_H
