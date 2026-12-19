#pragma once

#include <unordered_map>
#include <vector>

std::vector<int> getMutualFollowers(
    const std::unordered_map<int, std::vector<int>>& followersMap,
    const std::vector<int>& targetUserIds
);
