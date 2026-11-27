#include "scheduler.h"
#include "queue.h"

#include <algorithm>
#include <fstream>
#include <sstream>
#include <numeric>

namespace {
    std::string trim(const std::string& s) {
        const std::string ws = " \t\r\n";
        std::size_t a = s.find_first_not_of(ws);
        if (a == std::string::npos) return "";
        std::size_t b = s.find_last_not_of(ws);
        return s.substr(a, b - a + 1);
    }

    std::vector<std::string> split(const std::string& s, char sep) {
        std::vector<std::string> out;
        std::stringstream ss(s);
        std::string item;
        while (std::getline(ss, item, sep)) {
            item = trim(item);
            if (!item.empty()) out.push_back(item);
        }
        return out;
    }
}

bool ScheduleSolver::loadFromFile(const std::string& path, std::string& err) {
    std::ifstream in(path);
    if (!in) {
        err = "无法打开文件: " + path;
        return false;
    }

    events_.clear();
    athletes_.clear();
    std::string line;
    enum class Section { None, Events, Athletes };
    Section section = Section::None;

    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        std::string t = trim(line);
        if (t.empty() || t[0] == '#') continue;

        if (t == "[events]") { section = Section::Events; continue; }
        if (t == "[athletes]") { section = Section::Athletes; continue; }

        if (section == Section::Events) {
            std::size_t sp = t.find_first_of(" \t");
            if (sp == std::string::npos) {
                err = "项目行格式错误(应为: 编号 名称): " + t;
                return false;
            }
            int id = -1;
            try { id = std::stoi(t.substr(0, sp)); }
            catch (...) { err = "项目编号不是整数: " + t; return false; }
            std::string name = trim(t.substr(sp + 1));
            if (name.empty()) { err = "项目名称为空: " + t; return false; }
            for (const auto& e : events_) {
                if (e.id == id) { err = "项目编号重复: " + std::to_string(id); return false; }
            }
            events_.push_back({id, name});
        } else if (section == Section::Athletes) {
            auto parts = split(t, ' ');
            if (parts.size() < 3) {
                err = "运动员至少需报名 2 个项目才可能产生冲突: " + t;
                return false;
            }
            Athlete a;
            a.name = parts[0];
            for (std::size_t i = 1; i < parts.size(); ++i) {
                int id = -1;
                try { id = std::stoi(parts[i]); }
                catch (...) { err = "项目编号不是整数: " + parts[i]; return false; }
                a.events.push_back(id);
            }
            athletes_.push_back(a);
        } else {
            err = "数据出现在任何分段之前: " + t;
            return false;
        }
    }

    if (events_.empty()) { err = "未读取到任何项目，请检查 [events] 段"; return false; }
    if (athletes_.empty()) { err = "未读取到任何运动员，请检查 [athletes] 段"; return false; }

    std::sort(events_.begin(), events_.end(), [](const Event& a, const Event& b) {
        return a.id < b.id;
    });
    for (std::size_t i = 0; i < events_.size(); ++i) {
        if (events_[i].id != static_cast<int>(i)) {
            err = "项目编号必须从 0 连续编号，发现 " + std::to_string(events_[i].id);
            return false;
        }
    }
    for (const auto& a : athletes_) {
        for (int id : a.events) {
            if (id < 0 || id >= static_cast<int>(events_.size())) {
                err = "运动员 " + a.name + " 的项目编号越界: " + std::to_string(id);
                return false;
            }
        }
    }

    buildConflictGraph();
    return true;
}

void ScheduleSolver::buildConflictGraph() {
    int n = static_cast<int>(events_.size());
    conflict_.assign(n, std::vector<bool>(n, false));
    for (const auto& a : athletes_) {
        for (std::size_t i = 0; i < a.events.size(); ++i) {
            for (std::size_t j = i + 1; j < a.events.size(); ++j) {
                conflict_[a.events[i]][a.events[j]] = true;
                conflict_[a.events[j]][a.events[i]] = true;
            }
        }
    }
}

int ScheduleSolver::conflictEdges() const {
    int cnt = 0;
    for (std::size_t i = 0; i < conflict_.size(); ++i)
        for (std::size_t j = i + 1; j < conflict_.size(); ++j)
            if (conflict_[i][j]) ++cnt;
    return cnt;
}

