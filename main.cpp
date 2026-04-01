#include <iostream>
#include <vector>
#include <string>
#include <ctime>
#include <chrono>
#include <iomanip>
#include <cstdlib>

// ImGui 核心
#include "imgui.h"
#include "imgui_impl_glfw.h"
#if defined(__arm__) || defined(__aarch64__)
#define IMGUI_IMPL_OPENGL_ES3
#endif
#include "imgui_impl_opengl3.h"

// 視窗庫
#include <GLFW/glfw3.h>

// 輔助函數：取得環境變數或預設值
std::string GetEnv(const std::string& key, const std::string& defaultValue) {
    const char* val = std::getenv(key.c_str());
    return (val == nullptr) ? defaultValue : std::string(val);
}

// --- 定義樣式顏色 ---
void SetupTheme() {
    auto& style = ImGui::GetStyle();
    ImVec4* colors = style.Colors;

    style.WindowRounding = 8.0f;
    style.ChildRounding = 8.0f;
    style.FrameRounding = 4.0f;
    style.GrabRounding = 4.0f;
    style.WindowPadding = ImVec2(15, 15);
    style.ItemSpacing = ImVec2(10, 10);

    // 深藍色系主題 (模擬圖片)
    colors[ImGuiCol_WindowBg] = ImVec4(0.06f, 0.11f, 0.17f, 1.00f);     // #101c2c
    colors[ImGuiCol_ChildBg] = ImVec4(0.10f, 0.15f, 0.22f, 1.00f);      // #1a2637
    colors[ImGuiCol_Border] = ImVec4(0.15f, 0.22f, 0.32f, 1.00f);
    colors[ImGuiCol_FrameBg] = ImVec4(0.12f, 0.18f, 0.28f, 1.00f);
    colors[ImGuiCol_Header] = ImVec4(0.15f, 0.25f, 0.40f, 1.00f);
    colors[ImGuiCol_HeaderHovered] = ImVec4(0.20f, 0.35f, 0.55f, 1.00f);
    colors[ImGuiCol_Button] = ImVec4(0.15f, 0.25f, 0.40f, 1.00f);
    colors[ImGuiCol_ButtonHovered] = ImVec4(0.20f, 0.35f, 0.55f, 1.00f);
    colors[ImGuiCol_Text] = ImVec4(0.90f, 0.90f, 0.95f, 1.00f);
}

// 輔助函數：繪製帶標籤的狀態
void DrawStatusTag(const char* label, ImVec4 color) {
    ImGui::PushStyleColor(ImGuiCol_Button, color);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, color);
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, color);
    ImGui::Button(label);
    ImGui::PopStyleColor(3);
}

