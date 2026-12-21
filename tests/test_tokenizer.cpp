#include <gtest/gtest.h>
#include "search/tokenizer.hpp"

TEST(TokenizerTest, SplitsPunctuationAndLowercases) {
    std::vector<std::string> expected = {"self", "defined", "isnt", "it"};
    EXPECT_EQ(Tokenizer::tokenize("Self-defined, isn't it?"), expected);
}
