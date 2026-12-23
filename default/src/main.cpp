#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/modify/GameManager.hpp>
#include <Geode/modify/GameStatsManager.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <imgui-cocos.hpp>

using namespace geode::prelude;

bool s_menuAberto = true;
bool s_mostrarBotaoTela = true;
int s_temaCor = 0;

bool s_noclip = false;
bool s_jumpHack = false;
bool s_noMirror = false;
bool s_freezePlayer = false;

bool s_practiceMusic = false;
bool s_iconBypass = false;
bool s_mainLevelsBypass = false;
bool s_copyHack = false;

bool s_noTrail = false;
bool s_forceTrail = false;
bool s_noWavePulse = false;
bool s_hidePlayer = false;
bool s_hideAttempts = false;

float s_speedhack = 1.0f;
bool s_noShake = false;
bool s_autoPractice = false;

void aplicarTemaMegaHack() {
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowRounding = 4.0f;
    style.FrameRounding = 3.0f;
    style.GrabRounding = 3.0f;
    style.WindowBorderSize = 1.0f;
    style.ItemSpacing = ImVec2(8, 6);

    ImVec4 accent;
    if (s_temaCor == 0) accent = ImVec4(0.16f, 0.48f, 0.85f, 1.00f);
    else if (s_temaCor == 1) accent = ImVec4(0.55f, 0.22f, 0.85f, 1.00f);
    else if (s_temaCor == 2) accent = ImVec4(0.82f, 0.18f, 0.24f, 1.00f);
    else accent = ImVec4(0.15f, 0.68f, 0.38f, 1.00f);

    ImVec4* colors = style.Colors;
    colors[ImGuiCol_WindowBg] = ImVec4(0.09f, 0.09f, 0.11f, 0.94f);
    colors[ImGuiCol_TitleBg] = accent;
    colors[ImGuiCol_TitleBgActive] = accent;
    colors[ImGuiCol_TitleBgCollapsed] = ImVec4(accent.x * 0.7f, accent.y * 0.7f, accent.z * 0.7f, 0.85f);
    colors[ImGuiCol_FrameBg] = ImVec4(0.16f, 0.16f, 0.20f, 1.00f);
    colors[ImGuiCol_FrameBgHovered] = ImVec4(0.22f, 0.22f, 0.28f, 1.00f);
    colors[ImGuiCol_CheckMark] = accent;
    colors[ImGuiCol_SliderGrab] = accent;
    colors[ImGuiCol_SliderGrabActive] = accent;
    colors[ImGuiCol_Button] = ImVec4(0.18f, 0.18f, 0.22f, 1.00f);
    colors[ImGuiCol_ButtonHovered] = accent;
    colors[ImGuiCol_Header] = accent;
}

bool temCheatAtivo() {
    return s_noclip || s_jumpHack || s_freezePlayer || s_speedhack != 1.0f;
}

