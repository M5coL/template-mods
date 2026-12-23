#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/CCKeyboardDispatcher.hpp>
#include <geode.imgui/include/ImGui.hpp>

using namespace geode::prelude;

bool s_menuAberto = true;
bool s_noclip = false;
float s_speedhack = 1.0f;

// Abre e fecha a overlay com a tecla TAB do teclado Bluetooth
class $modify(MyKeyboard, CCKeyboardDispatcher) {
    bool dispatchKeyboardMSG(enumKeyCodes key, bool isKeyDown, bool isKeyRepeat) {
        if (isKeyDown && !isKeyRepeat && key == KEY_Tab) {
            s_menuAberto = !s_menuAberto;
            return true;
        }
        return CCKeyboardDispatcher::dispatchKeyboardMSG(key, isKeyDown, isKeyRepeat);
    }
};

// Desenha as janelas flutuantes estilo Mega Hack
$execute {
    ImGuiCocos::get().setup([] {
        // Tema escuro estilo Mega Hack
        ImGui::StyleColorsDark();
    }).draw([] {
        if (!s_menuAberto) return;

        // Janela 1: Player
        ImGui::SetNextWindowPos(ImVec2(30, 30), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize(ImVec2(210, 160), ImGuiCond_FirstUseEver);
        if (ImGui::Begin("Player")) {
            ImGui::Checkbox("Noclip", &s_noclip);
            ImGui::SliderFloat("Speedhack", &s_speedhack, 0.1f, 3.0f, "%.2fx");
        }
        ImGui::End();

        // Janela 2: Status (ao lado da primeira)
        ImGui::SetNextWindowPos(ImVec2(250, 30), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize(ImVec2(210, 160), ImGuiCond_FirstUseEver);
        if (ImGui::Begin("Info")) {
            ImGui::Text("Pressione TAB para ocultar");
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
