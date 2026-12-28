/******************************************************************************
**  libDXFrw - Annotation Entity Tests (Leader, Hatch)                       **
**                                                                           **
**  Copyright (C) 2025 libdxfrw contributors                                **
**                                                                           **
**  This library is free software, licensed under the terms of the GNU       **
**  General Public License as published by the Free Software Foundation,     **
**  either version 2 of the License, or (at your option) any later version.  **
**  You should have received a copy of the GNU General Public License        **
**  along with this program.  If not, see <http://www.gnu.org/licenses/>.    **
******************************************************************************/

#include "libdxfrw.h"
#include "test_interface.h"
#include <iostream>
#include <cstdio>
#include <fstream>
#include <cmath>

bool testBasicLeader() {
    std::cout << "\n=== Test: Basic Leader ===" << std::endl;

    const char* filename = "test_basic_leader.dxf";

    // Write leader
    {
        dxfRW dxf(filename);
        class LeaderWriter : public TestInterface {
        public:
            virtual void writeEntities() {
                DRW_Leader leader;
                leader.arrow = 1;  // Enable arrowhead
                leader.leadertype = 0;  // Straight line segments
                leader.flag = 3;

                // Add vertices (leader path)
                leader.vertexlist.push_back(new DRW_Coord(0.0, 0.0, 0.0));
                leader.vertexlist.push_back(new DRW_Coord(30.0, 30.0, 0.0));
                leader.vertexlist.push_back(new DRW_Coord(60.0, 30.0, 0.0));

                dxfWriter->writeLeader(&leader);

                // Clean up vertices
                for (size_t i = 0; i < leader.vertexlist.size(); i++) {
                    delete leader.vertexlist[i];
                }
                leader.vertexlist.clear();
            }
            dxfRW* dxfWriter;
        };

        LeaderWriter writer;
        writer.dxfWriter = &dxf;
        if (!dxf.write(&writer, DRW::AC1015, false)) {
            std::cout << "✗ Failed to write leader" << std::endl;
            return false;
        }
    }

    // Read and verify
    {
        dxfRW dxf(filename);
        TestInterface reader;
        if (!dxf.read(&reader, false)) {
            std::cout << "✗ Failed to read leader" << std::endl;
            std::remove(filename);
            return false;
        }

        if (reader.leaderCount != 1) {
            std::cout << "✗ Expected 1 leader, got " << reader.leaderCount << std::endl;
            std::remove(filename);
            return false;
        }

        std::cout << "✓ Basic leader test passed" << std::endl;
    }

    std::remove(filename);
    return true;
}

bool testSplineLeader() {
    std::cout << "\n=== Test: Spline Leader ===" << std::endl;

    const char* filename = "test_spline_leader.dxf";

    // Write spline leader
    {
        dxfRW dxf(filename);
        class LeaderWriter : public TestInterface {
        public:
            virtual void writeEntities() {
                DRW_Leader leader;
                leader.arrow = 1;
                leader.leadertype = 1;  // Spline path
                leader.flag = 3;

                // Add vertices for spline path
                leader.vertexlist.push_back(new DRW_Coord(0.0, 0.0, 0.0));
                leader.vertexlist.push_back(new DRW_Coord(20.0, 40.0, 0.0));
                leader.vertexlist.push_back(new DRW_Coord(50.0, 50.0, 0.0));
                leader.vertexlist.push_back(new DRW_Coord(80.0, 40.0, 0.0));

                dxfWriter->writeLeader(&leader);

                for (size_t i = 0; i < leader.vertexlist.size(); i++) {
                    delete leader.vertexlist[i];
                }
                leader.vertexlist.clear();
            }
            dxfRW* dxfWriter;
        };

        LeaderWriter writer;
        writer.dxfWriter = &dxf;
        if (!dxf.write(&writer, DRW::AC1015, false)) {
            std::cout << "✗ Failed to write spline leader" << std::endl;
            return false;
        }
    }

    // Read and verify
    {
        dxfRW dxf(filename);
        TestInterface reader;
        if (!dxf.read(&reader, false)) {
            std::cout << "✗ Failed to read spline leader" << std::endl;
            std::remove(filename);
            return false;
        }

        if (reader.leaderCount != 1) {
            std::cout << "✗ Expected 1 leader, got " << reader.leaderCount << std::endl;
            std::remove(filename);
            return false;
        }

        std::cout << "✓ Spline leader test passed" << std::endl;
    }

    std::remove(filename);
    return true;
}

