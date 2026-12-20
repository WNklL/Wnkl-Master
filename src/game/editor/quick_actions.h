// This file can be included several times.

#ifndef REGISTER_QUICK_ACTION
// This helps IDEs properly syntax highlight the uses of the macro below.
#define REGISTER_QUICK_ACTION(name, text, callback, disabled, active, button_color, description)
#endif

#define ALWAYS_FALSE []() -> bool { return false; }
#define DEFAULT_BTN []() -> int { return -1; }

REGISTER_QUICK_ACTION(
	ShowHelp,
	"Yardımı Göster",
	[&]() { ShowHelp(); },
	ALWAYS_FALSE,
	ALWAYS_FALSE,
	DEFAULT_BTN,
	"[F1] Harita editörünün DDNet Wiki sayfasını web tarayıcısında aç.")
REGISTER_QUICK_ACTION(
	ToggleGrid,
	"Izgarayı Aç/Kapat",
	[&]() { MapView()->MapGrid()->Toggle(); },
	ALWAYS_FALSE,
	[&]() -> bool { return MapView()->MapGrid()->IsEnabled(); },
	DEFAULT_BTN,
	"[Ctrl+G] Izgara görünümünü aç veya kapat.")
REGISTER_QUICK_ACTION(
	GameTilesAir,
	"Oyun Karoları: Hava",
	[&]() { FillGameTiles(EGameTileOp::AIR); },
	[&]() -> bool { return !CanFillGameTiles(); },
	ALWAYS_FALSE,
	DEFAULT_BTN,
	"Bu katmandan oyun karoları oluştur.")
REGISTER_QUICK_ACTION(
	GameTilesHookable,
	"Oyun Karoları: Tutunabilir",
	[&]() { FillGameTiles(EGameTileOp::HOOKABLE); },
	[&]() -> bool { return !CanFillGameTiles(); },
	ALWAYS_FALSE,
	DEFAULT_BTN,
	"Bu katmandan oyun karoları oluştur.")
REGISTER_QUICK_ACTION(
	GameTilesDeath,
	"Oyun Karoları: Ölümcül",
	[&]() { FillGameTiles(EGameTileOp::DEATH); },
	[&]() -> bool { return !CanFillGameTiles(); },
	ALWAYS_FALSE,
	DEFAULT_BTN,
	"Bu katmandan oyun karoları oluştur.")
REGISTER_QUICK_ACTION(
	GameTilesUnhookable,
	"Oyun Karoları: Tutunulamaz",
	[&]() { FillGameTiles(EGameTileOp::UNHOOKABLE); },
	[&]() -> bool { return !CanFillGameTiles(); },
	ALWAYS_FALSE,
	DEFAULT_BTN,
	"Bu katmandan oyun karoları oluştur.")
REGISTER_QUICK_ACTION(
	GameTilesHookthrough,
	"Oyun Karoları: Kanca Geçirgen",
	[&]() { FillGameTiles(EGameTileOp::HOOKTHROUGH); },
	[&]() -> bool { return !CanFillGameTiles(); },
	ALWAYS_FALSE,
	DEFAULT_BTN,
	"Bu katmandan oyun karoları oluştur.")
REGISTER_QUICK_ACTION(
	GameTilesFreeze,
	"Oyun Karoları: Dondurucu (Freeze)",
	[&]() { FillGameTiles(EGameTileOp::FREEZE); },
	[&]() -> bool { return !CanFillGameTiles(); },
	ALWAYS_FALSE,
	DEFAULT_BTN,
	"Bu katmandan oyun karoları oluştur.")
REGISTER_QUICK_ACTION(
	GameTilesUnfreeze,
	"Oyun Karoları: Don Çözücü",
	[&]() { FillGameTiles(EGameTileOp::UNFREEZE); },
	[&]() -> bool { return !CanFillGameTiles(); },
	ALWAYS_FALSE,
	DEFAULT_BTN,
	"Bu katmandan oyun karoları oluştur.")
