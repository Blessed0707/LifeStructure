#include "GuiApp.hpp"
#include "appPaths.hpp"
#include "theme.hpp"
#include <iostream>

namespace
{

//Width of the navigation rail, in layout units.
constexpr float kSidebarWidth = 240.0f;

//Breathing room inside the two panes. ImGui does not apply WindowPadding to a
//child window unless it has a border or ImGuiChildFlags_AlwaysUseWindowPadding,
//so without these the content starts on the very first pixel of the pane.
constexpr ImVec2 kSidebarPadding = ImVec2(20.0f, 24.0f);
constexpr ImVec2 kContentPadding = ImVec2(44.0f, 32.0f);

//A line of text 1500px wide is unreadable, but a narrow column in a wide window
//looks unfinished. This caps the column and centres it in whatever is left.
constexpr float kMaxContentWidth = 1120.0f;

//Font sizes in layout units. They are multiplied by the display scale when
//loaded so the glyphs are rasterised at full resolution.
constexpr float kBodySize = 16.0f;
constexpr float kHeaderSize = 22.0f;
constexpr float kTitleSize = 30.0f;

} // namespace

GuiApp::GuiApp()
{
    // ---- 1. Initialize GLFW and create a window ----
    if (!glfwInit())
    {
        std::cerr << "Failed to initialize GLFW\n";
        return;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 2);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE); // required on macOS
    glfwWindowHint(GLFW_MAXIMIZED, GLFW_TRUE);           // open maximized to fill the screen

    //Ask for a real-resolution framebuffer on Retina displays rather than a
    //scaled-up low-resolution one.
    glfwWindowHint(GLFW_SCALE_TO_MONITOR, GLFW_TRUE);

    window = glfwCreateWindow(1600, 1000, "LifeStructure", nullptr, nullptr);
    if (window == nullptr)
    {
        std::cerr << "Failed to create GLFW window\n";
        glfwTerminate();
        return;
    }

    //Below this the sidebar and content would start overlapping.
    glfwSetWindowSizeLimits(window, 900, 600, GLFW_DONT_CARE, GLFW_DONT_CARE);

    glfwMakeContextCurrent(window);
    glfwSwapInterval(1); // enable vsync

    // ---- 2. Work out the display scale ----
    float xScale = 1.0f;
    float yScale = 1.0f;
    glfwGetWindowContentScale(window, &xScale, &yScale);
    dpiScale = (xScale > 0.0f) ? xScale : 1.0f;

    // ---- 3. Set up Dear ImGui ----
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();

    //The layout is fixed and driven by code, so there is nothing worth saving
    //between runs. This also stops a stray imgui.ini appearing in the repo.
    io.IniFilename = nullptr;

    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

    // ---- 4. Fonts ----
    //Rasterised at the display scale, then scaled back down for layout. This is
    //what makes text crisp on a Retina screen instead of soft and undersized.
    fontBody = io.Fonts->AddFontFromFileTTF(
        paths::resourcePath("assets/fonts/Chivo/ttf/Chivo-Regular.ttf").c_str(),
        kBodySize * dpiScale);
    fontHeader = io.Fonts->AddFontFromFileTTF(
        paths::resourcePath("assets/fonts/Chivo/ttf/Chivo-Regular.ttf").c_str(),
        kHeaderSize * dpiScale);
    fontTitle = io.Fonts->AddFontFromFileTTF(
        paths::resourcePath("assets/fonts/Chivo/ttf/Chivo-Bold.ttf").c_str(),
        kTitleSize * dpiScale);

    if (fontBody == nullptr || fontHeader == nullptr || fontTitle == nullptr)
    {
        //Missing font files are a working-directory problem, not a crash. ImGui
        //falls back to its built-in font, so say so and carry on.
        std::cerr << "Could not load fonts from " << paths::resourcePath("assets/fonts")
                  << " -- falling back to the built-in font.\n";
    }

    io.FontGlobalScale = 1.0f / dpiScale;

    // ---- 5. Theme ----
    theme::apply();
    ImGui::GetStyle().ScaleAllSizes(1.0f); //sizes are already in layout units

    const char* glsl_version = "#version 150";
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init(glsl_version);
}

GuiApp::~GuiApp()
{
    //The constructor can fail partway, so only tear down what was built.
    if (window != nullptr)
    {
        ImGui_ImplOpenGL3_Shutdown();
        ImGui_ImplGlfw_Shutdown();
        ImGui::DestroyContext();
        glfwDestroyWindow(window);
    }
    glfwTerminate();
}

void GuiApp::addFeature(std::unique_ptr<Feature> feature)
{
    feature->setFont(fontBody, fontHeader, fontTitle);
    features.push_back(std::move(feature));
}

void GuiApp::selectScreen(int index)
{
    if (index < 0 || index >= static_cast<int>(features.size()))
    {
        return;
    }

    activeScreen = index;

    //Re-read from the database on arrival, so a screen never shows data that
    //another part of the app has since changed.
    features[activeScreen]->loadStorage();
}