bool testSolidHatch() {
    std::cout << "\n=== Test: Solid Hatch ===" << std::endl;

    const char* filename = "test_solid_hatch.dxf";

    // Write solid hatch
    {
        dxfRW dxf(filename);
        class HatchWriter : public TestInterface {
        public:
            virtual void writeEntities() {
                DRW_Hatch hatch;
                hatch.name = "SOLID";
                hatch.solid = 1;  // Solid fill
                hatch.associative = 0;
                hatch.hstyle = 0;
                hatch.hpattern = 1;
                hatch.loopsnum = 1;

                // Create boundary loop (rectangle)
                DRW_HatchLoop* loop = new DRW_HatchLoop(0);

                // Add lines for rectangular boundary
                DRW_Line* line1 = new DRW_Line();
                line1->basePoint = DRW_Coord(0.0, 0.0, 0.0);
                line1->secPoint = DRW_Coord(100.0, 0.0, 0.0);
                loop->objlist.push_back(line1);

                DRW_Line* line2 = new DRW_Line();
                line2->basePoint = DRW_Coord(100.0, 0.0, 0.0);
                line2->secPoint = DRW_Coord(100.0, 50.0, 0.0);
                loop->objlist.push_back(line2);

                DRW_Line* line3 = new DRW_Line();
                line3->basePoint = DRW_Coord(100.0, 50.0, 0.0);
                line3->secPoint = DRW_Coord(0.0, 50.0, 0.0);
                loop->objlist.push_back(line3);

                DRW_Line* line4 = new DRW_Line();
                line4->basePoint = DRW_Coord(0.0, 50.0, 0.0);
                line4->secPoint = DRW_Coord(0.0, 0.0, 0.0);
                loop->objlist.push_back(line4);

                loop->update();
                hatch.appendLoop(loop);

                dxfWriter->writeHatch(&hatch);
            }
            dxfRW* dxfWriter;
        };

        HatchWriter writer;
        writer.dxfWriter = &dxf;
        if (!dxf.write(&writer, DRW::AC1015, false)) {
            std::cout << "✗ Failed to write solid hatch" << std::endl;
            return false;
        }
    }

    // Read and verify
    {
        dxfRW dxf(filename);
        TestInterface reader;
        if (!dxf.read(&reader, false)) {
            std::cout << "✗ Failed to read solid hatch" << std::endl;
            std::remove(filename);
            return false;
        }

        if (reader.hatchCount != 1) {
            std::cout << "✗ Expected 1 hatch, got " << reader.hatchCount << std::endl;
            std::remove(filename);
            return false;
        }

        std::cout << "✓ Solid hatch test passed" << std::endl;
    }

    std::remove(filename);
    return true;
}

bool testPatternHatch() {
    std::cout << "\n=== Test: Pattern Hatch ===" << std::endl;

    const char* filename = "test_pattern_hatch.dxf";

    // Write pattern hatch
    {
        dxfRW dxf(filename);
        class HatchWriter : public TestInterface {
        public:
            virtual void writeEntities() {
                DRW_Hatch hatch;
                hatch.name = "ANSI31";  // Standard hatch pattern
                hatch.solid = 0;  // Pattern fill
                hatch.associative = 0;
                hatch.hstyle = 0;
                hatch.hpattern = 0;  // User-defined
                hatch.loopsnum = 1;
                hatch.angle = M_PI / 4.0;  // 45 degrees
                hatch.scale = 1.0;

                // Create boundary loop (triangle)
                DRW_HatchLoop* loop = new DRW_HatchLoop(0);

                DRW_Line* line1 = new DRW_Line();
                line1->basePoint = DRW_Coord(0.0, 0.0, 0.0);
                line1->secPoint = DRW_Coord(100.0, 0.0, 0.0);
                loop->objlist.push_back(line1);

                DRW_Line* line2 = new DRW_Line();
                line2->basePoint = DRW_Coord(100.0, 0.0, 0.0);
                line2->secPoint = DRW_Coord(50.0, 86.6, 0.0);
                loop->objlist.push_back(line2);

                DRW_Line* line3 = new DRW_Line();
                line3->basePoint = DRW_Coord(50.0, 86.6, 0.0);
                line3->secPoint = DRW_Coord(0.0, 0.0, 0.0);
                loop->objlist.push_back(line3);

                loop->update();
                hatch.appendLoop(loop);

                dxfWriter->writeHatch(&hatch);
            }
            dxfRW* dxfWriter;
        };

        HatchWriter writer;
        writer.dxfWriter = &dxf;
        if (!dxf.write(&writer, DRW::AC1015, false)) {
            std::cout << "✗ Failed to write pattern hatch" << std::endl;
            return false;
        }
    }

    // Read and verify
    {
        dxfRW dxf(filename);
        TestInterface reader;
        if (!dxf.read(&reader, false)) {
            std::cout << "✗ Failed to read pattern hatch" << std::endl;
            std::remove(filename);
            return false;
        }

        if (reader.hatchCount != 1) {
            std::cout << "✗ Expected 1 hatch, got " << reader.hatchCount << std::endl;
            std::remove(filename);
            return false;
        }

        std::cout << "✓ Pattern hatch test passed" << std::endl;
    }

    std::remove(filename);
    return true;
}

