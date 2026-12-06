#pragma once
#include "geometry.h"

struct HalfEdge;
struct Face;

struct Vertex {
    Point p;
    HalfEdge* incident;
    Vertex(Point p = {});
};

struct HalfEdge {
    Vertex* origin;
    HalfEdge* twin;
    HalfEdge* next;
    HalfEdge* prev;
    Face* face;
    HalfEdge();
};

struct Face {
    HalfEdge* outer;
    bool isHole;
    Face();
};

struct DCEL {
    vector<Vertex*> vertices;
    vector<HalfEdge*> halfEdges;
    vector<Face*> faces;

    Vertex* addVertex(const Point&);
    HalfEdge* addHalfEdgePair(Vertex*, Vertex*);
    void build(const vector<Point>&, const vector<vector<Point>>&);
    bool isAngleInterior(const Point&, const Point&, const Point&, const Point&);
    void addDiagonal(Vertex*, Vertex*);
    vector<vector<Point>> extractFaces();
    ~DCEL();
};