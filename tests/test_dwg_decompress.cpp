/******************************************************************************
**  libDXFrw - DWG Decompressor Tests                                        **
**                                                                           **
**  Copyright (C) 2026 libdxfrw contributors                                 **
**                                                                           **
**  This library is free software, licensed under the terms of the GNU       **
**  General Public License as published by the Free Software Foundation,     **
**  either version 2 of the License, or (at your option) any later version.  **
**  You should have received a copy of the GNU General Public License        **
**  along with this program.  If not, see <http://www.gnu.org/licenses/>.    **
******************************************************************************/

/**
 * Tests for the R2004 (AC1018) and R2007 (AC1021) DWG decompressors, and for
 * element counts in R2000 (AC1015) and R2004 entities.
 *
 * Every case checks the whole output buffer: the expected bytes, followed by
 * untouched filler up to and including a guard area past dsize. The input is
 * followed by bytes that must never be used, so that reads past csize change
 * the output.
 */

#include "drw_entities.h"
#include "intern/dwgbuffer.h"
#include "intern/dwgreader15.h"
#include "intern/dwgutil.h"
#include "test_interface.h"
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

typedef std::vector<duint8> Bytes;

static const duint8 UNTOUCHED = 0xCC;
static const size_t GUARD = 16;

static int totalTests = 0;
static int failedTests = 0;

static Bytes bytes(const std::string& s) {
    return Bytes(s.begin(), s.end());
}

static void check(const char* name, int version, const Bytes& input,
                  duint32 dsize, const Bytes& expected) {
    Bytes in(input);
    in.insert(in.end(), 32, 0xEE);
    Bytes out(dsize + GUARD, UNTOUCHED);
    duint32 csize = static_cast<duint32>(input.size());

    std::cout << name << ": " << std::flush;
    if (version == 18) {
        dwgCompressor comp;
        comp.decompress18(&in[0], &out[0], csize, dsize);
    } else {
        dwgCompressor::decompress21(&in[0], &out[0], csize, dsize);
    }

    Bytes want(expected);
    want.resize(out.size(), UNTOUCHED);
    totalTests++;
    if (out == want) {
        std::cout << "passed" << std::endl;
    } else {
        failedTests++;
        size_t i = 0;
        while (out[i] == want[i])
            i++;
        std::cout << "FAILED at output byte " << i << " (dsize " << dsize
                  << "): expected " << int(want[i]) << ", got " << int(out[i])
                  << std::endl;
    }
}

static void testValid18() {
    // 4 literals, overlapping back reference plus 2 literals, short back
    // reference, end of stream
    const duint8 in[] = {0x01, 'A', 'B', 'C', 'D',
                         0x7E, 0x00, 'x', 'y',
                         0x22, 0x04, 0x00,
                         0x11, 0x00, 0x00};
    check("18 literals and offsets", 18, Bytes(in, in + sizeof(in)), 16,
          bytes("ABCDABCDABxyxyxy"));

    // extended literal length (20) and extended back reference length (293)
    Bytes ext(1, 0x00);
    ext.push_back(0x02);
    Bytes lit = bytes("abcdefghijklmnopqrst");
    ext.insert(ext.end(), lit.begin(), lit.end());
    const duint8 tail[] = {0x20, 0x00, 0x05, 0x4C, 0x00, 0x11, 0x00, 0x00};
    ext.insert(ext.end(), tail, tail + sizeof(tail));
    Bytes want;
    for (size_t i = 0; i < 313; ++i)
        want.push_back(lit[i % lit.size()]);
    check("18 extended lengths", 18, ext, 313, want);
}

static void testValid21() {
    // 8 literals, back reference of 4 at offset 8, 2 literals (stored reversed)
    const duint8 in[] = {0x00, 'A', 'B', 'C', 'D', 'E', 'F', 'G', 'H',
                         0x47, 0x02, 'x', 'y'};
    check("21 literals and offsets", 21, Bytes(in, in + sizeof(in)), 14,
          bytes("ABCDEFGHABCDyx"));

    // a 7 byte literal chunk writes 7 bytes, in the order 6,5,1,2,3,4,0
    const duint8 seven[] = {0x20, 0x00, 0x00, 0x07, 1, 2, 3, 4, 5, 6, 7};
    const duint8 swapped[] = {7, 6, 2, 3, 4, 5, 1};
    check("21 7 byte literal chunk", 21, Bytes(seven, seven + sizeof(seven)), 7,
          Bytes(swapped, swapped + sizeof(swapped)));
}

