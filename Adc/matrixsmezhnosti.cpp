
#include <iostream>
using namespace std;

void CreateMatrix(int**& matrix, int n)
{
    matrix = new int*[n];

    for (int i = 0; i < n; i++)
    {
        matrix[i] = new int[n];

        for (int j = 0; j < n; j++)
        {
            matrix[i][j] = 0;
        }
    }
}

void ReadEdges(int** matrix, int m)
{
    int u, v;

    for (int i = 0; i < m; i++)
    {
        cin >> u >> v;

        matrix[u - 1][v - 1] = 1;
        matrix[v - 1][u - 1] = 1;
    }
}

void PrintMatrix(int** matrix, int n)
{
    for (int i = 0; i < n; i++)
    {
        for (int j = 0; j < n; j++)
        {
            cout << matrix[i][j] << " ";
        }

        cout << endl;
    }
}

void DeleteMatrix(int** matrix, int n)
{
    for (int i = 0; i < n; i++)
    {
        delete[] matrix[i];
    }

    delete[] matrix;
}

int main()
{
    int n, m;
    cin >> n >> m;

    int** matrix = nullptr;

    CreateMatrix(matrix, n);
    ReadEdges(matrix, m);
    PrintMatrix(matrix, n);
    DeleteMatrix(matrix, n);

    return 0;
}
