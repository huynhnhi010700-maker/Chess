#include "test_framework.hpp"
#include <cstring>

// Cach dung:
//   XiangqiTests              -> chay tat ca test
//   XiangqiTests <tu_khoa>    -> chi chay test co ten chua <tu_khoa>
int main(int argc, char** argv) {
    const char* filter = argc > 1 ? argv[1] : nullptr;
    int run = 0, failed = 0;
    for (const auto& t : tf::registry()) {
        if (filter && t.name.find(filter) == std::string::npos) continue;
        tf::failuresInCurrentTest() = 0;
        t.fn();
        ++run;
        if (tf::failuresInCurrentTest() > 0) {
            ++failed;
            std::cout << "[ FAILED ] " << t.name << "\n";
        } else {
            std::cout << "[   OK   ] " << t.name << "\n";
        }
    }
    std::cout << "\n" << (run - failed) << "/" << run << " test passed";
    if (failed) std::cout << ", " << failed << " test failed";
    std::cout << "\n";
    return failed == 0 ? 0 : 1;
}
