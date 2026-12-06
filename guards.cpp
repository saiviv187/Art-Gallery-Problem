 

#include "guards.h"

struct DSU {
    vector<int> p, r;

    DSU(int n) : p(n), r(n, 0) {
        iota(p.begin(), p.end(), 0);
    }

    int find(int x) {
        return (p[x] == x) ? x : (p[x] = find(p[x]));
    }

    void unite(int a, int b) {
        a = find(a);
        b = find(b);
        if (a == b) return;
        if (r[a] < r[b]) swap(a, b);
        p[b] = a;
        if (r[a] == r[b]) r[a]++;
    }
};

GuardResult computeGuards(const vector<Triangle>& tris, int n_total, int h,
                          const vector<Point>& orig_pts,
                          const vector<Diagonal>& diagonals) {
    GuardResult res;
    res.bound = (n_total + 2 * h) / 3;
    res.count = 0;
    if (tris.empty()) return res;

    set<pair<int, int>> bridgeEdges;
    for (const auto& d : diagonals) {
        if (!d.isBridge) continue;
        bridgeEdges.insert({min(d.u.orig_id, d.v.orig_id), max(d.u.orig_id, d.v.orig_id)});
    }

    int T = (int)tris.size();
    DSU dsu(3 * T);
    auto cornerId = [&](int tri, int k) { return 3 * tri + k; };

    map<pair<int, int>, vector<pair<int, int>>> edgeOcc;
    for (int i = 0; i < T; i++) {
        int ids[3] = {tris[i].a.orig_id, tris[i].b.orig_id, tris[i].c.orig_id};
        for (int j = 0; j < 3; j++) {
            int u = ids[j], v = ids[(j + 1) % 3];
            edgeOcc[{min(u, v), max(u, v)}].push_back({i, j});
        }
    }

    for (const auto& it : edgeOcc) {
        if ((int)it.second.size() != 2) continue;
        if (bridgeEdges.count(it.first)) continue;

        int t1 = it.second[0].first;
        int t2 = it.second[1].first;
        int ids1[3] = {tris[t1].a.orig_id, tris[t1].b.orig_id, tris[t1].c.orig_id};
        int ids2[3] = {tris[t2].a.orig_id, tris[t2].b.orig_id, tris[t2].c.orig_id};

        for (int a = 0; a < 3; a++) {
            for (int b = 0; b < 3; b++) {
                if (ids1[a] == ids2[b] &&
                    (ids1[a] == it.first.first || ids1[a] == it.first.second)) {
                    dsu.unite(cornerId(t1, a), cornerId(t2, b));
                }
            }
        }
    }

    map<int, int> rootToTopo;
    vector<int> topoToOrig;
    vector<array<int, 3>> topoIds(T);
    int nextTopo = 0;

    for (int i = 0; i < T; i++) {
        int ids[3] = {tris[i].a.orig_id, tris[i].b.orig_id, tris[i].c.orig_id};
        for (int k = 0; k < 3; k++) {
            int root = dsu.find(cornerId(i, k));
            if (!rootToTopo.count(root)) {
                rootToTopo[root] = nextTopo++;
                topoToOrig.push_back(ids[k]);
            }
            topoIds[i][k] = rootToTopo[root];
        }
    }

    map<pair<int, int>, vector<int>> edge2tri;
    for (int i = 0; i < T; i++) {
        for (int j = 0; j < 3; j++) {
            int u = topoIds[i][j], v = topoIds[i][(j + 1) % 3];
            edge2tri[{min(u, v), max(u, v)}].push_back(i);
        }
    }

    vector<int> col(nextTopo, -1), t_map(nextTopo, -1);
    for (int i = 0; i < nextTopo; i++) t_map[i] = topoToOrig[i];

    vector<bool> tri_vis(T, false);
    queue<int> Q;

    for (int start_tri = 0; start_tri < T; start_tri++) {
        if (tri_vis[start_tri]) continue;

        tri_vis[start_tri] = true;
        Q.push(start_tri);

        bool used[3] = {false, false, false};
        for (int k = 0; k < 3; k++) {
            int id = topoIds[start_tri][k];
            if (col[id] != -1) {
                if (used[col[id]]) throw runtime_error("invalid seed coloring");
                used[col[id]] = true;
            }
        }
        for (int k = 0; k < 3; k++) {
            int id = topoIds[start_tri][k];
            if (col[id] == -1) {
                for (int c = 0; c < 3; c++) {
                    if (!used[c]) {
                        col[id] = c;
                        used[c] = true;
                        break;
                    }
                }
            }
        }

        while (!Q.empty()) {
            int t_idx = Q.front();
            Q.pop();

            int ids[3] = {topoIds[t_idx][0], topoIds[t_idx][1], topoIds[t_idx][2]};
            for (int j = 0; j < 3; j++) {
                int u = ids[j], v = ids[(j + 1) % 3];
                auto key = make_pair(min(u, v), max(u, v));

                for (int nbr_tri : edge2tri[key]) {
                    if (nbr_tri == t_idx) continue;

                    int nbr[3] = {topoIds[nbr_tri][0], topoIds[nbr_tri][1], topoIds[nbr_tri][2]};
                    int w = -1;
                    for (int k = 0; k < 3; k++) {
                        if (nbr[k] != u && nbr[k] != v) w = nbr[k];
                    }

                    int expected = 3 - col[u] - col[v];
                    if (col[w] == -1) col[w] = expected;
                    else if (col[w] != expected)
                        throw runtime_error("inconsistent 3-coloring across dual cycle");

                    if (!tri_vis[nbr_tri]) {
                        tri_vis[nbr_tri] = true;
                        Q.push(nbr_tri);
                    }
                }
            }
        }
    }

    for (int i = 0; i < T; i++) {
        int a = topoIds[i][0], b = topoIds[i][1], c = topoIds[i][2];
        if (col[a] == col[b] || col[b] == col[c] || col[c] == col[a]) {
            throw runtime_error("triangle is not properly 3-colored");
        }
    }

    vector<int> cnt(3, 0);
    for (int c : col) if (c != -1) cnt[c]++;

    int mc = 0;
    if (cnt[1] < cnt[mc]) mc = 1;
    if (cnt[2] < cnt[mc]) mc = 2;

    for (int i = 0; i < nextTopo; i++) {
        if (col[i] == mc) res.locs.push_back(orig_pts[t_map[i]]);
    }

    res.count = (int)res.locs.size();
    return res;
}