static void testCorrupted18() {
    const duint8 first[] = {0x0F, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10,
                            11, 12, 13, 14, 15, 16, 17, 18, 0x11};
    check("18 first literals exceed output", 18,
          Bytes(first, first + sizeof(first)), 4, Bytes(first + 1, first + 5));

    const duint8 mid[] = {0x01, 1, 2, 3, 4, 0x43, 0x00, 5, 6, 7, 0x11};
    const duint8 midWant[] = {1, 2, 3, 4, 4, 4};
    check("18 back reference and literals exceed output", 18,
          Bytes(mid, mid + sizeof(mid)), 6, Bytes(midWant, midWant + 6));

    const duint8 full[] = {0x01, 1, 2, 3, 4, 0x41, 0x00, 9, 0x11};
    check("18 back reference after output is full", 18,
          Bytes(full, full + sizeof(full)), 4, Bytes(full + 1, full + 5));

    const duint8 shortIn[] = {0x0F, 1, 2, 3};
    check("18 truncated literals", 18, Bytes(shortIn, shortIn + 4), 32,
          Bytes(shortIn + 1, shortIn + 4));

    check("18 truncated literal length", 18, Bytes(3, 0x00), 512, Bytes());
    check("18 empty input", 18, Bytes(), 16, Bytes());
    check("18 one byte input", 18, Bytes(1, 0x11), 16, Bytes());
}

static void testCorrupted21() {
    Bytes over(21, 7);
    over[0] = 0x0C; // 20 literals
    check("21 literals exceed output", 21, over, 8, Bytes());

    const duint8 past[] = {0x08, 1, 2}; // 16 literals, 2 available
    check("21 literals exceed input", 21, Bytes(past, past + 3), 64, Bytes());

    check("21 stream ends after literals", 21, bytes(std::string("\0ABCDEFGH", 9)),
          64, bytes("ABCDEFGH"));

    check("21 empty input", 21, Bytes(), 16, Bytes());
}

// Back references before the start of the output. Without the bounds checks
// these read about 4 GB past the buffer and crash, so they run last.
static void testBadOffset18() {
    const duint8 equal[] = {0x01, 1, 2, 3, 4, 0x21, 0x10, 0x00, 0x11};
    check("18 offset one before output start", 18,
          Bytes(equal, equal + sizeof(equal)), 64, Bytes(equal + 1, equal + 5));

    const duint8 far[] = {0x01, 1, 2, 3, 4, 0x21, 0x00, 0x3F, 0x11, 0x00, 0x00};
    check("18 offset far before output start", 18,
          Bytes(far, far + sizeof(far)), 64, Bytes(far + 1, far + 5));
}

// Writes the bit-coded values of a DWG object, most significant bit first.
struct BitWriter {
    Bytes data;
    int used = 0;

    void bits(unsigned value, int count) {
        while (count-- > 0) {
            if (used % 8 == 0)
                data.push_back(0);
            data.back() |= ((value >> count) & 1) << (7 - used % 8);
            ++used;
        }
    }
    void rawLong(duint32 v) {
        for (int i = 0; i < 4; ++i)
            bits((v >> (8 * i)) & 0xFF, 8);
    }
    void zero() { bits(2, 2); }              // BS, BL or BD with value 0
    void bitLong(dint32 v) { bits(0, 2); rawLong(v); }
};

// Common data of an AC1015 entity, up to where its own fields start.
static BitWriter entityHeader(int type = 0, int handle = 0, bool noLinks = true) {
    BitWriter w;
    w.bits(1, 2);       // object type, one byte
    w.bits(type, 8);
    w.rawLong(0);       // object size
    w.bits(1, 8);       // handle, one byte
    w.bits(handle, 8);
    w.zero();           // extended data size
    w.bits(0, 1);       // graphics flag
    w.bits(0, 2);       // entity mode
    w.zero();           // reactors
    w.bits(noLinks, 1); // no links
    w.zero();           // color
    w.zero();           // line type scale
    w.bits(0, 4);       // line type and plot style flags
    w.zero();           // invisibility
    w.bits(0, 8);       // line weight
    return w;
}