bool testHatchWithArcBoundary() {
    std::cout << "\n=== Test: Hatch with Arc Boundary ===" << std::endl;

    const char* filename = "test_hatch_arc.dxf";

    // Write hatch with arc boundary
    {
        dxfRW dxf(filename);
        class HatchWriter : public TestInterface {
        public:
            virtual void writeEntities() {
                DRW_Hatch hatch;
                hatch.name = "SOLID";
                hatch.solid = 1;
                hatch.associative = 0;
                hatch.hstyle = 0;
                hatch.hpattern = 1;
                hatch.loopsnum = 1;

                // Create boundary with arc (semicircle + line)
                DRW_HatchLoop* loop = new DRW_HatchLoop(0);

                // Arc from (-50,0) to (50,0) going through top
                DRW_Arc* arc = new DRW_Arc();
                arc->basePoint = DRW_Coord(0.0, 0.0, 0.0);  // Center
                arc->radious = 50.0;
                arc->staangle = 0.0;
                arc->endangle = M_PI;  // 180 degrees
                loop->objlist.push_back(arc);

                // Line closing the bottom
                DRW_Line* line = new DRW_Line();
                line->basePoint = DRW_Coord(-50.0, 0.0, 0.0);
                line->secPoint = DRW_Coord(50.0, 0.0, 0.0);
                loop->objlist.push_back(line);

                loop->update();
                hatch.appendLoop(loop);

                dxfWriter->writeHatch(&hatch);
            }
            dxfRW* dxfWriter;
        };

        HatchWriter writer;
        writer.dxfWriter = &dxf;
        if (!dxf.write(&writer, DRW::AC1015, false)) {
            std::cout << "✗ Failed to write hatch with arc" << std::endl;
            return false;
        }
    }

    // Read and verify
    {
        dxfRW dxf(filename);
        TestInterface reader;
        if (!dxf.read(&reader, false)) {
            std::cout << "✗ Failed to read hatch with arc" << std::endl;
            std::remove(filename);
            return false;
        }

        if (reader.hatchCount != 1) {
            std::cout << "✗ Expected 1 hatch, got " << reader.hatchCount << std::endl;
            std::remove(filename);
            return false;
        }

        std::cout << "✓ Hatch with arc boundary test passed" << std::endl;
    }

    std::remove(filename);
    return true;
}

