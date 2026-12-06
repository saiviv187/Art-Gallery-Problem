#include "geometry.h"

const long double EPS = 1e-9;
long double global_sweepY = 0;
 


Point::Point(long double _x, long double _y, int _orig_id, int _topo_id)
    : x(_x), y(_y), orig_id(_orig_id), topo_id(_topo_id) {}

bool Point::operator==(const Point& o) const { return fabsl(x - o.x) < EPS && fabsl(y - o.y) < EPS; }
bool Point::operator!=(const Point& o) const {  return !(*this == o); }
bool Point::operator<(const Point& o) const { if (fabsl(y - o.y) > EPS) return y > o.y;
        return x < o.x;}

long double cross2(const Point& O, const Point& A, const Point& B) {
    return (A.x - O.x) * (B.y - O.y) - (A.y - O.y) * (B.x - O.x);
}

long double signedArea(const vector<Point>& P) {
    long double a = 0;
    int n = P.size();
    for (int i = 0; i < n; i++) {
        int j = (i + 1) % n;
        a += P[i].x * P[j].y - P[j].x * P[i].y;
    }
    return a / 2.0;
}

bool pointInTriangle(const Point& a, const Point& b, const Point& c, const Point& p) {
    long double d1 = cross2(a, b, p), d2 = cross2(b, c, p), d3 = cross2(c, a, p);
    return (d1 >= -EPS && d2 >= -EPS && d3 >= -EPS);
}

bool sweepGT(const Point& a, const Point& b) {
    if (fabsl(a.y - b.y) > EPS) return a.y > b.y;
    return a.x < b.x;
}

bool isAbove(const Point& a, const Point& b) { return a < b; }

long double xAtY(const Point& a, const Point& b, long double y) {
    if (fabsl(a.y - b.y) < EPS) return min(a.x, b.x);
    return a.x + (b.x - a.x) * (y - a.y) / (b.y - a.y);
}



VertexType classifyVertex(const Point& prev, const Point& curr, const Point& next, bool isHole) {
    bool prevAbove = isAbove(prev, curr);
    bool nextAbove = isAbove(next, curr);
    long double c = cross2(prev, curr, next);

    if (!prevAbove && !nextAbove) return (c > EPS) ? V_START : V_SPLIT;
    if (prevAbove && nextAbove)   return (c > EPS) ? V_END : V_MERGE;
    return V_REGULAR;  
}