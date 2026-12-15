#include "graph.h"
#include "../xml/xml_checker.h"

IdMap::IdMap() : buckets(16), entries(0) {}

int IdMap::bucketOf(const string& id) const {
    unsigned long long value = 0;
    for (unsigned char c : id)
        value = value * 31 + c;
    return value % buckets.size();
}

// double the table when it gets full, then put everything back
void IdMap::grow() {
    vector<vector<Entry>> old = buckets;
    buckets.clear();
    buckets.resize(old.size() * 2);

    for (const auto& bucket : old) {
        for (const Entry& entry : bucket)
            buckets[bucketOf(entry.id)].push_back(entry);
    }
}

void IdMap::put(const string& id, int index) {
    if (entries >= (int)buckets.size())
        grow();
    buckets[bucketOf(id)].push_back({id, index});
    entries++;
}

int IdMap::get(const string& id) const {
    for (const Entry& entry : buckets[bucketOf(id)]) {
        if (entry.id == id)
            return entry.index;
    }
    return -1;
}

// what we read from the file for each user, before connecting them
struct UserRecord {
    string id;
    string name;
    vector<string> followerIds;
};

static vector<UserRecord> readUsers(const string& xml) {
    vector<UserRecord> records;
    vector<string> path;        // stack of the tags we are inside

    for (const Token& token : tokenize(xml)) {
        if (token.type == OPEN_TAG) {
            path.push_back(token.name);
            if (token.name == "user")
                records.push_back(UserRecord());
        }
        else if (token.type == CLOSE_TAG) {
            if (!path.empty())
                path.pop_back();
        }
        else if (token.type == TEXT && path.size() >= 2 && !records.empty()) {
            string tag = path.back();
            string parent = path[path.size() - 2];

            if (tag == "id" && parent == "user")
                records.back().id = token.raw;
            else if (tag == "name" && parent == "user")
                records.back().name = token.raw;
            else if (tag == "id" && parent == "follower")
                records.back().followerIds.push_back(token.raw);
        }
    }
    return records;
}

void Graph::build(const string& xml) {
    users.clear();
    ids = IdMap();
    vector<UserRecord> records = readUsers(xml);

    // add all the users first, because a follower can appear later in the file
    for (const UserRecord& record : records) {
        if (record.id.empty() || ids.get(record.id) != -1)
            continue;
        ids.put(record.id, users.size());
        users.push_back({record.id, record.name, {}, {}});
    }

    // now connect them
    vector<int> lastAddedTo(users.size(), -1);    // to ignore repeated followers
    for (const UserRecord& record : records) {
        int user = ids.get(record.id);
        if (user == -1)
            continue;

        for (const string& followerId : record.followerIds) {
            int follower = ids.get(followerId);
            if (follower == -1 || follower == user || lastAddedTo[follower] == user)
                continue;

            lastAddedTo[follower] = user;
            users[user].followers.push_back(follower);
            users[follower].following.push_back(user);
        }
    }
}

int Graph::mostInfluencer() const {
    int best = -1;
    for (int i = 0; i < size(); i++) {
        if (best == -1 || users[i].followers.size() > users[best].followers.size())
            best = i;
    }
    return best;
}

int Graph::mostActive() const {
    int best = -1;
    int bestCount = -1;
    vector<int> countedFor(users.size(), -1);    // so a mutual follow counts once

    for (int i = 0; i < size(); i++) {
        int count = 0;
        for (int other : users[i].followers) {
            if (countedFor[other] != i) {
                countedFor[other] = i;
                count++;
            }
        }
        for (int other : users[i].following) {
            if (countedFor[other] != i) {
                countedFor[other] = i;
                count++;
            }
        }

        if (count > bestCount) {
            best = i;
            bestCount = count;
        }
    }
    return best;
}

// turns "12" into 12, returns false for ids like "abc", "1a" or huge numbers
static bool toNumber(const string& text, int& number) {
    if (text.empty() || text.size() > 9)
        return false;
    for (char c : text) {
        if (c < '0' || c > '9')
            return false;
    }
    number = stoi(text);
    return true;
}

unordered_map<int, vector<int>> Graph::followersMap() const {
    unordered_map<int, vector<int>> result;
    for (const User& user : users) {
        int id;
        if (!toNumber(user.id, id))
            continue;

        vector<int>& list = result[id];
        for (int f : user.followers) {
            int followerId;
            if (toNumber(users[f].id, followerId))
                list.push_back(followerId);
        }
    }
    return result;
}
