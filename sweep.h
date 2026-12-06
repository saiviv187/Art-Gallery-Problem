#pragma once
#include "geometry.h"

struct SweepEdge {
    Point a, b;
    mutable Point helper;
    mutable bool helperIsMerge;

    SweepEdge(Point p1={}, Point p2={}, Point h={});
    long double xAt(long double y) const;
};

struct EdgeCmp {
    bool operator()(const SweepEdge&, const SweepEdge&) const;
};

struct SweepVertex {
    Point p, prev, next;
    VertexType type;
    int idx;
    bool isHole;
};

struct Diagonal {
    Point u, v;
    bool isBridge = false;
};

class SweepLine {
public:
    vector<Point> outerBoundary;
    vector<vector<Point>> holes;
    vector<Diagonal> diagonals;

    long double sweepY;
    set<SweepEdge, EdgeCmp> status;
    vector<SweepVertex> events;

    void addDiagonal(const Point&, const Point&, bool isB=false);
    void insertEdge(const Point&, const Point&, Point);
    void removeEdge(const Point&, const Point&);
    const SweepEdge* getEdge(const Point&, const Point&);
    const SweepEdge* findLeftEdge(const Point&);

    void handleStart(const SweepVertex&);
    void handleEnd(const SweepVertex&);
    void handleSplit(const SweepVertex&);
    void handleMerge(const SweepVertex&);
    void handleRegular(const SweepVertex&);

    void run();
};