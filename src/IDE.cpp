#include "IDE.h"
#include "imgui.h"

IDE::IDE() {
    code = "";
    goBack = false;
}

void IDE::Draw(MazeGenerator& maze, Simulation& simulation) {
    // Minimal implementation to allow compilation and basic UI
    ImGui::Begin("Code Editor", nullptr, ImGuiWindowFlags_None);
    
    if (ImGui::Button("Back")) {
        goBack = true;
    }
    
    char buffer[1024 * 16];
    strncpy(buffer, code.c_str(), sizeof(buffer));
    
    if (ImGui::InputTextMultiline("##code", buffer, sizeof(buffer), ImVec2(-1, -1))) {
        code = buffer;
    }
    
    ImGui::End();
}
