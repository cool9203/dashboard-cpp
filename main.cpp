#include <iostream>
#include <vector>

// ImGui 核心
#include "imgui.h"
#include "imgui_impl_glfw.h"
#if defined(__arm__) || defined(__aarch64__)
#define IMGUI_IMPL_OPENGL_ES3
#endif
#include "imgui_impl_opengl3.h"

// 視窗庫
#include <GLFW/glfw3.h>

// 模擬一個存檔函數
void MySaveFunction() {
    std::cout << "數據已成功儲存！" << std::endl;
}

int main() {
    // --- 1. 初始化 GLFW ---
    if (!glfwInit()) return 1;

    // 取得主螢幕資訊以實現全螢幕
    GLFWmonitor* monitor = glfwGetPrimaryMonitor();
    const GLFWvidmode* mode = glfwGetVideoMode(monitor);

    // 設定無邊框全螢幕提示
    glfwWindowHint(GLFW_DECORATED, GLFW_FALSE); 
    glfwWindowHint(GLFW_RED_BITS, mode->redBits);
    glfwWindowHint(GLFW_GREEN_BITS, mode->greenBits);
    glfwWindowHint(GLFW_BLUE_BITS, mode->blueBits);
    glfwWindowHint(GLFW_REFRESH_RATE, mode->refreshRate);

    // 建立視窗 (寬, 高, 標題, 螢幕指標, 共享視窗)
    GLFWwindow* window = glfwCreateWindow(mode->width, mode->height, "C++ GUI App", NULL, NULL);
    if (!window) {
        glfwTerminate();
        return 1;
    }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1); // 開啟垂直同步 (V-Sync)

    // --- 2. 初始化 ImGui ---
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO(); (void)io;
    
    // 設定樣式 (可選 Dark 或 Light)
    ImGui::StyleColorsDark();

    // 綁定後端
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    #if defined(__arm__) || defined(__aarch64__)
        ImGui_ImplOpenGL3_Init("#version 300 es");
    #else
        ImGui_ImplOpenGL3_Init("#version 130");
    #endif

    // 綁定字型
    // 注意：GetGlyphRangesChineseFull() 會包含數千個字元，生成非常大的紋理。
    // 在樹莓派或低配顯卡上，建議只加載需要的範圍。
    io.Fonts->AddFontFromFileTTF("./msjh.ttc", 20.0f, NULL, io.Fonts->GetGlyphRangesChineseFull());

    // --- 3. 準備變數 ---
    char buf[128] = "在此輸入統計名稱";
    float f = 0.5f;
    std::vector<float> values = { 0.2f, 0.5f, 0.8f, 0.4f, 0.9f, 0.3f, 0.7f };

    double last_time = glfwGetTime();
    double target_fps = 240.0; 
    double target_frame_time = 1.0 / target_fps;

    // --- 4. 主迴圈 ---
    while (!glfwWindowShouldClose(window)) {
        double frame_start_time = glfwGetTime();

        // 處理輸入事件
        glfwPollEvents(); 

        // 按下 ESC 鍵退出全螢幕程式
        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
            glfwSetWindowShouldClose(window, true);

        // 開始新的一幀
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        // 設定 ImGui 視窗撐滿整個螢幕
        ImGui::SetNextWindowPos(ImVec2(0, 0));
        ImGui::SetNextWindowSize(io.DisplaySize);
        
        // 建立一個沒有標題列、不能移動、不能縮放的背景視窗
        ImGui::Begin("Main Dashboard", nullptr, 
            ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize);

        ImGui::Text("C++ 統計圖表全螢幕控制面板");
        ImGui::Separator();

        // 數值調整
        ImGui::SliderFloat("調整參數", &f, 0.0f, 1.0f);
        ImGui::InputText("專案名稱", buf, IM_ARRAYSIZE(buf));

        // 簡易內建統計圖 (ImGui 自帶，非 ImPlot)
        ImGui::PlotLines("歷史數據", values.data(), values.size(), 0, "模擬波形", 0.0f, 1.0f, ImVec2(0, 150));

        ImGui::TextColored(ImVec4(1.0f, 1.0f, 0.0f, 1.0f), "提示：按 ESC 鍵退出程式");
        
        ImGui::End();

        // --- 5. 渲染 ---
        ImGui::Render();
        int display_w, display_h;
        glfwGetFramebufferSize(window, &display_w, &display_h);
        glViewport(0, 0, display_w, display_h);
        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        glfwSwapBuffers(window);

        // 控制幀率：計算本幀工作時間，並等待剩餘時間
        double frame_end_time = glfwGetTime();
        double frame_elapsed = frame_end_time - frame_start_time;
        double wait_time = target_frame_time - frame_elapsed;
        if (wait_time > 0.0) {
            glfwWaitEventsTimeout(wait_time);
        }
    }

    // --- 6. 清理 ---
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();

    glfwDestroyWindow(window);
    glfwTerminate();

    return 0;
}