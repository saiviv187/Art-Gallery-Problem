#pragma once
#include <bits/stdc++.h>
using namespace std;

extern const long double EPS;
extern long double global_sweepY;

struct Point {
    long double x, y;
    int orig_id, topo_id;

    Point(long double _x = 0, long double _y = 0, int _orig_id = -1, int _topo_id = -1);

    bool operator==(const Point& o) const;
    bool operator!=(const Point& o) const;
    bool operator<(const Point& o) const;
};

struct Triangle { Point a, b, c; };

long double cross2(const Point&, const Point&, const Point&);
long double signedArea(const vector<Point>&);
bool pointInTriangle(const Point&, const Point&, const Point&, const Point&);
bool sweepGT(const Point&, const Point&);
bool isAbove(const Point&, const Point&);
long double xAtY(const Point&, const Point&, long double);

enum VertexType { V_START, V_END, V_SPLIT, V_MERGE, V_REGULAR };
VertexType classifyVertex(const Point&, const Point&, const Point&, bool);