#pragma once
#include "document.hpp"
#include <vector>
class Reader{
    public:
    virtual ~Reader() = default;
    virtual std::vector<Document*> read(std::filesystem::path path, std::vector<Document*>& readstream) = 0;
};
