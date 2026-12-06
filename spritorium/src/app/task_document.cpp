#include "task.hpp"

#include "app/logger.hpp"
#include "app/app_state.hpp"

namespace spto
{

    void TaskLoadDocument::execute()
    {
        g_ctx.create_sprite_from_document_record(record, filepath);
    }

    void TaskSaveDocument::execute()
    {
        bool success = io::write_document_on_disk(filepath, document);
        if (success)
        {
            document->is_unsaved_document = false;
            document->filepath = filepath;
        }
    }

    void TaskDestroyDocument::execute()
    {
        const auto it = std::remove(g_ctx.sprites.begin(), g_ctx.sprites.end(), document);

        if (it == g_ctx.sprites.end())
        {
            spto::warn("Document not found to be destroyed");
            return;
        }

        g_ctx.sprites.erase(it);
    }

    void TaskLoadImageFromDisk::execute()
    {
        g_ctx.create_sprite_from_bitmaps(filename, { image });
    }

}