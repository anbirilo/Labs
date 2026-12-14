#include <algorithm>
#include <fstream>
#include <functional>
#include <numeric>
#include <queue>
#include <vector>

using namespace std;

struct Edge {
    int to;
    int id;         
    long long period; 
};

int main() {
    ifstream in("input.txt");
    ofstream out("output.txt");

    int n, k;
    in >> n >> k;

    vector<vector<Edge>> g(n + 1);
    for (int i = 1; i <= k; ++i) {
        int u, v;
        long long a, b;
        in >> u >> a >> v >> b;
        long long period = 2 * lcm(a, b);
        g[u].push_back({v, i, period});
        g[v].push_back({u, i, period});
    }

    const long long INF = -1;
    vector<long long> dist(n + 1, INF);
    vector<int> parent(n + 1, 0), device(n + 1, 0);

    using State = pair<long long, int>; 
    priority_queue<State, vector<State>, greater<State>> q;
    dist[1] = 0;
    q.push({0, 1});

    while (!q.empty()) {
        auto [time, v] = q.top();
        q.pop();
        if (time != dist[v]) continue;

        for (const Edge& e : g[v]) {
            long long arrive = (time / e.period + 1) * e.period + 1;
            if (dist[e.to] == INF || arrive < dist[e.to]) {
                dist[e.to] = arrive;
                parent[e.to] = v;
                device[e.to] = e.id;
                q.push({arrive, e.to});
            }
        }
    }

    if (dist[n] == INF) {
        out << -1 << '\n';
        return 0;
    }

    vector<int> path;
    for (int v = n; v != 1; v = parent[v]) path.push_back(device[v]);
    reverse(path.begin(), path.end());

    out << dist[n] / 2;
    if (dist[n] % 2) out << ".5";
    out << '\n';
    for (size_t i = 0; i < path.size(); ++i) {
        if (i) out << ' ';
        out << path[i];
    }
    out << '\n';
}