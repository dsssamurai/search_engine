#include "files/xlsx.hpp"

#include <OpenXLSX.hpp>

#include <cstdint>
#include <exception>
#include <filesystem>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

std::vector<std::unique_ptr<Document>>& XLSXReader::read(
    std::filesystem::path path,
    std::vector<std::unique_ptr<Document>>& readstream
) {
    const auto sourcePath = std::make_shared<std::filesystem::path>(path);
    const auto fileName = path.string();

    OpenXLSX::XLDocument book;
    try { //также как и в json, выдача ошибки прописана библиотекой
        book.open(fileName);
    } catch (const std::exception& error) {
        throw std::runtime_error(
            "Не удалось открыть файл " + fileName + ": " + error.what()
        );
    }

    auto workbook = book.workbook();
    if (workbook.worksheetCount() == 0) {
        throw std::runtime_error("В файле " + fileName + " нет листов");
    }

    auto sheet = workbook.worksheet(1); //по усл, тексты на 1 странице
    const auto rowCount = sheet.rowCount();
    const auto columnCount = sheet.columnCount();

    std::uint16_t titleColumn = 0;
    std::uint16_t contentColumn = 0;
    //увы функции аналогичной GetColumn нет(((
    for (std::uint16_t column = 1; column <= columnCount; ++column) {
        const OpenXLSX::XLCellValue value = sheet.cell(1, column).value();
        if (value.type() != OpenXLSX::XLValueType::String) {
            continue;
        }
        const auto name = value.get<std::string>();
        if (name == "title") {
            titleColumn = column;
        }
        if (name == "content") {
            contentColumn = column;
        }
    }

    if (titleColumn == 0) {
        throw std::runtime_error("В файле " + fileName + " нет колонки title");
    }
    if (contentColumn == 0) {
        throw std::runtime_error("В файле " + fileName + " нет колонки content");
    }

    for (std::uint32_t row = 2; row <= rowCount; ++row) {
        const OpenXLSX::XLCellValue titleValue = sheet.cell(row, titleColumn).value();
        const OpenXLSX::XLCellValue contentValue = sheet.cell(row, contentColumn).value();

        const auto titleType = titleValue.type();
        const auto contentType = contentValue.type();

        if (titleType != OpenXLSX::XLValueType::String &&
            titleType != OpenXLSX::XLValueType::Empty) {
            throw std::runtime_error(
                fileName + ": строка " + std::to_string(row) + ", title должен быть строкой"
            );
        }
        if (contentType != OpenXLSX::XLValueType::String &&
            contentType != OpenXLSX::XLValueType::Empty) {
            throw std::runtime_error(
                fileName + ": строка " + std::to_string(row) + ", content должен быть строкой"
            );
        }

        std::string title;
        std::string content;

        if (titleType == OpenXLSX::XLValueType::String) {
            title = titleValue.get<std::string>();
        }
        if (contentType == OpenXLSX::XLValueType::String) {
            content = contentValue.get<std::string>();
        }

        readstream.push_back(std::make_unique<Document>(
            sourcePath, std::move(title), std::move(content)
        ));
    }

    return readstream;
}