bool testMultipleAnnotations() {
    std::cout << "\n=== Test: Multiple Annotations ===" << std::endl;

    const char* filename = "test_multi_annot.dxf";

    // Write multiple annotations
    {
        dxfRW dxf(filename);
        class AnnotWriter : public TestInterface {
        public:
            virtual void writeEntities() {
                // First leader
                DRW_Leader leader1;
                leader1.arrow = 1;
                leader1.leadertype = 0;
                leader1.flag = 3;
                leader1.vertexlist.push_back(new DRW_Coord(10.0, 10.0, 0.0));
                leader1.vertexlist.push_back(new DRW_Coord(30.0, 30.0, 0.0));
                dxfWriter->writeLeader(&leader1);
                for (size_t i = 0; i < leader1.vertexlist.size(); i++) {
                    delete leader1.vertexlist[i];
                }

                // Second leader
                DRW_Leader leader2;
                leader2.arrow = 1;
                leader2.leadertype = 0;
                leader2.flag = 3;
                leader2.vertexlist.push_back(new DRW_Coord(100.0, 10.0, 0.0));
                leader2.vertexlist.push_back(new DRW_Coord(80.0, 30.0, 0.0));
                dxfWriter->writeLeader(&leader2);
                for (size_t i = 0; i < leader2.vertexlist.size(); i++) {
                    delete leader2.vertexlist[i];
                }

                // Hatch
                DRW_Hatch hatch;
                hatch.name = "SOLID";
                hatch.solid = 1;
                hatch.associative = 0;
                hatch.loopsnum = 1;

                DRW_HatchLoop* loop = new DRW_HatchLoop(0);
                DRW_Line* l1 = new DRW_Line();
                l1->basePoint = DRW_Coord(50.0, 50.0, 0.0);
                l1->secPoint = DRW_Coord(70.0, 50.0, 0.0);
                loop->objlist.push_back(l1);
                DRW_Line* l2 = new DRW_Line();
                l2->basePoint = DRW_Coord(70.0, 50.0, 0.0);
                l2->secPoint = DRW_Coord(70.0, 70.0, 0.0);
                loop->objlist.push_back(l2);
                DRW_Line* l3 = new DRW_Line();
                l3->basePoint = DRW_Coord(70.0, 70.0, 0.0);
                l3->secPoint = DRW_Coord(50.0, 70.0, 0.0);
                loop->objlist.push_back(l3);
                DRW_Line* l4 = new DRW_Line();
                l4->basePoint = DRW_Coord(50.0, 70.0, 0.0);
                l4->secPoint = DRW_Coord(50.0, 50.0, 0.0);
                loop->objlist.push_back(l4);
                loop->update();
                hatch.appendLoop(loop);

                dxfWriter->writeHatch(&hatch);
            }
            dxfRW* dxfWriter;
        };

        AnnotWriter writer;
        writer.dxfWriter = &dxf;
        if (!dxf.write(&writer, DRW::AC1015, false)) {
            std::cout << "✗ Failed to write multiple annotations" << std::endl;
            return false;
        }
    }

    // Read and verify
    {
        dxfRW dxf(filename);
        TestInterface reader;
        if (!dxf.read(&reader, false)) {
            std::cout << "✗ Failed to read multiple annotations" << std::endl;
            std::remove(filename);
            return false;
        }

        if (reader.leaderCount != 2) {
            std::cout << "✗ Expected 2 leaders, got " << reader.leaderCount << std::endl;
            std::remove(filename);
            return false;
        }

        if (reader.hatchCount != 1) {
            std::cout << "✗ Expected 1 hatch, got " << reader.hatchCount << std::endl;
            std::remove(filename);
            return false;
        }

        std::cout << "✓ Multiple annotations test passed" << std::endl;
    }

    std::remove(filename);
    return true;
}

// A polyline boundary followed by an edge boundary with spline edges must survive
// a write/read round trip.
class HatchBoundaryInterface : public TestInterface {
public:
    dxfRW* dxfWriter = nullptr;
    std::vector<DRW_HatchLoop*> loops;