REGISTER_QUICK_ACTION(
	GameTilesDeepFreeze,
	"Oyun Karoları: Derin Don (Deep Freeze)",
	[&]() { FillGameTiles(EGameTileOp::DEEP_FREEZE); },
	[&]() -> bool { return !CanFillGameTiles(); },
	ALWAYS_FALSE,
	DEFAULT_BTN,
	"Bu katmandan oyun karoları oluştur.")
REGISTER_QUICK_ACTION(
	GameTilesDeepUnfreeze,
	"Oyun Karoları: Derin Don Çözücü",
	[&]() { FillGameTiles(EGameTileOp::DEEP_UNFREEZE); },
	[&]() -> bool { return !CanFillGameTiles(); },
	ALWAYS_FALSE,
	DEFAULT_BTN,
	"Bu katmandan oyun karoları oluştur.")
REGISTER_QUICK_ACTION(
	GameTilesBlueCheckTele,
	"Oyun Karoları: Mavi Kontrol Işınlanması",
	[&]() { FillGameTiles(EGameTileOp::BLUE_CHECK_TELE); },
	[&]() -> bool { return !CanFillGameTiles(); },
	ALWAYS_FALSE,
	DEFAULT_BTN,
	"Bu katmandan oyun karoları oluştur.")
REGISTER_QUICK_ACTION(
	GameTilesRedCheckTele,
	"Oyun Karoları: Kırmızı Kontrol Işınlanması",
	[&]() { FillGameTiles(EGameTileOp::RED_CHECK_TELE); },
	[&]() -> bool { return !CanFillGameTiles(); },
	ALWAYS_FALSE,
	DEFAULT_BTN,
	"Bu katmandan oyun karoları oluştur.")
REGISTER_QUICK_ACTION(
	GameTilesLiveFreeze,
	"Oyun Karoları: Canlı Don (Live Freeze)",
	[&]() { FillGameTiles(EGameTileOp::LIVE_FREEZE); },
	[&]() -> bool { return !CanFillGameTiles(); },
	ALWAYS_FALSE,
	DEFAULT_BTN,
	"Bu katmandan oyun karoları oluştur.")
REGISTER_QUICK_ACTION(
	GameTilesLiveUnfreeze,
	"Oyun Karoları: Canlı Don Çözücü",
	[&]() { FillGameTiles(EGameTileOp::LIVE_UNFREEZE); },
	[&]() -> bool { return !CanFillGameTiles(); },
	ALWAYS_FALSE,
	DEFAULT_BTN,
	"Bu katmandan oyun karoları oluştur.")
REGISTER_QUICK_ACTION(
	AddGroup,
	"Grup Ekle",
	[&]() { AddGroup(); },
	ALWAYS_FALSE,
	ALWAYS_FALSE,
	DEFAULT_BTN,
	"Yeni bir katman grubu ekle.")
REGISTER_QUICK_ACTION(
	ResetZoom,
	"Yakınlaştırmayı Sıfırla",
	[&]() { MapView()->ResetZoom(); },
	ALWAYS_FALSE,
	ALWAYS_FALSE,
	DEFAULT_BTN,
	"[Numpad*] Normal yakınlaştırmaya dön ve editör kaymasını sıfırla.")
REGISTER_QUICK_ACTION(
	ZoomOut,
	"Uzaklaştır",
	[&]() { MapView()->Zoom()->ChangeValue(50.0f); },
	ALWAYS_FALSE,
	ALWAYS_FALSE,
	DEFAULT_BTN,
	"[Numpad-] Görünümü uzaklaştır.")
REGISTER_QUICK_ACTION(
	ZoomIn,
	"Yakınlaştır",
	[&]() { MapView()->Zoom()->ChangeValue(-50.0f); },
	ALWAYS_FALSE,
	ALWAYS_FALSE,
	DEFAULT_BTN,
	"[Numpad+] Görünüme yakınlaş.")
REGISTER_QUICK_ACTION(
	Refocus,
	"Odağı Sıfırla",
	[&]() { MapView()->Focus(); },
	ALWAYS_FALSE,
	ALWAYS_FALSE,
	DEFAULT_BTN,
	"[Home] Harita odağını başlangıç noktasına getir.")
