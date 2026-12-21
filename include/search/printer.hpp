#pragma once

#include <iostream>
#include <iomanip>
#include "search/searcher.hpp"

class Printer
{
public:
    static void Print(const SearchResponse& response)
    {
        for (const auto& message : response.spellingMessages)
        {
            std::cout << message << '\n';
        }

        std::cout << '\n';

        for (std::size_t i = 0; i < response.results.size(); ++i)
        {
            const auto& current_ans = response.results[i];

            std::cout << (i + 1) << ". " << current_ans.document->GetPath().filename().string();

            std::cout << " - \"" << current_ans.document->GetTitle() << "\"\n";

            bool first = true;
            std::cout << "   ";

            for (const auto& [token, count] : current_ans.matches)
            {
                if (!first)
                {
                    std::cout << ", ";
                }

                std::cout << token << ": " << count;
                first = false;
            }

            std::cout << '\n';

            const double percent = current_ans.tokenCount == 0
                ? 0.0 : 100.0 * current_ans.score / current_ans.tokenCount;

            std::cout << "   total: " << current_ans.score
                      << " of " << current_ans.tokenCount
                      << " tokens ("
                      << std::fixed << std::setprecision(2)
                      << percent << "%)\n";

            if (current_ans.similarity.has_value())
            {
                std::cout << "   similarity: "
                          << std::fixed << std::setprecision(6)
                          << *current_ans.similarity << '\n';
            }

            std::cout << '\n';
        }
    }
};