#ifndef ENGINE_CLIENT_ANDROID_LIFECYCLE_H
#define ENGINE_CLIENT_ANDROID_LIFECYCLE_H

#include <base/detect.h>

#include <string>

struct SAndroidSafeAreaInsets
{
	int m_Left = 0;
	int m_Top = 0;
	int m_Right = 0;
	int m_Bottom = 0;
};

#if defined(CONF_PLATFORM_ANDROID)
#include <android/android_main.h>
#endif

namespace AndroidLifecycle
{
inline SAndroidSafeAreaInsets GetSafeAreaInsets()
{
#if defined(CONF_PLATFORM_ANDROID)
	return GetAndroidSafeAreaInsets();
#else
	return {};
#endif
}

inline int ConsumeMemoryTrimLevel()
{
#if defined(CONF_PLATFORM_ANDROID)
	return ConsumeAndroidMemoryTrimLevel();
#else
	return 0;
#endif
}

inline bool OpenImportDocument()
{
#if defined(CONF_PLATFORM_ANDROID)
	return OpenAndroidImportDocument();
#else
	return false;
#endif
}

inline bool ExportDocument(const char *pSuggestedName, const char *pContent)
{
#if defined(CONF_PLATFORM_ANDROID)
	return ExportAndroidDocument(pSuggestedName, pContent);
#else
	(void)pSuggestedName;
	(void)pContent;
	return false;
#endif
}

inline bool ConsumeImportedDocument(std::string &OutContent)
{
#if defined(CONF_PLATFORM_ANDROID)
	return ConsumeAndroidImportedDocument(OutContent);
#else
	OutContent.clear();
	return false;
#endif
}
} // namespace AndroidLifecycle

#endif // ENGINE_CLIENT_ANDROID_LIFECYCLE_H
