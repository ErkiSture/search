#include<vector>
#include<sstream>
#include<iostream>
#include <algorithm>

#include"querier.h"
#include"index/index.h"

Querier::Querier(Storage& storage) : storage_(storage)
{
}

std::vector<SearchResult> Querier::search(std::string query)
{
    std::vector<std::string> queryWords;
    std::stringstream ss(query);
    std::string word;

    while (ss >> word) {
        queryWords.push_back(word);
    }

    // Calculate score for each url
    std::unordered_map<std::string, int> scores;

    for (const std::string& word : queryWords) {
        auto start = std::chrono::steady_clock::now();

        PostingList postings = storage_.loadIndexOfWord(word);

        auto end = std::chrono::steady_clock::now();

        std::cout << "Loading postings took "
            << std::chrono::duration_cast<std::chrono::milliseconds>(
                end - start).count()
            << " ms\n\n";
        for (const auto& [url, frequency] : postings) {
            scores[url] += frequency;
        }
    }




    // Select top 10 results
    auto start = std::chrono::steady_clock::now();
    using Result = std::pair<int, std::string>;

    auto cmp = [](const Result& a, const Result& b) {
        return a.first > b.first;
        };

    std::priority_queue<Result, std::vector<Result>, decltype(cmp)> heap(cmp);

    for (const auto& [url, score] : scores) {
        heap.emplace(Result(score, url));

        if (heap.size() > 10) {
            heap.pop();
        }
    }

    // Extract top results
    std::vector<std::string> urls;
    while (!heap.empty()) {
        urls.push_back(heap.top().second);
        heap.pop();
    }

    // Load metadata for only the top 10
    auto metadata = storage_.loadPageMetadataBulk(urls);

    std::vector<SearchResult> results;
    results.reserve(urls.size());

    for (const auto& url : urls) {
        auto it = metadata.find(url);

        if (it == metadata.end()) {
            continue;
        }

        results.push_back({
            url,
            scores.at(url),
            it->second.first,
            it->second.second
            });
    }

    // Highest score first
    std::sort(results.begin(), results.end(),
        [](const SearchResult& a, const SearchResult& b) {
            return a.score > b.score;
        });

    auto end = std::chrono::steady_clock::now();

    std::cout << "Building results and sorting them took: "
        << std::chrono::duration_cast<std::chrono::milliseconds>(
            end - start).count()
        << " ms\n\n";

    return results;
}