// The same for an AC1018 entity.
static BitWriter entityHeader18() {
    BitWriter w;
    w.zero();           // object type
    w.rawLong(0);       // object size
    w.bits(0, 8);       // handle
    w.zero();           // extended data size
    w.bits(0, 1);       // graphics flag
    w.bits(0, 2);       // entity mode
    w.zero();           // reactors
    w.bits(1, 1);       // no extension dictionary
    w.zero();           // color
    w.zero();           // line type scale
    w.bits(0, 4);       // line type and plot style flags
    w.zero();           // invisibility
    w.bits(0, 8);       // line weight
    return w;
}

struct InsertProbe : public DRW_Insert {
    using DRW_Insert::parseDwg;
};

struct LWPolylineProbe : public DRW_LWPolyline {
    using DRW_LWPolyline::parseDwg;
};

struct SplineProbe : public DRW_Spline {
    using DRW_Spline::parseDwg;
};

static void expect(const char* name, bool ok) {
    ++totalTests;
    if (!ok) {
        ++failedTests;
        std::cout << "\u2717 " << name << std::endl;
    }
}

// A count larger than the data left can hold must fail the entity before any
// element is read; a negative one must not reach vector::reserve.
static void testElementCounts() {
    const dint32 counts[] = { -1, 100000 };
    for (dint32 count : counts) {
        BitWriter w = entityHeader();
        w.zero();               // flags
        w.bitLong(count);       // vertices
        LWPolylineProbe pline;
        dwgBuffer buf(w.data.data(), w.data.size());
        bool parsed = pline.parseDwg(DRW::AC1015, &buf);
        expect("lwpolyline vertex count", !parsed && pline.vertlist.empty());

        BitWriter s = entityHeader();
        s.bits(1, 2);           // scenario 1
        s.bits(1, 8);
        s.zero();               // degree
        s.bits(0, 3);           // rational, closed, periodic
        s.zero();               // knot tolerance
        s.zero();               // control point tolerance
        s.bitLong(count);       // knots
        s.zero();               // control points
        s.bits(0, 1);           // weight
        SplineProbe spline;
        dwgBuffer sbuf(s.data.data(), s.data.size());
        parsed = spline.parseDwg(DRW::AC1015, &sbuf);
        expect("spline knot count", !parsed && spline.knotslist.empty());
    }
}

// An INSERT may own more attributes than fit in a byte.
static void testManyAttributes() {
    BitWriter w = entityHeader18();
    w.zero(); w.zero(); w.zero();   // insertion point
    w.bits(3, 2);                   // unit scale
    w.zero();                       // angle
    w.zero(); w.zero(); w.zero();   // extrusion
    w.bits(1, 1);                   // has attributes
    w.bitLong(300);
    w.data.resize(w.data.size() + 400, 0);  // null handles
    InsertProbe insert;
    dwgBuffer buf(w.data.data(), w.data.size());
    expect("insert with 300 attributes", insert.parseDwg(DRW::AC1018, &buf));
}

struct PolylineProbe : public DRW_Polyline {
    using DRW_Polyline::parseDwg;
};

class ChainReader : public dwgReader15 {
public:
    ChainReader(std::ifstream* stream) : dwgReader15(stream, NULL) {
        version = DRW::AC1015;
    }
    bool readVertices(DRW_Polyline& pline) {
        return readPlineVertex(pline, fileBuf);
    }
    // Reads the entity at loc and returns the handle its chain continues with
    duint32 readEntity(duint32 loc, DRW_Interface& intfa) {
        objHandle obj(0, 1, loc);
        readDwgEntity(fileBuf, obj, intfa);
        return nextEntLink;
    }
};

