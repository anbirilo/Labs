#include <bits/stdc++.h>
using namespace std;

int main() {
    ifstream fin("input.txt");
    ofstream fout("output.txt");

    int n;
    fin >> n;
    vector<vector<int>> a(n, vector<int>(n));
    for (int i = 0; i < n; i++)
        for (int j = 0; j < n; j++)
            fin >> a[i][j];

    vector<int> label(n, 0);  
    int counter = 0;

    for (int start = 0; start < n; start++) {
        if (label[start]) continue;
        queue<int> q;
        label[start] = ++counter;
        q.push(start);
        while (!q.empty()) {
            int v = q.front();
            q.pop();
            for (int u = 0; u < n; u++) {
                if (a[v][u] && !label[u]) {
                    label[u] = ++counter;
                    q.push(u);
                }
            }
        }
    }

    for (int i = 0; i < n; i++)
        fout << label[i] << (i + 1 < n ? ' ' : '\n');
}