# Unnamed CodeViz Diagram

```mermaid
graph TD

    base.cv::user["**Artist**<br>[External]"]
    base.cv::libsdl3["**SDL3**<br>c:\Projects\spritorium\xmake.lua `add_requires("libsdl3 3.4.0")`"]
    base.cv::spdlog["**spdlog**<br>c:\Projects\spritorium\xmake.lua `add_requires("spdlog 1.17.0")`"]
    base.cv::zpp_bits["**zpp_bits**<br>c:\Projects\spritorium\xmake.lua `add_requires("zpp_bits 4.7.1")`"]
    subgraph base.cv::spritorium["**Spritorium Application**<br>[External]"]
        base.cv::application["**Application**<br>c:\Projects\spritorium\spritorium\src\app\application.hpp `Application`, c:\Projects\spritorium\spritorium\src\app\application.cpp `Application::Run`"]
        base.cv::appState["**Application State**<br>c:\Projects\spritorium\spritorium\src\app\app_state.hpp `AppState`"]
        base.cv::imState["**ImGui State**<br>c:\Projects\spritorium\spritorium\src\app\im_state.hpp `ImState`"]
        base.cv::logger["**Logger**<br>c:\Projects\spritorium\spritorium\src\app\logger.hpp `LoggerInit`"]
        base.cv::toolManager["**Tool Manager**<br>c:\Projects\spritorium\spritorium\src\tools\tool_manager.hpp `ToolManager`"]
        base.cv::sprite["**Sprite Document**<br>c:\Projects\spritorium\spritorium\src\editor\sprite.hpp `Sprite`, c:\Projects\spritorium\spritorium\src\editor\sprite.cpp `Sprite::RenderProcess`"]
        base.cv::layer["**Sprite Layer**<br>c:\Projects\spritorium\spritorium\src\editor\layer.hpp `LayerContext`"]
        base.cv::history["**History System**<br>c:\Projects\spritorium\spritorium\src\editor\history.hpp `HistorySystem`"]
        base.cv::view["**Sprite View**<br>c:\Projects\spritorium\spritorium\src\editor\view.hpp `ViewContext`"]
        %% Edges at this level (grouped by source)
        base.cv::application["**Application**<br>c:\Projects\spritorium\spritorium\src\app\application.hpp `Application`, c:\Projects\spritorium\spritorium\src\app\application.cpp `Application::Run`"] -->|"Manages state via"| base.cv::appState["**Application State**<br>c:\Projects\spritorium\spritorium\src\app\app_state.hpp `AppState`"]
        base.cv::application["**Application**<br>c:\Projects\spritorium\spritorium\src\app\application.hpp `Application`, c:\Projects\spritorium\spritorium\src\app\application.cpp `Application::Run`"] -->|"Renders UI using"| base.cv::imState["**ImGui State**<br>c:\Projects\spritorium\spritorium\src\app\im_state.hpp `ImState`"]
        base.cv::application["**Application**<br>c:\Projects\spritorium\spritorium\src\app\application.hpp `Application`, c:\Projects\spritorium\spritorium\src\app\application.cpp `Application::Run`"] -->|"Logs messages to"| base.cv::logger["**Logger**<br>c:\Projects\spritorium\spritorium\src\app\logger.hpp `LoggerInit`"]
        base.cv::application["**Application**<br>c:\Projects\spritorium\spritorium\src\app\application.hpp `Application`, c:\Projects\spritorium\spritorium\src\app\application.cpp `Application::Run`"] -->|"Interacts with"| base.cv::toolManager["**Tool Manager**<br>c:\Projects\spritorium\spritorium\src\tools\tool_manager.hpp `ToolManager`"]
        base.cv::application["**Application**<br>c:\Projects\spritorium\spritorium\src\app\application.hpp `Application`, c:\Projects\spritorium\spritorium\src\app\application.cpp `Application::Run`"] -->|"Creates and Manages"| base.cv::sprite["**Sprite Document**<br>c:\Projects\spritorium\spritorium\src\editor\sprite.hpp `Sprite`, c:\Projects\spritorium\spritorium\src\editor\sprite.cpp `Sprite::RenderProcess`"]
        base.cv::application["**Application**<br>c:\Projects\spritorium\spritorium\src\app\application.hpp `Application`, c:\Projects\spritorium\spritorium\src\app\application.cpp `Application::Run`"] -->|"Creates and Manages"| base.cv::view["**Sprite View**<br>c:\Projects\spritorium\spritorium\src\editor\view.hpp `ViewContext`"]
        base.cv::appState["**Application State**<br>c:\Projects\spritorium\spritorium\src\app\app_state.hpp `AppState`"] -->|"Manages collection of"| base.cv::sprite["**Sprite Document**<br>c:\Projects\spritorium\spritorium\src\editor\sprite.hpp `Sprite`, c:\Projects\spritorium\spritorium\src\editor\sprite.cpp `Sprite::RenderProcess`"]
        base.cv::appState["**Application State**<br>c:\Projects\spritorium\spritorium\src\app\app_state.hpp `AppState`"] -->|"Manages collection of"| base.cv::view["**Sprite View**<br>c:\Projects\spritorium\spritorium\src\editor\view.hpp `ViewContext`"]
        base.cv::sprite["**Sprite Document**<br>c:\Projects\spritorium\spritorium\src\editor\sprite.hpp `Sprite`, c:\Projects\spritorium\spritorium\src\editor\sprite.cpp `Sprite::RenderProcess`"] -->|"Contains multiple"| base.cv::layer["**Sprite Layer**<br>c:\Projects\spritorium\spritorium\src\editor\layer.hpp `LayerContext`"]
        base.cv::sprite["**Sprite Document**<br>c:\Projects\spritorium\spritorium\src\editor\sprite.hpp `Sprite`, c:\Projects\spritorium\spritorium\src\editor\sprite.cpp `Sprite::RenderProcess`"] -->|"Uses for Undo/Redo"| base.cv::history["**History System**<br>c:\Projects\spritorium\spritorium\src\editor\history.hpp `HistorySystem`"]
        base.cv::view["**Sprite View**<br>c:\Projects\spritorium\spritorium\src\editor\view.hpp `ViewContext`"] -->|"Renders and Interacts with"| base.cv::sprite["**Sprite Document**<br>c:\Projects\spritorium\spritorium\src\editor\sprite.hpp `Sprite`, c:\Projects\spritorium\spritorium\src\editor\sprite.cpp `Sprite::RenderProcess`"]
    end
    %% Edges at this level (grouped by source)
    base.cv::user["**Artist**<br>[External]"] -->|"Uses"| base.cv::application["**Application**<br>c:\Projects\spritorium\spritorium\src\app\application.hpp `Application`, c:\Projects\spritorium\spritorium\src\app\application.cpp `Application::Run`"]
    base.cv::application["**Application**<br>c:\Projects\spritorium\spritorium\src\app\application.hpp `Application`, c:\Projects\spritorium\spritorium\src\app\application.cpp `Application::Run`"] -->|"Uses"| base.cv::libsdl3["**SDL3**<br>c:\Projects\spritorium\xmake.lua `add_requires("libsdl3 3.4.0")`"]
    base.cv::application["**Application**<br>c:\Projects\spritorium\spritorium\src\app\application.hpp `Application`, c:\Projects\spritorium\spritorium\src\app\application.cpp `Application::Run`"] -->|"Logs to"| base.cv::spdlog["**spdlog**<br>c:\Projects\spritorium\xmake.lua `add_requires("spdlog 1.17.0")`"]
    base.cv::sprite["**Sprite Document**<br>c:\Projects\spritorium\spritorium\src\editor\sprite.hpp `Sprite`, c:\Projects\spritorium\spritorium\src\editor\sprite.cpp `Sprite::RenderProcess`"] -->|"Serializes/Deserializes data using"| base.cv::zpp_bits["**zpp_bits**<br>c:\Projects\spritorium\xmake.lua `add_requires("zpp_bits 4.7.1")`"]

```
---
*Generated by [CodeViz.ai](https://codeviz.ai) on 11/30/2026, 8:33:16 AM*
