#ifndef GRAPH_H
#define GRAPH_H

#include <string>
#include <unordered_map>
#include <vector>
using namespace std;

// Our own hash table: user id -> index in the users list (uses chaining)
class IdMap {
public:
    IdMap();
    void put(const string& id, int index);
    int get(const string& id) const;        // returns -1 if not found

private:
    struct Entry {
        string id;
        int index;
    };

    vector<vector<Entry>> buckets;
    int entries;

    int bucketOf(const string& id) const;
    void grow();
};

struct User {
    string id;
    string name;
    vector<int> followers;      // people who follow this user
    vector<int> following;      // people this user follows
};

class Graph {
public:
    void build(const string& xml);          // the xml should be consistent

    int size() const { return users.size(); }
    const User& user(int index) const { return users[index]; }
    int indexOf(const string& id) const { return ids.get(id); }

    int mostInfluencer() const;             // most followers, -1 if no users
    int mostActive() const;                 // most connections, -1 if no users

    // same data in the format relations.cpp expects (number ids only)
    unordered_map<int, vector<int>> followersMap() const;

private:
    vector<User> users;
    IdMap ids;
};

#endif