    virtual void writeEntities() {
        DRW_Hatch hatch;
        hatch.name = "SOLID";
        hatch.solid = 1;

        DRW_HatchLoop* polyLoop = new DRW_HatchLoop(2);
        DRW_LWPolyline* pline = new DRW_LWPolyline();
        pline->flags = 1;  // closed
        pline->addVertex(DRW_Vertex2D(0.0, 0.0, 0.0));
        pline->addVertex(DRW_Vertex2D(10.0, 0.0, 0.5));
        pline->addVertex(DRW_Vertex2D(10.0, 10.0, 0.0));
        polyLoop->objlist.push_back(pline);
        hatch.appendLoop(polyLoop);

        DRW_HatchLoop* edgeLoop = new DRW_HatchLoop(0);
        DRW_Spline* rational = new DRW_Spline();
        rational->degree = 2;
        rational->flags = 4 | 2;  // rational, periodic
        rational->knotslist = {0.0, 0.0, 0.0, 1.0, 1.0, 1.0};
        // z of a rational control point is its weight
        rational->controllist = {new DRW_Coord(40.0, 0.0, 1.0),
                                 new DRW_Coord(45.0, 5.0, 0.5),
                                 new DRW_Coord(50.0, 0.0, 2.0)};
        edgeLoop->objlist.push_back(rational);

        DRW_Spline* fitted = new DRW_Spline();
        fitted->degree = 3;
        fitted->knotslist = {0.0, 0.0, 0.0, 0.0, 1.0, 1.0, 1.0, 1.0};
        fitted->controllist = {new DRW_Coord(50.0, 0.0, 0.0), new DRW_Coord(48.0, -6.0, 0.0),
                               new DRW_Coord(42.0, -6.0, 0.0), new DRW_Coord(40.0, -1.0, 0.0)};
        fitted->fitlist = {new DRW_Coord(50.0, 0.0, 0.0), new DRW_Coord(40.0, -1.0, 0.0)};
        fitted->tgStart = DRW_Coord(0.0, -1.0, 0.0);
        fitted->tgEnd = DRW_Coord(-1.0, 1.0, 0.0);
        edgeLoop->objlist.push_back(fitted);

        DRW_Line* line = new DRW_Line();
        line->basePoint = DRW_Coord(40.0, -1.0, 0.0);
        line->secPoint = DRW_Coord(40.0, 0.0, 0.0);
        edgeLoop->objlist.push_back(line);

        DRW_Ellipse* ellipse = new DRW_Ellipse();
        ellipse->secPoint = DRW_Coord(10.0, 0.0, 0.0);  // major axis
        ellipse->ratio = 0.5;
        ellipse->endparam = 2.0;
        ellipse->isccw = 0;  // clockwise
        edgeLoop->objlist.push_back(ellipse);
        hatch.appendLoop(edgeLoop);

        dxfWriter->writeHatch(&hatch);
    }

    virtual void addHatch(const DRW_Hatch *data) {
        hatchCount++;
        loops = data->looplist;
    }
};

static bool checkHatchBoundaries(const HatchBoundaryInterface& read, DRW::Version version) {
    if (read.hatchCount != 1 || read.loops.size() != 2) return false;

    if (read.loops[0]->objlist.size() != 1) return false;
    DRW_LWPolyline* pline = static_cast<DRW_LWPolyline*>(read.loops[0]->objlist[0]);
    if (pline->flags != 1 || pline->vertlist.size() != 3) return false;
    if (pline->vertlist[1]->x != 10.0 || pline->vertlist[1]->bulge != 0.5) return false;
    if (pline->vertlist[2]->y != 10.0 || pline->vertlist[2]->bulge != 0.0) return false;

    const DRW_HatchLoop* edges = read.loops[1];
    if (edges->numedges != 4 || edges->objlist.size() != 4) return false;
    if (edges->objlist[0]->eType != DRW::SPLINE || edges->objlist[1]->eType != DRW::SPLINE
            || edges->objlist[2]->eType != DRW::LINE
            || edges->objlist[3]->eType != DRW::ELLIPSE) return false;
    if (static_cast<DRW_Ellipse*>(edges->objlist[3])->isccw != 0) return false;

    DRW_Spline* rational = static_cast<DRW_Spline*>(edges->objlist[0]);
    if (rational->degree != 2 || rational->flags != 6) return false;
    if (rational->knotslist.size() != 6 || rational->controllist.size() != 3) return false;
    if (rational->controllist[1]->x != 45.0 || rational->controllist[1]->y != 5.0) return false;
    if (rational->controllist[0]->z != 1.0 || rational->controllist[1]->z != 0.5
            || rational->controllist[2]->z != 2.0) return false;

    DRW_Spline* fitted = static_cast<DRW_Spline*>(edges->objlist[1]);
    if (fitted->degree != 3 || fitted->flags != 0) return false;
    if (fitted->knotslist.size() != 8 || fitted->controllist.size() != 4) return false;
    // fit data exists in the file only from R2010
    if (version > DRW::AC1021) {
        if (fitted->fitlist.size() != 2 || fitted->nfit != 2) return false;
        if (fitted->fitlist[1]->x != 40.0 || fitted->fitlist[1]->y != -1.0) return false;
        if (fitted->tgStart.y != -1.0 || fitted->tgEnd.x != -1.0 || fitted->tgEnd.y != 1.0) return false;
    } else if (!fitted->fitlist.empty()) {
        return false;
    }

    DRW_Line* line = static_cast<DRW_Line*>(edges->objlist[2]);
    return line->basePoint.y == -1.0 && line->secPoint.x == 40.0;
}

