#include "explanations.h"

#include <base/system.h>

#include <game/mapitems.h>

// DDNet entity explanations by Lady Saavik
// TODO: Add other entities' tiles' explanations and improve new ones

// Tile Numbers For Explanations - TODO: Add/Improve tiles and explanations
enum
{
	TILE_PUB_AIR = 0,
	TILE_PUB_HOOKABLE = 1,
	TILE_PUB_DEATH = 2,
	TILE_PUB_UNHOOKABLE = 3,

	TILE_PUB_CREDITS1 = 140,
	TILE_PUB_CREDITS2 = 141,
	TILE_PUB_CREDITS3 = 142,
	TILE_PUB_CREDITS4 = 143,
	TILE_PUB_CREDITS5 = 156,
	TILE_PUB_CREDITS6 = 157,
	TILE_PUB_CREDITS7 = 158,
	TILE_PUB_CREDITS8 = 159,

	TILE_PUB_ENTITIES_OFF1 = 190,
	TILE_PUB_ENTITIES_OFF2 = 191,
};

enum
{
	TILE_FNG_SPIKE_GOLD = 7,
	TILE_FNG_SPIKE_NORMAL = 8,
	TILE_FNG_SPIKE_RED = 9,
	TILE_FNG_SPIKE_BLUE = 10,
	TILE_FNG_SCORE_RED = 11,
	TILE_FNG_SCORE_BLUE = 12,

	TILE_FNG_SPIKE_GREEN = 14,
	TILE_FNG_SPIKE_PURPLE = 15,

	TILE_FNG_SPAWN = 192,
	TILE_FNG_SPAWN_RED = 193,
	TILE_FNG_SPAWN_BLUE = 194,
	TILE_FNG_FLAG_RED = 195,
	TILE_FNG_FLAG_BLUE = 196,
	TILE_FNG_SHIELD = 197,
	TILE_FNG_HEART = 198,
	TILE_FNG_SHOTGUN = 199,
	TILE_FNG_GRENADE = 200,
	TILE_FNG_NINJA = 201,
	TILE_FNG_LASER = 202,

	TILE_FNG_SPIKE_OLD1 = 208,
	TILE_FNG_SPIKE_OLD2 = 209,
	TILE_FNG_SPIKE_OLD3 = 210,
};

enum
{
	TILE_VANILLA_SPAWN = 192,
	TILE_VANILLA_SPAWN_RED = 193,
	TILE_VANILLA_SPAWN_BLUE = 194,
	TILE_VANILLA_FLAG_RED = 195,
	TILE_VANILLA_FLAG_BLUE = 196,
	TILE_VANILLA_SHIELD = 197,
	TILE_VANILLA_HEART = 198,
	TILE_VANILLA_SHOTGUN = 199,
	TILE_VANILLA_GRENADE = 200,
	TILE_VANILLA_NINJA = 201,
	TILE_VANILLA_LASER = 202,
};