REGISTER_QUICK_ACTION(
	Proof,
	"Önizleme Çerçevesi (Proof)",
	[&]() { MapView()->ProofMode()->Toggle(); },
	ALWAYS_FALSE,
	[&]() -> bool { return MapView()->ProofMode()->IsEnabled(); },
	DEFAULT_BTN,
	"Önizleme sınırlarını aç/kapat. Bu sınırlar oyuncunun varsayılan yakınlaştırmada görebileceği alanı temsil eder.")
REGISTER_QUICK_ACTION(
	AddTileLayer, "Karo Katmanı Ekle", [&]() { AddTileLayer(); }, ALWAYS_FALSE, ALWAYS_FALSE, DEFAULT_BTN, "Yeni bir karo katmanı oluştur.")
REGISTER_QUICK_ACTION(
	AddSwitchLayer,
	"Switch Katmanı Ekle",
	[&]() { AddSwitchLayer(); },
	[&]() -> bool { return !Map()->SelectedGroup()->m_GameGroup || Map()->m_pSwitchLayer; },
	ALWAYS_FALSE,
	DEFAULT_BTN,
	"Yeni bir switch katmanı oluştur.")
REGISTER_QUICK_ACTION(
	AddTuneLayer,
	"Ayar (Tune) Katmanı Ekle",
	[&]() { AddTuneLayer(); },
	[&]() -> bool { return !Map()->SelectedGroup()->m_GameGroup || Map()->m_pTuneLayer; },
	ALWAYS_FALSE,
	DEFAULT_BTN,
	"Yeni bir ayar (tuning) katmanı oluştur.")
REGISTER_QUICK_ACTION(
	AddSpeedupLayer,
	"Hızlandırıcı Katman Ekle",
	[&]() { AddSpeedupLayer(); },
	[&]() -> bool { return !Map()->SelectedGroup()->m_GameGroup || Map()->m_pSpeedupLayer; },
	ALWAYS_FALSE,
	DEFAULT_BTN,
	"Yeni bir hızlandırıcı (speedup) katmanı oluştur.")
REGISTER_QUICK_ACTION(
	AddTeleLayer,
	"Işınlanma Katmanı Ekle",
	[&]() { AddTeleLayer(); },
	[&]() -> bool { return !Map()->SelectedGroup()->m_GameGroup || Map()->m_pTeleLayer; },
	ALWAYS_FALSE,
	DEFAULT_BTN,
	"Yeni bir ışınlanma (tele) katmanı oluştur.")
REGISTER_QUICK_ACTION(
	AddFrontLayer,
	"Ön Katman (Front) Ekle",
	[&]() { AddFrontLayer(); },
	[&]() -> bool { return !Map()->SelectedGroup()->m_GameGroup || Map()->m_pFrontLayer; },
	ALWAYS_FALSE,
	DEFAULT_BTN,
	"Yeni bir ön karo katmanı oluştur.")
REGISTER_QUICK_ACTION(
	AddQuadsLayer, "Quad Katmanı Ekle", [&]() { AddQuadsLayer(); }, ALWAYS_FALSE, ALWAYS_FALSE, DEFAULT_BTN, "Yeni bir quad katmanı oluştur.")
REGISTER_QUICK_ACTION(
	AddSoundLayer, "Ses Katmanı Ekle", [&]() { AddSoundLayer(); }, ALWAYS_FALSE, ALWAYS_FALSE, DEFAULT_BTN, "Yeni bir ses katmanı oluştur.")
REGISTER_QUICK_ACTION(
	SaveAs,
	"Farklı Kaydet",
	[&]() {
		char aDefaultName[IO_MAX_PATH_LENGTH];
		fs_split_file_extension(fs_filename(Map()->m_aFilename), aDefaultName, sizeof(aDefaultName));
		m_FileBrowser.ShowFileDialog(IStorage::TYPE_SAVE, CFileBrowser::EFileType::MAP, "Haritayı kaydet", "Farklı kaydet", "maps", aDefaultName, CallbackSaveMap, this);
	},
	ALWAYS_FALSE,
	ALWAYS_FALSE,
	DEFAULT_BTN,
	"[Ctrl+Shift+S] Mevcut haritayı yeni bir adla kaydet.")
