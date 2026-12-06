#include "dcel.h"


Vertex::Vertex(Point p) : p(p), incident(nullptr) {}

HalfEdge::HalfEdge() : origin(nullptr), twin(nullptr), next(nullptr), prev(nullptr), face(nullptr) {}

Face::Face() : outer(nullptr), isHole(false) {}

Vertex* DCEL::addVertex(const Point& p) {
    Vertex* v = new Vertex(p);
    vertices.push_back(v);
    return v;
}

HalfEdge* DCEL::addHalfEdgePair(Vertex* u, Vertex* v) {
    HalfEdge* he1 = new HalfEdge(); 
    HalfEdge* he2 = new HalfEdge(); 
    he1->origin = u; he2->origin = v;
    he1->twin = he2; he2->twin = he1;
    if (!u->incident) u->incident = he1;
    if (!v->incident) v->incident = he2;
    halfEdges.push_back(he1);
    halfEdges.push_back(he2);
    return he1;
}

void DCEL::build(const vector<Point>& outer, const vector<vector<Point>>& holes) {
    auto buildRing = [&](const vector<Point>& pts, Face* f) -> vector<HalfEdge*> {
        int n = pts.size();
        vector<Vertex*> verts(n);
        vector<HalfEdge*> edges(n);
        for (int i = 0; i < n; i++) verts[i] = addVertex(pts[i]);
        for (int i = 0; i < n; i++) {
            int j = (i + 1) % n;
            edges[i] = addHalfEdgePair(verts[i], verts[j]);
            edges[i]->face = f;
        }
        for (int i = 0; i < n; i++) {
            edges[i]->next = edges[(i + 1) % n];
            edges[i]->prev = edges[(i - 1 + n) % n];
        }
        for (int i = 0; i < n; i++) {
            edges[i]->twin->next = edges[(i - 1 + n) % n]->twin;
            edges[i]->twin->prev = edges[(i + 1) % n]->twin;
        }
        return edges;
    };

    Face* outerFace = new Face();
    outerFace->isHole = false;
    auto outerEdges = buildRing(outer, outerFace);
    outerFace->outer = outerEdges[0];
    faces.push_back(outerFace);

    Face* unbounded = new Face();
    unbounded->isHole = true;
    unbounded->outer = nullptr;
    faces.push_back(unbounded);

    for (auto he : outerEdges) he->twin->face = unbounded;

    for (auto& hole : holes) {
        Face* holeFace = new Face();
        holeFace->isHole = true;
        auto holeEdges = buildRing(hole, outerFace);
        holeFace->outer = holeEdges[0]->twin; 
        faces.push_back(holeFace);
        for (auto he : holeEdges) he->twin->face = holeFace;
    }
}

bool DCEL::isAngleInterior(const Point& a, const Point& b, const Point& c, const Point& d) {
    long double cp = cross2(a, b, c);
    long double cp1 = cross2(a, b, d);
    long double cp2 = cross2(b, c, d);
    if (cp > EPS) return (cp1 > EPS) && (cp2 > EPS);
    else if (cp < -EPS) return (cp1 > EPS) || (cp2 > EPS);
    else return cp1 > EPS;
}

void DCEL::addDiagonal(Vertex* u, Vertex* v) {
    HalfEdge* hu = nullptr;
    HalfEdge* curU = u->incident;
    do {
        if (curU->face && !curU->face->isHole) {
            if (isAngleInterior(curU->prev->origin->p, u->p, curU->twin->origin->p, v->p)) { hu = curU; break; }
        }
        curU = curU->twin->next;
    } while (curU != u->incident);

    HalfEdge* hv = nullptr;
    HalfEdge* curV = v->incident;
    do {
        if (curV->face && !curV->face->isHole) {
            if (isAngleInterior(curV->prev->origin->p, v->p, curV->twin->origin->p, u->p)) { hv = curV; break; }
        }
        curV = curV->twin->next;
    } while (curV != v->incident);

    if (!hu) {
        curU = u->incident;
        do { if (curU->face && !curU->face->isHole) { hu = curU; break; } curU = curU->twin->next; } while (curU != u->incident);
    }
    if (!hv) {
        curV = v->incident;
        do { if (curV->face && !curV->face->isHole) { hv = curV; break; } curV = curV->twin->next; } while (curV != v->incident);
    }

    if (!hu || !hv) return; 

    if (hu->face != hv->face) {
        if (!hu->face->isHole && !hu->face->outer) {
            HalfEdge* e = hu; do { e->face = hv->face; e = e->next; } while (e != hu);
        } else if (!hv->face->isHole && !hv->face->outer) {
            HalfEdge* e = hv; do { e->face = hu->face; e = e->next; } while (e != hv);
        } else return; 
    }

    bool sameComponent = false;
    HalfEdge* tmp = hu;
    do { if (tmp == hv) { sameComponent = true; break; } tmp = tmp->next; } while (tmp != hu);

    HalfEdge* d1 = new HalfEdge(); 
    HalfEdge* d2 = new HalfEdge(); 
    d1->twin = d2; d2->twin = d1;
    d1->origin = u; d2->origin = v;

    if (sameComponent) {
        Face* oldFace = hu->face;
        Face* f1 = new Face(); f1->isHole = false;
        Face* f2 = new Face(); f2->isHole = false;

        d1->next = hv;       d1->prev = hu->prev;
        d2->next = hu;       d2->prev = hv->prev;
        hu->prev->next = d1; hv->prev->next = d2;
        hu->prev = d2;       hv->prev = d1;

        d1->face = f1; d2->face = f2;
        f1->outer = d1; f2->outer = d2;

        HalfEdge* e = d1; do { e->face = f1; e = e->next; } while (e != d1);
        e = d2; do { e->face = f2; e = e->next; } while (e != d2);

        faces.push_back(f1); faces.push_back(f2);
        oldFace->outer = nullptr;
    } else {
        d1->next = hv;       d1->prev = hu->prev;
        d2->next = hu;       d2->prev = hv->prev;
        hu->prev->next = d1; hv->prev->next = d2;
        hu->prev = d2;       hv->prev = d1;

        Face* merged = hu->face;
        d1->face = merged; d2->face = merged;
        HalfEdge* e = d1; do { e->face = merged; e = e->next; } while (e != d1);
        merged->outer = d1;
    }

    halfEdges.push_back(d1); halfEdges.push_back(d2);
}

vector<vector<Point>> DCEL::extractFaces() {
    vector<vector<Point>> result;
    for (auto f : faces) {
        if (f->isHole || !f->outer) continue;
        vector<Point> poly;
        HalfEdge* start = f->outer;
        HalfEdge* cur = start;
        do {
            poly.push_back(cur->origin->p);
            cur = cur->next;
        } while (cur != start);
        if (poly.size() >= 3) result.push_back(poly);
    }
    return result;
}

DCEL::~DCEL() {
    for (auto v : vertices) delete v;
    for (auto e : halfEdges) delete e;
    for (auto f : faces) delete f;
}