int main() {
    // --- 1. 初始化 GLFW ---
    if (!glfwInit()) return 1;

    GLFWmonitor* monitor = glfwGetPrimaryMonitor();
    const GLFWvidmode* mode = glfwGetVideoMode(monitor);

    glfwWindowHint(GLFW_DECORATED, GLFW_FALSE); 
    glfwWindowHint(GLFW_RED_BITS, mode->redBits);
    glfwWindowHint(GLFW_GREEN_BITS, mode->greenBits);
    glfwWindowHint(GLFW_BLUE_BITS, mode->blueBits);
    glfwWindowHint(GLFW_REFRESH_RATE, mode->refreshRate);

    GLFWwindow* window = glfwCreateWindow(mode->width, mode->height, GetEnv("WINDOW_TITLE", "Dashboard").c_str(), NULL, NULL);
    if (!window) {
        glfwTerminate();
        return 1;
    }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(0);

    // --- 2. 初始化 ImGui ---
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO(); (void)io;
    SetupTheme();

    ImGui_ImplGlfw_InitForOpenGL(window, true);
    #if defined(__arm__) || defined(__aarch64__)
        ImGui_ImplOpenGL3_Init("#version 300 es");
    #else
        ImGui_ImplOpenGL3_Init("#version 130");
    #endif

    // 綁定字型
    io.Fonts->AddFontFromFileTTF(GetEnv("FONT_PATH", "./msjh.ttc").c_str(), 22.0f, NULL, io.Fonts->GetGlyphRangesChineseFull());

    // --- 3. 準備模擬資料 ---
    std::vector<float> chart_data = { 0.1f, 0.1f, 0.1f, 0.15f, 0.3f, 0.5f, 0.4f, 0.45f, 0.9f, 0.45f, 0.4f, 0.5f, 0.35f, 0.2f, 0.15f, 0.25f, 0.15f, 0.15f };
    const char* hot_products[] = { "蜂蜜紅茶", "優質高蛋白牛乳 無加糖", "低糖錫蘭紅茶", "無糖台灣金萱茶", "鮮奶茶", "奶茶400ml", "錫蘭紅茶" };
    float hot_scores[] = { 0.95f, 0.85f, 0.82f, 0.78f, 0.70f, 0.65f, 0.60f };

    // --- 4. 主迴圈 ---
    while (!glfwWindowShouldClose(window)) {
        // 取得當前時間
        auto now = std::chrono::system_clock::now();
        std::time_t t = std::chrono::system_clock::to_time_t(now);
        char now_time_h_m_s_str[20];
        std::strftime(now_time_h_m_s_str, sizeof(now_time_h_m_s_str), "%H:%M:%S", std::localtime(&t));

        glfwPollEvents(); 

        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
            glfwSetWindowShouldClose(window, true);

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        ImGui::SetNextWindowPos(ImVec2(0, 0));
        ImGui::SetNextWindowSize(io.DisplaySize);
        ImGui::Begin("DashboardMain", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove);

        // --- Header ---
        std::string header_str = "最後更新：%s | 更新倒數：即時 59 秒";
        float header_str_width = ImGui::CalcTextSize(header_str.c_str()).x;
        ImGui::PushFont(io.Fonts->Fonts[0]);
        ImGui::TextColored(ImVec4(0.4f, 0.6f, 0.9f, 1.0f), "消費者儀表板");
        ImGui::SameLine(ImGui::GetWindowWidth() - header_str_width - 50);
        ImGui::Text(header_str.c_str(), now_time_h_m_s_str);
        ImGui::PopFont();
        ImGui::Separator();
        ImGui::Spacing();

        // --- Layout Split ---
        float window_width = ImGui::GetContentRegionAvail().x;
        float window_height = ImGui::GetContentRegionAvail().y;

        // 左側區域 (73%)
        ImGui::BeginGroup();
        {
            // 1. 尖峰時段圖表
            std::string date_str = "日期：2026-03-25 ~ 03-31";
            float date_str_width = ImGui::CalcTextSize(date_str.c_str()).x;
            ImGui::BeginChild("PeakHours", ImVec2(window_width * 0.73f, window_height * 0.55f), true, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
            ImGui::Text("尖峰與順暢時段");
            ImGui::SameLine(ImGui::GetWindowWidth() - date_str_width - 15);
            ImGui::Text(date_str.c_str());
            ImGui::PlotLines("##Chart", chart_data.data(), chart_data.size(), 0, NULL, 0.0f, 1.0f, ImVec2(ImGui::GetWindowWidth() - 30, ImGui::GetWindowHeight() - 60));
            ImGui::EndChild();

            ImGui::Spacing();

            // 2. 下方兩個卡片
            ImGui::BeginChild("BottomLeftSplit", ImVec2(window_width * 0.73f, window_height * 0.42f), false);
            {
                // 可買商品 (50%)
                ImGui::BeginChild("AvailableProds", ImVec2(ImGui::GetWindowWidth() * 0.49f, 0), true);
                ImGui::Text("現在可買商品");
                ImGui::Separator();
                const char* items[] = { "愛玉", "瑪奇機能氣泡飲", "曼特寧咖啡豆巧克球", "IP錫蘭紅茶餅" };
                const char* prices[] = { "NT$ 12", "NT$ 20", "NT$ 60", "NT$ 50" };
                for (int i = 0; i < 4; i++) {
                    ImGui::Text("%s", items[i]);
                    ImGui::SameLine(ImGui::GetWindowWidth() - 180);
                    ImGui::TextDisabled("%s", prices[i]);
                    ImGui::SameLine(ImGui::GetWindowWidth() - 90);
                    DrawStatusTag("供應充足", ImVec4(0.2f, 0.5f, 0.2f, 0.8f));
                }
                ImGui::EndChild();

                ImGui::SameLine();

                // 商品介紹 (50%)
                ImGui::BeginChild("ProductIntro", ImVec2(0, 0), true);
                ImGui::Text("替代推薦與商品介紹");
                ImGui::Separator();
                ImGui::Spacing();
                ImGui::TextColored(ImVec4(1, 1, 1, 1), "無加糖厚濃高纖黑豆奶");
                ImGui::TextDisabled("NT$ 32"); 
                ImGui::SameLine();
                DrawStatusTag("剩餘數量 2", ImVec4(0.6f, 0.2f, 0.1f, 0.8f));
                ImGui::TextWrapped("375ml\n每瓶含20g蛋白質\n...");
                ImGui::EndChild();
            }
            ImGui::EndChild();
        }
        ImGui::EndGroup();

        ImGui::SameLine();

        // 右側側邊欄 (25%)
        ImGui::BeginChild("HotProducts", ImVec2(0, 0), true);
        ImGui::Text("熱門商品 Top 15");
        ImGui::Separator();
        for (int i = 0; i < 7; i++) {
            ImGui::Text("%d. %s", i + 1, hot_products[i]);
            ImGui::PushStyleColor(ImGuiCol_PlotHistogram, ImVec4(0.3f, 0.4f, 0.8f, 0.8f));
            ImGui::ProgressBar(hot_scores[i], ImVec2(-1, 15), "");
            ImGui::PopStyleColor();
            ImGui::Spacing();
        }
        ImGui::EndChild();

        ImGui::End();

        // --- 5. 渲染 ---
        ImGui::Render();
        int display_w, display_h;
        glfwGetFramebufferSize(window, &display_w, &display_h);
        glViewport(0, 0, display_w, display_h);
        glClearColor(0.06f, 0.11f, 0.17f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        glfwSwapBuffers(window);
    }

    // --- 6. 清理 ---
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    glfwDestroyWindow(window);
    glfwTerminate();

    return 0;
}