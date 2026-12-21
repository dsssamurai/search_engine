#include <gtest/gtest.h>
#include "search/embedings.hpp"
#include "search/FAISSsearcher.hpp"

namespace {
const std::filesystem::path data(TEST_DATA_DIR);
}


TEST(EmbeddingTest, KnownCoordinatesForCat) {
    std::array<float, 512> expected{};
    expected[200] = expected[344] = expected[461] = 0.5f;
    expected[384] = -0.5f;
    EXPECT_EQ(Embedding::make_embeddings({"cat"}), expected);
}

TEST(FAISSSearcherTest, UsesIdsInsteadOfJsonPositions) {
    FAISSSearcher searcher(data / "index");
    auto response = searcher.search("cats", 1);
    ASSERT_EQ(response.results.size(), 1u);
    const auto& result = response.results[0];
    ASSERT_NE(result.document, nullptr);
    EXPECT_EQ(result.document->GetTitle(), "Second");
    EXPECT_EQ(result.document->GetPath(), "cats.json");
    ASSERT_TRUE(result.similarity.has_value());
    EXPECT_NEAR(*result.similarity, 1.0, 1e-6);
}
