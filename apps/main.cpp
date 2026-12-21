#include <charconv>
#include <cstddef>
#include <exception>
#include <filesystem>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <system_error>
#include <unordered_map>
#include <vector>

#include "document/DocumentLoader.hpp"
#include "document/FileReader.hpp"
#include "document/document.hpp"

#include "files/csv.hpp"
#include "files/json.hpp"
#include "files/xlsx.hpp"

#include "search/searcher.hpp"
#include "search/FAISSsearcher.hpp"
#include "search/printer.hpp"

int main(int argc, char* argv[])
{
    try
    {
        std::vector<std::filesystem::path> paths;
        std::string query;
        std::size_t top = 0;
        bool hasQuery = false;
        std::filesystem::path indexDirectory;
        std::filesystem::path dumpFile;

        for (int i = 1; i < argc; ++i)
        {
            std::string arg = argv[i];

            if (arg == "--docs")
            {
                if (i + 1 >= argc || argv[i + 1][0] == '-')
                {
                    throw std::runtime_error(
                        "После --docs необходимо указать хотя бы один файл");
                }

                while (i + 1 < argc && argv[i + 1][0] != '-')
                {
                    paths.emplace_back(argv[++i]);
                }
            }
            else if (arg == "--index")
            {
                if (!indexDirectory.empty())
                {
                    throw std::runtime_error(
                        "Параметр --index указан повторно");
                }

                if (i + 1 >= argc || argv[i + 1][0] == '-' || argv[i + 1][0] == '\0')
                {
                    throw std::runtime_error(
                        "После --index необходимо указать каталог");
                }

                indexDirectory = argv[++i];
            }
            else if (arg == "--dump")
            {
                if (!dumpFile.empty())
                {
                    throw std::runtime_error(
                        "Параметр --dump указан повторно");
                }

                if (i + 1 >= argc || argv[i + 1][0] == '-' || argv[i + 1][0] == '\0')
                {
                    throw std::runtime_error(
                        "После --dump необходимо указать файл");
                }

                dumpFile = argv[++i];
            }
            else if (arg == "--query")
            {
                if (hasQuery)
                {
                    throw std::runtime_error(
                        "Параметр --query указан повторно");
                }

                if (i + 1 >= argc)
                {
                    throw std::runtime_error(
                        "Не указан поисковый запрос");
                }

                query = argv[++i];

                if (query.rfind("--", 0) == 0)
                {
                    throw std::runtime_error(
                        "Не указан поисковый запрос");
                }

                hasQuery = true;
            }
            else if (arg == "--top")
            {
                if (i + 1 >= argc)
                {
                    throw std::runtime_error(
                        "Не указано значение параметра --top");
                }

                if (top != 0)
                {
                    throw std::runtime_error(
                        "Параметр --top указан повторно");
                }

                std::string value = argv[++i];

                auto [ptr, ec] = std::from_chars( //проверка от лукавого: "5авс" не должно пройти, поэтому не stoi и т.п
                    value.data(),
                    value.data() + value.size(),
                    top
                );

                if (ec != std::errc{} ||
                    ptr != value.data() + value.size() ||
                    top == 0)
                {
                    throw std::runtime_error(
                        "Значение --top должно быть положительным целым числом");
                }
            }
            else
            {
                throw std::runtime_error(
                    "Неизвестный аргумент: " + arg);
            }
        }

        if (!paths.empty() && !indexDirectory.empty())
        {
            throw std::runtime_error(
                "Нельзя одновременно указывать --docs и --index");
        }

        if (paths.empty() && indexDirectory.empty())
        {
            throw std::runtime_error(
                "Укажите --docs или --index");
        }

        if (!dumpFile.empty() && indexDirectory.empty())
        {
            throw std::runtime_error(
                "Параметр --dump работает только вместе с --index");
        }

        if (!hasQuery && dumpFile.empty())
        {
            throw std::runtime_error(
                "Не указан обязательный параметр --query");
        }

        if (!indexDirectory.empty())
        {
            FAISSSearcher searcher(indexDirectory);

            if (!dumpFile.empty())
            {
                searcher.Dump(dumpFile);
            }

            if (hasQuery)
            {
                Printer::Print(searcher.search(query, top));
            }

            return 0;
        }

        CSVReader csv;
        JSONReader json;
        XLSXReader xlsx;
        std::unordered_map<std::string, Reader*> dictionary = {{".csv", &csv}, {".json", &json},{".xlsx", &xlsx}};
        DocumentLoader loader(std::move(dictionary));
        std::vector<std::unique_ptr<Document>> documents = loader.LoadDocuments(paths);

        Searcher searcher = Searcher(documents);
        Printer::Print(searcher.search(query, top));
        return 0;
    }
    catch (const std::exception& e)
    {
        std::cerr << "Ошибка: " << e.what() << '\n';
        return 1;
    }
}
