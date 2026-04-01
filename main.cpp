#include <iostream>
#include <vector>
#include <string>
#include <ctime>
#include <chrono>
#include <iomanip>
#include <cstdlib>
#include <cfloat>
#include <thread>
#include <mutex>
#include <atomic>
#include <algorithm>

// 第三方庫 (位於 includes 目錄)
#include "includes/httplib.h"
#include "includes/json.hpp"

using json = nlohmann::json;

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

// --- 資料結構 ---
struct Product {
    std::string name;
    std::string brand;
    float price;
    int quantity;
    float score; // 用於熱門商品進度條
};

struct TrafficPoint {
    int hour;
    float count;
};

struct DashboardData {
    std::vector<float> hourly_traffic = std::vector<float>(24, 0.0f);
    std::vector<Product> available_products;
    std::vector<Product> top_products;
    std::string last_update_time = "尚未更新";
    std::string promo_product_name = "請稍候...";
    std::string promo_product_desc = "";
    float promo_product_price = 0.0f;
    int promo_product_qty = 0;
};

DashboardData g_DashboardData;
std::mutex g_DataMutex;
std::atomic<bool> g_IsFetching(false);

// --- API 抓取邏輯 ---
class DataFetcher {
public:
    static void FetchAll(const std::string& base_url) {
        if (g_IsFetching) return;
        g_IsFetching = true;

        std::thread([base_url]() {
            try {
                httplib::Client cli(base_url);
                cli.set_connection_timeout(5);
                cli.set_read_timeout(5);

                DashboardData newData;

                // 1. 抓取流量資料
                auto res_traffic = cli.Get("/api/consumer/traffic/hourly?days=7&split=combined");
                if (res_traffic && res_traffic->status == 200) {
                    auto j = json::parse(res_traffic->body);
                    if (j.contains("series")) {
                        for (auto& item : j["series"]) {
                            int hour = item["hour_of_day"];
                            if (hour >= 0 && hour < 24) {
                                newData.hourly_traffic[hour] = (float)item["transaction_count"];
                            }
                        }
                    }
                }

                // 2. 抓取可買商品
                auto res_avail = cli.Get("/api/consumer/products/available");
                if (res_avail && res_avail->status == 200) {
                    auto j = json::parse(res_avail->body);
                    if (j.contains("items")) {
                        for (auto& item : j["items"]) {
                            Product p;
                            p.name = item.value("product_name", "未知");
                            p.price = item.value("price", 0.0f);
                            p.quantity = item.value("current_quantity", 0);
                            newData.available_products.push_back(p);
                        }

                        // 排序：從多到少
                        std::sort(newData.available_products.begin(), newData.available_products.end(), [](const Product& a, const Product& b) {
                            return a.quantity > b.quantity;
                        });
                    }
                }

                // 3. 抓取熱門商品
                auto res_top = cli.Get("/api/consumer/products/top?days=7&top_n=15");
                if (res_top && res_top->status == 200) {
                    auto j = json::parse(res_top->body);
                    if (j.contains("items")) {
                        float max_count = 1.0f;
                        // 先找出最大值做歸一化
                        for (auto& item : j["items"]) {
                            float count = item.value("sold_count", 0.0f);
                            if (count > max_count) max_count = count;
                        }

                        for (auto& item : j["items"]) {
                            Product p;
                            p.name = item.value("product_name", "未知");
                            p.score = (float)item.value("sold_count", 0.0f) / max_count;
                            newData.top_products.push_back(p);
                        }
                    }
                }

                // 4. 商品推薦 (取可買商品的第一個作為推薦)
                if (!newData.available_products.empty()) {
                    auto& p = newData.available_products[0];
                    newData.promo_product_name = p.name;
                    newData.promo_product_price = p.price;
                    newData.promo_product_qty = p.quantity;
                    newData.promo_product_desc = "今日推薦商品，歡迎選購！";
                }

                // 更新時間
                auto now = std::chrono::system_clock::now();
                std::time_t t = std::chrono::system_clock::to_time_t(now);
                char time_str[20];
                std::strftime(time_str, sizeof(time_str), "%H:%M:%S", std::localtime(&t));
                newData.last_update_time = time_str;

                // 更新全域資料
                {
                    std::lock_guard<std::mutex> lock(g_DataMutex);
                    g_DashboardData = std::move(newData);
                }
            } catch (...) {
                // 忽略錯誤
            }
            g_IsFetching = false;
        }).detach();
    }
};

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

    // --- 3. 準備資料 ---
    std::string base_url = GetEnv("API_URL", "http://dashboardapi.aikcitri.qzz.io");
    int refresh_interval = std::stoi(GetEnv("REFRESH_INTERVAL", "60").c_str());
    DataFetcher::FetchAll(base_url); // 初始抓取
    auto last_refresh = std::chrono::system_clock::now();

    // --- 4. 主迴圈 ---
    while (!glfwWindowShouldClose(window)) {
        // 定期重新整理 (每 refresh_interval 秒)
        auto now = std::chrono::system_clock::now();
        if (std::chrono::duration_cast<std::chrono::seconds>(now - last_refresh).count() >= refresh_interval) {
            DataFetcher::FetchAll(base_url);
            last_refresh = now;
        }

        // 取得當前時間
        std::time_t t = std::chrono::system_clock::to_time_t(now);
        char now_time_h_m_s_str[20];
        std::strftime(now_time_h_m_s_str, sizeof(now_time_h_m_s_str), "%H:%M:%S", std::localtime(&t));

        // 鎖定資料快取以供 UI 使用
        DashboardData uiData;
        {
            std::lock_guard<std::mutex> lock(g_DataMutex);
            uiData = g_DashboardData;
        }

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
        std::string header_str = "最後更新：%s | 更新倒數：%d 秒";
        int countdown = refresh_interval - std::chrono::duration_cast<std::chrono::seconds>(now - last_refresh).count();
        float header_str_width = ImGui::CalcTextSize(header_str.c_str()).x + 100;
        ImGui::PushFont(io.Fonts->Fonts[0]);
        ImGui::TextColored(ImVec4(0.4f, 0.6f, 0.9f, 1.0f), "消費者儀表板");
        ImGui::SameLine(ImGui::GetWindowWidth() - header_str_width - 50);
        ImGui::Text(header_str.c_str(), uiData.last_update_time.c_str(), countdown);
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
            std::string date_str = "日期：2026-03-26 ~ 04-01";
            float date_str_width = ImGui::CalcTextSize(date_str.c_str()).x;
            ImGui::BeginChild("PeakHours", ImVec2(window_width * 0.73f, window_height * 0.55f), true, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
            ImGui::Text("尖峰與順暢時段");
            ImGui::SameLine(ImGui::GetWindowWidth() - date_str_width - 15);
            ImGui::Text(date_str.c_str());
            ImGui::PlotLines("##Chart", uiData.hourly_traffic.data(), uiData.hourly_traffic.size(), 0, NULL, 0.0f, FLT_MAX, ImVec2(ImGui::GetWindowWidth() - 30, ImGui::GetWindowHeight() - 100));

            // 繪製時間軸 (底下的 00:00 ~ 23:00)
            float chart_width = ImGui::GetItemRectSize().x;
            float start_x = ImGui::GetCursorPosX() + 10;
            float axis_y = ImGui::GetWindowHeight() - 35;

            for (int h = 0; h <= 21; h += 3) {
                char label[10];
                snprintf(label, sizeof(label), "%02d:00", h);
                float x_offset = (float)h / 23.0f * (chart_width - 40); 
                ImGui::SetCursorPos(ImVec2(start_x + x_offset, axis_y));
                ImGui::TextDisabled("%s", label);
                ImGui::SameLine();
            }
            ImGui::Dummy(ImVec2(0, 20)); // 為底部留點空間
            ImGui::EndChild();

            ImGui::Spacing();

            // 2. 下方兩個卡片
            ImGui::BeginChild("BottomLeftSplit", ImVec2(window_width * 0.73f, window_height * 0.42f), false);
            {
                // 可買商品 (50%)
                ImGui::BeginChild("AvailableProds", ImVec2(ImGui::GetWindowWidth() * 0.49f, 0), true);
                ImGui::Text("現在可買商品");
                ImGui::Separator();

                int items_per_page = 8;
                int total_items = uiData.available_products.size();
                int total_pages = (total_items + items_per_page - 1) / items_per_page;
                if (total_pages == 0) total_pages = 1;

                static int current_page = 0;
                static double last_page_change_time = 0;
                if (ImGui::GetTime() - last_page_change_time > 3.0) {
                    current_page = (current_page + 1) % total_pages;
                    last_page_change_time = ImGui::GetTime();
                }

                int start_idx = current_page * items_per_page;
                for (int i = 0; i < items_per_page; i++) {
                    int idx = start_idx + i;
                    if (idx >= total_items) break;
                    auto& p = uiData.available_products[idx];

                    ImGui::Text("%s", p.name.c_str());
                    
                    // 計算位置以靠右對齊多個標籤
                    float right_pos = ImGui::GetWindowWidth() - 10;
                    float status_w = 90;
                    float qty_w = 110;
                    float price_w = 80;

                    // 價格標籤
                    ImGui::SameLine(right_pos - status_w - qty_w - price_w);
                    char p_str[32]; snprintf(p_str, sizeof(p_str), "NT$ %.0f", p.price);
                    DrawStatusTag(p_str, ImVec4(0.12f, 0.18f, 0.28f, 1.0f));

                    // 數量標籤
                    ImGui::SameLine(right_pos - status_w - qty_w);
                    char q_str[32]; snprintf(q_str, sizeof(q_str), "剩餘數量 %d", p.quantity);
                    DrawStatusTag(q_str, ImVec4(0.12f, 0.18f, 0.28f, 1.0f));

                    // 狀態標籤
                    ImGui::SameLine(right_pos - status_w);
                    if (p.quantity > 5)
                        DrawStatusTag("供應充足", ImVec4(0.2f, 0.5f, 0.2f, 0.8f));
                    else if (p.quantity > 2)
                        DrawStatusTag("數量有限", ImVec4(0.5f, 0.5f, 0.2f, 0.8f));
                    else if (p.quantity > 0)
                        DrawStatusTag("即將完售", ImVec4(0.5f, 0.2f, 0.2f, 0.8f));
                }

                // 繪製分頁圓點
                ImGui::SetCursorPosY(ImGui::GetWindowHeight() - 25);
                float dot_radius = 4.0f;
                float dot_spacing = 12.0f;
                float total_dots_width = total_pages * dot_radius * 2 + (total_pages - 1) * dot_spacing;
                ImGui::SetCursorPosX((ImGui::GetWindowWidth() - total_dots_width) * 0.5f);
                
                // 提交一個 Dummy 項目以擴展視窗邊界，避免 assertion 錯誤
                ImGui::Dummy(ImVec2(total_dots_width, dot_radius * 2));

                ImDrawList* draw_list = ImGui::GetWindowDrawList();
                ImVec2 dot_start_pos = ImGui::GetItemRectMin(); // 使用 Dummy 的起始位置
                for (int i = 0; i < total_pages; i++) {
                    ImVec2 center = ImVec2(dot_start_pos.x + i * (dot_radius * 2 + dot_spacing) + dot_radius, dot_start_pos.y + dot_radius);
                    ImU32 color = (i == current_page) ? IM_COL32(100, 150, 255, 255) : IM_COL32(100, 100, 100, 150);
                    draw_list->AddCircleFilled(center, dot_radius, color);
                }

                ImGui::EndChild();

                ImGui::SameLine();

                // 商品介紹 (50%)
                ImGui::BeginChild("ProductIntro", ImVec2(0, 0), true);
                ImGui::Text("替代推薦與商品介紹");
                ImGui::Separator();
                ImGui::Spacing();
                ImGui::TextColored(ImVec4(1, 1, 1, 1), "%s", uiData.promo_product_name.c_str());
                ImGui::TextDisabled("NT$ %.0f", uiData.promo_product_price); 
                ImGui::SameLine();
                char qty_str[32];
                snprintf(qty_str, sizeof(qty_str), "剩餘數量 %d", uiData.promo_product_qty);
                DrawStatusTag(qty_str, ImVec4(0.6f, 0.2f, 0.1f, 0.8f));
                ImGui::TextWrapped("%s", uiData.promo_product_desc.c_str());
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
        for (size_t i = 0; i < uiData.top_products.size(); i++) {
            auto& p = uiData.top_products[i];
            ImGui::Text("%zu. %s", i + 1, p.name.c_str());
            ImGui::PushStyleColor(ImGuiCol_PlotHistogram, ImVec4(0.3f, 0.4f, 0.8f, 0.8f));
            ImGui::ProgressBar(p.score, ImVec2(-1, 15), "");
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