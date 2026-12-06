#include "tool_manager.hpp"

#include <cassert>

#include <imgui.h>

ToolManager::ToolManager()
    : color(C_WHITE)
    , active_tool(ToolType::Pencil)
    , brush_size(1)
    , active_brush_shape(BrushShape::Square)
    , prev_brush_size(1)
    , saved_prev_brush(false)
{
    new_tool(ToolType::Pencil, std::make_unique<tool::Pencil>());
    new_tool(ToolType::Eraser, std::make_unique<tool::Eraser>());
    new_tool(ToolType::Rectangle, std::make_unique<tool::Rectangle>());
    new_tool(ToolType::Ellipse, std::make_unique<tool::Ellipse>());
    new_tool(ToolType::Pipette, std::make_unique<tool::Pipette>());
    new_tool(ToolType::Bucket, std::make_unique<tool::Bucket>());

    current_brush = create_brush_circle(brush_size, color);
}

void ToolManager::set_active(ToolType type)
{
    active_tool = type;
    if (type == ToolType::Pipette || type == ToolType::Bucket)
    {
        if (!saved_prev_brush)
        {
            prev_brush_size = brush_size;
            saved_prev_brush = true;
        }
        set_brush_size(1);
    }
    else {
        if (saved_prev_brush)
        {
            saved_prev_brush = false;
            set_brush_size(prev_brush_size);
        }
        else
        {
            set_brush_size(brush_size);
        }
    }
}

void ToolManager::set_brush_color(const RGBA& color_in)
{
    color = color_in;
    brush_update();
}

ToolBase* ToolManager::get_active_tool() const
{
    auto it = tool_map.find(active_tool);
    return (it != tool_map.end() ? it->second.get() : nullptr);
}

void ToolManager::set_brush_shape(BrushShape shape)
{
    active_brush_shape = shape;
    switch(shape)
    {
        case BrushShape::Square: current_brush = create_brush_square(brush_size, color); break;
        case BrushShape::Circle: current_brush = create_brush_circle(brush_size, color); break;
    }
}

void ToolManager::set_brush_size(int size)
{
    brush_size = size;
    brush_update();
}

void ToolManager::brush_update()
{
    set_brush_shape(active_brush_shape);
}