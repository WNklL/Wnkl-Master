#ifndef GAME_EDITOR_ENUMS_H
#define GAME_EDITOR_ENUMS_H

constexpr const char *GAME_TILE_OP_NAMES[] = {
	"Hava",
	"Tutunabilir",
	"Ölümcül",
	"Tutunulamaz",
	"İçinden Kanca Geçen",
	"Freeze",
	"Unfreeze",
	"Deep Freeze",
	"Deep Unfreeze",
	"Mavi Kontrol-Tele",
	"Kırmızı Kontrol-Tele",
	"Canlı Freeze",
	"Canlı Unfreeze",
};
enum class EGameTileOp
{
	AIR,
	HOOKABLE,
	DEATH,
	UNHOOKABLE,
	HOOKTHROUGH,
	FREEZE,
	UNFREEZE,
	DEEP_FREEZE,
	DEEP_UNFREEZE,
	BLUE_CHECK_TELE,
	RED_CHECK_TELE,
	LIVE_FREEZE,
	LIVE_UNFREEZE,
};

constexpr const char *AUTOMAP_REFERENCE_NAMES[] = {
	"Oyun Katmanı",
	"Tutunabilir",
	"Ölümcül",
	"Tutunulamaz",
	"Freeze",
	"Unfreeze",
	"Deep Freeze",
	"Deep Unfreeze",
	"Canlı Freeze",
	"Canlı Unfreeze",
};

#endif
