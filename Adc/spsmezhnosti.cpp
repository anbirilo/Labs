
#include <iostream>
#include <vector>
using namespace std;

void ReadEdges(vector<vector<int>>& graph, int m)
{
    int u, v;

    for (int i = 0; i < m; i++)
    {
        cin >> u >> v;

        graph[u - 1].push_back(v);
        graph[v - 1].push_back(u);
    }
}

void PrintGraph(vector<vector<int>>& graph, int n)
{
    for (int i = 0; i < n; i++)
    {
        cout << graph[i].size();

        for (int j = 0; j < graph[i].size(); j++)
        {
            cout << " " << graph[i][j];
        }

        cout << endl;
    }
}

int main()
{
    int n, m;
    cin >> n >> m;

    vector<vector<int>> graph(n);

    ReadEdges(graph, m);
    PrintGraph(graph, n);

    return 0;
}
