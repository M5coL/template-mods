#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <imgui-cocos.hpp>

using namespace geode::prelude;

bool s_menuAberto = true;
bool s_noclip = false;
float s_speedhack = 1.0f;

// Desenha o botão de abrir/fechar e as janelas flutuantes estilo Mega Hack
$on_mod(Loaded) {
    ImGuiCocos::get().setup([] {
        ImGui::StyleColorsDark();
    }).draw([] {
        // Botão flutuante discreto no canto superior esquerdo para abrir/fechar
        ImGui::SetNextWindowPos(ImVec2(10, 10), ImGuiCond_Always);
        ImGui::SetNextWindowBgAlpha(0.5f);
        if (ImGui::Begin("##ToggleBtn", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoMove)) {
            if (ImGui::Button(s_menuAberto ? "Fechar MH" : "Abrir MH")) {
                s_menuAberto = !s_menuAberto;
            }
        }
        ImGui::End();

        if (!s_menuAberto) return;

        // Janela 1: Player
        ImGui::SetNextWindowPos(ImVec2(30, 55), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize(ImVec2(210, 160), ImGuiCond_FirstUseEver);
        if (ImGui::Begin("Player")) {
            ImGui::Checkbox("Noclip", &s_noclip);
            ImGui::SliderFloat("Speedhack", &s_speedhack, 0.1f, 3.0f, "%.2fx");
        }
        ImGui::End();

        // Janela 2: Info (ao lado da primeira)
        ImGui::SetNextWindowPos(ImVec2(250, 55), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize(ImVec2(210, 160), ImGuiCond_FirstUseEver);
        if (ImGui::Begin("Info")) {
            ImGui::Text("Mega Overlay v1.0");
            ImGui::Text("FPS: %.1f", ImGui::GetIO().Framerate);
        }
        ImGui::End();
    });
}

// Aplica Noclip e Speedhack na fase
class $modify(MyPlayLayer, PlayLayer) {
    void destroyPlayer(PlayerObject* player, GameObject* object) {
        if (s_noclip) return;
        PlayLayer::destroyPlayer(player, object);
    }

    void update(float dt) {
        PlayLayer::update(dt * s_speedhack);
    }
};
