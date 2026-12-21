#include <gtest/gtest.h>
#include <sstream>
#include "search/printer.hpp"
#include "search/spellchecker.hpp"


TEST(DocumentTest, StoresFields) {
    auto path = std::make_shared<std::filesystem::path>("data/pets.csv");
    Document doc(path, "Pets", "Two cats");
    EXPECT_EQ(doc.GetPath(), *path);
    EXPECT_EQ(doc.GetTitle(), "Pets");
    EXPECT_EQ(doc.GetContent(), "Two cats");
}

TEST(SpellcheckerTest, FixesSubstitution) {
    Spellchecker checker({{"milk", 1}});
    EXPECT_EQ(checker.remove_mistakes("milc"), "milk");
}

TEST(SpellcheckerTest, BreaksTieByFrequency) {
    Spellchecker checker({{"cat", 2}, {"cut", 10}});
    EXPECT_EQ(checker.remove_mistakes("cot"), "cut");
}

class SearcherTest : public testing::Test {
protected:
    std::vector<std::unique_ptr<Document>> docs;

    void SetUp() override {
        auto path = std::make_shared<std::filesystem::path>("pets.csv");
        docs.push_back(std::make_unique<Document>(path, "First", "Cat milk"));
        docs.push_back(std::make_unique<Document>(path, "Second", "CAT cat dog"));
        docs.push_back(std::make_unique<Document>(path, "Cat", "dog milk"));
    }
};

TEST_F(SearcherTest, RanksByOccurrencesAndIgnoresTitles) {
    Searcher searcher(docs);
    auto response = searcher.search("cat");
    ASSERT_EQ(response.results.size(), 2u);
    EXPECT_EQ(response.results[0].document, docs[1].get());
    EXPECT_EQ(response.results[1].document, docs[0].get());
    EXPECT_EQ(response.results[0].score, 2u);
    EXPECT_EQ(response.results[0].tokenCount, 3u);
    EXPECT_FALSE(response.results[0].similarity.has_value());
}

TEST_F(SearcherTest, KeepsInputOrderOnTie) {
    Searcher searcher(docs);
    auto response = searcher.search("milk");
    ASSERT_EQ(response.results.size(), 2u);
    EXPECT_EQ(response.results[0].document, docs[0].get());
    EXPECT_EQ(response.results[1].document, docs[2].get());
}

TEST_F(SearcherTest, TopAppliedAfterRanking) {
    Searcher searcher(docs);
    auto response = searcher.search("cat", 1);
    ASSERT_EQ(response.results.size(), 1u);
    EXPECT_EQ(response.results[0].document, docs[1].get());
}

class PrinterTest : public testing::Test {
protected:
    Document doc{std::make_shared<std::filesystem::path>("data/pets.csv"), "Pets", "cat dog"};
    std::ostringstream output;
    std::ostream saved{nullptr};
    std::streambuf* previous = nullptr;

    void SetUp() override {
        saved.copyfmt(std::cout);
        previous = std::cout.rdbuf(output.rdbuf());
    }
    void TearDown() override {
        std::cout.rdbuf(previous);
        std::cout.copyfmt(saved);
    }
};

TEST_F(PrinterTest, PrintsStatisticsWithoutSimilarity) {
    SearchResponse response;
    response.results.push_back({&doc, {{"cat", 1}}, 1, 2});
    Printer::Print(response);
    auto text = output.str();
    EXPECT_NE(text.find("pets.csv"), std::string::npos);
    EXPECT_NE(text.find("cat: 1"), std::string::npos);
    EXPECT_NE(text.find("50.00%"), std::string::npos);
    EXPECT_EQ(text.find("similarity"), std::string::npos);
}
