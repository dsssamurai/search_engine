#include <gtest/gtest.h>
#include "document/DocumentLoader.hpp"
#include "files/csv.hpp"
#include "files/json.hpp"
#include "files/xlsx.hpp"

namespace {
const std::filesystem::path data(TEST_DATA_DIR);
using Documents = std::vector<std::unique_ptr<Document>>;
}


TEST(CSVReaderTest, ReadsQuotedCommaAndReorderedColumns) {
    CSVReader reader;
    Documents docs;
    reader.read(data / "pets.csv", docs);
    ASSERT_EQ(docs.size(), 2u);
    EXPECT_EQ(docs[0]->GetContent(), "cat, milk");
    EXPECT_EQ(docs[1]->GetTitle(), "Second");
    EXPECT_EQ(docs[1]->GetPath(), data / "pets.csv");
}

TEST(JSONReaderTest, ReadsArrayInOrder) {
    JSONReader reader;
    Documents docs;
    reader.read(data / "pets.json", docs);
    ASSERT_EQ(docs.size(), 2u);
    EXPECT_EQ(docs[0]->GetTitle(), "First");
    EXPECT_EQ(docs[1]->GetContent(), "dog");
    EXPECT_EQ(docs[0]->GetPath(), data / "pets.json");
}

TEST(XLSXReaderTest, ReadsOnlyFirstSheetByColumnName) {
    XLSXReader reader;
    Documents docs;
    reader.read(data / "pets.xlsx", docs);
    ASSERT_EQ(docs.size(), 2u);
    EXPECT_EQ(docs[0]->GetTitle(), "First");
    EXPECT_EQ(docs[0]->GetContent(), "cat milk");
    EXPECT_EQ(docs[1]->GetTitle(), "Second");
    EXPECT_EQ(docs[1]->GetPath(), data / "pets.xlsx");
}

class RecordingReader : public Reader {
public:
    std::vector<std::filesystem::path> calls;
    Documents& read(std::filesystem::path path, Documents& docs) override {
        calls.push_back(path);
        docs.push_back(std::make_unique<Document>(
            std::make_shared<std::filesystem::path>(path), "title", "body"));
        return docs;
    }
};

TEST(DocumentLoaderTest, ChoosesReaderAndPreservesOrder) {
    RecordingReader csv, json;
    DocumentLoader loader({{".csv", &csv}, {".json", &json}});
    std::vector<std::filesystem::path> paths = {data / "pets.csv", data / "pets.json", data / "pets.csv"};
    auto docs = loader.LoadDocuments(paths);
    ASSERT_EQ(docs.size(), paths.size());
    EXPECT_EQ(csv.calls.size(), 2u);
    EXPECT_EQ(json.calls.size(), 1u);
    for (std::size_t i = 0; i < docs.size(); ++i) {
        EXPECT_EQ(docs[i]->GetPath(), paths[i]);
    }
}
