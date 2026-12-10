
#include <bits/stdc++.h>
using namespace std;

vector<int> head_, to_, cap_, nxt_;

void addEdge(int u, int v, int c) {
    to_.push_back(v); cap_.push_back(c); nxt_.push_back(head_[u]); head_[u] = (int)to_.size() - 1;
    to_.push_back(u); cap_.push_back(0); nxt_.push_back(head_[v]); head_[v] = (int)to_.size() - 1;
}

int main() {
    freopen("input.txt", "r", stdin);
    freopen("output.txt", "w", stdout);

    int n, m, k;
    scanf("%d %d %d", &n, &m, &k);
    vector<int> x(k), y(k);
    for (int i = 0; i < k; i++) { scanf("%d", &x[i]); x[i]--; }
    for (int i = 0; i < k; i++) { scanf("%d", &y[i]); y[i]--; }
    vector<int> a(n * m);
    for (int i = 0; i < n * m; i++) scanf("%d", &a[i]);

    vector<char> isExit(n * m, 0);
    for (int j = 0; j < k; j++) isExit[(n - 1) * m + y[j]] = 1;

    int V = 2 * n * m + 2, S = 2 * n * m, T = S + 1;
    head_.assign(V, -1);

    int dr[4] = {-1, 1, 0, 0}, dc[4] = {0, 0, -1, 1};
    for (int r = 0; r < n; r++)
        for (int c = 0; c < m; c++) {
            int id = r * m + c;
            if (a[id] == 1) continue;
            if (isExit[id]) { addEdge(2 * id, T, k); continue; } 
            addEdge(2 * id, 2 * id + 1, 1);                      
            for (int d = 0; d < 4; d++) {
                int nr = r + dr[d], nc = c + dc[d];
                if (nr < 0 || nr >= n || nc < 0 || nc >= m) continue;
                int nid = nr * m + nc;
                if (a[nid] == 1) continue;
                addEdge(2 * id + 1, 2 * nid, 1);
            }
        }

    vector<int> sEdge(k, -1);
    for (int i = 0; i < k; i++) {
        int id = x[i];                       
        if (a[id] == 1) continue;
        sEdge[i] = (int)to_.size();
        addEdge(S, 2 * id, 1);
    }

    int flow = 0;
    vector<int> par(V);
    while (true) {
        fill(par.begin(), par.end(), -1);   
        queue<int> q; q.push(S); par[S] = -2;
        while (!q.empty() && par[T] == -1) {
            int u = q.front(); q.pop();
            for (int e = head_[u]; e != -1; e = nxt_[e])
                if (cap_[e] > 0 && par[to_[e]] == -1) { par[to_[e]] = e; q.push(to_[e]); }
        }
        if (par[T] == -1) break;
        for (int v = T; v != S; v = to_[par[v] ^ 1]) { cap_[par[v]]--; cap_[par[v] ^ 1]++; }
        flow++;
    }

    vector<int> mark(n * m, 0);
    for (int i = 0; i < k; i++) {
        if (sEdge[i] == -1 || cap_[sEdge[i]] != 0) continue;
        int id = x[i];
        while (true) {
            mark[id] = i + 2;              
            if (isExit[id]) break;
            int nid = -1;
            for (int e = head_[2 * id + 1]; e != -1; e = nxt_[e])
                if ((e % 2 == 0) && cap_[e] == 0) { nid = to_[e] / 2; break; }
            if (nid == -1) break;
            id = nid;
        }
    }

    printf("%d\n", flow);
    for (int r = 0; r < n; r++) {
        for (int c = 0; c < m; c++) {
            int id = r * m + c;
            printf("%d ", a[id] == 1 ? 1 : mark[id]);
        }
        printf("\n");
    }
    return 0;
}