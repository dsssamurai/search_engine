#include "document/document.hpp"

const std::filesystem::path& Document::GetPath() const{
    return *path;
}
const std::string& Document::GetTitle() const{
    return title;
}
const std::string& Document::GetContent() const{
    return content;
}
