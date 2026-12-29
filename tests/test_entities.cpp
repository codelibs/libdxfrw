/******************************************************************************
**  libDXFrw - Entity Tests                                                 **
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
#include <cstdlib>
#include <new>

// Counts live heap blocks so that tests can detect leaks without a sanitizer
static long liveAllocations = 0;

void* operator new(std::size_t size) {
    void* p = std::malloc(size ? size : 1);
    if (!p) throw std::bad_alloc();
    ++liveAllocations;
    return p;
}

void operator delete(void* p) noexcept {
    if (p) {
        --liveAllocations;
        std::free(p);
    }
}

void operator delete(void* p, std::size_t) noexcept {
    operator delete(p);
}

// Helper to compare doubles
bool doubleEquals(double a, double b, double epsilon = 0.0001) {
    return std::abs(a - b) < epsilon;
}

bool testArcEntity() {
    std::cout << "\n=== Test: Arc Entity ===" << std::endl;

    const char* filename = "test_arc.dxf";

    // Write arc
    {
        dxfRW dxf(filename);
        class ArcWriter : public TestInterface {
        public:
            virtual void writeEntities() {
                DRW_Arc arc;
                arc.basePoint.x = 100.0;
                arc.basePoint.y = 100.0;
                arc.basePoint.z = 0.0;
                arc.radious = 50.0;
                arc.staangle = 0.0;          // 0 degrees
                arc.endangle = M_PI / 2.0;   // 90 degrees
                dxfWriter->writeArc(&arc);
            }
            dxfRW* dxfWriter;
        };

        ArcWriter writer;
        writer.dxfWriter = &dxf;
        if (!dxf.write(&writer, DRW::AC1015, false)) {
            std::cout << "✗ Failed to write arc" << std::endl;
            return false;
        }
    }

    // Read and verify arc
    {
        dxfRW dxf(filename);
        TestInterface reader;
        if (!dxf.read(&reader, false)) {
            std::cout << "✗ Failed to read arc" << std::endl;
            std::remove(filename);
            return false;
        }

        if (reader.arcCount != 1) {
            std::cout << "✗ Expected 1 arc, got " << reader.arcCount << std::endl;
            std::remove(filename);
            return false;
        }

        std::cout << "✓ Arc entity test passed" << std::endl;
    }

    std::remove(filename);
    return true;
}

bool testEllipseEntity() {
    std::cout << "\n=== Test: Ellipse Entity ===" << std::endl;

    const char* filename = "test_ellipse.dxf";

    // Write ellipse
    {
        dxfRW dxf(filename);
        class EllipseWriter : public TestInterface {
        public:
            virtual void writeEntities() {
                DRW_Ellipse ellipse;
                ellipse.basePoint.x = 50.0;
                ellipse.basePoint.y = 50.0;
                ellipse.basePoint.z = 0.0;
                ellipse.secPoint.x = 30.0;  // Major axis endpoint
                ellipse.secPoint.y = 0.0;
                ellipse.secPoint.z = 0.0;
                ellipse.ratio = 0.5;        // Minor/major axis ratio
                ellipse.staparam = 0.0;
                ellipse.endparam = 2.0 * M_PI;
                dxfWriter->writeEllipse(&ellipse);
            }
            dxfRW* dxfWriter;
        };

        EllipseWriter writer;
        writer.dxfWriter = &dxf;
        if (!dxf.write(&writer, DRW::AC1015, false)) {
            std::cout << "✗ Failed to write ellipse" << std::endl;
            return false;
        }
    }

    // Read and verify ellipse
    {
        dxfRW dxf(filename);
        TestInterface reader;
        if (!dxf.read(&reader, false)) {
            std::cout << "✗ Failed to read ellipse" << std::endl;
            std::remove(filename);
            return false;
        }

        if (reader.ellipseCount != 1) {
            std::cout << "✗ Expected 1 ellipse, got " << reader.ellipseCount << std::endl;
            std::remove(filename);
            return false;
        }

        std::cout << "✓ Ellipse entity test passed" << std::endl;
    }

    std::remove(filename);
    return true;
}

bool testRayAndXlineEntities() {
    std::cout << "\n=== Test: Ray and XLine Entities ===" << std::endl;

    const char* filename = "test_ray_xline.dxf";

    // Write ray and xline
    {
        dxfRW dxf(filename);
        class RayXlineWriter : public TestInterface {
        public:
            virtual void writeEntities() {
                // Write ray
                DRW_Ray ray;
                ray.basePoint.x = 10.0;
                ray.basePoint.y = 10.0;
                ray.basePoint.z = 0.0;
                ray.secPoint.x = 1.0;  // Direction vector
                ray.secPoint.y = 1.0;
                ray.secPoint.z = 0.0;
                dxfWriter->writeRay(&ray);

                // Write xline (infinite line)
                DRW_Xline xline;
                xline.basePoint.x = 20.0;
                xline.basePoint.y = 20.0;
                xline.basePoint.z = 0.0;
                xline.secPoint.x = 0.0;  // Direction vector
                xline.secPoint.y = 1.0;
                xline.secPoint.z = 0.0;
                dxfWriter->writeXline(&xline);
            }
            dxfRW* dxfWriter;
        };

        RayXlineWriter writer;
        writer.dxfWriter = &dxf;
        if (!dxf.write(&writer, DRW::AC1015, false)) {
            std::cout << "✗ Failed to write ray/xline" << std::endl;
            return false;
        }
    }

    // Read and verify
    {
        dxfRW dxf(filename);
        TestInterface reader;
        if (!dxf.read(&reader, false)) {
            std::cout << "✗ Failed to read ray/xline" << std::endl;
            std::remove(filename);
            return false;
        }

        if (reader.rayCount != 1 || reader.xlineCount != 1) {
            std::cout << "✗ Expected 1 ray and 1 xline, got " << reader.rayCount
                      << " rays and " << reader.xlineCount << " xlines" << std::endl;
            std::remove(filename);
            return false;
        }

        std::cout << "✓ Ray and XLine entity test passed" << std::endl;
    }

    std::remove(filename);
    return true;
}

bool testTraceAndSolidEntities() {
    std::cout << "\n=== Test: Trace and Solid Entities ===" << std::endl;

    const char* filename = "test_trace_solid.dxf";

    // Write trace and solid
    {
        dxfRW dxf(filename);
        class TraceSolidWriter : public TestInterface {
        public:
            virtual void writeEntities() {
                // Write trace (filled triangle/quad)
                DRW_Trace trace;
                trace.basePoint.x = 0.0;
                trace.basePoint.y = 0.0;
                trace.basePoint.z = 0.0;
                trace.secPoint.x = 10.0;
                trace.secPoint.y = 0.0;
                trace.secPoint.z = 0.0;
                trace.thirdPoint.x = 10.0;
                trace.thirdPoint.y = 10.0;
                trace.thirdPoint.z = 0.0;
                trace.fourPoint.x = 0.0;
                trace.fourPoint.y = 10.0;
                trace.fourPoint.z = 0.0;
                dxfWriter->writeTrace(&trace);

                // Write solid
                DRW_Solid solid;
                solid.basePoint.x = 20.0;
                solid.basePoint.y = 0.0;
                solid.basePoint.z = 0.0;
                solid.secPoint.x = 30.0;
                solid.secPoint.y = 0.0;
                solid.secPoint.z = 0.0;
                solid.thirdPoint.x = 30.0;
                solid.thirdPoint.y = 10.0;
                solid.thirdPoint.z = 0.0;
                solid.fourPoint.x = 20.0;
                solid.fourPoint.y = 10.0;
                solid.fourPoint.z = 0.0;
                dxfWriter->writeSolid(&solid);
            }
            dxfRW* dxfWriter;
        };

        TraceSolidWriter writer;
        writer.dxfWriter = &dxf;
        if (!dxf.write(&writer, DRW::AC1015, false)) {
            std::cout << "✗ Failed to write trace/solid" << std::endl;
            return false;
        }
    }

    // Read and verify
    {
        dxfRW dxf(filename);
        TestInterface reader;
        if (!dxf.read(&reader, false)) {
            std::cout << "✗ Failed to read trace/solid" << std::endl;
            std::remove(filename);
            return false;
        }

        if (reader.traceCount != 1 || reader.solidCount != 1) {
            std::cout << "✗ Expected 1 trace and 1 solid, got " << reader.traceCount
                      << " traces and " << reader.solidCount << " solids" << std::endl;
            std::remove(filename);
            return false;
        }

        std::cout << "✓ Trace and Solid entity test passed" << std::endl;
    }

    std::remove(filename);
    return true;
}

bool test3DFaceEntity() {
    std::cout << "\n=== Test: 3D Face Entity ===" << std::endl;

    const char* filename = "test_3dface.dxf";

    // Write 3D face
    {
        dxfRW dxf(filename);
        class Face3DWriter : public TestInterface {
        public:
            virtual void writeEntities() {
                DRW_3Dface face;
                face.basePoint.x = 0.0;
                face.basePoint.y = 0.0;
                face.basePoint.z = 0.0;
                face.secPoint.x = 10.0;
                face.secPoint.y = 0.0;
                face.secPoint.z = 5.0;
                face.thirdPoint.x = 10.0;
                face.thirdPoint.y = 10.0;
                face.thirdPoint.z = 10.0;
                face.fourPoint.x = 0.0;
                face.fourPoint.y = 10.0;
                face.fourPoint.z = 5.0;
                dxfWriter->write3dface(&face);
            }
            dxfRW* dxfWriter;
        };

        Face3DWriter writer;
        writer.dxfWriter = &dxf;
        if (!dxf.write(&writer, DRW::AC1015, false)) {
            std::cout << "✗ Failed to write 3D face" << std::endl;
            return false;
        }
    }

    // Read and verify
    {
        dxfRW dxf(filename);
        TestInterface reader;
        if (!dxf.read(&reader, false)) {
            std::cout << "✗ Failed to read 3D face" << std::endl;
            std::remove(filename);
            return false;
        }

        if (reader.face3dCount != 1) {
            std::cout << "✗ Expected 1 3D face, got " << reader.face3dCount << std::endl;
            std::remove(filename);
            return false;
        }

        std::cout << "✓ 3D Face entity test passed" << std::endl;
    }

    std::remove(filename);
    return true;
}

bool testMultipleEntities() {
    std::cout << "\n=== Test: Multiple Entities ===" << std::endl;

    const char* filename = "test_multiple.dxf";

    // Write multiple entities
    {
        dxfRW dxf(filename);
        class MultiWriter : public TestInterface {
        public:
            virtual void writeEntities() {
                // Multiple points
                for (int i = 0; i < 5; i++) {
                    DRW_Point point;
                    point.basePoint.x = i * 10.0;
                    point.basePoint.y = i * 10.0;
                    point.basePoint.z = 0.0;
                    dxfWriter->writePoint(&point);
                }

                // Multiple lines
                for (int i = 0; i < 3; i++) {
                    DRW_Line line;
                    line.basePoint.x = i * 20.0;
                    line.basePoint.y = 0.0;
                    line.basePoint.z = 0.0;
                    line.secPoint.x = i * 20.0;
                    line.secPoint.y = 50.0;
                    line.secPoint.z = 0.0;
                    dxfWriter->writeLine(&line);
                }

                // Multiple circles
                for (int i = 0; i < 4; i++) {
                    DRW_Circle circle;
                    circle.basePoint.x = i * 30.0;
                    circle.basePoint.y = 100.0;
                    circle.basePoint.z = 0.0;
                    circle.radious = 10.0 + i * 5.0;
                    dxfWriter->writeCircle(&circle);
                }
            }
            dxfRW* dxfWriter;
        };

        MultiWriter writer;
        writer.dxfWriter = &dxf;
        if (!dxf.write(&writer, DRW::AC1015, false)) {
            std::cout << "✗ Failed to write multiple entities" << std::endl;
            return false;
        }
    }

    // Read and verify
    {
        dxfRW dxf(filename);
        TestInterface reader;
        if (!dxf.read(&reader, false)) {
            std::cout << "✗ Failed to read multiple entities" << std::endl;
            std::remove(filename);
            return false;
        }

        if (reader.pointCount != 5 || reader.lineCount != 3 || reader.circleCount != 4) {
            std::cout << "✗ Expected 5 points, 3 lines, 4 circles, got "
                      << reader.pointCount << " points, "
                      << reader.lineCount << " lines, "
                      << reader.circleCount << " circles" << std::endl;
            std::remove(filename);
            return false;
        }

        std::cout << "✓ Multiple entities test passed" << std::endl;
    }

    std::remove(filename);
    return true;
}

// Reads one entity of each type that owns child objects, keeping copies of them
class ChildListReader : public TestInterface {
public:
    DRW_LWPolyline* lwpolyline = nullptr;
    DRW_Polyline* polyline = nullptr;
    DRW_Spline* spline = nullptr;
    DRW_Hatch* hatch = nullptr;
    DRW_Leader* leader = nullptr;

    ~ChildListReader() { clear(); }
    void clear() {
        delete lwpolyline; lwpolyline = nullptr;
        delete polyline; polyline = nullptr;
        delete spline; spline = nullptr;
        delete hatch; hatch = nullptr;
        delete leader; leader = nullptr;
    }
    virtual void addLWPolyline(const DRW_LWPolyline& data) { lwpolyline = new DRW_LWPolyline(data); }
    virtual void addPolyline(const DRW_Polyline& data) { polyline = new DRW_Polyline(data); }
    virtual void addSpline(const DRW_Spline* data) { spline = new DRW_Spline(*data); }
    virtual void addHatch(const DRW_Hatch* data) { hatch = new DRW_Hatch(*data); }
    virtual void addLeader(const DRW_Leader* data) { leader = new DRW_Leader(*data); }

    bool copiesAreIntact() const {
        if (!lwpolyline || !polyline || !spline || !hatch || !leader) return false;
        if (lwpolyline->vertlist.size() != 1 || lwpolyline->vertlist[0]->x != 1.0) return false;
        if (polyline->vertlist.size() != 1 || polyline->vertlist[0]->basePoint.x != 2.0) return false;
        if (spline->controllist.size() != 1 || spline->controllist[0]->x != 3.0) return false;
        if (spline->fitlist.size() != 1 || spline->fitlist[0]->x != 4.0) return false;
        if (leader->vertexlist.size() != 1 || leader->vertexlist[0]->x != 5.0) return false;
        if (hatch->looplist.size() != 2) return false;
        if (hatch->looplist[0]->objlist.size() != 1 || hatch->looplist[1]->objlist.size() != 2) return false;
        const DRW_LWPolyline* boundary = static_cast<DRW_LWPolyline*>(hatch->looplist[0]->objlist[0]);
        if (boundary->vertlist.size() != 1 || boundary->vertlist[0]->x != 6.0) return false;
        const DRW_Spline* edge = static_cast<DRW_Spline*>(hatch->looplist[1]->objlist[1]);
        return edge->controllist.size() == 1 && edge->controllist[0]->x == 9.0;
    }
};

bool testChildObjectsAreReleased() {
    std::cout << "\n=== Test: Child Objects Are Released ===" << std::endl;

    const char* filename = "test_child_objects.dxf";
    {
        std::ofstream out(filename);
        out << "0\nSECTION\n2\nENTITIES\n"
            << "0\nLWPOLYLINE\n90\n1\n10\n1.0\n20\n0.0\n"
            << "0\nPOLYLINE\n0\nVERTEX\n10\n2.0\n20\n0.0\n0\nSEQEND\n"
            << "0\nSPLINE\n10\n3.0\n20\n0.0\n11\n4.0\n21\n0.0\n"
            << "0\nLEADER\n10\n5.0\n20\n0.0\n"
            << "0\nHATCH\n91\n2\n"
            << "92\n2\n93\n1\n10\n6.0\n20\n0.0\n"
            << "92\n0\n93\n2\n"
            << "72\n1\n10\n7.0\n20\n0.0\n11\n8.0\n21\n0.0\n"
            << "72\n4\n94\n1\n95\n0\n96\n1\n10\n9.0\n20\n0.0\n"
            << "0\nENDSEC\n0\nEOF\n";
    }

    bool intact = true;
    long before = 0;
    long after = 0;
    // The first pass absorbs one-time allocations made by the library
    for (int pass = 0; pass < 2; ++pass) {
        before = liveAllocations;
        {
            ChildListReader reader;
            dxfRW dxf(filename);
            intact = dxf.read(&reader, false) && reader.copiesAreIntact() && intact;
        }
        after = liveAllocations;
    }
    std::remove(filename);

    if (!intact) {
        std::cout << "✗ Copied entities do not hold their child objects" << std::endl;
        return false;
    }
    if (after != before) {
        std::cout << "✗ " << (after - before) << " allocations leaked" << std::endl;
        return false;
    }

    std::cout << "✓ Child objects release test passed" << std::endl;
    return true;
}

// Assignment has to copy the extended data, as the copy constructor does
template <class T>
static bool assignsOwnExtData() {
    T source, target;
    source.extData.push_back(new DRW_Variant(1000, UTF8STRING("source")));
    target.extData.push_back(new DRW_Variant(1070, 1));
    target = source;
    T& self = target;
    target = self;
    return target.extData.size() == 1 && target.extData[0] != source.extData[0]
        && *target.extData[0]->content.s == "source";
}

bool testAssignment() {
    std::cout << "\n=== Test: Copy Assignment ===" << std::endl;

    long before = liveAllocations;
    bool ok = assignsOwnExtData<DRW_Point>() && assignsOwnExtData<DRW_Layer>();

    {
        DRW_Point source, target;
        source.layer = "A";
        source.colorName = "red";
        source.color = 1;
        std::list<DRW_Variant> group(1, DRW_Variant(1000, UTF8STRING("app")));
        source.appData.push_back(group);
        target.appData.push_back(group);
        target = source;
        // appData elements are assigned in place and must point to themselves
        const DRW_Variant& copied = target.appData.front().front();
        ok = ok && target.layer == "A" && target.colorName == "red"
            && target.color == 1
            && copied.content.s != source.appData.front().front().content.s;
    }

    if (!ok || liveAllocations != before) {
        std::cout << "✗ Assigned objects share or leak data" << std::endl;
        return false;
    }
    std::cout << "✓ Assigned objects own their data" << std::endl;
    return true;
}

// Copy construction has to keep everything that assignment keeps
bool testCopyConstruction() {
    std::cout << "\n=== Test: Copy Construction ===" << std::endl;

    DRW_Point source;
    source.colorName = "red";
    source.proxyGraphics = "proxy";
    source.appData.push_back(
        std::list<DRW_Variant>(1, DRW_Variant(1000, UTF8STRING("app"))));
    DRW_Point copy(source);

    if (copy.colorName != "red" || copy.proxyGraphics != "proxy"
        || copy.appData.size() != 1
        || *copy.appData.front().front().content.s != "app") {
        std::cout << "✗ The copy lost data" << std::endl;
        return false;
    }
    std::cout << "✓ The copy keeps the data" << std::endl;
    return true;
}

int main(int argc, char* argv[]) {
    std::cout << "libdxfrw Entity Tests" << std::endl;
    std::cout << "=====================" << std::endl;

    int failedTests = 0;
    int totalTests = 0;

    totalTests++;
    if (!testAssignment()) failedTests++;

    totalTests++;
    if (!testCopyConstruction()) failedTests++;

    totalTests++;
    if (!testArcEntity()) failedTests++;

    totalTests++;
    if (!testEllipseEntity()) failedTests++;

    totalTests++;
    if (!testRayAndXlineEntities()) failedTests++;

    totalTests++;
    if (!testTraceAndSolidEntities()) failedTests++;

    totalTests++;
    if (!test3DFaceEntity()) failedTests++;

    totalTests++;
    if (!testMultipleEntities()) failedTests++;

    totalTests++;
    if (!testChildObjectsAreReleased()) failedTests++;

    std::cout << "\n=====================" << std::endl;
    std::cout << "Tests: " << (totalTests - failedTests) << "/" << totalTests << " passed" << std::endl;

    if (failedTests > 0) {
        std::cout << "✗ " << failedTests << " test(s) failed" << std::endl;
        return 1;
    } else {
        std::cout << "✓ All entity tests passed!" << std::endl;
        return 0;
    }
}
