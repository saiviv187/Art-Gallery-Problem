 
#pragma once
#include "geometry.h"
#include "sweep.h"

struct GuardResult {
    int bound, count;
    vector<Point> locs;
};

GuardResult computeGuards(const vector<Triangle>& tris, int n_total, int h,
                          const vector<Point>& orig_pts,
                          const vector<Diagonal>& diagonals);
