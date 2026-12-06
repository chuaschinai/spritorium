#pragma once

#include <memory>
#include <unordered_map>

#include <glad/glad.h>

#include "tool_base.hpp"
#include "brush.hpp"

enum class ToolType
{
    Pencil,
    Eraser,
    Rectangle,
    Ellipse,
    Pipette,
    Bucket
};

enum class BrushShape
{
    Square,
    Circle
};

inline const char* get_name_from_tool_type(ToolType tool_type)
{
    switch (tool_type)
    {
        case ToolType::Pencil: return "Pencil";
        case ToolType::Eraser: return "Eraser";
        case ToolType::Rectangle: return "Rectangle";
        case ToolType::Ellipse: return "Ellipse";
        case ToolType::Pipette: return "Pipette";
        case ToolType::Bucket: return "Bucket";
    }
}

class ToolManager
{
public:
    RGBA color;
    ToolType active_tool;
    std::unique_ptr<Brush> current_brush;
    int brush_size;
    BrushShape active_brush_shape;

    ToolManager();

    void set_active(ToolType type);
    ToolBase* get_active_tool() const;
    void set_brush_shape(BrushShape shape);
    void set_brush_size(int size);
    void set_brush_color(const RGBA& color_in);
    void brush_update();
    
private:
    int prev_brush_size;
    bool saved_prev_brush;

    void new_tool(ToolType type, std::unique_ptr<ToolBase> tool) { tool_map[type] = std::move(tool); }

    std::unordered_map<ToolType, std::unique_ptr<ToolBase>> tool_map;
};