$on_mod(Loaded) {
    ImGuiCocos::get().setup([] {
        aplicarTemaMegaHack();
    }).draw([] {
        aplicarTemaMegaHack();

        if (ImGui::IsKeyPressed(ImGuiKey_Tab, false)) {
            s_menuAberto = !s_menuAberto;
        }

        if (s_mostrarBotaoTela) {
            ImGui::SetNextWindowPos(ImVec2(8, 8), ImGuiCond_Always);
            ImGui::SetNextWindowBgAlpha(0.65f);
            if (ImGui::Begin("##ToggleMH", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoMove)) {
                if (ImGui::Button(s_menuAberto ? "Ocultar [TAB]" : "Abrir [TAB]")) {
                    s_menuAberto = !s_menuAberto;
                }
            }
            ImGui::End();
        }

        if (!s_menuAberto) return;

        float larguraTela = ImGui::GetIO().DisplaySize.x;
        float margem = 10.0f;
        float espaco = 8.0f;
        float larguraColuna = (larguraTela - (margem * 2.0f) - (espaco * 4.0f)) / 5.0f;
        if (larguraColuna < 150.0f) larguraColuna = 175.0f;
        float alturaColuna = 260.0f;
        float posY = 48.0f;

        ImGui::SetNextWindowPos(ImVec2(margem, posY), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize(ImVec2(larguraColuna, alturaColuna), ImGuiCond_FirstUseEver);
        if (ImGui::Begin("Player")) {
            ImGui::Checkbox("Noclip", &s_noclip);
            ImGui::Checkbox("Jump Hack", &s_jumpHack);
            ImGui::Checkbox("No Mirror Portal", &s_noMirror);
            ImGui::Checkbox("Freeze Player", &s_freezePlayer);
        }
        ImGui::End();

        ImGui::SetNextWindowPos(ImVec2(margem + (larguraColuna + espaco) * 1, posY), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize(ImVec2(larguraColuna, alturaColuna), ImGuiCond_FirstUseEver);
        if (ImGui::Begin("Bypass")) {
            ImGui::Checkbox("Practice Music", &s_practiceMusic);
            ImGui::Checkbox("Icon Bypass", &s_iconBypass);
            ImGui::Checkbox("Main Levels Bypass", &s_mainLevelsBypass);
            ImGui::Checkbox("Copy Hack", &s_copyHack);
        }
        ImGui::End();

        ImGui::SetNextWindowPos(ImVec2(margem + (larguraColuna + espaco) * 2, posY), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize(ImVec2(larguraColuna, alturaColuna), ImGuiCond_FirstUseEver);
        if (ImGui::Begin("Visual")) {
            ImGui::Checkbox("No Trail", &s_noTrail);
            ImGui::Checkbox("Force Trail", &s_forceTrail);
            ImGui::Checkbox("No Wave Pulse", &s_noWavePulse);
            ImGui::Checkbox("Hide Player", &s_hidePlayer);
            ImGui::Checkbox("Hide Attempts", &s_hideAttempts);
        }
        ImGui::End();

        ImGui::SetNextWindowPos(ImVec2(margem + (larguraColuna + espaco) * 3, posY), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize(ImVec2(larguraColuna, alturaColuna), ImGuiCond_FirstUseEver);
        if (ImGui::Begin("Speed & Global")) {
            ImGui::Text("Speedhack:");
            ImGui::SetNextItemWidth(-1);
            ImGui::SliderFloat("##Speed", &s_speedhack, 0.1f, 3.0f, "%.2fx");
            if (ImGui::Button("0.5x")) s_speedhack = 0.5f;
            ImGui::SameLine();
            if (ImGui::Button("1.0x")) s_speedhack = 1.0f;
            ImGui::SameLine();
            if (ImGui::Button("1.5x")) s_speedhack = 1.5f;
            ImGui::Separator();
            ImGui::Checkbox("No Camera Shake", &s_noShake);
            ImGui::Checkbox("Auto Practice", &s_autoPractice);
        }
        ImGui::End();

        ImGui::SetNextWindowPos(ImVec2(margem + (larguraColuna + espaco) * 4, posY), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize(ImVec2(larguraColuna, alturaColuna), ImGuiCond_FirstUseEver);
        if (ImGui::Begin("Mega Overlay")) {
            ImGui::Text("Status:");
            ImGui::SameLine();
            if (temCheatAtivo()) {
                ImGui::TextColored(ImVec4(1.0f, 0.25f, 0.25f, 1.0f), "CHEAT ATIVO");
            } else {
                ImGui::TextColored(ImVec4(0.25f, 1.0f, 0.35f, 1.0f), "LEGIT");
            }
            ImGui::Text("FPS: %.1f", ImGui::GetIO().Framerate);
            ImGui::Checkbox("Botao na Tela", &s_mostrarBotaoTela);
            ImGui::Separator();
            ImGui::Text("Cor do Menu:");
            if (ImGui::Button("Azul")) s_temaCor = 0;
            ImGui::SameLine();
            if (ImGui::Button("Roxo")) s_temaCor = 1;
            if (ImGui::Button("Vermelho")) s_temaCor = 2;
            ImGui::SameLine();
            if (ImGui::Button("Verde")) s_temaCor = 3;
        }
        ImGui::End();
    });
}

class $modify(MHPlayLayer, PlayLayer) {
    bool init(GJGameLevel* level, bool useReplay, bool dontCreateObjects) {
        if (!PlayLayer::init(level, useReplay, dontCreateObjects)) return false;
        if (s_autoPractice) {
            this->togglePracticeMode(true);
        }
        return true;
    }

    void destroyPlayer(PlayerObject* player, GameObject* object) {
        if (s_noclip) return;
        PlayLayer::destroyPlayer(player, object);
    }

    void toggleFlipped(bool p0, bool p1) {
        if (s_noMirror) return;
        PlayLayer::toggleFlipped(p0, p1);
    }

    void update(float dt) {
        if (s_hideAttempts && m_attemptLabel) {
            m_attemptLabel->setVisible(false);
        }
        PlayLayer::update(dt * s_speedhack);
    }
};

class $modify(MHBaseGameLayer, GJBaseGameLayer) {
    void shakeCamera(float duration, float strength, float interval) {
        if (s_noShake) return;
        GJBaseGameLayer::shakeCamera(duration, strength, interval);
    }

    void update(float dt) {
        if (s_freezePlayer) return;
        GJBaseGameLayer::update(dt);
    }
};

class $modify(MHPlayerObject, PlayerObject) {
    void update(float dt) {
        PlayerObject::update(dt);
        if (s_jumpHack) {
            m_isOnGround = true;
        }
        if (s_noTrail && m_regularTrail) {
            m_regularTrail->setVisible(false);
        } else if (s_forceTrail && m_regularTrail) {
            m_regularTrail->setVisible(true);
        }
        if (s_noWavePulse) {
            m_waveSize = 1.0f;
        }
        if (s_hidePlayer) {
            this->setVisible(false);
        }
    }
};

class $modify(MHGameManager, GameManager) {
    bool isIconUnlocked(int id, IconType type) {
        if (s_iconBypass) return true;
        return GameManager::isIconUnlocked(id, type);
    }

    bool isColorUnlocked(int id, UnlockType type) {
        if (s_iconBypass) return true;
        return GameManager::isColorUnlocked(id, type);
    }
};

class $modify(MHGameStatsManager, GameStatsManager) {
    bool isItemUnlocked(UnlockType type, int id) {
        if (s_practiceMusic && type == UnlockType::GJItem && id == 17) return true;
        if (s_mainLevelsBypass) return true;
        return GameStatsManager::isItemUnlocked(type, id);
    }
};

class $modify(MHLevelInfoLayer, LevelInfoLayer) {
    bool init(GJGameLevel* level, bool challenge) {
        if (s_copyHack && level) {
            level->m_password = 1;
        }
        return LevelInfoLayer::init(level, challenge);
    }
};
