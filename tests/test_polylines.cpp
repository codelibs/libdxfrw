/******************************************************************************
**  libDXFrw - Polyline and Spline Tests                                    **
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
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <string>
#include <utility>
#include <vector>

bool testLWPolyline() {
    std::cout << "\n=== Test: LWPolyline (Lightweight Polyline) ===" << std::endl;

    const char* filename = "test_lwpolyline.dxf";

    // Write LWPolyline
    {
        dxfRW dxf(filename);
        class LWPolylineWriter : public TestInterface {
        public:
            virtual void writeEntities() {
                DRW_LWPolyline lwpoly;
                lwpoly.vertlist.push_back(new DRW_Vertex2D(0.0, 0.0, 0.0));
                lwpoly.vertlist.push_back(new DRW_Vertex2D(100.0, 0.0, 0.0));
                lwpoly.vertlist.push_back(new DRW_Vertex2D(100.0, 100.0, 0.0));
                lwpoly.vertlist.push_back(new DRW_Vertex2D(0.0, 100.0, 0.0));
                lwpoly.flags = 1;  // Closed polyline
                dxfWriter->writeLWPolyline(&lwpoly);

                // Clean up vertices
                for (size_t i = 0; i < lwpoly.vertlist.size(); i++) {
                    delete lwpoly.vertlist[i];
                }
            }
            dxfRW* dxfWriter;
        };

        LWPolylineWriter writer;
        writer.dxfWriter = &dxf;
        if (!dxf.write(&writer, DRW::AC1015, false)) {
            std::cout << "✗ Failed to write LWPolyline" << std::endl;
            return false;
        }
    }

    // Read and verify
    {
        dxfRW dxf(filename);
        TestInterface reader;
        if (!dxf.read(&reader, false)) {
            std::cout << "✗ Failed to read LWPolyline" << std::endl;
            std::remove(filename);
            return false;
        }

        if (reader.lwPolylineCount != 1) {
            std::cout << "✗ Expected 1 LWPolyline, got " << reader.lwPolylineCount << std::endl;
            std::remove(filename);
            return false;
        }

        std::cout << "✓ LWPolyline test passed" << std::endl;
    }

    std::remove(filename);
    return true;
}

bool testPolyline() {
    std::cout << "\n=== Test: Polyline (3D Polyline) ===" << std::endl;

    const char* filename = "test_polyline.dxf";

    // Write Polyline
    {
        dxfRW dxf(filename);
        class PolylineWriter : public TestInterface {
        public:
            virtual void writeEntities() {
                DRW_Polyline poly;
                poly.flags = 8;  // 3D polyline
                poly.vertlist.push_back(new DRW_Vertex(0.0, 0.0, 0.0, 0.0));
                poly.vertlist.push_back(new DRW_Vertex(50.0, 0.0, 10.0, 0.0));
                poly.vertlist.push_back(new DRW_Vertex(50.0, 50.0, 20.0, 0.0));
                poly.vertlist.push_back(new DRW_Vertex(0.0, 50.0, 10.0, 0.0));
                dxfWriter->writePolyline(&poly);

                // Clean up vertices
                for (size_t i = 0; i < poly.vertlist.size(); i++) {
                    delete poly.vertlist[i];
                }
            }
            dxfRW* dxfWriter;
        };

        PolylineWriter writer;
        writer.dxfWriter = &dxf;
        if (!dxf.write(&writer, DRW::AC1015, false)) {
            std::cout << "✗ Failed to write Polyline" << std::endl;
            return false;
        }
    }

    // Read and verify
    {
        dxfRW dxf(filename);
        TestInterface reader;
        if (!dxf.read(&reader, false)) {
            std::cout << "✗ Failed to read Polyline" << std::endl;
            std::remove(filename);
            return false;
        }

        if (reader.polylineCount != 1) {
            std::cout << "✗ Expected 1 Polyline, got " << reader.polylineCount << std::endl;
            std::remove(filename);
            return false;
        }

        std::cout << "✓ Polyline test passed" << std::endl;
    }

    std::remove(filename);
    return true;
}

bool testPolylineVertexFlags() {
    std::cout << "\n=== Test: Polyline Vertex Flags ===" << std::endl;

    const char* filename = "test_polyline_vertex_flags.dxf";

    {
        dxfRW dxf(filename);
        class PolylineWriter : public TestInterface {
        public:
            virtual void writeEntities() {
                DRW_Polyline poly;
                poly.flags = 8;
                DRW_Vertex* v1 = new DRW_Vertex(0.0, 0.0, 0.0, 0.0);
                v1->flags = 32;
                DRW_Vertex* v2 = new DRW_Vertex(50.0, 0.0, 10.0, 0.0);
                v2->flags = 32;
                poly.vertlist.push_back(v1);
                poly.vertlist.push_back(v2);
                dxfWriter->writePolyline(&poly);

                for (size_t i = 0; i < poly.vertlist.size(); i++) {
                    delete poly.vertlist[i];
                }
            }
            dxfRW* dxfWriter;
        };

        PolylineWriter writer;
        writer.dxfWriter = &dxf;
        if (!dxf.write(&writer, DRW::AC1015, false)) {
            std::cout << "✗ Failed to write Polyline" << std::endl;
            return false;
        }
    }

    {
        class PolylineReader : public TestInterface {
        public:
            std::vector<int> vertexFlags;
            virtual void addPolyline(const DRW_Polyline& data) {
                polylineCount++;
                for (size_t i = 0; i < data.vertlist.size(); i++) {
                    vertexFlags.push_back(data.vertlist[i]->flags);
                }
            }
        };

        dxfRW dxf(filename);
        PolylineReader reader;
        if (!dxf.read(&reader, false)) {
            std::cout << "✗ Failed to read Polyline" << std::endl;
            std::remove(filename);
            return false;
        }

        if (reader.vertexFlags.size() != 2) {
            std::cout << "✗ Expected 2 vertices, got " << reader.vertexFlags.size() << std::endl;
            std::remove(filename);
            return false;
        }

        for (size_t i = 0; i < reader.vertexFlags.size(); i++) {
            if (reader.vertexFlags[i] != 32) {
                std::cout << "✗ Expected vertex flags 32, got " << reader.vertexFlags[i] << std::endl;
                std::remove(filename);
                return false;
            }
        }

        std::cout << "✓ Polyline vertex flags test passed" << std::endl;
    }

    std::remove(filename);
    return true;
}

bool testSpline() {
    std::cout << "\n=== Test: Spline ===" << std::endl;

    const char* filename = "test_spline.dxf";

    // Write Spline
    {
        dxfRW dxf(filename);
        class SplineWriter : public TestInterface {
        public:
            virtual void writeEntities() {
                DRW_Spline spline;
                spline.degree = 3;  // Cubic spline
                spline.ncontrol = 5;  // Number of control points

                // Add control points
                spline.controllist.push_back(new DRW_Coord(0.0, 0.0, 0.0));
                spline.controllist.push_back(new DRW_Coord(25.0, 50.0, 0.0));
                spline.controllist.push_back(new DRW_Coord(50.0, 50.0, 0.0));
                spline.controllist.push_back(new DRW_Coord(75.0, 0.0, 0.0));
                spline.controllist.push_back(new DRW_Coord(100.0, 0.0, 0.0));

                // Add knots
                spline.nknots = 9;  // degree + control points + 1
                spline.knotslist.push_back(0.0);
                spline.knotslist.push_back(0.0);
                spline.knotslist.push_back(0.0);
                spline.knotslist.push_back(0.0);
                spline.knotslist.push_back(0.5);
                spline.knotslist.push_back(1.0);
                spline.knotslist.push_back(1.0);
                spline.knotslist.push_back(1.0);
                spline.knotslist.push_back(1.0);

                dxfWriter->writeSpline(&spline);

                // Clean up
                for (size_t i = 0; i < spline.controllist.size(); i++) {
                    delete spline.controllist[i];
                }
            }
            dxfRW* dxfWriter;
        };

        SplineWriter writer;
        writer.dxfWriter = &dxf;
        if (!dxf.write(&writer, DRW::AC1015, false)) {
            std::cout << "✗ Failed to write Spline" << std::endl;
            return false;
        }
    }

    // Read and verify
    {
        dxfRW dxf(filename);
        TestInterface reader;
        if (!dxf.read(&reader, false)) {
            std::cout << "✗ Failed to read Spline" << std::endl;
            std::remove(filename);
            return false;
        }

        if (reader.splineCount != 1) {
            std::cout << "✗ Expected 1 Spline, got " << reader.splineCount << std::endl;
            std::remove(filename);
            return false;
        }

        std::cout << "✓ Spline test passed" << std::endl;
    }

    std::remove(filename);
    return true;
}

bool testClosedLWPolyline() {
    std::cout << "\n=== Test: Closed LWPolyline ===" << std::endl;

    const char* filename = "test_closed_lwpoly.dxf";

    // Write closed LWPolyline (pentagon)
    {
        dxfRW dxf(filename);
        class ClosedPolyWriter : public TestInterface {
        public:
            virtual void writeEntities() {
                DRW_LWPolyline lwpoly;
                lwpoly.flags = 1;  // Closed

                // Pentagon vertices
                for (int i = 0; i < 5; i++) {
                    double angle = i * 2.0 * M_PI / 5.0;
                    double x = 50.0 + 30.0 * cos(angle);
                    double y = 50.0 + 30.0 * sin(angle);
                    lwpoly.vertlist.push_back(new DRW_Vertex2D(x, y, 0.0));
                }

                dxfWriter->writeLWPolyline(&lwpoly);

                // Clean up
                for (size_t i = 0; i < lwpoly.vertlist.size(); i++) {
                    delete lwpoly.vertlist[i];
                }
            }
            dxfRW* dxfWriter;
        };

        ClosedPolyWriter writer;
        writer.dxfWriter = &dxf;
        if (!dxf.write(&writer, DRW::AC1015, false)) {
            std::cout << "✗ Failed to write closed LWPolyline" << std::endl;
            return false;
        }
    }

    // Read and verify
    {
        dxfRW dxf(filename);
        TestInterface reader;
        if (!dxf.read(&reader, false)) {
            std::cout << "✗ Failed to read closed LWPolyline" << std::endl;
            std::remove(filename);
            return false;
        }

        if (reader.lwPolylineCount != 1) {
            std::cout << "✗ Expected 1 closed LWPolyline, got " << reader.lwPolylineCount << std::endl;
            std::remove(filename);
            return false;
        }

        std::cout << "✓ Closed LWPolyline test passed" << std::endl;
    }

    std::remove(filename);
    return true;
}

bool testPolylineWithBulge() {
    std::cout << "\n=== Test: LWPolyline with Bulge (Arc Segments) ===" << std::endl;

    const char* filename = "test_bulge_lwpoly.dxf";

    // Write LWPolyline with bulge
    {
        dxfRW dxf(filename);
        class BulgePolyWriter : public TestInterface {
        public:
            virtual void writeEntities() {
                DRW_LWPolyline lwpoly;

                // Rectangle with rounded corners using bulge
                DRW_Vertex2D* v1 = new DRW_Vertex2D(0.0, 0.0, 0.5);  // bulge for arc
                DRW_Vertex2D* v2 = new DRW_Vertex2D(100.0, 0.0, 0.5);
                DRW_Vertex2D* v3 = new DRW_Vertex2D(100.0, 100.0, 0.5);
                DRW_Vertex2D* v4 = new DRW_Vertex2D(0.0, 100.0, 0.5);

                lwpoly.vertlist.push_back(v1);
                lwpoly.vertlist.push_back(v2);
                lwpoly.vertlist.push_back(v3);
                lwpoly.vertlist.push_back(v4);
                lwpoly.flags = 1;  // Closed

                dxfWriter->writeLWPolyline(&lwpoly);

                // Clean up
                for (size_t i = 0; i < lwpoly.vertlist.size(); i++) {
                    delete lwpoly.vertlist[i];
                }
            }
            dxfRW* dxfWriter;
        };

        BulgePolyWriter writer;
        writer.dxfWriter = &dxf;
        if (!dxf.write(&writer, DRW::AC1015, false)) {
            std::cout << "✗ Failed to write LWPolyline with bulge" << std::endl;
            return false;
        }
    }

    // Read and verify
    {
        dxfRW dxf(filename);
        TestInterface reader;
        if (!dxf.read(&reader, false)) {
            std::cout << "✗ Failed to read LWPolyline with bulge" << std::endl;
            std::remove(filename);
            return false;
        }

        if (reader.lwPolylineCount != 1) {
            std::cout << "✗ Expected 1 LWPolyline with bulge, got " << reader.lwPolylineCount << std::endl;
            std::remove(filename);
            return false;
        }

        std::cout << "✓ LWPolyline with bulge test passed" << std::endl;
    }

    std::remove(filename);
    return true;
}

// Raw group code/value pairs of an ASCII DXF file.
typedef std::vector<std::pair<int, std::string> > Pairs;

static std::string trim(const std::string& s) {
    size_t b = s.find_first_not_of(" \t\r\n");
    if (b == std::string::npos) return "";
    size_t e = s.find_last_not_of(" \t\r\n");
    return s.substr(b, e - b + 1);
}

static Pairs readPairs(const char* filename) {
    Pairs pairs;
    std::ifstream in(filename);
    std::string code, value;
    while (std::getline(in, code) && std::getline(in, value))
        pairs.push_back(std::make_pair(std::atoi(code.c_str()), trim(value)));
    return pairs;
}

// Every record (code 0) of the given type, as the values of one group code
// joined with ','.
static std::vector<std::string> recordValues(const Pairs& pairs,
                                             const std::string& type, int code) {
    std::vector<std::string> records;
    bool inside = false;
    for (size_t i = 0; i < pairs.size(); i++) {
        if (pairs[i].first == 0) {
            inside = pairs[i].second == type;
            if (inside) records.push_back("");
        } else if (inside && pairs[i].first == code) {
            if (!records.back().empty()) records.back() += ",";
            records.back() += pairs[i].second;
        }
    }
    return records;
}

static bool expectValues(const char* what, const std::vector<std::string>& got,
                         const std::vector<std::string>& expected) {
    if (got == expected) return true;
    std::cout << "✗ Expected " << what << ":";
    for (size_t i = 0; i < expected.size(); i++)
        std::cout << " [" << expected[i] << "]";
    std::cout << ", got:";
    for (size_t i = 0; i < got.size(); i++)
        std::cout << " [" << got[i] << "]";
    std::cout << std::endl;
    return false;
}

static std::vector<std::string> list(const std::string& a) {
    return std::vector<std::string>(1, a);
}

static std::vector<std::string> list(const std::string& a, const std::string& b) {
    std::vector<std::string> v(1, a);
    v.push_back(b);
    return v;
}

// Writes one polyline and returns the raw pairs of the file.
static Pairs writeAndScan(DRW_Polyline& poly, DRW::Version version) {
    class Writer : public TestInterface {
    public:
        DRW_Polyline* poly;
        dxfRW* dxfWriter;
        virtual void writeEntities() { dxfWriter->writePolyline(poly); }
    };

    const char* filename = "test_polyline_raw.dxf";
    dxfRW dxf(filename);
    Writer writer;
    writer.poly = &poly;
    writer.dxfWriter = &dxf;
    Pairs pairs;
    if (dxf.write(&writer, version, false))
        pairs = readPairs(filename);
    std::remove(filename);
    for (size_t i = 0; i < poly.vertlist.size(); i++)
        delete poly.vertlist[i];
    poly.vertlist.clear();
    return pairs;
}

// Polyface with one position vertex and one face record.
static void fillPolyface(DRW_Polyline& poly, int identifier) {
    poly.flags = 64;
    poly.vertexcount = 3;
    poly.facecount = 1;
    DRW_Vertex* position = new DRW_Vertex(1.0, 2.0, 3.0, 0.0);
    position->flags = 192;
    poly.appendVertex(position);
    DRW_Vertex* face = new DRW_Vertex();
    face->flags = 128;
    face->vindex1 = 1;
    face->vindex2 = 2;
    face->vindex3 = 3;
    face->identifier = identifier;
    poly.appendVertex(face);
}

bool testPolylineSubclassMarkers() {
    std::cout << "\n=== Test: Polyline and Vertex Subclass Markers ===" << std::endl;
    bool ok = true;

    const int polyFlags[] = {0, 8, 16};
    const char* polyMarker[] = {"AcDb2dPolyline", "AcDb3dPolyline", "AcDbPolygonMesh"};
    const char* vertexMarker[] = {"AcDb2dVertex", "AcDb3dPolylineVertex",
                                  "AcDbPolygonMeshVertex"};
    // a user-built vertex with flags 0 still needs the 3D or mesh bit
    const char* vertexFlags[] = {"", "32", "64"};

    for (int i = 0; i < 3; i++) {
        DRW_Polyline poly;
        poly.flags = polyFlags[i];
        poly.appendVertex(new DRW_Vertex(1.0, 2.0, 0.0, 0.0));
        Pairs pairs = writeAndScan(poly, DRW::AC1015);
        ok &= expectValues("POLYLINE markers", recordValues(pairs, "POLYLINE", 100),
                           list(std::string("AcDbEntity,") + polyMarker[i]));
        ok &= expectValues("VERTEX markers", recordValues(pairs, "VERTEX", 100),
                           list(std::string("AcDbEntity,AcDbVertex,") + vertexMarker[i]));
        ok &= expectValues("VERTEX flags", recordValues(pairs, "VERTEX", 70),
                           list(vertexFlags[i]));
    }

    DRW_Polyline poly;
    fillPolyface(poly, 0);
    Pairs pairs = writeAndScan(poly, DRW::AC1015);
    ok &= expectValues("polyface markers", recordValues(pairs, "POLYLINE", 100),
                       list("AcDbEntity,AcDbPolyFaceMesh"));
    ok &= expectValues("polyface VERTEX markers", recordValues(pairs, "VERTEX", 100),
                       list("AcDbEntity,AcDbVertex,AcDbPolyFaceMeshVertex",
                            "AcDbEntity,AcDbFaceRecord"));
    ok &= expectValues("polyface VERTEX flags", recordValues(pairs, "VERTEX", 70),
                       list("192", "128"));
    ok &= expectValues("polyface vertex count", recordValues(pairs, "POLYLINE", 71),
                       list("3"));
    ok &= expectValues("polyface face count", recordValues(pairs, "POLYLINE", 72),
                       list("1"));

    if (ok) std::cout << "✓ Subclass marker test passed" << std::endl;
    return ok;
}

bool testPolylineCounts() {
    std::cout << "\n=== Test: Polyline M/N Counts ===" << std::endl;
    bool ok = true;

    DRW_Polyline mesh;
    mesh.flags = 16 | 32;
    mesh.vertexcount = 4;
    mesh.facecount = 5;
    Pairs pairs = writeAndScan(mesh, DRW::AC1015);
    ok &= expectValues("mesh M count", recordValues(pairs, "POLYLINE", 71), list("4"));
    ok &= expectValues("mesh N count", recordValues(pairs, "POLYLINE", 72), list("5"));

    DRW_Polyline plain;
    plain.flags = 32; // closed in N means nothing without the mesh bit
    pairs = writeAndScan(plain, DRW::AC1015);
    ok &= expectValues("no M count", recordValues(pairs, "POLYLINE", 71), list(""));

    if (ok) std::cout << "✓ Polyline count test passed" << std::endl;
    return ok;
}

bool testPolylineVersionCodes() {
    std::cout << "\n=== Test: Polyline Codes per DXF Version ===" << std::endl;
    bool ok = true;

    DRW_Polyline r12;
    fillPolyface(r12, 7);
    Pairs pairs = writeAndScan(r12, DRW::AC1009);
    ok &= expectValues("R12 VERTEX markers", recordValues(pairs, "VERTEX", 100),
                       list("", ""));
    ok &= expectValues("R12 identifiers", recordValues(pairs, "VERTEX", 91),
                       list("", ""));

    DRW_Polyline r2000;
    fillPolyface(r2000, 7);
    pairs = writeAndScan(r2000, DRW::AC1015);
    ok &= expectValues("R2000 identifiers", recordValues(pairs, "VERTEX", 91),
                       list("", ""));

    DRW_Polyline r2010;
    fillPolyface(r2010, 7);
    pairs = writeAndScan(r2010, DRW::AC1024);
    ok &= expectValues("R2010 identifiers", recordValues(pairs, "VERTEX", 91),
                       list("", "7"));

    DRW_Polyline r2010zero;
    fillPolyface(r2010zero, 0);
    pairs = writeAndScan(r2010zero, DRW::AC1024);
    ok &= expectValues("R2010 zero identifier", recordValues(pairs, "VERTEX", 91),
                       list("", ""));

    if (ok) std::cout << "✓ Polyline version codes test passed" << std::endl;
    return ok;
}

bool testVertexCopy() {
    std::cout << "\n=== Test: Vertex Defaults and addVertex ===" << std::endl;
    bool ok = true;

    DRW_Vertex built(1.0, 2.0, 3.0, 0.5);
    if (built.eType != DRW::VERTEX || built.tgdir != 0.0) {
        std::cout << "✗ Expected VERTEX with tgdir 0, got eType " << built.eType
                  << " tgdir " << built.tgdir << std::endl;
        ok = false;
    }

    DRW_Vertex source(1.0, 2.0, 3.0, 0.5);
    source.flags = 130;
    source.tgdir = 45.0;
    source.vindex1 = 1;
    source.vindex2 = 2;
    source.vindex3 = -3;
    source.vindex4 = 4;
    source.identifier = 9;

    DRW_Polyline poly;
    poly.addVertex(source);
    const DRW_Vertex* copy = poly.vertlist.at(0);
    if (copy->flags != 130 || copy->tgdir != 45.0 || copy->vindex1 != 1 ||
        copy->vindex2 != 2 || copy->vindex3 != -3 || copy->vindex4 != 4 ||
        copy->identifier != 9) {
        std::cout << "✗ Expected addVertex to keep all vertex fields" << std::endl;
        ok = false;
    }
    delete copy;

    if (ok) std::cout << "✓ Vertex copy test passed" << std::endl;
    return ok;
}

bool testPaperSpaceOwners() {
    std::cout << "\n=== Test: Paper Space Block Owners ===" << std::endl;

    const char* filename = "test_paper_space.dxf";
    dxfRW dxf(filename);
    TestInterface writer;
    if (!dxf.write(&writer, DRW::AC1015, false)) {
        std::cout << "✗ Failed to write file" << std::endl;
        return false;
    }
    Pairs pairs = readPairs(filename);
    std::remove(filename);

    // BLOCK_RECORD 1F is *Model_Space, 1E is *Paper_Space
    bool ok = expectValues("BLOCK_RECORD handles",
                           recordValues(pairs, "BLOCK_RECORD", 5), list("1F", "1E"));
    ok &= expectValues("BLOCK owners", recordValues(pairs, "BLOCK", 330),
                       list("1F", "1E"));
    ok &= expectValues("ENDBLK owners", recordValues(pairs, "ENDBLK", 330),
                       list("1F", "1E"));

    if (ok) std::cout << "✓ Paper space owner test passed" << std::endl;
    return ok;
}

int main(int argc, char* argv[]) {
    std::cout << "libdxfrw Polyline and Spline Tests" << std::endl;
    std::cout << "===================================" << std::endl;

    int failedTests = 0;
    int totalTests = 0;

    totalTests++;
    if (!testLWPolyline()) failedTests++;

    totalTests++;
    if (!testPolyline()) failedTests++;

    totalTests++;
    if (!testPolylineVertexFlags()) failedTests++;

    totalTests++;
    if (!testSpline()) failedTests++;

    totalTests++;
    if (!testClosedLWPolyline()) failedTests++;

    totalTests++;
    if (!testPolylineWithBulge()) failedTests++;

    totalTests++;
    if (!testPolylineSubclassMarkers()) failedTests++;

    totalTests++;
    if (!testPolylineCounts()) failedTests++;

    totalTests++;
    if (!testPolylineVersionCodes()) failedTests++;

    totalTests++;
    if (!testVertexCopy()) failedTests++;

    totalTests++;
    if (!testPaperSpaceOwners()) failedTests++;

    std::cout << "\n===================================" << std::endl;
    std::cout << "Tests: " << (totalTests - failedTests) << "/" << totalTests << " passed" << std::endl;

    if (failedTests > 0) {
        std::cout << "✗ " << failedTests << " test(s) failed" << std::endl;
        return 1;
    } else {
        std::cout << "✓ All polyline/spline tests passed!" << std::endl;
        return 0;
    }
}
