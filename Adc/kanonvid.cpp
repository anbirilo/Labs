#include <fstream>
#include <vector>

using namespace std;

int main() {
    ifstream in("input.txt");
    ofstream out("output.txt");

    int n;
    in >> n;

    vector<int> parent(n, 0);
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < n; ++j) {
            int x;
            in >> x;
            if (x == 1) parent[j] = i + 1; 
        }
    }

    for (int i = 0; i < n; ++i) {
        if (i) out << ' ';
        out << parent[i];
    }
    out << '\n';
}