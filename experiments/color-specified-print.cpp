#include <bits/stdc++.h>
using namespace std;

int main() {
    string s;
    getline(cin, s);

    stack<string> stk;
    string got;

    for (size_t i = 0; i < s.size(); i++) {
        if (s[i] == '<') {
            cout << got;
            got.clear();
        }
        else if (s[i] == '>') {
            bool isClosing = !got.empty() && got[0] == '/';

            if (isClosing) {
                if (!stk.empty()) {
                    stk.pop();
                }

                if (!stk.empty()) {
                    cout << format("\033[{}m", stk.top());
                } else {
                    cout << "\033[0m";
                }
            }
            else {
                if (!got.empty()) {
                    stk.push(got);
                    cout << format("\033[{}m", stk.top());
                }
            }

            got.clear();
        }
        else {
            got += s[i];
        }
    }

    cout << got << '\n';
}

//  stdin:
//  <34>This is a blue text. <31>This should become red now.</> now it is blue.</> reset.
//  stdout:
//  ...
