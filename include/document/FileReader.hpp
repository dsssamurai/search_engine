#pragma once
#include "document.hpp"
#include <vector>
class Reader{
    public:
    virtual ~Reader() = default;
    virtual std::vector<std::unique_ptr<Document>>& read(std::filesystem::path path, std::vector<std::unique_ptr<Document>>& readstream) = 0;
};
