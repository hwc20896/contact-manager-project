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
    {10, "Lily Ng", "22342569347", "Classmates"}
};

int main(){
    int currentlySelectingRelative = 0;

    std::println("       \033[1mCurrent Contact List\033[0m ({} items)\n", contactList.size());
    std::println("----------------------------------------------");
    for (const auto& [idx, ct] : contactList | std::views::enumerate){
        const auto& [id, name, phone, group] = ct;
        if (currentlySelectingRelative == idx){
            std::println("\033[32m({:04}) >\033[0m | \033[33m{:<30}\033[0m | \033[33m{:<11}\033[0m | \033[33m{:<20}\033[0m |",
                id, name, phone, group
            );
        }
        else{
            std::println("({:04}) · | {:<30} | {:<11} | {:<20} |", id, name, phone, group);
        }
    }
    std::println("----------------------------------------------\n");

    std::println("    Currently on Page (1 / 2)  < - >");
    std::println("    Search (\033[37mby\033[0m <\033[1mIndex\033[0m>) : \033[37m<all>\033[0m");
}