const char *CExplanations::ExplainDDNet(int Tile, int Layer)
{
	switch(Tile)
	{
	case TILE_AIR:
		return "BOŞ: Silgi olarak kullanılabilir.";
	case TILE_SOLID:
		if(Layer == LAYER_GAME)
			return "TUTUNABİLİR: Kanca atılabilir ve çarpışılabilir.";
		break;
	case TILE_DEATH:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT)
			return "ÖLÜM: Tee'yi öldürür.";
		break;
	case TILE_NOHOOK:
		if(Layer == LAYER_GAME)
			return "TUTUNULAMAZ: Kanca atılamaz ancak çarpışılabilir.";
		break;
	case TILE_NOLASER:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT)
			return "LAZER ENGELLEYİCİ: Çeken/Dönen lazer ve plazma taretlerinin tee'lere ulaşmasını engeller.";
		break;
	case TILE_THROUGH_CUT:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT)
			return "İÇİNDEN TUTUNMA: Yeni içinden tutunma karosu için kısayol.";
		break;
	case TILE_THROUGH_ALL:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT)
			return "İÇİNDEN TUTUNMA: Bir çarpışma karosuyla birleştirildiğinde içinden tutunma sağlar, aksi halde her yönden kancayı durdurur.";
		break;
	case TILE_THROUGH_DIR:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT)
			return "İÇİNDEN TUTUNMA: Bir çarpışma karosuyla birleştirildiğinde içinden tutunma sağlar, aksi halde tek yönden kancayı durdurur.";
		break;
	case TILE_THROUGH:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT)
			return "İÇİNDEN TUTUNMA: Tutunabilir/Tutunulamaz karolarla birleştirilerek duvarların arkasına kanca atılmasını sağlar.";
		break;
	case TILE_JUMP:
		if(Layer == LAYER_SWITCH)
			return "ZIPLAMA: Belirlenen zıplama sayısını ayarlar (varsayılan 2).";
		break;
	case TILE_FREEZE:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT)
			return "FREEZE: Tee'leri 3 saniye dondurur.";
		if(Layer == LAYER_SWITCH)
			return "FREEZE: Tee'leri belirlenen saniye kadar dondurur.";
		break;
	case TILE_UNFREEZE:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT)
			return "UNFREEZE: Dondurmayı anında kaldırır.";
		break;
	case TILE_TELEINEVIL:
		if(Layer == LAYER_TELE)
			return "KIRMIZI IŞINLANMA: Bu karoya değen tee, aynı numaralı TO noktasında belirir. Hız ve kancalar sıfırlanır.";
		break;
	case TILE_DFREEZE:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT || Layer == LAYER_SWITCH)
			return "DEEP FREEZE: Kalıcı dondurma. Sadece UNDEEP karosu bu etkiyi kaldırabilir.";
		break;
	case TILE_DUNFREEZE:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT || Layer == LAYER_SWITCH)
			return "UNDEEP: DEEP FREEZE etkisini kaldırır.";
		break;
	case TILE_LFREEZE:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT || Layer == LAYER_SWITCH)
			return "CANLI FREEZE: Canlı donmuş tee hareket edemez veya zıplayamaz; kanca ve silahlar kullanılabilir.";
		break;
	case TILE_LUNFREEZE:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT || Layer == LAYER_SWITCH)
			return "CANLI UNFREEZE: CANLI FREEZE etkisini kaldırır.";
		break;
	case TILE_TELEINWEAPON:
		if(Layer == LAYER_TELE)
			return "SİLAH IŞINLANMA: İçine atılan mermileri TELEPORT TO noktasına ışınlar. Yön, açı ve uzunluk korunur.";
		break;
	case TILE_TELEINHOOK:
		if(Layer == LAYER_TELE)
			return "KANCA IŞINLANMA: İçine giren kancaları TELEPORT TO noktasına ışınlar. Yön, açı ve uzunluk korunur.";
		break;
	case TILE_WALLJUMP:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT)
			return "DUVAR ZIPLAMASI: Duvarın yanına yerleştirilir. Duvara tırmanmayı sağlar.";
		break;
	case TILE_EHOOK_ENABLE:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT)
			return "SONSUZ KANCA: Sonsuz kancayı etkinleştirir.";
		break;
	case TILE_EHOOK_DISABLE:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT)
			return "SONSUZ KANCA KAPALI: Sonsuz kancayı devre dışı bırakır.";
		break;
	case TILE_HIT_ENABLE:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT)
			return "VURUŞ AÇIK: Diğer oyunculara vurabilirsiniz.";
		if(Layer == LAYER_SWITCH)
			return "VURUŞ AÇIK: Gecikme numarasıyla belirli silahlar için vurmayı açabilirsiniz.";
		break;
	case TILE_HIT_DISABLE:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT)
			return "VURUŞ KAPALI: Diğer oyunculara vuramazsınız.";
		if(Layer == LAYER_SWITCH)
			return "VURUŞ KAPALI: Gecikme numarasıyla belirli silahlar için vurmayı kapatabilirsiniz.";
		break;
	case TILE_SOLO_ENABLE:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT)
			return "SOLO: Solo bölüme girdiniz.";
		break;
	case TILE_SOLO_DISABLE: // also TILE_SWITCHTIMEDOPEN
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT)
			return "SOLO: Solo bölümden çıktınız.";
		if(Layer == LAYER_SWITCH)
			return "ZAMAN ANAHTARI: Aynı numaralı anahtarı (örn. kapıyı kapatır) belirlenen saniye boyunca açar.";
		break;
	case TILE_SWITCHTIMEDCLOSE:
		if(Layer == LAYER_SWITCH)
			return "ZAMAN ANAHTARI: Aynı numaralı anahtarı (örn. kapıyı açar) belirlenen saniye boyunca kapatır.";
		break;
	case TILE_SWITCHOPEN:
		if(Layer == LAYER_SWITCH)
			return "ANAHTAR: Aynı numaralı anahtarı etkinleştirir (örn. kapıyı kapatır).";
		break;
	case TILE_SWITCHCLOSE:
		if(Layer == LAYER_SWITCH)
			return "ANAHTAR: Aynı numaralı anahtarı devre dışı bırakır (örn. kapıyı açar).";
		break;
	case TILE_TELEIN:
		if(Layer == LAYER_TELE)
			return "MAVİ IŞINLANMA: Bu karoya değen tee, aynı numaralı TO noktasında belirir. Hız ve kanca korunur.";
		break;
	case TILE_TELEOUT:
		if(Layer == LAYER_TELE)
			return "IŞINLANMA HEDEFİ: Aynı numaraya sahip girişler, silah ve kanca ışınlanmaları için hedef nokta.";
		break;
	case TILE_SPEED_BOOST_OLD:
		if(Layer == LAYER_SPEEDUP)
			return "ESKİ HIZLANDIRICI: Tee'ye belirlenen hızı verir. Ok yönü ve açıyı gösterir. Artık kullanılmıyor.";
		break;
	case TILE_TELECHECK: // also TILE_SPEED_BOOST
		if(Layer == LAYER_TELE)
			return "KONTROL NOKTASI IŞINLANMASI: Bu karoya dokunduktan sonra herhangi bir CFRM sizi aynı numaralı CTO'ya ışınlar.";
		if(Layer == LAYER_SPEEDUP)
			return "HIZLANDIRICI: Tee'ye belirlenen hızı verir. Ok yönü ve açıyı gösterir.";
		break;
	case TILE_TELECHECKOUT:
		if(Layer == LAYER_TELE)
			return "KONTROL NOKTASI HEDEFİ: Aynı numaralı kontrol noktasına dokunup CFROM ışınlanmasına giren tee'ler burada belirir.";
		break;
	case TILE_TELECHECKIN:
		if(Layer == LAYER_TELE)
			return "MAVİ KONTROL NOKTASI IŞINLANMASI: Tee'leri en son dokunulan kontrol noktasıyla aynı numaralı CTO'ya gönderir. Hız ve kanca korunur.";
		break;
	case TILE_REFILL_JUMPS:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT)
			return "ZIPLAMA DOLDURUCU: Tüm zıplamaları yeniler.";
		break;
	case TILE_START:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT)
			return "BAŞLANGIÇ: Yarış sürenizi saymaya başlar.";
		break;
	case TILE_FINISH:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT)
			return "BİTİŞ: Yarışın sonu.";
		break;
	case TILE_STOP:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT)
			return "DURDURUCU: İçinden kanca atabilir ve ateş edebilirsiniz. Okun tersi yönde içinden geçemezsiniz.";
		break;
	case TILE_STOPS:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT)
			return "DURDURUCU: İçinden kanca atabilir ve ateş edebilirsiniz. Okların tersi yönünde içinden geçemezsiniz.";
		break;
	case TILE_STOPA:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT)
			return "DURDURUCU: İçinden kanca atabilir ve ateş edebilirsiniz. İçinden geçemezsiniz.";
		break;
	case TILE_TELECHECKINEVIL:
		if(Layer == LAYER_TELE)
			return "KIRMIZI KONTROL NOKTASI IŞINLANMASI: Tee'leri son dokunulan kontrol noktası numarasına sahip CTO'ya gönderir. Hız ve kanca sıfırlanır.";
		break;
	case TILE_CP:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT)
			return "YAVAŞLATICI: Silahların, kalkanın, canın ve dönen lazerin yavaş hareket etmesine neden olur.";
		break;
	case TILE_CP_F:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT)
			return "HIZLANDIRICI: Silahların, kalkanın, canın ve dönen lazerin hızlı hareket etmesine neden olur.";
		break;
	case TILE_TUNE:
		if(Layer == LAYER_TUNE)
			return "AYAR BÖLGESİ: Tanımlanan özel sunucu ayarlarının (tune) çalıştığı alan.";
		break;
	case TILE_OLDLASER:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT)
			return "GENEL ESKİ POMPALI: Pompalı sekse bile daima ateş edene doğru çeker. Atıcı kendine vuramaz. Haritanın herhangi bir yerine sadece 1 karo yerleştirin.";
		break;
	case TILE_NPC:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT)
			return "GENEL ÇARPIŞMA KAPALI: Kimse kimseyle çarpışamaz. Haritaya yalnızca 1 karo yerleştirin.";
		break;
	case TILE_EHOOK:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT)
			return "GENEL SONSUZ KANCA AÇIK: Herkes sonsuz kancaya sahip olur. Haritaya yalnızca 1 karo yerleştirin.";
		break;
	case TILE_NOHIT:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT)
			return "GENEL VURUŞ KAPALI: Kimse kimseye vuramaz. Haritaya yalnızca 1 karo yerleştirin.";
		break;
	case TILE_NPH:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT)
			return "GENEL KANCA KAPALI: Kimse kimseye kanca atamaz. Haritaya yalnızca 1 karo yerleştirin.";
		break;
	case TILE_UNLOCK_TEAM:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT)
			return "TAKIM KİLİDİNİ KALDIR: Biri öldüğünde tüm takımın ölmemesi için takım kilidini zorla kaldırır.";
		break;
	case TILE_ADD_TIME:
		if(Layer == LAYER_SWITCH)
			return "CEZA: Mevcut yarış sürenize ekleme yapar. BONUS'un tersidir.";
		break;
	case TILE_NPC_DISABLE:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT)
			return "ÇARPIŞMA KAPALI: Diğer oyuncularla çarpışamazsınız.";
		break;
	case TILE_UNLIMITED_JUMPS_DISABLE:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT)
			return "SÜPER ZIPLAMA KAPALI: Sınırsız havada zıplamaya sahip olmazsınız.";
		break;
	case TILE_JETPACK_DISABLE:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT)
			return "JETPACK KAPALI: Jetpack silahınızı kaybedersiniz.";
		break;
	case TILE_NPH_DISABLE:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT)
			return "DİĞERLERİNE KANCA KAPALI: Başkalarına kanca atamazsınız.";
		break;
	case TILE_SUBTRACT_TIME:
		if(Layer == LAYER_SWITCH)
			return "BONUS: Mevcut yarış sürenizden zaman eksiltir. CEZA'nın tersidir.";
		break;
	case TILE_NPC_ENABLE:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT)
			return "ÇARPIŞMA: Diğer oyuncularla çarpışabilirsiniz.";
		break;
	case TILE_UNLIMITED_JUMPS_ENABLE:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT)
			return "SÜPER ZIPLAMA: Sınırsız havada zıplama hakkınız olur.";
		break;
	case TILE_JETPACK_ENABLE:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT)
			return "JETPACK: Jetpack silahına sahip olursunuz.";
		break;
	case TILE_NPH_ENABLE:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT)
			return "DİĞERLERİNE KANCA: Başkalarına kanca atabilirsiniz.";
		break;
	case TILE_CREDITS_1:
	case TILE_CREDITS_2:
	case TILE_CREDITS_3:
	case TILE_CREDITS_4:
	case TILE_CREDITS_5:
	case TILE_CREDITS_6:
	case TILE_CREDITS_7:
	case TILE_CREDITS_8:
		return "EMEĞİ GEÇENLER: Varlıkları tasarlayanlar.";
	case TILE_ENTITIES_OFF_1:
	case TILE_ENTITIES_OFF_2:
		return "VARLIKLAR KAPALI İŞARETİ: Varlıklar açık oynayanları haritadaki önemli ipuçları, işaretler veya yazılar hakkında bilgilendirir.";
	// Entities
	case ENTITY_OFFSET + ENTITY_SPAWN:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT)
			return "DOĞMA NOKTASI: Oyuna katılan veya haritada ölen tee'ler burada belirir.";
		break;
	case ENTITY_OFFSET + ENTITY_SPAWN_RED:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT)
			return "DOĞMA NOKTASI: Kırmızı takım üyeleri burada doğar, DDRace'de normal doğma noktasıyla aynıdır.";
		break;
	case ENTITY_OFFSET + ENTITY_SPAWN_BLUE:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT)
			return "DOĞMA NOKTASI: Mavi takım üyeleri burada doğar, DDRace'de normal doğma noktasıyla aynıdır.";
		break;
	case ENTITY_OFFSET + ENTITY_FLAGSTAND_RED:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT)
			return "BAYRAK: DDRace'de kullanılmaz. Kırmızı takım bayrağının bulunduğu yer.";
		break;
	case ENTITY_OFFSET + ENTITY_FLAGSTAND_BLUE:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT)
			return "BAYRAK: DDRace'de kullanılmaz. Mavi takım bayrağının bulunduğu yer.";
		break;
	case ENTITY_OFFSET + ENTITY_ARMOR_1:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT || Layer == LAYER_SWITCH)
			return "KALKAN: Tüm silahları (çekiç ve tabanca hariç) geri alır.";
		break;
	case ENTITY_OFFSET + ENTITY_HEALTH_1:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT || Layer == LAYER_SWITCH)
			return "CAN: FREEZE karosu gibi çalışır. Tee'leri varsayılan olarak 3 saniye dondurur.";
		break;
	case ENTITY_OFFSET + ENTITY_WEAPON_SHOTGUN:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT || Layer == LAYER_SWITCH)
			return "POMPALI: Tee'leri kendine doğru çeker. Duvarlardan seker.";
		break;
	case ENTITY_OFFSET + ENTITY_WEAPON_GRENADE:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT || Layer == LAYER_SWITCH)
			return "BOMBAATAR: Patlayan mermiler atar. Roket olarak da bilinir.";
		break;
	case ENTITY_OFFSET + ENTITY_POWERUP_NINJA:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT || Layer == LAYER_SWITCH)
			return "NINJA: En karanlık gecelerde sizi görünmez yapar.";
		break;
	case ENTITY_OFFSET + ENTITY_WEAPON_LASER:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT || Layer == LAYER_SWITCH)
			return "LAZER (TÜFEK): Vurulan tee'nin donmasını çözer. Duvarlardan seker.";
		break;
	case ENTITY_OFFSET + ENTITY_LASER_FAST_CCW:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT || Layer == LAYER_SWITCH)
			return "DÖNEN LAZER: Dondurucu lazerin (LAZER UZUNLUĞU ile yapılan) başladığı karo. Saat yönünün tersine, hızlı.";
		break;
	case ENTITY_OFFSET + ENTITY_LASER_NORMAL_CCW:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT || Layer == LAYER_SWITCH)
			return "DÖNEN LAZER: Dondurucu lazerin başladığı karo. Saat yönünün tersine, orta hızda.";
		break;
	case ENTITY_OFFSET + ENTITY_LASER_SLOW_CCW:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT || Layer == LAYER_SWITCH)
			return "DÖNEN LAZER: Dondurucu lazerin başladığı karo. Saat yönünün tersine, yavaş.";
		break;
	case ENTITY_OFFSET + ENTITY_LASER_STOP:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT || Layer == LAYER_SWITCH)
			return "SABİT LAZER: Dondurucu lazerin başladığı karo.";
		break;
	case ENTITY_OFFSET + ENTITY_LASER_SLOW_CW:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT || Layer == LAYER_SWITCH)
			return "DÖNEN LAZER: Dondurucu lazerin başladığı karo. Saat yönünde, yavaş.";
		break;
	case ENTITY_OFFSET + ENTITY_LASER_NORMAL_CW:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT || Layer == LAYER_SWITCH)
			return "DÖNEN LAZER: Dondurucu lazerin başladığı karo. Saat yönünde, orta hızda.";
		break;
	case ENTITY_OFFSET + ENTITY_LASER_FAST_CW:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT || Layer == LAYER_SWITCH)
			return "DÖNEN LAZER: Dondurucu lazerin başladığı karo. Saat yönünde, hızlı.";
		break;
	case ENTITY_OFFSET + ENTITY_LASER_SHORT:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT || Layer == LAYER_SWITCH)
			return "LAZER UZUNLUĞU: KAPI veya DÖNEN LAZER yanına konur, onu 3 karo uzunluğunda yapar.";
		break;
	case ENTITY_OFFSET + ENTITY_LASER_MEDIUM:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT || Layer == LAYER_SWITCH)
			return "LAZER UZUNLUĞU: KAPI veya DÖNEN LAZER yanına konur, onu 6 karo uzunluğunda yapar.";
		break;
	case ENTITY_OFFSET + ENTITY_LASER_LONG:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT || Layer == LAYER_SWITCH)
			return "LAZER UZUNLUĞU: KAPI veya DÖNEN LAZER yanına konur, onu 9 karo uzunluğunda yapar.";
		break;
	case ENTITY_OFFSET + ENTITY_LASER_C_SLOW:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT || Layer == LAYER_SWITCH)
			return "LAZER UZUNLUK DEĞİŞİMİ: LAZER UZUNLUĞU yanına konur, sürekli uzayıp kısalmasını sağlar. Yalnızca LAZER'de çalışır, KAPI'da çalışmaz. Uzama, yavaş.";
		break;
	case ENTITY_OFFSET + ENTITY_LASER_C_NORMAL:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT || Layer == LAYER_SWITCH)
			return "LAZER UZUNLUK DEĞİŞİMİ: LAZER UZUNLUĞU yanına konur, sürekli uzayıp kısalmasını sağlar. Yalnızca LAZER'de çalışır, KAPI'da çalışmaz. Uzama, orta hızda.";
		break;
	case ENTITY_OFFSET + ENTITY_LASER_C_FAST:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT || Layer == LAYER_SWITCH)
			return "LAZER UZUNLUK DEĞİŞİMİ: LAZER UZUNLUĞU yanına konur, sürekli uzayıp kısalmasını sağlar. Yalnızca LAZER'de çalışır, KAPI'da çalışmaz. Uzama, hızlı.";
		break;
	case ENTITY_OFFSET + ENTITY_LASER_O_SLOW:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT || Layer == LAYER_SWITCH)
			return "LAZER UZUNLUK DEĞİŞİMİ: LAZER UZUNLUĞU yanına konur, sürekli uzayıp kısalmasını sağlar. Yalnızca LAZER'de çalışır, KAPI'da çalışmaz. Kısalma, yavaş.";
		break;
	case ENTITY_OFFSET + ENTITY_LASER_O_NORMAL:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT || Layer == LAYER_SWITCH)
			return "LAZER UZUNLUK DEĞİŞİMİ: LAZER UZUNLUĞU yanına konur, sürekli uzayıp kısalmasını sağlar. Yalnızca LAZER'de çalışır, KAPI'da çalışmaz. Kısalma, orta hızda.";
		break;
	case ENTITY_OFFSET + ENTITY_LASER_O_FAST:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT || Layer == LAYER_SWITCH)
			return "LAZER UZUNLUK DEĞİŞİMİ: LAZER UZUNLUĞU yanına konur, sürekli uzayıp kısalmasını sağlar. Yalnızca LAZER'de çalışır, KAPI'da çalışmaz. Kısalma, hızlı.";
		break;
	case ENTITY_OFFSET + ENTITY_PLASMAE:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT || Layer == LAYER_SWITCH)
			return "PLAZMA TARETİ: En yakın tee'ye plazma mermileri atar. Çarptığı engelde (duvar veya tee) patlar.";
		break;
	case ENTITY_OFFSET + ENTITY_PLASMAF:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT || Layer == LAYER_SWITCH)
			return "PLAZMA TARETİ: En yakın tee'ye FREEZE gibi donduran plazma mermileri atar.";
		break;
	case ENTITY_OFFSET + ENTITY_PLASMA:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT || Layer == LAYER_SWITCH)
			return "PLAZMA TARETİ: En yakın tee'ye dondurucu plazma atar ve çarptığı engelde patlar.";
		break;
	case ENTITY_OFFSET + ENTITY_PLASMAU:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT || Layer == LAYER_SWITCH)
			return "PLAZMA TARETİ: En yakın tee'ye dondurmayı çözen (UNFREEZE) plazma mermileri atar.";
		break;
	case ENTITY_OFFSET + ENTITY_CRAZY_SHOTGUN_EX:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT || Layer == LAYER_SWITCH)
			return "PATLAYAN MERMİ: Patlamayla duvarlardan seker. Mermiye dokunmak FREEZE karosu gibi 3 saniye dondurur.";
		break;
	case ENTITY_OFFSET + ENTITY_CRAZY_SHOTGUN:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT || Layer == LAYER_SWITCH)
			return "MERMİ: Patlamadan duvarlardan seker. Mermiye dokunmak FREEZE karosu gibi 3 saniye dondurur.";
		break;
	case ENTITY_OFFSET + ENTITY_ARMOR_SHOTGUN:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT || Layer == LAYER_SWITCH)
			return "POMPALI KALKANI: Pompalı silahını geri alır.";
		break;
	case ENTITY_OFFSET + ENTITY_ARMOR_GRENADE:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT || Layer == LAYER_SWITCH)
			return "BOMBAATAR KALKANI: Bombaatar silahını geri alır.";
		break;
	case ENTITY_OFFSET + ENTITY_ARMOR_NINJA:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT || Layer == LAYER_SWITCH)
			return "NINJA KALKANI: Ninja gücünü geri alır.";
		break;
	case ENTITY_OFFSET + ENTITY_ARMOR_LASER:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT || Layer == LAYER_SWITCH)
			return "LAZER KALKANI: Lazer silahını geri alır.";
		break;
	case ENTITY_OFFSET + ENTITY_DRAGGER_WEAK:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT || Layer == LAYER_SWITCH)
			return "ÇEKEN LAZER: En yakın tee'yi yakalayıp çeker. Duvarların ve LAZER ENGELLEYİCİ'nin arkasındaki tee'lere ulaşamaz. Zayıf.";
		break;
	case ENTITY_OFFSET + ENTITY_DRAGGER_NORMAL:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT || Layer == LAYER_SWITCH)
			return "ÇEKEN LAZER: En yakın tee'yi yakalayıp çeker. Duvarların ve LAZER ENGELLEYİCİ'nin arkasındaki tee'lere ulaşamaz. Orta güçte.";
		break;
	case ENTITY_OFFSET + ENTITY_DRAGGER_STRONG:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT || Layer == LAYER_SWITCH)
			return "ÇEKEN LAZER: En yakın tee'yi yakalayıp çeker. Duvarların ve LAZER ENGELLEYİCİ'nin arkasındaki tee'lere ulaşamaz. Güçlü.";
		break;
	case ENTITY_OFFSET + ENTITY_DRAGGER_WEAK_NW:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT || Layer == LAYER_SWITCH)
			return "ÇEKEN LAZER: En yakın tee'yi çeker. Duvarların arkasına ulaşabilir ancak LAZER ENGELLEYİCİ'den geçemez. Zayıf.";
		break;
	case ENTITY_OFFSET + ENTITY_DRAGGER_NORMAL_NW:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT || Layer == LAYER_SWITCH)
			return "ÇEKEN LAZER: En yakın tee'yi çeker. Duvarların arkasına ulaşabilir ancak LAZER ENGELLEYİCİ'den geçemez. Orta güçte.";
		break;
	case ENTITY_OFFSET + ENTITY_DRAGGER_STRONG_NW:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT || Layer == LAYER_SWITCH)
			return "ÇEKEN LAZER: En yakın tee'yi çeker. Duvarların arkasına ulaşabilir ancak LAZER ENGELLEYİCİ'den geçemez. Güçlü.";
		break;
	case ENTITY_OFFSET + ENTITY_DOOR:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT || Layer == LAYER_SWITCH)
			return "KAPI: LAZER UZUNLUĞU ile birleştirilerek kapı oluşturur. İçinden geçilemez (yalnızca NINJA ile).";
		break;
	case TILE_TELE_GUN_ENABLE:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT)
			return "TELEGUN: Tabancayı telegun olarak etkinleştirir.";
		break;
	case TILE_TELE_GUN_DISABLE:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT)
			return "TELEGUN KAPALI: Tabancayı normal silaha döndürür.";
		break;
	case TILE_ALLOW_TELE_GUN:
		if(Layer == LAYER_FRONT)
			return "TELEGUN: Çarpışma karosu üzerine yerleştirilir; ışınlanma noktası oluşturur, hareketi sıfırlar.";
		if(Layer == LAYER_SWITCH)
			return "TELEGUN: Işınlanma noktası oluşturur, hareketi sıfırlar; gecikme numarasıyla belirli silahlar için seçilir.";
		break;
	case TILE_ALLOW_BLUE_TELE_GUN:
		if(Layer == LAYER_FRONT)
			return "TELEGUN: Çarpışma karosu üzerine yerleştirilir; ışınlanma noktası oluşturur, hareketi korur.";
		if(Layer == LAYER_SWITCH)
			return "TELEGUN: Işınlanma noktası oluşturur, hareketi korur; gecikme numarasıyla belirli silahlar için seçilir.";
		break;
	case TILE_TELE_GRENADE_ENABLE:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT)
			return "TELEBOMBA: Bombaatarı telebomba silahı olarak etkinleştirir.";
		break;
	case TILE_TELE_GRENADE_DISABLE:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT)
			return "TELEBOMBA KAPALI: Bombaatarı normal silaha döndürür.";
		break;
	case TILE_TELE_LASER_ENABLE:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT)
			return "TELELAZER: Lazeri telelazer silahı olarak etkinleştirir.";
		break;
	case TILE_TELE_LASER_DISABLE:
		if(Layer == LAYER_GAME || Layer == LAYER_FRONT)
			return "TELELAZER KAPALI: Lazeri normal silaha döndürür.";
		break;
	}
	if(Tile >= TILE_TIME_CHECKPOINT_FIRST && Tile <= TILE_TIME_CHECKPOINT_LAST && (Layer == LAYER_GAME || Layer == LAYER_FRONT))
		return "ZAMAN KONTROL NOKTASI: Mevcut yarış sürenizi rekorunuzla karşılaştırarak daha hızlı mı yoksa daha yavaş mı koştuğunuzu gösterir.";
	return nullptr;
}

