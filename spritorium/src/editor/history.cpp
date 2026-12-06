#include "history.hpp"

#include "core/pixel.hpp"
#include "editor/sprite.hpp"
#include "editor/layer.hpp" // IWYU pragma: keep

namespace editor
{

    /*
        HistoryCommands
    */

    void CommandSpriteDraw::execute(HistoryCmdType type)
    {
        auto const layer = document->get_layer_by_id(layer_id);

        pixel::make_replace(&layer->image, pos, (type == HistoryCmdType::Undo ? &prev_image : &next_image), PixelFilterOp::Passthrough);

        layer->dirty.add_full();
    }

    void CommandLayerSelection::execute(HistoryCmdType type)
    {
        document->active_layer_index = (type == HistoryCmdType::Undo ? prev_index : next_index);
    }

    void CommandLayerStateList::execute(HistoryCmdType type)
    {
        document->layers = (type == HistoryCmdType::Undo ? prev_list : next_list);
    }

    /*
        HistorySystem
    */
    
    void HistorySystem::undo()
    {
        if (undo_stack.empty()) { return; }

        auto history = std::move(undo_stack.back());
        undo_stack.pop_back();
        
        history->execute(HistoryCmdType::Undo);

        redo_stack.push_back(std::move(history));
    }

    void HistorySystem::redo()
    {
        if (redo_stack.empty()) { return; }

        auto history = std::move(redo_stack.back());
        redo_stack.pop_back();
        
        history->execute(HistoryCmdType::Redo);

        undo_stack.push_back(std::move(history));
    }

    void HistorySystem::commit(std::unique_ptr<HistoryCommand> ctx)
    {
        const float data_size = ctx->get_data_size();

        undo_stack.push_back(std::move(ctx));

        for (const auto& redo : redo_stack)
        {
            total_bytes -= redo->get_data_size();
        }

        redo_stack.clear();

        total_bytes += data_size;
        while (total_bytes > MAX_MB_HISTORY_SIZE * 1000000.0f)
        {
            total_bytes -= undo_stack.front()->get_data_size();
            undo_stack.erase(undo_stack.begin());
        }
    }

}