#pragma once

#include <memory>
#include <queue>

#include "core/io.hpp"
#include "core/bitmap.hpp"

namespace editor { struct Sprite; }

namespace spto
{

    struct ITask
    {
        virtual ~ITask() = default;
        virtual void execute() = 0;
    };

    struct TaskManager
    {
        void push(std::unique_ptr<ITask> cmd) { tasks.push(std::move(cmd)); }
        void process()
        {
            while (!tasks.empty())
            {
                tasks.front()->execute();
                tasks.pop();
            }
        }

    private:
        std::queue<std::unique_ptr<ITask>> tasks;
    };

    /*
    * Defined tasks
    */

    struct TaskDestroyView final : public ITask
    {
        int id;

        TaskDestroyView(int id) : id(id) {}
        
        void execute() override;
    };

    struct TaskLoadDocument final : public ITask
    {
        io::DocumentRecord record;
        std::string filepath;

        TaskLoadDocument(io::DocumentRecord record, const std::string& filepath) : record(record), filepath(filepath) {}

        void execute() override;
    };

    struct TaskSaveDocument final : public ITask
    {
        editor::RefSprite document;
        std::string filepath;

        TaskSaveDocument(editor::RefSprite document, const std::string& filepath) : document(document), filepath(filepath) {}

        void execute() override;
    };

    struct TaskDestroyDocument final : public ITask
    {
        editor::RefSprite document;

        TaskDestroyDocument(editor::RefSprite document) : document(document) {}

        void execute() override;
    };

    struct TaskLoadImageFromDisk final : public ITask
    {
        Bitmap image;
        std::string filename;

        TaskLoadImageFromDisk(const std::string& filepath, const std::string& filename) : image(filepath), filename(filename) {}

        void execute() override;
    };
}