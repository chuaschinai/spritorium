#include "task.hpp"

#include "app/app_state.hpp"
#include "app/logger.hpp"

namespace spto
{
    void TaskDestroyView::execute()
    {
        const auto it = std::remove_if(g_ctx.views.begin(), g_ctx.views.end(),
        [this](const auto& el)
        {
            return el->id == id;
        });
        
        if (it == g_ctx.views.end())
        {
            spto::warn("View with Id: {}, not found to be destroyed!", id);
            return;
        }

        g_ctx.views.erase(it);
        g_ctx.selected_view = (g_ctx.views.size() > 0 ? g_ctx.views.size() - 1 : -1);
    }

}