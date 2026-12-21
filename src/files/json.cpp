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

std::vector<std::unique_ptr<Document>>& JSONReader::read(std::filesystem::path path, std::vector<std::unique_ptr<Document>>& readstream) {
    std::ifstream input(path, std::ios::binary);
    if (!input.is_open()) {
        throw std::runtime_error("Не удалось открыть файл " + path.string());
    }

    nlohmann::json root;
    try { //ошибки разбора кидает сама библиотека, я только дописываю имя файла
        input.exceptions(std::ios::badbit);
        root = nlohmann::json::parse(input);
    } catch (const std::exception& error) {
        throw std::runtime_error(path.string() + ": " + error.what());
    }
    if (!root.is_array()) {
        throw std::runtime_error("В файле " + path.string() + " ожидался массив документов");
    }

    const auto sourcePath = std::make_shared<std::filesystem::path>(path);
    for (std::size_t i = 0; i < root.size(); ++i) {
        auto& row = root[i];
        const auto where = path.string() + ": запись " + std::to_string(i + 1); //чтобы было понятно, где ошибка
        if (!row.is_object()) {
            throw std::runtime_error(where + " должна быть JSON-объектом");
        }
        if (!row.contains("title") || !row.contains("content")) {
            throw std::runtime_error(where + ": отсутствует поле title или content");
        }
        if (!row["title"].is_string() || !row["content"].is_string()) {
            throw std::runtime_error(where + ": поля title и content должны быть строками");
        }
        //get_ref дает ссылку на строку внутри json, поэтому ее можно забрать move-ом без копии
        auto& title = row["title"].get_ref<std::string&>();
        auto& content = row["content"].get_ref<std::string&>();
        readstream.push_back(std::make_unique<Document>(sourcePath, std::move(title), std::move(content)));
    }
    return readstream;
}
