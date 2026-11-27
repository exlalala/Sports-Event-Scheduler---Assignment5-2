#ifdef _WIN32
#include <windows.h>
#endif

#include "scheduler.h"

#include <iostream>
#include <fstream>
#include <string>

namespace {
    void printUsage() {
        cout << "用法: scheduler.exe <输入文件> [选项]\n"
                  << "\n"
                  << "选项:\n"
                  << "  --order=degree   按冲突度降序分组 (默认, 场次更少)\n"
                  << "  --order=input    按输入顺序分组 (教材原始顺序)\n"
                  << "  --json <路径>    额外导出 JSON 文件\n"
                  << "  -o <路径>        把文本报告写入文件\n"
                  << "  --help           显示本帮助\n"
                  << "\n"
                  << "提示: 直接双击本程序即可运行示例数据。\n";
    }

    bool fileExists(const string& p) {
        ifstream f(p);
        return static_cast<bool>(f);
    }

    string findDemoInput() {
        if (fileExists("data\\sports.txt")) return "data\\sports.txt";
#ifdef _WIN32
        char buf[MAX_PATH] = {0};
        DWORD n = GetModuleFileNameA(nullptr, buf, MAX_PATH);
        if (n > 0) {
            string p(buf, n);
            size_t slash = p.find_last_of("\\/");
            if (slash != string::npos) {
                string dir = p.substr(0, slash);
                for (int level = 0; level < 3; ++level) {
                    string cand = dir + "\\data\\sports.txt";
                    if (fileExists(cand)) return cand;
                    size_t parent = dir.find_last_of("\\/");
                    if (parent == string::npos || parent == 0) break;
                    dir = dir.substr(0, parent);
                }
            }
        }
#endif
        return "";
    }

    void pauseBeforeExit() {
#ifdef _WIN32
        cout << "\n按任意键关闭窗口...\n";
        system("pause >nul");
#endif
    }
}

int main(int argc, char* argv[]) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif

    bool interactive = (argc < 2);
    string input;
    string order = "degree";
    string reportPath;
    string jsonPath;

    if (interactive) {
        input = findDemoInput();
        if (input.empty()) {
            cerr << "找不到示例数据 data\\sports.txt。\n"
                      << "请把 scheduler.exe 放在项目目录内运行，或使用命令行指定输入文件。\n";
            pauseBeforeExit();
            return 1;
        }
        cout << "===== 双击模式：自动运行示例数据 =====\n";
        cout << "正在读取: data\\sports.txt\n\n";
        (void)input;
    } else {
        input = argv[1];
        if (input == "--help" || input == "-h") {
            printUsage();
            return 0;
        }
    }

    for (int i = (interactive ? 1 : 2); i < argc; ++i) {
        string a = argv[i];
        if (a.rfind("--order=", 0) == 0) {
            order = a.substr(8);
            if (order != "degree" && order != "input") {
                cerr << "错误: --order 只支持 degree 或 input\n";
                pauseBeforeExit();
                return 1;
            }
        } else if (a == "-o") {
            if (i + 1 >= argc) { cerr << "错误: -o 缺少文件路径\n"; pauseBeforeExit(); return 1; }
            reportPath = argv[++i];
        } else if (a == "--json") {
            if (i + 1 >= argc) { cerr << "错误: --json 缺少文件路径\n"; pauseBeforeExit(); return 1; }
            jsonPath = argv[++i];
        } else {
            cerr << "警告: 忽略未知参数 " << a << "\n";
        }
    }

    ScheduleSolver solver;
    string err;
    if (!solver.loadFromFile(input, err)) {
        cerr << "读取失败: " << err << "\n";
        pauseBeforeExit();
        return 1;
    }

    if (interactive) {
        bool allValid = true;
        for (const string& ord : {"degree", "input"}) {
            if (ord == "input") {
                cout << "\n\n########## 对比：输入顺序分组 ##########\n\n";
            }
            Schedule sched = solver.solve(ord);
            string detail;
            bool valid = solver.validate(sched, detail);
            cout << solver.buildReport(sched, valid, detail);
            allValid = allValid && valid;
        }
        pauseBeforeExit();
        return allValid ? 0 : 2;
    }

    Schedule sched = solver.solve(order);
    string detail;
    bool valid = solver.validate(sched, detail);
    string report = solver.buildReport(sched, valid, detail);

    cout << report;

    if (!reportPath.empty()) {
        ofstream out(reportPath, ios::binary);
        out << "\xEF\xBB\xBF" << report;
        if (!out) { cerr << "警告: 无法写入报告 " << reportPath << "\n"; }
    }
    if (!jsonPath.empty()) {
        ofstream out(jsonPath, ios::binary);
        out << "\xEF\xBB\xBF" << solver.buildJson(sched);
        if (!out) { cerr << "警告: 无法写入 JSON " << jsonPath << "\n"; }
    }

    return valid ? 0 : 2;
}
