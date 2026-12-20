import os

with open("wnkl_music_player_lyrics.cpp", "r", encoding="utf-8") as f:
    code = f.read()

# Replace includes
code = code.replace('#include <game/client/bc_ui_animations.h>', '// bc_ui_animations inline\nstatic inline float EaseOutCubic(float x) { return 1.0f - std::pow(1.0f - x, 3.0f); }')
code = code.replace('#include <game/client/components/bestclient/version.h>', '#include <engine/shared/http.h>')
code = code.replace('BCUiAnimations::EaseOutCubic', 'EaseOutCubic')
code = code.replace('WNKL/" WNKL_VERSION " (https://github.com/BestProjectTeam/WNKL)', 'WnklClient/1.0 (DDNet)')
code = code.replace('return "WNKL";', 'return "Wnkl";')
code = code.replace('return "Lyrics not found";', 'return "Sözler bulunamadı";')
code = code.replace('return "No connection";', 'return "Bağlantı yok";')

with open("src/game/client/components/wnkl/ext/music_player_lyrics.cpp", "w", encoding="utf-8") as f:
    f.write(code)

print("Successfully written music_player_lyrics.cpp")
