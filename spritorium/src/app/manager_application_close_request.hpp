#pragma once

#include <deque>

#include <imgui_internal.h>

namespace app
{
    // Manage one or multiple views/documents to close
    struct ManagerApplicationCloseRequest
    {
        std::deque<int> pending_view_ids_to_close;
        ImGuiWindow* current_im_gui_window_to_close;
        int current_view_id_to_close;
        bool request_close;

        ManagerApplicationCloseRequest()
            : current_im_gui_window_to_close(nullptr)
            , current_view_id_to_close(-1)
            , request_close(false)
        {}

        bool is_empty() const { return pending_view_ids_to_close.empty(); }
        int get_top_id() const { return pending_view_ids_to_close.back(); }

        void add_view_id_to_close(int id)
        {
            const auto it = std::ranges::find(pending_view_ids_to_close, id);
            assert(it == pending_view_ids_to_close.end() && "Already view with same Id on deque!");
            pending_view_ids_to_close.push_back(id);
        }

        void cancel()
        {
            request_close = false;
            pending_view_ids_to_close.clear();
        }
    };
};