bool testHatchBoundaryRoundTrip() {
    std::cout << "\n=== Test: Hatch Boundary Round Trip ===" << std::endl;

    const char* filename = "test_hatch_boundary.dxf";
    const DRW::Version versions[] = {DRW::AC1015, DRW::AC1024};
    bool success = true;

    for (DRW::Version version : versions) {
        for (bool binary : {false, true}) {
            dxfRW dxf(filename);
            HatchBoundaryInterface writer;
            writer.dxfWriter = &dxf;
            HatchBoundaryInterface reader;
            dxfRW dxfRead(filename);
            if (!dxf.write(&writer, version, binary) || !dxfRead.read(&reader, false)
                    || !checkHatchBoundaries(reader, version)) {
                std::cout << "✗ Hatch boundaries lost for version " << version
                          << (binary ? " binary" : " ascii") << std::endl;
                success = false;
            }
        }
    }

    std::remove(filename);
    if (success) std::cout << "✓ Hatch boundary round trip test passed" << std::endl;
    return success;
}

// Malformed HATCH records must not crash the reader.
bool testMalformedHatch() {
    std::cout << "\n=== Test: Malformed Hatch ===" << std::endl;

    const char* filename = "test_malformed_hatch.dxf";
    // Each case is inserted ahead of a valid boundary with a single line edge.
    const char* cases[] = {
        "93\n4\n",   // edge count before any boundary path
        "91\n-1\n",  // negative boundary path count
    };
    bool success = true;

    for (const char* bad : cases) {
        std::ofstream(filename) << "0\nSECTION\n2\nENTITIES\n0\nHATCH\n2\nSOLID\n"
                                << bad
                                << "92\n1\n93\n1\n72\n1\n10\n0.0\n20\n0.0\n11\n10.0\n21\n0.0\n"
                                << "0\nENDSEC\n0\nEOF\n";

        class HatchReader : public TestInterface {
        public:
            size_t loops = 0;
            size_t edges = 0;
            virtual void addHatch(const DRW_Hatch* data) {
                loops = data->looplist.size();
                if (loops == 1) edges = data->looplist[0]->objlist.size();
            }
        } reader;
        dxfRW dxfRead(filename);
        if (!dxfRead.read(&reader, false) || reader.loops != 1 || reader.edges != 1) {
            std::cout << "✗ Boundary lost after malformed record " << bad << std::endl;
            success = false;
        }
    }

    std::remove(filename);
    if (success) std::cout << "✓ Malformed hatch test passed" << std::endl;
    return success;
}

int main(int argc, char* argv[]) {
    std::cout << "libdxfrw Annotation Entity Tests" << std::endl;
    std::cout << "=================================" << std::endl;

    int failedTests = 0;
    int totalTests = 0;

    totalTests++;
    if (!testBasicLeader()) failedTests++;

    totalTests++;
    if (!testSplineLeader()) failedTests++;

    totalTests++;
    if (!testSolidHatch()) failedTests++;

    totalTests++;
    if (!testPatternHatch()) failedTests++;

    totalTests++;
    if (!testHatchWithArcBoundary()) failedTests++;

    totalTests++;
    if (!testHatchBoundaryRoundTrip()) failedTests++;

    totalTests++;
    if (!testMalformedHatch()) failedTests++;

    totalTests++;
    if (!testMultipleAnnotations()) failedTests++;

    std::cout << "\n=================================" << std::endl;
    std::cout << "Tests: " << (totalTests - failedTests) << "/" << totalTests << " passed" << std::endl;

    if (failedTests > 0) {
        std::cout << "✗ " << failedTests << " test(s) failed" << std::endl;
        return 1;
    } else {
        std::cout << "✓ All annotation tests passed!" << std::endl;
        return 0;
    }
}