const char *CExplanations::ExplainFNG(int Tile, int Layer)
{
	switch(Tile)
	{
	case TILE_PUB_AIR:
		return "BOŞ: Silgi olarak kullanılabilir.";
	case TILE_PUB_HOOKABLE:
		if(Layer == LAYER_GAME)
			return "TUTUNABİLİR: Kanca atılabilir ve çarpışılabilir.";
		break;
	case TILE_PUB_DEATH:
		if(Layer == LAYER_GAME)
			return "ÖLÜM: Tee'yi öldürür.";
		break;
	case TILE_PUB_UNHOOKABLE:
		if(Layer == LAYER_GAME)
			return "TUTUNULAMAZ: Kanca atılamaz ancak çarpışılabilir.";
		break;
	case TILE_FNG_SPIKE_GOLD:
		if(Layer == LAYER_GAME)
			return "ALTIN DİKEN: Tee'yi öldürür ve öldürene puan verir. Verilen puan sunucu ayarlarında belirlenir.";
		break;
	case TILE_FNG_SPIKE_NORMAL:
		if(Layer == LAYER_GAME)
			return "NORMAL DİKEN: Tee'yi öldürür ve öldürene puan verir. Verilen puan sunucu ayarlarında belirlenir.";
		break;
	case TILE_FNG_SPIKE_RED:
		if(Layer == LAYER_GAME)
			return "KIRMIZI DİKEN: Kırmızı takım dikenleri. Öldüren mavi takımdaysa eksi puan verir. Verilen puan sunucu ayarlarında belirlenir.";
		break;
	case TILE_FNG_SPIKE_BLUE:
		if(Layer == LAYER_GAME)
			return "MAVİ DİKEN: Mavi takım dikenleri. Öldüren kırmızı takımdaysa eksi puan verir. Verilen puan sunucu ayarlarında belirlenir.";
		break;
	case TILE_FNG_SCORE_RED:
		if(Layer == LAYER_GAME)
			return "SKOR: Lazer metni kullanarak kırmızı takım skorunu gösteren eski karo. Artık FNG2'de kullanılmıyor.";
		break;
	case TILE_FNG_SCORE_BLUE:
		if(Layer == LAYER_GAME)
			return "SKOR: Lazer metni kullanarak mavi takım skorunu gösteren eski karo. Artık FNG2'de kullanılmıyor.";
		break;
	case TILE_FNG_SPIKE_GREEN:
		if(Layer == LAYER_GAME)
			return "YEŞİL DİKEN: Tee'yi öldürür ve öldürene puan verir. Verilen puan sunucu ayarlarında belirlenir.";
		break;
	case TILE_FNG_SPIKE_PURPLE:
		if(Layer == LAYER_GAME)
			return "MOR DİKEN: Tee'yi öldürür ve öldürene puan verir. Verilen puan sunucu ayarlarında belirlenir.";
		break;
	case TILE_FNG_SPAWN:
		if(Layer == LAYER_GAME)
			return "DOĞMA NOKTASI: Tee'ler oyuna katıldıktan veya öldükten sonra burada belirir.";
		break;
	case TILE_FNG_SPAWN_RED:
		if(Layer == LAYER_GAME)
			return "DOĞMA NOKTASI: Kırmızı takım üyeleri burada doğar.";
		break;
	case TILE_FNG_SPAWN_BLUE:
		if(Layer == LAYER_GAME)
			return "DOĞMA NOKTASI: Mavi takım üyeleri burada doğar.";
		break;
	case TILE_FNG_FLAG_RED:
		if(Layer == LAYER_GAME)
			return "BAYRAK: FNG'de kullanılmaz. Kırmızı takım bayrağının bulunduğu yer.";
		break;
	case TILE_FNG_FLAG_BLUE:
		if(Layer == LAYER_GAME)
			return "BAYRAK: FNG'de kullanılmaz. Mavi takım bayrağının bulunduğu yer.";
		break;
	case TILE_FNG_SHIELD:
		if(Layer == LAYER_GAME)
			return "KALKAN: FNG'de hiçbir işlevi yoktur.";
		break;
	case TILE_FNG_HEART:
		if(Layer == LAYER_GAME)
			return "CAN: FNG'de hiçbir işlevi yoktur.";
		break;
	case TILE_FNG_SHOTGUN:
		if(Layer == LAYER_GAME)
			return "POMPALI: FNG'de kullanılmaz. 10 mermili pompalı tüfek verir.";
		break;
	case TILE_FNG_GRENADE:
		if(Layer == LAYER_GAME)
			return "BOMBAATAR: 10 mermili bombaatar silahı verir. FNG'de pek kullanışlı değildir.";
		break;
	case TILE_FNG_NINJA:
		if(Layer == LAYER_GAME)
			return "NİNJA: FNG'de hiçbir işlevi yoktur.";
		break;
	case TILE_FNG_LASER:
		if(Layer == LAYER_GAME)
			return "LAZER: 10 mermili lazer silahı verir. FNG'de pek kullanışlı değildir.";
		break;
	case TILE_FNG_SPIKE_OLD1:
	case TILE_FNG_SPIKE_OLD2:
	case TILE_FNG_SPIKE_OLD3:
		if(Layer == LAYER_GAME)
			return "DİKEN: Eski FNG dikenleri. Artık kullanılmıyor.";
		break;
	}
	if((Tile >= TILE_PUB_CREDITS1 && Tile <= TILE_PUB_CREDITS8) && Layer == LAYER_GAME)
		return "EMEĞİ GEÇENLER: Varlıkları tasarlayanlar.";
	else if((Tile == TILE_PUB_ENTITIES_OFF1 || Tile == TILE_PUB_ENTITIES_OFF2) && Layer == LAYER_GAME)
		return "VARLIKLAR KAPALI İŞARETİ: Varlıklarla oynayan oyuncuları haritadaki önemli işaretler, ipuçları, bilgiler veya metinler hakkında bilgilendirir.";
	return nullptr;
}

