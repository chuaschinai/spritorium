#include "io.hpp"
#include "app/logger.hpp"

#include <fstream>

#include <zpp_bits.h>

namespace io
{

    DocumentRecord create_document_record(const editor::RefSprite& sprite)
    {
        DocumentRecord r;
        r.Name = sprite->name;
        r.Size = sprite->size;

        for (const auto& l : sprite->layers)
        {
            LayerRecord lr;
            lr.Name = l->name;
            lr.Pixels = l->image.pixels;
            lr.IsHidden = l->is_hidden;
            r.Layers.push_back(lr);
        }
        
        return r;
    }

    bool write_document_on_disk(const std::string& filepath, const editor::RefSprite& sprite)
    {
        auto [data, out] = zpp::bits::data_out();

        FileHeader header(0, 1, 0);

        try
        {
            out(header).or_throw();
            out(create_document_record(sprite)).or_throw();
        }
        catch(std::exception& e) {
            spto::warn("Failed WriteDocumentOnDisk: {}", e.what());
            return false;
        }

        std::ofstream file(filepath, std::ios::out | std::ios::binary);
        if (!file.is_open())
        {
            spto::warn("Failed to open file for writing: {}", filepath);
            return false;
        }

        file.write(reinterpret_cast<const char*>(data.data()), data.size());
        file.close();

        return true;
    }

    std::variant<bool, DocumentRecord> read_document_from_disk(const std::string& filepath)
    {
        std::ifstream file(filepath, std::ios::binary | std::ios::ate);
        std::streamsize size = file.tellg();
        file.seekg(0, std::ios::beg);

        std::vector<char> data(size);
        file.read(data.data(), size);

        zpp::bits::in in(data);

        FileHeader header;
        DocumentRecord r;

        try
        {
            in(header).or_throw();
            in(r).or_throw();
        }
        catch(std::exception& e) {
            spto::warn("Failed ReadDocumentFromDisk: {}", e.what());
            return false;
        }

        return r;
    }

}