// Appends an object with its size in front and returns where it starts.
static duint32 addObject(Bytes& file, const BitWriter& w) {
    duint32 loc = static_cast<duint32>(file.size());
    file.push_back(w.data.size() & 0xFF);
    file.push_back(w.data.size() >> 8);
    file.insert(file.end(), w.data.begin(), w.data.end());
    return loc;
}

// A vertex chain whose entities are all missing has to end.
static void testMissingChainEntities() {
    BitWriter w = entityHeader();
    w.bits(0, 8);                   // owner
    w.bits(0, 8);                   // extension dictionary
    w.bits(0, 8);                   // layer
    w.bits(0x51, 8); w.bits(1, 8);  // first vertex
    w.bits(0x51, 8); w.bits(2, 8);  // last vertex
    w.bits(0, 8);                   // SEQEND
    PolylineProbe pline;
    dwgBuffer buf(w.data.data(), w.data.size());
    expect("polyline with two vertex handles",
           pline.parseDwg(DRW::AC1015, &buf));

    std::ifstream stream;
    ChainReader reader(&stream);
    expect("missing vertices end the chain", !reader.readVertices(pline));
}

// A first byte of 0x80 or more must not be shifted as a negative value.
static void testBigEndianShort() {
    duint8 data[] = { 0x80, 0x01, 0xFF, 0xFE };
    dwgBuffer buf(data, sizeof(data));
    expect("big-endian short 0x8001", buf.getBERawShort16() == 0x8001);
    expect("big-endian short 0xFFFE", buf.getBERawShort16() == 0xFFFE);
}

// Reading the vertices of a polyline must not change which entity follows the
// polyline in its block.
static void testLinkAfterPolyline() {
    Bytes file;

    BitWriter p = entityHeader(15, 1, false);   // POLYLINE 2D
    p.zero(); p.zero();             // flags, curve type
    p.zero(); p.zero();             // start and end width
    p.bits(1, 1);                   // thickness
    p.zero();                       // elevation
    p.bits(1, 1);                   // extrusion
    p.bits(0, 8);                   // owner
    p.bits(0, 8);                   // extension dictionary
    p.bits(0x41, 8); p.bits(0, 8);  // previous entity
    p.bits(0x41, 8); p.bits(4, 8);  // next entity
    p.bits(0, 8);                   // layer
    p.bits(0x51, 8); p.bits(2, 8);  // first vertex
    p.bits(0x51, 8); p.bits(2, 8);  // last vertex
    p.bits(0x31, 8); p.bits(3, 8);  // SEQEND
    duint32 polylineLoc = addObject(file, p);

    BitWriter v = entityHeader(10, 2);          // VERTEX 2D
    v.bits(0, 8);                   // flags
    v.zero(); v.zero(); v.zero();   // point
    v.zero(); v.zero();             // start and end width
    v.zero(); v.zero();             // bulge, tangent
    v.bits(0, 8);                   // owner
    v.bits(0, 8);                   // extension dictionary
    v.bits(0, 8);                   // layer
    duint32 vertexLoc = addObject(file, v);

    const char* name = "test_dwg_chain.bin";
    std::ofstream(name, std::ios::binary)
        .write(reinterpret_cast<const char*>(&file[0]), file.size());
    {
        std::ifstream stream(name, std::ios::binary);
        ChainReader reader(&stream);
        reader.ObjectMap[2] = objHandle(0, 2, vertexLoc);
        TestInterface intfa;
        duint32 next = reader.readEntity(polylineLoc, intfa);
        expect("polyline read with its vertex",
               intfa.polylineCount == 1 && reader.ObjectMap.empty());
        expect("chain continues after the polyline", next == 4);
    }
    std::remove(name);
}

int main() {
    std::cout << "libdxfrw DWG Decompressor Tests" << std::endl;

    testValid18();
    testValid21();
    testCorrupted18();
    testCorrupted21();
    testBadOffset18();
    testElementCounts();
    testManyAttributes();
    testMissingChainEntities();
    testLinkAfterPolyline();
    testBigEndianShort();

    std::cout << "Tests: " << totalTests - failedTests << "/" << totalTests
              << " passed" << std::endl;
    return failedTests == 0 ? 0 : 1;
}
