
#include <iostream>
using namespace std;

void ReadParents(int* P, int n)
{
    int u, v;

    for (int i = 0; i < n - 1; i++)
    {
        cin >> u >> v;
        P[v - 1] = u;
    }
}

void PrintArray(int* P, int n)
{
    for (int i = 0; i < n; i++)
    {
        cout << P[i] << " ";
    }
}

int main()
{
    int n;
    cin >> n;

    int* P = new int[n];

    for (int i = 0; i < n; i++)
    {
        P[i] = 0;
    }

    ReadParents(P, n);
    PrintArray(P, n);

    delete[] P;

    return 0;
}
