#pragma once
#include <string>
#include <vector>
using namespace std;

struct Event {
    int id;
    string name;
};

struct Athlete {
    string name;
    vector<int> events;
};

struct Schedule {
    int rounds = 0;
    vector<int> groupOf;
    vector<vector<int>> byRound;
    string order;
};

class ScheduleSolver {
public:
    bool loadFromFile(const string& path, string& err);

    Schedule solve(const string& order) const;

    bool validate(const Schedule& s, string& detail) const;

    string buildReport(const Schedule& s, bool valid, const string& detail) const;

    string buildJson(const Schedule& s) const;

    int eventCount() const { return static_cast<int>(events_.size()); }
    int athleteCount() const { return static_cast<int>(athletes_.size()); }
    int conflictEdges() const;

private:
    vector<Event> events_;
    vector<Athlete> athletes_;
    vector<vector<bool>> conflict_;

    void buildConflictGraph();
    string eventName(int id) const;
};
