#include <bits/stdc++.h>
using namespace std;

int n, counter_ = 0;
vector<vector<int>> a;
vector<int> label_;

void dfs(int v) {
    label_[v] = ++counter_;
    for (int u = 0; u < n; u++) {
        if (a[v][u] && !label_[u])
            dfs(u);
    }
}

int main() {
    ifstream fin("input.txt");
    ofstream fout("output.txt");

    fin >> n;
    a.assign(n, vector<int>(n));
    label_.assign(n, 0);
    for (int i = 0; i < n; i++)
        for (int j = 0; j < n; j++)
            fin >> a[i][j];

    for (int s = 0; s < n; s++)
        if (!label_[s]) dfs(s);

    for (int i = 0; i < n; i++)
        fout << label_[i] << (i + 1 < n ? ' ' : '\n');
}