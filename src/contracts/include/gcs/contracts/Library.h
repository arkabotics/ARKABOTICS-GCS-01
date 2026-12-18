#pragma once
#include <gcs/domain/media/Video.h>
#include <vector>

namespace gcs::library
{
constexpr int pageSize = 6;
constexpr int maxItems = 10000;
enum class Order : std::uint8_t { Newest, Oldest, Largest, Name };
struct Item {
    std::string name;
    std::string identity;
    std::string poster;
    std::string codec;
    std::string issue;
    std::int64_t utcMs{};
    std::int64_t bytes{};
    std::int64_t durationMs{};
    int width{};
    int height{};
    bool owned{};
};
struct Page {
    std::vector<Item> items;
    std::int64_t freeBytes{-1};
    std::int64_t capacity{-1};
    int total{};
    int index{};
};
} // namespace gcs::library
