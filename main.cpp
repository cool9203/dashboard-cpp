#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"
#include <GLFW/glfw3.h> // 你需要安裝 glfw 庫

int main() {
    // 1. 初始化視窗系統 (GLFW)
    if (!glfwInit()) return 1;
    GLFWwindow* window = glfwCreateWindow(1280, 720, "My App", NULL, NULL);
    glfwMakeContextCurrent(window);

    // 2. 初始化 ImGui 
    ImGui::CreateContext();
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 130");

    // 3. 主迴圈 (這才是不會崩潰的關鍵)
    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();

        // 啟動 ImGui 幀
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        // --- 你的 UI 代碼寫在這裡 ---
        ImGui::Begin("Hello Window");
        ImGui::Text("終於沒崩潰了！");
        if (ImGui::Button("Save")) { /* Do something */ }
        ImGui::End();
        // ------------------------

        // 渲染畫面
        ImGui::Render();
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        glfwSwapBuffers(window);
    }

    // 4. 清理
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    glfwTerminate();

    return 0;
}