Schedule ScheduleSolver::solve(const std::string& order) const {
    int n = static_cast<int>(events_.size());
    Schedule s;
    s.order = order;
    s.groupOf.assign(n, 0);

    std::vector<int> ids(n);
    std::iota(ids.begin(), ids.end(), 0);

    if (order == "degree") {
        std::stable_sort(ids.begin(), ids.end(), [&](int a, int b) {
            int da = 0, db = 0;
            for (bool c : conflict_[a]) if (c) ++da;
            for (bool c : conflict_[b]) if (c) ++db;
            return da > db;
        });
    }

    CircularQueue q(n);
    for (int id : ids) q.push(id);

    std::vector<bool> clash(n, false);
    int remaining = n;
    s.rounds = 0;

    while (remaining > 0) {
        ++s.rounds;
        std::fill(clash.begin(), clash.end(), false);
        int roundSize = static_cast<int>(q.size());
        int placed = 0;

        for (int k = 0; k < roundSize; ++k) {
            int i = -1;
            q.pop(i);
            if (!clash[i]) {
                s.groupOf[i] = s.rounds;
                ++placed;
                for (int j = 0; j < n; ++j) {
                    if (conflict_[i][j]) clash[j] = true;
                }
            } else {
                q.push(i);
            }
        }
        remaining -= placed;
        if (placed == 0) break;
    }

    s.byRound.assign(s.rounds, {});
    for (int i = 0; i < n; ++i) {
        int g = s.groupOf[i];
        if (g >= 1 && g <= s.rounds) s.byRound[g - 1].push_back(i);
    }
    for (auto& r : s.byRound) {
        std::sort(r.begin(), r.end());
    }
    return s;
}

bool ScheduleSolver::validate(const Schedule& s, std::string& detail) const {
    std::ostringstream oss;
    int violations = 0;
    for (const auto& a : athletes_) {
        std::vector<int> groups;
        for (int id : a.events) groups.push_back(s.groupOf[id]);
        std::sort(groups.begin(), groups.end());
        for (std::size_t i = 1; i < groups.size(); ++i) {
            if (groups[i] == groups[i - 1]) {
                oss << "  冲突: 运动员「" << a.name << "」的项目 "
                    << groups[i] << " 场次出现重复\n";
                ++violations;
            }
        }
    }
    if (violations == 0) {
        oss << "校验通过: 全部 " << athletes_.size()
            << " 名运动员的参赛项目均无时间冲突";
    } else {
        oss << "共发现 " << violations << " 处冲突";
    }
    detail = oss.str();
    return violations == 0;
}

std::string ScheduleSolver::eventName(int id) const {
    for (const auto& e : events_) if (e.id == id) return e.name;
    return "项目" + std::to_string(id);
}

std::string ScheduleSolver::buildReport(const Schedule& s, bool valid, const std::string& detail) const {
    std::ostringstream o;
    o << "==================================================\n";
    o << "            运动会赛程自动排布系统 - 结果报告\n";
    o << "==================================================\n\n";
    o << "输入统计\n";
    o << "  比赛项目数  : " << eventCount() << "\n";
    o << "  参赛运动员  : " << athleteCount() << "\n";
    o << "  冲突关系数  : " << conflictEdges() << " (由报名数据自动生成)\n";
    o << "  分组策略    : " << (s.order == "degree" ? "冲突度降序 (Welsh-Powell 启发式)" : "输入顺序") << "\n";
    o << "  比赛场次    : " << s.rounds << "\n\n";

    o << "--------------------------------------------------\n";
    o << "各场次安排\n";
    o << "--------------------------------------------------\n";
    for (int g = 1; g <= s.rounds; ++g) {
        o << "  第 " << g << " 场 (" << s.byRound[g - 1].size() << " 项): ";
        for (std::size_t i = 0; i < s.byRound[g - 1].size(); ++i) {
            if (i) o << "、";
            int id = s.byRound[g - 1][i];
            o << eventName(id) << "[" << id << "]";
        }
        o << "\n";
    }

    o << "\n--------------------------------------------------\n";
    o << "运动员赛程\n";
    o << "--------------------------------------------------\n";
    for (const auto& a : athletes_) {
        o << "  " << a.name << ": ";
        for (std::size_t i = 0; i < a.events.size(); ++i) {
            if (i) o << "  ";
            o << eventName(a.events[i]) << "->第" << s.groupOf[a.events[i]] << "场";
        }
        o << "\n";
    }

    o << "\n--------------------------------------------------\n";
    o << "冲突校验\n";
    o << "--------------------------------------------------\n";
    o << "  " << detail << "\n";
    o << "  结论: " << (valid ? "可行赛程，无冲突" : "存在冲突，请检查数据") << "\n";
    o << "\n==================================================\n";
    return o.str();
}

std::string ScheduleSolver::buildJson(const Schedule& s) const {
    std::ostringstream o;
    o << "{\n";
    o << "  \"eventCount\": " << eventCount() << ",\n";
    o << "  \"athleteCount\": " << athleteCount() << ",\n";
    o << "  \"conflictEdges\": " << conflictEdges() << ",\n";
    o << "  \"rounds\": " << s.rounds << ",\n";
    o << "  \"order\": \"" << s.order << "\",\n";
    o << "  \"events\": [\n";
    for (std::size_t i = 0; i < events_.size(); ++i) {
        o << "    {\"id\": " << events_[i].id << ", \"name\": \"" << events_[i].name
          << "\", \"round\": " << s.groupOf[events_[i].id] << "}";
        if (i + 1 < events_.size()) o << ",";
        o << "\n";
    }
    o << "  ]\n";
    o << "}\n";
    return o.str();
}
