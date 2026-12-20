"#include "files/csv.hpp"

#include <rapidcsv.h>

#include <cstddef>
#include <filesystem>
#include <fstream>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

std::vector<std::unique_ptr<Document>>& CSVReader::read(
    std::filesystem::path path,
    std::vector<std::unique_ptr<Document>>& readstream
) {
    std::ifstream input(path, std::ios::binary);
    if (!input.is_open()) {
        throw std::runtime_error("Не удалось открыть файл " + path.string());
    }

    rapidcsv::Document csv(input, rapidcsv::LabelParams(0, -1)); //подключаем функционал для работы с доком, предполагаю, что первая строка - заголовки
    const auto titleColumn = csv.GetColumnIdx("title");
    const auto contentColumn = csv.GetColumnIdx("content"); //вообще предполагаю, что здесь int, вряд ли long long, но вдруг...

    if (titleColumn < 0) {
        throw std::runtime_error("В файле " + path.string() + " нет колонки title");
    }
    if (contentColumn < 0) {
        throw std::runtime_error("В файле " + path.string() + " нет колонки content");
    }

    const auto titleIndex = static_cast<std::size_t>(titleColumn);
    const auto contentIndex = static_cast<std::size_t>(contentColumn);
    const auto rowCount = csv.GetRowCount();
    const auto sourcePath = std::make_shared<std::filesystem::path>(path);

    for (std::size_t row = 0; row < rowCount; ++row) {
        const auto cells = csv.GetRow<std::string>(row);

        if (titleIndex >= cells.size() || contentIndex >= cells.size()) { //проверка на пустые столбцы
            throw std::runtime_error(
                "В файле " + path.string() + ": в записи "
                + std::to_string(row + 1)
                + " отсутствует ячейка title или content"
            );
        }

        const auto& title = cells[titleIndex];
        const auto& content = cells[contentIndex]; //а вот пустые надо фильтровать или нет?
        readstream.push_back(std::make_unique<Document>(sourcePath, title, content));
    }
    return readstream;
}
