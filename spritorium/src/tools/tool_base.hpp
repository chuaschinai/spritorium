#pragma once

#include <memory>

#include "core/types.hpp"
#include "editor/sprite.hpp"
#include "editor/layer.hpp" // IWYU pragma: keep
#include "tools/brush.hpp"

struct KeyState 
{
    bool shift;
    bool ctrl;
};

struct SpriteContext
{
    std::weak_ptr<editor::Sprite> sprite;
    Brush* current_brush;
    Vec2 mouse;
    bool hover;
    bool is_mouse_move;
};

struct ToolBase
{
    ~ToolBase() = default;

    virtual void mouse_pressed(SpriteContext& ctx, const KeyState& key, RGBA& color) {}
    virtual void mouse_released(SpriteContext& ctx, const KeyState& key, RGBA& color) {}
    virtual void mouse_down(SpriteContext& ctx, const KeyState& key, RGBA& color) {}

protected:
    Vec4 area;
    Vec2 max_size;

    Vec4 calc_area_with_brush(const Brush& brush);
    void start_point(const Vec2& size);
    void add_point(const Vec2& pos, const Brush& brush);
};

namespace tool
{

struct Pencil : public ToolBase
{
    virtual void mouse_pressed(SpriteContext& ctx, const KeyState& key, RGBA& color) override;
    virtual void mouse_released(SpriteContext& ctx, const KeyState& key, RGBA& color) override;
    virtual void mouse_down(SpriteContext& ctx, const KeyState& key, RGBA& color) override;

protected:
    Vec2 mouse_start;
};

struct Eraser final : public Pencil
{
    void mouse_released(SpriteContext& ctx, const KeyState& key, RGBA& color) override;
    void mouse_down(SpriteContext& ctx, const KeyState& key, RGBA& color) override;
};

struct Rectangle : public ToolBase
{
    virtual void mouse_pressed(SpriteContext& ctx, const KeyState& key, RGBA& color) override;
    virtual void mouse_released(SpriteContext& ctx, const KeyState& key, RGBA& color) override;
    virtual void mouse_down(SpriteContext& ctx, const KeyState& key, RGBA& color) override;
protected:
    Vec2 mouse_start;
};

struct Ellipse final : public Rectangle
{
    void mouse_down(SpriteContext& ctx, const KeyState& key, RGBA& color) override;
};

struct Pipette final : public ToolBase
{
    void mouse_down(SpriteContext& ctx, const KeyState& key, RGBA& color) override;
};

struct Bucket final : public ToolBase
{
    void mouse_pressed(SpriteContext& ctx, const KeyState& key, RGBA& color) override;
};

}
