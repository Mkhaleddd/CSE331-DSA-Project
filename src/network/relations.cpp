#include "relations.h"
#include <unordered_set>
#include <algorithm>
#include <utility>

using namespace std;

vector<int> getMutualFollowers(
    const unordered_map<int, vector<int>>& followersMap,
    const vector<int>& targetUserIds
) {
    if (targetUserIds.empty()) return {};

    // Start with the followers of the first user
    int firstId = targetUserIds[0];
    if (followersMap.find(firstId) == followersMap.end()) return {};

    unordered_set<int> common(
        followersMap.at(firstId).begin(),
        followersMap.at(firstId).end()
    );

    for (size_t i = 1; i < targetUserIds.size(); ++i) {
        int uid = targetUserIds[i];
        if (followersMap.find(uid) == followersMap.end()) return {};

        unordered_set<int> currentSet(
            followersMap.at(uid).begin(),
            followersMap.at(uid).end()
        );

        unordered_set<int> nextCommon;
        for (int followerId : common) {
            if (currentSet.count(followerId)) {
                nextCommon.insert(followerId);
            }
        }
        common = move(nextCommon);
    }

    vector<int> result(common.begin(), common.end());
    sort(result.begin(), result.end());
    return result;
}
