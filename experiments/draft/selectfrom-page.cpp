#include <print>
#include <vector>
#include <format>
#include <ranges>
using namespace std;

struct DisplayContact {
    int idx;
    std::string name, phone, group;
};

std::vector<DisplayContact> contactList = {
    {1, "Sarah Fan", "43117192356", "Classmates"},
    {2, "Mark Daniel", "49846599152", "Classmates"},
    {3, "Eric Hong", "73033716344", "Classmates"},
    {4, "Betty Ip", "97184877693", "Classmates"},
    {5, "Mia Ku", "18658279262", "Classmates"},
    {6, "William Kuong", "11335043174", "Classmates"},
    {7, "Marco Lei", "68458871223", "Classmates"},
    {8, "Pommy Lo", "84528151744", "Classmates"},
    {9, "Ray Lo", "46942934071", "Classmates"},
    {10, "Lily Ng", "22342569347", "Classmates"},
    {11, "Alina Tam", "34567890123", "Classmates"},
    {12, "Ana Wu", "43117192356", "Classmates"},
    {13, "Donald Zhai", "97184877693", "Classmates"}
};

int main(){
    int currentlySelectingRelative = 0;

    std::println("{:<22}\033[1mCurrent Contact List\033[0m {:>4} items)\n", "", std::format("({}", contactList.size()));
    std::println("╭──────────┬────────────────────────────────┬─────────────┬──────────────────────╮");
    std::println("| {:<8} | {:<30} | {:<11} | {:<20} |", "ID", "Name", "Phone", "Group");
    std::println("├──────────┼────────────────────────────────┼─────────────┼──────────────────────┤");
    for (const auto& [idx, ct] : contactList | std::views::enumerate){
        const auto& [id, name, phone, group] = ct;
        if (currentlySelectingRelative == idx){
            std::println("| \033[32m({:04}) >\033[0m | \033[32m{:<30}\033[0m | \033[32m{:<11}\033[0m | \033[32m{:<20}\033[0m |",
                id, name, phone, group
            );
        }
        else{
            std::println("| ({:04}) · | {:<30} | {:<11} | {:<20} |", id, name, phone, group);
        }
    }
    std::println("╰──────────┴────────────────────────────────┴─────────────┴──────────────────────╯");

    static constexpr auto PageModel = "{:<21}Page ({:<4} / {:>4})   [ < ]   [ > ]\n";
    static constexpr auto SearchBy = "Search (by {:s})";
    static constexpr auto SearchDisplayer = "{:<14}{:<17} : [ {:<30} ]\n";

    std::println(PageModel, "", 300, 1000);
    std::println(SearchDisplayer, "", std::format(SearchBy, "Phone"), "");
    std::println("{:<16}[Enter] Select   [ + ] Insert New   [Esc] Quit","");
}
