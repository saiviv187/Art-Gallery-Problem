#include "sweep.h"



SweepEdge::SweepEdge(Point p1, Point p2, Point h) {
    if (p1.y > p2.y || (p1.y == p2.y && p1.x < p2.x)) { a = p1; b = p2; } 
    else { a = p2; b = p1; }
    helper = h;
    helperIsMerge = false;
}

long double SweepEdge::xAt(long double y) const { return xAtY(a, b, y); }



bool EdgeCmp::operator()(const SweepEdge& e1, const SweepEdge& e2) const {
    if (e1.a == e2.a && e1.b == e2.b) return false;
    
    long double x1 = e1.xAt(global_sweepY);
    long double x2 = e2.xAt(global_sweepY);
    if (fabsl(x1 - x2) > EPS) return x1 < x2;
    
    long double m1 = (e1.b.x - e1.a.x) / (e1.a.y - e1.b.y + EPS);
    long double m2 = (e2.b.x - e2.a.x) / (e2.a.y - e2.b.y + EPS);

    if (fabsl(global_sweepY - e1.a.y) < EPS || fabsl(global_sweepY - e2.a.y) < EPS) {
        if (fabsl(m1 - m2) > EPS) return m1 < m2;
    } else {
        if (fabsl(m1 - m2) > EPS) return m1 > m2;
    }

    if (e1.a.x != e2.a.x) return e1.a.x < e2.a.x;
    if (e1.a.y != e2.a.y) return e1.a.y < e2.a.y;
    if (e1.b.x != e2.b.x) return e1.b.x < e2.b.x;
    return e1.b.y < e2.b.y;
}


void SweepLine::addDiagonal(const Point& u, const Point& v, bool isB) { 
    diagonals.push_back({u, v, isB}); 
}

void SweepLine::insertEdge(const Point& a, const Point& b, Point helper) { status.insert(SweepEdge(a, b, helper)); }
void SweepLine::removeEdge(const Point& a, const Point& b) { status.erase(SweepEdge(a, b, Point())); }

const SweepEdge* SweepLine::getEdge(const Point& a, const Point& b) {
    auto it = status.find(SweepEdge(a, b, Point()));
    return (it != status.end()) ? &(*it) : nullptr;
}

const SweepEdge* SweepLine::findLeftEdge(const Point& p) {
    SweepEdge dummy(Point(p.x, p.y + 1.0), Point(p.x, p.y - 1.0), Point());
    auto it = status.lower_bound(dummy);
    while (it != status.begin()) {
        --it;
        if (it->a != p && it->b != p) {
            if (it->xAt(global_sweepY) < p.x - EPS) return &(*it);
        }
    }
    return nullptr;
}

void SweepLine::handleStart(const SweepVertex& v) {
    long double savedY = sweepY; sweepY -= 1e-7;
    insertEdge(v.p, v.prev, v.p);
    insertEdge(v.p, v.next, v.p);
    sweepY = savedY;
}
 

void SweepLine::handleEnd(const SweepVertex& v) {
    const SweepEdge* ep = getEdge(v.p, v.prev);
    if (ep && ep->helperIsMerge) addDiagonal(v.p, ep->helper);
    const SweepEdge* en = getEdge(v.p, v.next);
    if (en && en->helperIsMerge) addDiagonal(v.p, en->helper);
    removeEdge(v.p, v.prev);
    removeEdge(v.p, v.next);
}
 


void SweepLine::handleSplit(const SweepVertex& v) {
    const SweepEdge* left = findLeftEdge(v.p);
    if (left) {
        addDiagonal(v.p, left->helper, v.isHole); // bridge if it is a holle!
        left->helper = v.p;
        left->helperIsMerge = false;
    }
    insertEdge(v.p, v.prev, v.p);
    insertEdge(v.p, v.next, v.p);
}
 

void SweepLine::handleMerge(const SweepVertex& v) {
    const SweepEdge* ep = getEdge(v.p, v.prev);
    if (ep && ep->helperIsMerge) addDiagonal(v.p, ep->helper);
    const SweepEdge* en = getEdge(v.p, v.next);
    if (en && en->helperIsMerge) addDiagonal(v.p, en->helper);
    removeEdge(v.p, v.prev);
    removeEdge(v.p, v.next);

    const SweepEdge* left = findLeftEdge(v.p);
    if (left && left->helperIsMerge) addDiagonal(v.p, left->helper);
    if (left) {
        left->helper = v.p;
        left->helperIsMerge = true;
    }
}

void SweepLine::handleRegular(const SweepVertex& v) {
    bool prevAbove = isAbove(v.prev, v.p);
    Point above = prevAbove ? v.prev : v.next;
    Point below = prevAbove ? v.next : v.prev;

    const SweepEdge* edgeAbove = getEdge(v.p, above);
    if (edgeAbove && edgeAbove->helperIsMerge) addDiagonal(v.p, edgeAbove->helper);
    removeEdge(v.p, above);

    const SweepEdge* left = findLeftEdge(v.p);
    bool leftBoundary = prevAbove;

    if (leftBoundary) {
        insertEdge(v.p, below, v.p);
    } else {
        insertEdge(v.p, below, v.p);
        if (left) {
            if (left->helperIsMerge) addDiagonal(v.p, left->helper);
            left->helper = v.p;
            left->helperIsMerge = false;
        }
    }
}

void SweepLine::run() {
    events.clear();
    int n = outerBoundary.size();
    for (int i = 0; i < n; i++) {
        events.push_back({outerBoundary[i], outerBoundary[(i - 1 + n) % n], outerBoundary[(i + 1) % n], 
                            classifyVertex(outerBoundary[(i - 1 + n) % n], outerBoundary[i], outerBoundary[(i + 1) % n], false), i, false});
    }
    int offset = n;
    for (auto& hole : holes) {
        int m = hole.size();
        for (int i = 0; i < m; i++) {
            events.push_back({hole[i], hole[(i - 1 + m) % m], hole[(i + 1) % m], 
                                classifyVertex(hole[(i - 1 + m) % m], hole[i], hole[(i + 1) % m], true), offset + i, true});
        }
        offset += m;
    }

    sort(events.begin(), events.end(), [](const SweepVertex& a, const SweepVertex& b){ return a.p < b.p; });

    for (auto& v : events) {
        sweepY = v.p.y; global_sweepY = sweepY;
        switch (v.type) {
            case V_START: handleStart(v); break;
            case V_END:   handleEnd(v);   break;
            case V_SPLIT: handleSplit(v); break;
            case V_MERGE: handleMerge(v); break;
            case V_REGULAR: handleRegular(v); break;
        }
    }
}