REGISTER_QUICK_ACTION(
	LoadCurrentMap,
	"Mevcut Haritayı Yükle",
	[&]() {
		if(HasUnsavedData())
		{
			if(!m_PopupEventWasActivated)
			{
				m_PopupEventType = POPEVENT_LOADCURRENT;
				m_PopupEventActivated = true;
			}
		}
		else
		{
			LoadCurrentMap();
		}
	},
	[&]() -> bool { return Client()->State() != IClient::STATE_ONLINE && Client()->State() != IClient::STATE_DEMOPLAYBACK; },
	ALWAYS_FALSE,
	DEFAULT_BTN,
	"[Ctrl+Shift+L] Oyundaki mevcut haritayı düzenlemek için aç.")
REGISTER_QUICK_ACTION(
	Envelopes,
	"Zarflar",
	[&]() { m_ActiveExtraEditor = m_ActiveExtraEditor == EXTRAEDITOR_ENVELOPES ? EXTRAEDITOR_NONE : EXTRAEDITOR_ENVELOPES; },
	ALWAYS_FALSE,
	ALWAYS_FALSE,
	[&]() -> int { return m_ShowPicker ? -1 : m_ActiveExtraEditor == EXTRAEDITOR_ENVELOPES; },
	"Zarf animasyon düzenleyicisini aç/kapat.")
REGISTER_QUICK_ACTION(
	ServerSettings,
	"Sunucu Ayarları",
	[&]() { m_ActiveExtraEditor = m_ActiveExtraEditor == EXTRAEDITOR_SERVER_SETTINGS ? EXTRAEDITOR_NONE : EXTRAEDITOR_SERVER_SETTINGS; },
	ALWAYS_FALSE,
	ALWAYS_FALSE,
	[&]() -> int { return m_ShowPicker ? -1 : m_ActiveExtraEditor == EXTRAEDITOR_SERVER_SETTINGS; },
	"Sunucu ayarları düzenleyicisini aç/kapat.")
REGISTER_QUICK_ACTION(
	History,
	"İşlem Geçmişi",
	[&]() { m_ActiveExtraEditor = m_ActiveExtraEditor == EXTRAEDITOR_HISTORY ? EXTRAEDITOR_NONE : EXTRAEDITOR_HISTORY; },
	ALWAYS_FALSE,
	ALWAYS_FALSE,
	[&]() -> int { return m_ShowPicker ? -1 : m_ActiveExtraEditor == EXTRAEDITOR_HISTORY; },
	"Editör işlem geçmişi görünümünü aç/kapat.")
REGISTER_QUICK_ACTION(
	AddImage,
	"Görsel Ekle",
	[&]() { m_FileBrowser.ShowFileDialog(IStorage::TYPE_ALL, CFileBrowser::EFileType::IMAGE, "Görsel ekle", "Ekle", "mapres", "", AddImage, this); },
	ALWAYS_FALSE,
	ALWAYS_FALSE,
	DEFAULT_BTN,
	"Haritada kullanmak için yeni bir görsel yükle.")
REGISTER_QUICK_ACTION(
	LayerPropAddImage,
	"Katman: Görsel Seç",
	[&]() { LayerSelectImage(); },
	[&]() -> bool { return !IsNonGameTileLayerSelected(); },
	ALWAYS_FALSE,
	DEFAULT_BTN,
	"Seçili katman için mapres görseli seç.")
REGISTER_QUICK_ACTION(
	ShowInfoOff,
	"Karo Bilgisi: Kapalı",
	[&]() {
		m_ShowTileInfo = SHOW_TILE_OFF;
	},
	ALWAYS_FALSE,
	[&]() -> bool { return m_ShowTileInfo == SHOW_TILE_OFF; },
	DEFAULT_BTN,
	"Karo bilgi numaralarını gösterme.")
