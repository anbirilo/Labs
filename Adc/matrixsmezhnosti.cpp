
#include <iostream>
using namespace std;

void CreateGraph(int**& graph, int n)
{
    graph = new int*[n];

    for (int i = 0; i < n; i++)
    {
        graph[i] = nullptr;
    }
}

void ReadEdges(int** graph, int* count, int m)
{
    int u, v;

    for (int i = 0; i < m; i++)
    {
        cin >> u >> v;

        count[u - 1]++;
        count[v - 1]++;
        
        int* temp1 = new int[count[u - 1]];
        int* temp2 = new int[count[v - 1]];

        for (int j = 0; j < count[u - 1] - 1; j++)
        {
            temp1[j] = graph[u - 1][j];
        }

        for (int j = 0; j < count[v - 1] - 1; j++)
        {
            temp2[j] = graph[v - 1][j];
        }

        temp1[count[u - 1] - 1] = v;
        temp2[count[v - 1] - 1] = u;

        delete[] graph[u - 1];
        delete[] graph[v - 1];

        graph[u - 1] = temp1;
        graph[v - 1] = temp2;
    }
}

void PrintGraph(int** graph, int* count, int n)
{
    for (int i = 0; i < n; i++)
    {
        for (int j = 0; j < count[i]; j++)
        {
            cout << graph[i][j] << " ";
        }

        cout << endl;
    }
}

void DeleteGraph(int** graph, int n)
{
    for (int i = 0; i < n; i++)
    {
        delete[] graph[i];
    }

    delete[] graph;
}

int main()
{
    int n, m;
    cin >> n >> m;

    int** graph = nullptr;
    int* count = new int[n]();

    CreateGraph(graph, n);
    ReadEdges(graph, count, m);
    PrintGraph(graph, count, n);

    DeleteGraph(graph, n);
    delete[] count;

    return 0;
}
