#include "imgui_manager.hpp" 

extern bool bNormalMapping; 
extern bool bParallaxMapping; 

extern GLfloat textureDepth_ParallaxMapping; 
extern GLint precisionLevel_ParallaxMapping; 

extern GLfloat angleCubeX; 
extern GLfloat angleCubeY; 
extern GLfloat angleCubeZ;

extern float camX, camY, camZ; 

bool ImGuiManager::initialized = false;

GLfloat cameraPosition[3] = { 4.0f, 0.0f, 6.0f }; 

bool ImGuiManager::Initialize(HWND hwnd) {
    if (initialized || !ENABLE_IMGUI)
        return false;

    // Setup Dear ImGui context
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO(); (void)io;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;     // Enable Keyboard Controls

    // Setup Dear ImGui style
    ImGui::StyleColorsDark();

    // Setup Platform/Renderer backends
    ImGui_ImplWin32_Init(hwnd);
    ImGui_ImplOpenGL3_Init("#version 130");

    initialized = true;
    return true;
}

void ImGuiManager::Cleanup() {
    if (!initialized || !ENABLE_IMGUI)
        return;

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();
    initialized = false;
}

void ImGuiManager::NewFrame() {
    if (!initialized || !ENABLE_IMGUI)
        return;

    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplWin32_NewFrame();
    ImGui::NewFrame();
}

void ImGuiManager::Render() {
    if (!initialized || !ENABLE_IMGUI)
        return;

    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

void ImGuiManager::RenderDebugWindow() {
    if (!initialized || !ENABLE_IMGUI)
        return;

    // Create a debug window
    ImGui::Begin("Debug Window");
    
    // Add any debug information you want to display
    ImGui::Text("Application average %.3f ms/frame (%.1f FPS)", 
        1000.0f / ImGui::GetIO().Framerate, ImGui::GetIO().Framerate);

    ImGui::Checkbox("Normal Mapping", &bNormalMapping);
    ImGui::Checkbox("Parallax Mapping", &bParallaxMapping);
    if(bParallaxMapping == true) 
    {
        ImGui::SliderFloat("depth scale", &textureDepth_ParallaxMapping, 0.0, 1.0);     
        // ImGui::SliderInt("precision", &precisionLevel_ParallaxMapping, 0, 15);     
    } 

    ImGui::SliderFloat("x rotation", &angleCubeX, 0.0, 360.0); 
    ImGui::SliderFloat("y rotation", &angleCubeY, 0.0, 360.0); 
    ImGui::SliderFloat("z rotation", &angleCubeZ, 0.0, 360.0); 

    ImGui::SliderFloat("camX", &camX, 0.0, 5.0); 
    ImGui::SliderFloat("camY", &camY, 0.0, 5.0); 
    ImGui::SliderFloat("camZ", &camZ, 0.0, 5.0); 

    ImGui::End();
}

