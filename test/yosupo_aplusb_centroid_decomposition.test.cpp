#define STANDALONE

#include <cassert>
#include <vector>
using namespace std;

#include "../tree/centroid/centroid_decomposition.cpp"

int main() {
    CentroidDecomposition empty(0);
    int root = empty.get(0);
    assert(root == -1 && empty.out.empty());

    CentroidDecomposition singleton(1);
    root = singleton.get(0);
    assert(root == 0 && singleton.out[root].empty());
}
