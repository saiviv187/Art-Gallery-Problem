#include "triangulation.h"


vector<Triangle> earClip(vector<Point> poly) {
    vector<Point> tmp;
    for (auto& p : poly) if (tmp.empty() || !(p == tmp.back())) tmp.push_back(p);
    if (!tmp.empty() && tmp.front() == tmp.back()) tmp.pop_back();
    poly = tmp;
    if (signedArea(poly) < 0) reverse(poly.begin(), poly.end());

    int n = poly.size();
    if (n < 3) return {};
    if (n == 3) {
        if (fabsl(cross2(poly[0], poly[1], poly[2])) > EPS) return {{poly[0], poly[1], poly[2]}};
        return {};
    }

    vector<int> prv(n), nxt(n);
    for (int i = 0; i < n; i++) { prv[i] = (i - 1 + n) % n; nxt[i] = (i + 1) % n; }

    vector<bool> active(n, true);
    int active_count = n;

    auto isEar = [&](int i) {
        if (!active[i]) return false;
        int p = prv[i], n_idx = nxt[i];
        if (cross2(poly[p], poly[i], poly[n_idx]) <= EPS) return false; 
        for (int j = nxt[n_idx]; j != p; j = nxt[j]) {
            if (pointInTriangle(poly[p], poly[i], poly[n_idx], poly[j])) {
                if (!(poly[j] == poly[p]) && !(poly[j] == poly[i]) && !(poly[j] == poly[n_idx])) return false;
            }
        }
        return true;
    };

    queue<int> ears;
    for (int i = 0; i < n; i++) if (isEar(i)) ears.push(i);

    vector<Triangle> tris;
    while (active_count > 3 && !ears.empty()) {
        int curr = ears.front(); ears.pop();
        if (!active[curr]) continue;
        if (isEar(curr)) {
            int p = prv[curr], n_idx = nxt[curr];
            tris.push_back({poly[p], poly[curr], poly[n_idx]});
            active[curr] = false;
            nxt[p] = n_idx; prv[n_idx] = p;
            active_count--;
            if (active[p]) ears.push(p);
            if (active[n_idx]) ears.push(n_idx);
        }
    }

    if (active_count == 3) {
        int p1 = -1, p2 = -1, p3 = -1;
        for (int i = 0; i < n; i++) {
            if (active[i]) {
                if (p1 == -1) p1 = i;
                else if (p2 == -1) p2 = i;
                else p3 = i;
            }
        }
        if (p1 != -1 && p2 != -1 && p3 != -1) {
            if (fabsl(cross2(poly[p1], poly[p2], poly[p3])) > EPS) tris.push_back({poly[p1], poly[p2], poly[p3]});
        }
    }
    return tris;
}

static pair<vector<Point>, vector<Point>> getMonotoneChains(const vector<Point>& poly) {
    int n = poly.size();

    int topIdx = 0, botIdx = 0;
    for (int i = 1; i < n; i++) {
        if (poly[i] < poly[topIdx]) topIdx = i;
        if (poly[botIdx] < poly[i]) botIdx = i;
    }

    vector<Point> left, right;

    int i = topIdx;
    while (i != botIdx) {
        left.push_back(poly[i]);
        i = (i + 1) % n;
    }
    left.push_back(poly[botIdx]);

    i = topIdx;
    while (i != botIdx) {
        right.push_back(poly[i]);
        i = (i - 1 + n) % n;
    }
    right.push_back(poly[botIdx]);

    return {left, right};
}

static bool isValidDiagonal(const Point& u, const Point& v, const Point& w, bool isLeftChain) {
    long double c = cross2(u, v, w);
    if (isLeftChain) return c < -EPS;
    return c > EPS;
}

vector<Triangle> triMonotone(const vector<Point>& inPoly) {
    vector<Point> poly = inPoly;
    vector<Triangle> result;
    int n = poly.size();

    if (n < 3) return result;
    if (n == 3) {
        if (fabsl(cross2(poly[0], poly[1], poly[2])) > EPS) {
            result.push_back({poly[0], poly[1], poly[2]});
        }
        return result;
    }

    if (signedArea(poly) < 0) reverse(poly.begin(), poly.end());

    auto chains = getMonotoneChains(poly);
    auto left = chains.first;
    auto right = chains.second;

    vector<pair<Point, int>> sorted;
    int li = 0, ri = 0;

    while (li < (int)left.size() && ri < (int)right.size()) {
        if (left[li] < right[ri]) {
            sorted.push_back({left[li++], 0});
        } else if (right[ri] < left[li]) {
            sorted.push_back({right[ri++], 1});
        } else {
            sorted.push_back({left[li++], 0});
            if (ri < (int)right.size()) {
                sorted.push_back({right[ri++], 1});
            }
        }
    }

    while (li < (int)left.size()) sorted.push_back({left[li++], 0});
    while (ri < (int)right.size()) sorted.push_back({right[ri++], 1});

    stack<pair<Point, int>> stk;
    stk.push(sorted[0]);
    stk.push(sorted[1]);

    for (int i = 2; i < (int)sorted.size() - 1; i++) {
        auto v = sorted[i];
        Point vp = v.first;
        int vChain = v.second;

        if (stk.top().second != vChain) {
            pair<Point, int> last = stk.top();
            while (stk.size() > 1) {
                auto u = stk.top(); stk.pop();
                auto w = stk.top();
                if (fabsl(cross2(vp, u.first, w.first)) > EPS) {
                    result.push_back({vp, u.first, w.first});
                }
            }
            stk.pop();
            stk.push(last);
            stk.push(v);
        } else {
            pair<Point, int> last = stk.top();
            stk.pop();

            while (!stk.empty()) {
                Point u = stk.top().first;
                if (isValidDiagonal(vp, last.first, u, vChain == 0)) {
                    if (fabsl(cross2(vp, last.first, u)) > EPS) {
                        result.push_back({vp, last.first, u});
                    }
                    last = stk.top();
                    stk.pop();
                } else {
                    break;
                }
            }

            stk.push(last);
            stk.push(v);
        }
    }

    Point vp = sorted.back().first;
    stk.pop();
    while (stk.size() > 1) {
        Point u = stk.top().first; stk.pop();
        Point w = stk.top().first;
        if (fabsl(cross2(vp, u, w)) > EPS) {
            result.push_back({vp, u, w});
        }
    }
    if ((int)result.size() != n - 2) {
    return earClip(poly);
}
    return result;
}