REGISTER_QUICK_ACTION(
	ShowInfoDec,
	"Karo Bilgisi: Ondalık (Dec)",
	[&]() {
		m_ShowTileInfo = SHOW_TILE_DECIMAL;
	},
	ALWAYS_FALSE,
	[&]() -> bool { return m_ShowTileInfo == SHOW_TILE_DECIMAL; },
	DEFAULT_BTN,
	"[Ctrl+I] Karo numaralarını ondalık formatta göster.")
REGISTER_QUICK_ACTION(
	ShowInfoHex,
	"Karo Bilgisi: Onaltılık (Hex)",
	[&]() {
		m_ShowTileInfo = SHOW_TILE_HEXADECIMAL;
	},
	ALWAYS_FALSE,
	[&]() -> bool { return m_ShowTileInfo == SHOW_TILE_HEXADECIMAL; },
	DEFAULT_BTN,
	"[Ctrl+Shift+I] Karo numaralarını onaltılık formatta göster.")
REGISTER_QUICK_ACTION(
	PreviewQuadEnvelopes,
	"Quad Zarflarını Önizle",
	[&]() {
		m_ShowEnvelopePreview = !m_ShowEnvelopePreview;
		m_ActiveEnvelopePreview = EEnvelopePreview::NONE;
	},
	ALWAYS_FALSE,
	[&]() -> bool { return m_ShowEnvelopePreview; },
	DEFAULT_BTN,
	"Bir quad katmanı seçildiğinde konum zarfına sahip quad'ların hareket rotasını önizle.")
REGISTER_QUICK_ACTION(
	DeleteLayer,
	"Katmanı Sil",
	[&]() { DeleteSelectedLayer(); },
	[&]() -> bool {
		std::shared_ptr<CLayer> pCurrentLayer = Map()->SelectedLayer(0);
		if(!pCurrentLayer)
			return true;
		return Map()->m_pGameLayer == pCurrentLayer;
	},
	ALWAYS_FALSE,
	DEFAULT_BTN,
	"Seçili katmanı sil.")
REGISTER_QUICK_ACTION(
	Pipette,
	"Renk Damlalığı",
	[&]() { m_ColorPipetteActive = !m_ColorPipetteActive; },
	ALWAYS_FALSE,
	[&]() -> bool { return m_ColorPipetteActive; },
	DEFAULT_BTN,
	"[Ctrl+Shift+C] Renk damlalığı. Ekrana tıklayarak piksel rengini seçin.")
REGISTER_QUICK_ACTION(
	MapDetails,
	"Harita Detayları",
	[&]() { MapDetails(); },
	ALWAYS_FALSE,
	ALWAYS_FALSE,
	DEFAULT_BTN,
	"Mevcut haritanın bilgilerini ve detaylarını düzenle.")
REGISTER_QUICK_ACTION(
	AddQuad,
	"Quad Ekle",
	[&]() { AddQuadOrSound(); },
	[&]() -> bool {
		std::shared_ptr<CLayer> pLayer = Map()->SelectedLayer(0);
		if(!pLayer)
			return false;
		return pLayer->m_Type != LAYERTYPE_QUADS;
	},
	ALWAYS_FALSE,
	DEFAULT_BTN,
	"[Ctrl+Q] Yeni bir quad ekle.")
REGISTER_QUICK_ACTION(
	AddSoundSource,
	"Ses Kaynağı Ekle",
	[&]() { AddQuadOrSound(); },
	[&]() -> bool {
		std::shared_ptr<CLayer> pLayer = Map()->SelectedLayer(0);
		if(!pLayer)
			return false;
		return pLayer->m_Type != LAYERTYPE_SOUNDS;
	},
	ALWAYS_FALSE,
	DEFAULT_BTN,
	"[Ctrl+Q] Yeni bir ses kaynağı ekle.")
REGISTER_QUICK_ACTION(
	TestMapLocally,
	"Haritayı Yerelde Test Et",
	[&]() { TestMapLocally(); },
	ALWAYS_FALSE,
	ALWAYS_FALSE,
	DEFAULT_BTN,
	"Mevcut haritayla yerel bir sunucu başlat ve otomatik bağlan.")

#undef ALWAYS_FALSE
#undef DEFAULT_BTN
