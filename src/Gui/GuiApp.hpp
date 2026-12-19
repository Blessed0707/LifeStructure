#pragma once
#include "imgui.h"
#include "backends/imgui_impl_glfw.h"
#include "backends/imgui_impl_opengl3.h"
#include <GLFW/glfw3.h>
#include "feature.hpp"
#include <memory>
#include <vector>

/*
    GuiApp
    Owns the window, the ImGui context and the list of features, and draws the
    shell those features live inside: a fixed sidebar on the left listing every
    feature, and the active feature's screen on the right.

    Because the sidebar is always on screen, a feature never needs to hand
    control back -- which is why render() returns nothing and there is no Back
    button.
*/
class GuiApp
{
private:
    GLFWwindow* window = nullptr;
    std::vector<std::unique_ptr<Feature>> features; //Holds pointers to any feature derived class

    //Font
    ImFont* fontTitle = nullptr;
    ImFont* fontBody = nullptr;
    ImFont* fontHeader = nullptr;

    //Ratio of real pixels to layout units. 2.0 on a Retina display, 1.0 on an
    //ordinary one. Fonts are rasterised at this multiple so text is sharp
    //rather than scaled up from a low-resolution bitmap.
    float dpiScale = 1.0f;

    //Which feature is on screen. Always a valid index once a feature exists.
    int activeScreen = 0;

    //True until the first frame has drawn, so the opening screen gets the same
    //load that switching to a screen does.
    bool needsInitialLoad = true;

    void renderSidebar();
    void renderContent();

    //Switches screens and refreshes that feature from the database.
    void selectScreen(int index);

public:
    GuiApp();
    ~GuiApp();

    GuiApp(const GuiApp&) = delete;
    GuiApp& operator=(const GuiApp&) = delete;

    void addFeature(std::unique_ptr<Feature> feature);
    void renderFrame();
    void run();

    //False when the window or the GL context could not be created, so main can
    //exit with an error instead of spinning on a dead window.
    bool ready() const { return window != nullptr; }
};