void GuiApp::renderSidebar()
{
    ImGui::PushStyleColor(ImGuiCol_ChildBg, theme::bgPanel);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, kSidebarPadding);
    ImGui::BeginChild("##sidebar", ImVec2(kSidebarWidth, 0),
                      ImGuiChildFlags_AlwaysUseWindowPadding);
    ImGui::PopStyleVar();

    //The product name only, at header weight. A tagline here would be the
    //first thing read on every screen and says nothing useful after the first.
    ImGui::PushFont(fontHeader);
    ImGui::Text("LifeStructure");
    ImGui::PopFont();

    theme::verticalSpace(14.0f);

    ImGui::PushFont(fontBody);
    for (int i = 0; i < static_cast<int>(features.size()); ++i)
    {
        //PushID keeps two features with the same label from colliding.
        ImGui::PushID(i);

        const bool isActive = (i == activeScreen);

        //A solid accent bar marks the active screen. The tinted Selectable
        //alone is quiet enough to be missed at a glance.
        const ImVec2 rowStart = ImGui::GetCursorScreenPos();

        if (ImGui::Selectable(features[i]->name().c_str(), isActive, ImGuiSelectableFlags_None,
                              ImVec2(0, 36)))
        {
            if (!isActive)
            {
                selectScreen(i);
            }
        }

        if (isActive)
        {
            const float height = ImGui::GetItemRectSize().y;
            ImGui::GetWindowDrawList()->AddRectFilled(
                ImVec2(rowStart.x - 12.0f, rowStart.y + 6.0f),
                ImVec2(rowStart.x - 9.0f, rowStart.y + height - 6.0f),
                ImGui::GetColorU32(theme::accent), 2.0f);
        }

        ImGui::PopID();
    }
    ImGui::PopFont();

    ImGui::EndChild();
    ImGui::PopStyleColor();
}

void GuiApp::renderContent()
{
    //Transparent, so the content area sits on the window background rather than
    //reading as a second card inside it.
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0, 0, 0, 0));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, kContentPadding);
    ImGui::BeginChild("##content", ImVec2(0, 0), ImGuiChildFlags_AlwaysUseWindowPadding);
    ImGui::PopStyleVar();

    if (features.empty())
    {
        theme::mutedText("No features are registered.");
    }
    else
    {
        //Centre a column of at most kMaxContentWidth. AutoResizeY lets the
        //column grow with its content so the scrollbar belongs to ##content and
        //there is only ever one of them.
        const float available = ImGui::GetContentRegionAvail().x;
        const float columnWidth = (available < kMaxContentWidth) ? available : kMaxContentWidth;

        if (available > columnWidth)
        {
            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (available - columnWidth) * 0.5f);
        }

        ImGui::BeginChild("##column", ImVec2(columnWidth, 0), ImGuiChildFlags_AutoResizeY);

        ImGui::PushFont(fontBody);
        features[activeScreen]->render();
        ImGui::PopFont();

        ImGui::EndChild();
    }

    ImGui::EndChild();
    ImGui::PopStyleColor();
}

void GuiApp::renderFrame()
{
    //One window filling the whole viewport. The old build drew a floating,
    //draggable ImGui window inside the OS window, which is the single clearest
    //tell that a program is an ImGui demo rather than an application.
    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(viewport->WorkPos);
    ImGui::SetNextWindowSize(viewport->WorkSize);

    const ImGuiWindowFlags rootFlags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
                                       ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse |
                                       ImGuiWindowFlags_NoBringToFrontOnFocus |
                                       ImGuiWindowFlags_NoNavFocus | ImGuiWindowFlags_NoScrollbar |
                                       ImGuiWindowFlags_NoScrollWithMouse;

    //The root window is only a container; its children carry the padding.
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
    ImGui::Begin("##root", nullptr, rootFlags);
    ImGui::PopStyleVar();

    renderSidebar();
    ImGui::SameLine(0.0f, 0.0f);
    renderContent();

    ImGui::End();
}

void GuiApp::run()
{
    if (!ready())
    {
        return;
    }

    while (!glfwWindowShouldClose(window))
    {
        glfwPollEvents();

        //Nothing to draw while minimised, and a zero-sized framebuffer upsets
        //the renderer, so idle instead of spinning.
        int displayW = 0;
        int displayH = 0;
        glfwGetFramebufferSize(window, &displayW, &displayH);
        if (displayW == 0 || displayH == 0)
        {
            glfwWaitEvents();
            continue;
        }

        if (needsInitialLoad)
        {
            //The opening screen gets the same database read that arriving at
            //any other screen does.
            selectScreen(activeScreen);
            needsInitialLoad = false;
        }

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        renderFrame();

        ImGui::Render();

        glViewport(0, 0, displayW, displayH);
        glClearColor(theme::bgBase.x, theme::bgBase.y, theme::bgBase.z, theme::bgBase.w);
        glClear(GL_COLOR_BUFFER_BIT);

        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        glfwSwapBuffers(window);
    }
}
