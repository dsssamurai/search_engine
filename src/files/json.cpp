#include "files/json.hpp"
#include <nlohmann/json.hpp>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

std::vector<std::unique_ptr<Document>>& JSONReader::read(
    std::filesystem::path path,
    std::vector<std::unique_ptr<Document>>& readstream
) {
    const auto sourcePath = std::make_shared<std::filesystem::path>(path);

    std::ifstream input(path, std::ios::binary);
    if (!input.is_open()) {
        throw std::runtime_error("Не удалось открыть файл " + path.string());
    }

    nlohmann::json root;
    try {
        input.exceptions(std::ios::badbit);
        root = nlohmann::json::parse(input);
        if (input.bad() || (input.fail() && !input.eof())) {
            throw std::runtime_error("Ошибка чтения");
        }
    } catch (const std::exception& error) {
        throw std::runtime_error(path.string() + ": " + error.what());
    }

    if (!root.is_array()) {
        throw std::runtime_error("В файле " + path.string() + " ожидался массив документов");
    }

    for (std::size_t i = 0; i < root.size(); ++i) {
        auto& row = root.at(i); //аналог обращения по индексу
        const auto location = path.string() + ": запись " + std::to_string(i + 1);

        if (!row.is_object()) {
            throw std::runtime_error(location + " должна быть JSON-объектом");
        }

        const bool title_in_row = row.contains("title");
        const bool content_in_row = row.contains("content");
        if (!title_in_row || !content_in_row) {
            throw std::runtime_error(location + ": отсутствует поле title или content");
        }

        auto& title_val = row.at("title");
        auto& content_val = row.at("content");
        if (!title_val.is_string() || !content_val.is_string()) {
            throw std::runtime_error(location + ": поля title и content должны быть строками");
        }

        auto& title = title_val.get_ref<std::string&>();
        auto& content = content_val.get_ref<std::string&>();
        readstream.push_back(std::make_unique<Document>(
            sourcePath, std::move(title), std::move(content)
        ));
    }

    return readstream;
}
