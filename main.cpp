#include "geometry.h"
#include "dcel.h"
#include "sweep.h"
#include "triangulation.h"
#include "guards.h"

#ifdef _WIN32
#include <direct.h>
#else
#include <sys/stat.h>
#endif

int main(int argc, char* argv[]) {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int T;
    if (!(cin >> T)) return 0;

    string reportPath = (argc > 1) ? argv[1] : "output/output.txt";
    if (reportPath.find('/') == string::npos && reportPath.find('\\') == string::npos) {
        reportPath = "output/" + reportPath;
    }

#ifdef _WIN32

    _mkdir("output");
#else
    mkdir("output", 0777);
#endif

    ofstream out(reportPath);
    if (!out) {
        cerr << "Failed to open text output file: " << reportPath << "\n";
        return 1;
    }
    ofstream jf("output/data.json");
    if (!jf) {
        cerr << "Failed to open JSON output file: output/data.json\n";
        return 1;
    }

    out << fixed << setprecision(7);
    jf << fixed << setprecision(9) << "[\n";

    for (int tc = 0; tc < T; tc++) {
        int v0; cin >> v0;
        vector<Point> orig_pts;
        
        vector<Point> outer(v0);
        for (int i = 0; i < v0; i++) { 
            cin >> outer[i].x >> outer[i].y; 
            outer[i].orig_id = orig_pts.size();
            orig_pts.push_back(outer[i]);
        }
        if (signedArea(outer) < 0) reverse(outer.begin(), outer.end());

        int h; cin >> h;
        vector<vector<Point>> holes(h);
        for (int i = 0; i < h; i++) {
            int vi; cin >> vi; holes[i].resize(vi);
            for (int j = 0; j < vi; j++) { 
                cin >> holes[i][j].x >> holes[i][j].y; 
                holes[i][j].orig_id = orig_pts.size();
                orig_pts.push_back(holes[i][j]);
            }
            if (signedArea(holes[i]) > 0) reverse(holes[i].begin(), holes[i].end());
        }

        int n_total = orig_pts.size();

        // Topological Rotation  (This will guarantee safety from sweep-line collinearities)
        long double th = 0.0012345;
        long double C = cosl(th), S = sinl(th);
        auto rot = [&](Point p) { return Point{p.x*C - p.y*S, p.x*S + p.y*C, p.orig_id, -1}; };
        
        for (auto& p : outer) p = rot(p);
        for (auto& hole : holes) for (auto& p : hole) p = rot(p);

        // Run Unified SweepLine
        SweepLine sweep;
        sweep.outerBoundary = outer;
        sweep.holes = holes;
        sweep.run();

        // Build DCEL structure
        DCEL dcel;
        dcel.build(outer, holes);
        
        // Map Original IDs safely to DCEL Vertices
        map<int, Vertex*> vertMap;
        for (auto v : dcel.vertices) vertMap[v->p.orig_id] = v;

        // 4. Apply BRIDGES 
        for (auto& d : sweep.diagonals) {
            if (d.isBridge) {
                if (vertMap.count(d.u.orig_id) && vertMap.count(d.v.orig_id))
                    dcel.addDiagonal(vertMap[d.u.orig_id], vertMap[d.v.orig_id]);
            }
        }
        // Apply SPLITS second (partitions into monotone pieces)
        for (auto& d : sweep.diagonals) {
            if (!d.isBridge) {
                if (vertMap.count(d.u.orig_id) && vertMap.count(d.v.orig_id))
                    dcel.addDiagonal(vertMap[d.u.orig_id], vertMap[d.v.orig_id]);
            }
        }

        // Extract strictly monotonic sub-polygons
        auto monotonePieces = dcel.extractFaces();
        vector<Triangle> tris;
        for (auto& piece : monotonePieces) {
            auto ts = triMonotone(piece);
            tris.insert(tris.end(), ts.begin(), ts.end());
        }

        
        vector<Triangle> final_tris;
        for (auto& t : tris) {
            Point a = orig_pts[t.a.orig_id]; a.orig_id = t.a.orig_id; a.topo_id = t.a.orig_id;
            Point b = orig_pts[t.b.orig_id]; b.orig_id = t.b.orig_id; b.topo_id = t.b.orig_id;
            Point c = orig_pts[t.c.orig_id]; c.orig_id = t.c.orig_id; c.topo_id = t.c.orig_id;
            if (fabsl(cross2(a, b, c)) > EPS) final_tris.push_back({a, b, c});
        }

        // Compute guards

        GuardResult guards = computeGuards(final_tris, n_total, h, orig_pts,sweep.diagonals);

        sort(guards.locs.begin(), guards.locs.end(), [](const Point& a, const Point& b) {
            if (fabsl(a.x - b.x) > EPS) return a.x < b.x;
            return a.y < b.y;
        });
        guards.locs.erase(unique(guards.locs.begin(), guards.locs.end(), [](const Point& a, const Point& b) {
            return fabsl(a.x - b.x) < EPS && fabsl(a.y - b.y) < EPS;
        }), guards.locs.end());
        guards.count = guards.locs.size();

        for (auto& t : final_tris)
            out <<  (double)t.a.x << "," << (double)t.a.y << " "
                <<  (double)t.b.x << "," << (double)t.b.y << " "
                <<  (double)t.c.x << "," << (double)t.c.y << "\n";
        out << guards.count << "\n";
        // out << "Guard locations:\n";
        for (int k = 0; k < (int)guards.locs.size(); k++)
            out <<   (double)guards.locs[k].x << "," << (double)guards.locs[k].y << "\n";
        out << "\n";

        if (tc > 0) jf << ",\n";
        jf << "{\n  \"outer\":[";
        for (int i = 0; i < v0; i++) { Point p = orig_pts[i]; jf << "[" << (double)p.x << "," << (double)p.y << "]"; if(i+1<v0) jf << ","; }
        jf << "],\n  \"holes\":[";
        int pt_idx = v0;
        for (int i = 0; i < h; i++) {
            jf << "[";
            for (int j = 0; j < (int)holes[i].size(); j++) {
                Point p = orig_pts[pt_idx++]; jf << "[" << (double)p.x << "," << (double)p.y << "]";
                if(j+1 < (int)holes[i].size()) jf << ",";
            }
            jf << "]"; if(i+1 < h) jf << ",";
        }
        jf << "],\n  \"triangles\":[";
        for (int i = 0; i < (int)final_tris.size(); i++) {
            auto& t = final_tris[i];
            jf << "[[" << (double)t.a.x << "," << (double)t.a.y << "],[" << (double)t.b.x << "," << (double)t.b.y << "],[" << (double)t.c.x << "," << (double)t.c.y << "]]";
            if(i+1 < (int)final_tris.size()) jf << ",";
        }
        jf << "],\n  \"guard_bound\":" << guards.bound << ",\n  \"guards\":[";
        for (int i = 0; i < (int)guards.locs.size(); i++) {
            jf << "[" << (double)guards.locs[i].x << "," << (double)guards.locs[i].y << "]";
            if(i+1 < (int)guards.locs.size()) jf << ",";
        }
        jf << "]\n}\n";
    }
    jf << "]\n";
    return 0;
}
