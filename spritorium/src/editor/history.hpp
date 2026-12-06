#pragma once

#include <vector>

#include <spdlog/spdlog.h>

#include "core/bitmap.hpp"

#define MAX_MB_HISTORY_SIZE 30

namespace editor
{

struct Sprite;
struct LayerContext;

enum class HistoryCmdType { Undo, Redo };

struct HistoryCommand
{
    virtual ~HistoryCommand() = default;
    virtual void execute(HistoryCmdType type) = 0;
    virtual float get_data_size() { return sizeof(*this); }
};

struct CommandSpriteDraw : public HistoryCommand
{
    CommandSpriteDraw(Sprite* document, int layer_id, const Vec2& pos, const Bitmap& prev_image, const Bitmap& next_image)
    : document(document)
    , layer_id(layer_id)
    , pos(pos)
    , prev_image(prev_image)
    , next_image(next_image)
    {}

    void execute(HistoryCmdType type) override;

    float get_data_size() override { return static_cast<float>(prev_image.get_total_bytes()) * 2.0f; }

    Sprite* document;
    Bitmap prev_image;
    Bitmap next_image;
    Vec2 pos;
    int layer_id;
};

struct CommandLayerSelection : public HistoryCommand
{
    CommandLayerSelection(Sprite* document, int prev_index, int next_index)
    : document(document)
    , prev_index(prev_index)
    , next_index(next_index)
    {}
    
    void execute(HistoryCmdType type) override;

    Sprite* document;
    int prev_index;
    int next_index;
};

struct CommandLayerStateList : public HistoryCommand
{
    CommandLayerStateList(Sprite* document, std::vector<RefLayer>& prev_list, std::vector<RefLayer>& next_list)
    : document(document)
    , prev_list(prev_list)
    , next_list(next_list)
    {}

    void execute(HistoryCmdType type) override;

    Sprite* document;
    std::vector<RefLayer> prev_list;
    std::vector<RefLayer> next_list;
};

struct HistorySystem
{
    void undo();
    void redo();
    void commit(std::unique_ptr<HistoryCommand> ctx);

    float total_bytes { 0 };

private:
    std::vector<std::unique_ptr<HistoryCommand>> undo_stack;
    std::vector<std::unique_ptr<HistoryCommand>> redo_stack;
};

}