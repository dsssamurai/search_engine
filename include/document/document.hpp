#pragma once
#include <iostream>
#include <filesystem>
#include <memory>
class Document{
    private:
    std::shared_ptr<std::filesystem::path> path; /*если файлов оч мало, то просто происходит дубляж много 
    раз одной и той же информации
    */
    std::string title;
    std::string content;
    public:
    const std::filesystem::path& GetPath() const;
    const std::string& GetTitle() const;
    const std::string& GetContent() const;
    explicit Document(std::shared_ptr<std::filesystem::path> path, std::string title, std::string content) : 
    path(path), title(std::move(title)), content(std::move(content)){}; /*ссылка на объект умрет после вызова функции, 
    из-за этого ссылку использовать нельзя. Но копировать тексты Бог знает какого размера - это долго/дорого/и т.д, поэтому использую move-семантику */ 
    ~Document() = default;
};