const char *CExplanations::ExplainVanilla(int Tile, int Layer)
{
	switch(Tile)
	{
	case TILE_PUB_AIR:
		return "BOŞ: Silgi olarak kullanılabilir.";
	case TILE_PUB_HOOKABLE:
		if(Layer == LAYER_GAME)
			return "TUTUNABİLİR: Kanca atılabilir ve çarpışılabilir.";
		break;
	case TILE_PUB_DEATH:
		if(Layer == LAYER_GAME)
			return "ÖLÜM: Tee'yi öldürür.";
		break;
	case TILE_PUB_UNHOOKABLE:
		if(Layer == LAYER_GAME)
			return "TUTUNULAMAZ: Kanca atılamaz ancak çarpışılabilir.";
		break;
	case TILE_VANILLA_SPAWN:
		if(Layer == LAYER_GAME)
			return "DOĞMA NOKTASI: Tee'ler oyuna katıldıktan veya öldükten sonra burada belirir.";
		break;
	case TILE_VANILLA_SPAWN_RED:
		if(Layer == LAYER_GAME)
			return "DOĞMA NOKTASI: Kırmızı takım üyeleri burada doğar.";
		break;
	case TILE_VANILLA_SPAWN_BLUE:
		if(Layer == LAYER_GAME)
			return "DOĞMA NOKTASI: Mavi takım üyeleri burada doğar.";
		break;
	case TILE_VANILLA_FLAG_RED:
		if(Layer == LAYER_GAME)
			return "BAYRAK: Kırmızı takım bayrağının bulunduğu yer.";
		break;
	case TILE_VANILLA_FLAG_BLUE:
		if(Layer == LAYER_GAME)
			return "BAYRAK: Mavi takım bayrağının bulunduğu yer.";
		break;
	case TILE_VANILLA_SHIELD:
		if(Layer == LAYER_GAME)
			return "KALKAN: Oyuncuya +1 kalkan verir.";
		break;
	case TILE_VANILLA_HEART:
		if(Layer == LAYER_GAME)
			return "CAN: Oyuncuya +1 can verir.";
		break;
	case TILE_VANILLA_SHOTGUN:
		if(Layer == LAYER_GAME)
			return "POMPALI: 10 mermili pompalı tüfek verir.";
		break;
	case TILE_VANILLA_GRENADE:
		if(Layer == LAYER_GAME)
			return "BOMBAATAR: 10 mermili bombaatar silahı verir.";
		break;
	case TILE_VANILLA_NINJA:
		if(Layer == LAYER_GAME)
			return "NİNJA: Belirli bir süre ninja verir.";
		break;
	case TILE_VANILLA_LASER:
		if(Layer == LAYER_GAME)
			return "LAZER: 10 mermili lazer silahı verir.";
		break;
	}
	if((Tile >= TILE_PUB_CREDITS1 && Tile <= TILE_PUB_CREDITS8) && Layer == LAYER_GAME)
		return "EMEĞİ GEÇENLER: Varlıkları tasarlayanlar.";
	else if((Tile == TILE_PUB_ENTITIES_OFF1 || Tile == TILE_PUB_ENTITIES_OFF2) && Layer == LAYER_GAME)
		return "VARLIKLAR KAPALI İŞARETİ: Varlıklarla oynayan oyuncuları haritadaki önemli işaretler, ipuçları, bilgiler veya metinler hakkında bilgilendirir.";
	return nullptr;
}

const char *CExplanations::Explain(EGametype Gametype, int Tile, int Layer)
{
	switch(Gametype)
	{
	case EGametype::NONE:
		return nullptr;
	case EGametype::DDNET:
		return ExplainDDNet(Tile, Layer);
	case EGametype::FNG:
		return ExplainFNG(Tile, Layer);
	case EGametype::RACE:
		return nullptr; // TODO: Explanations for Race
	case EGametype::VANILLA:
		return ExplainVanilla(Tile, Layer);
	case EGametype::BLOCKWORLDS:
		return nullptr; // TODO: Explanations for Blockworlds
	}
	dbg_assert_failed("Gametype invalid: %d", (int)Gametype);
}
