#include <iostream>
#include <vector>

using namespace std;

int main() {
    ios_base::sync_with_stdio(false);
    cin.tie(NULL);

    int n;
    if (!(cin >> n)) return 0;

    vector<int> P(n + 1, 0);

    for (int i = 0; i < n - 1; ++i) {
        int u, v;
        cin >> u >> v;
        P[v] = u;
    }

    for (int i = 1; i <= n; ++i) {
        cout << P[i];
        if (i < n) {
            cout << " ";
        }
    }
    cout << "\n";

    return 0;
}