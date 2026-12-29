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
#include <cstring>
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
    void nameReferences() {
        nameDimstyleReferences();
    }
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

struct DimstyleProbe : public DRW_Dimstyle {
    using DRW_Dimstyle::parseDwg;
    using DRW_Dimstyle::dimtxstyH;
    using DRW_Dimstyle::dimldrblkH;
    using DRW_Dimstyle::dimblkH;
    using DRW_Dimstyle::dimblk1H;
    using DRW_Dimstyle::dimblk2H;
};

static void rawShort(BitWriter& w, duint16 v) {
    w.bits(v & 0xFF, 8);
    w.bits(v >> 8, 8);
}
static void bitShort(BitWriter& w, int v) {
    w.bits(0, 2);
    rawShort(w, static_cast<duint16>(v));
}
static void bitDouble(BitWriter& w, double v) {
    unsigned char raw[8];
    std::memcpy(raw, &v, 8);    // the test runs on little endian machines
    w.bits(0, 2);
    for (int i = 0; i < 8; ++i)
        w.bits(raw[i], 8);
}
// TV up to R2004, TU from R2007 on
static void text(BitWriter& w, DRW::Version version, const std::string& t) {
    bitShort(w, static_cast<int>(t.size()));
    for (char c : t) {
        w.bits(static_cast<unsigned char>(c), 8);
        if (version > DRW::AC1018)
            w.bits(0, 8);
    }
}
static void color(BitWriter& w, DRW::Version version, int index) {
    bitShort(w, version < DRW::AC1018 ? index : 0);
    if (version >= DRW::AC1018) {
        w.bitLong(static_cast<dint32>(0xC3000000u | index));
        w.bits(0, 8);
    }
}
static void handleRef(BitWriter& w, int ref) {
    w.bits(0x51, 8);    // hard pointer, one byte
    w.bits(ref, 8);
}

// A DIMSTYLE object with a different value in every field, laid out as in the
// Open Design Specification. endOfData is the object size in bits, which the
// caller learns from a first pass.
static BitWriter dimstyleObject(DRW::Version v, duint32 endOfData,
                                duint32* sizeInBits, duint32* handleBits) {
    const bool r14 = v < DRW::AC1015;
    BitWriter w, str;
    BitWriter& strings = v > DRW::AC1018 ? str : w;

    if (v > DRW::AC1021) {          // object type
        w.bits(0, 2); w.bits(69, 8);
    } else {
        bitShort(w, 69);
    }
    if (v > DRW::AC1014 && v < DRW::AC1024)
        w.rawLong(endOfData);
    w.bits(1, 8); w.bits(7, 8);     // handle
    w.zero();                       // extended data size
    if (r14)
        w.rawLong(endOfData);
    w.bitLong(1);                   // reactors
    if (v > DRW::AC1015)
        w.bits(0, 1);               // has an extension dictionary
    if (v > DRW::AC1024)
        w.bits(0, 1);               // no binary data

    text(strings, v, "custom");     // name
    if (v < DRW::AC1021) {
        w.bits(1, 1);               // referenced
        w.zero();                   // xref index
        w.bits(1, 1);               // xref dependent
    } else {
        bitShort(w, 256);           // xref dependent
    }

    if (r14) {
        const int bits1[] = {1, 0, 1, 0, 1, 1, 1, 0, 1, 0, 1}; // tol..soxd
        for (int b : bits1)
            w.bits(b, 1);
        w.bits(3, 8);               // altd
        w.bits(8, 8);               // zin
        w.bits(1, 1); w.bits(0, 1); // sd1, sd2
        const int chars[] = {2, 4, 5};      // tolj, just, fit
        for (int c : chars)
            w.bits(c, 8);
        w.bits(1, 1);               // upt
        const int chars2[] = {6, 7, 9, 11}; // tzin, altz, alttz, tad
        for (int c : chars2)
            w.bits(c, 8);
        const int shorts[] = {12, 13, 14, 15, 16, 17}; // unit .. alttd
        for (int i : shorts)
            bitShort(w, i);
        for (int i = 40; i <= 48; ++i)
            bitDouble(w, i + 0.5);  // scale .. tm
        for (int i = 140; i <= 147; ++i)
            bitDouble(w, i + 0.5);  // txt .. gap
        const char* names[] = {"post", "apost", "blk", "blk1", "blk2"};
        for (const char* n : names)
            text(strings, v, n);
        color(w, v, 21); color(w, v, 22); color(w, v, 23);
    } else {
        text(strings, v, "post");
        text(strings, v, "apost");
        for (int i = 40; i <= 48; ++i)
            bitDouble(w, i + 0.5);  // scale .. tm
        if (v > DRW::AC1018) {
            bitDouble(w, 49.5);     // fxl
            bitDouble(w, 50.5);     // jog angle
            bitShort(w, 1);         // text fill
            color(w, v, 9);         // text fill color
        }
        const int bits1[] = {1, 0, 1, 0, 1, 1}; // tol .. se2
        for (int b : bits1)
            w.bits(b, 1);
        bitShort(w, 11); bitShort(w, 8); bitShort(w, 3); // tad, zin, azin
        if (v > DRW::AC1018)
            bitShort(w, 1);         // arc symbol
        for (int i = 140; i <= 147; ++i)
            bitDouble(w, i + 0.5);  // txt .. gap
        bitDouble(w, 148.5);        // altrnd
        w.bits(1, 1);               // alt
        bitShort(w, 24);            // altd
        w.bits(0, 1); w.bits(1, 1); w.bits(0, 1); w.bits(1, 1); // tofl..soxd
        color(w, v, 21); color(w, v, 22); color(w, v, 23);
        // adec, dec, tdec, altu, alttd, aunit, frac, lunit, dsep, tmove, just
        const int shorts[] = {31, 32, 33, 34, 35, 36, 37, 38, ',', 39, 4};
        for (int i : shorts)
            bitShort(w, i);
        w.bits(1, 1); w.bits(0, 1); // sd1, sd2
        const int shorts2[] = {2, 6, 7, 9};     // tolj, tzin, altz, alttz
        for (int i : shorts2)
            bitShort(w, i);
        w.bits(1, 1);               // upt
        bitShort(w, 5);             // fit
        if (v > DRW::AC1018)
            w.bits(1, 1);           // fxlon
        if (v > DRW::AC1021) {
            w.bits(0, 1);           // text direction
            bitDouble(w, 1.5); text(strings, v, "mzs");
            bitDouble(w, 2.5); text(strings, v, "mzs2");
        }
        bitShort(w, 25); bitShort(w, 30);       // lwd, lwe
    }
    w.bits(1, 1);                   // bit 0 of the flags

    if (v > DRW::AC1018) {          // string stream: text, its size, a set bit
        const int count = str.used;
        for (int i = 0; i < count; ++i)
            w.bits((str.data[i / 8] >> (7 - i % 8)) & 1, 1);
        rawShort(w, static_cast<duint16>(count));
        w.bits(1, 1);
    }
    *sizeInBits = w.used;

    handleRef(w, 2);                // control object
    handleRef(w, 3);                // reactor
    handleRef(w, 4);                // extension dictionary
    handleRef(w, 5);                // xref block
    handleRef(w, 0x11);             // text style
    if (!r14) {
        for (int ref = 0x12; ref <= 0x15; ++ref)
            handleRef(w, ref);      // arrow blocks
    }
    if (v > DRW::AC1018) {
        for (int ref = 0x16; ref <= 0x18; ++ref)
            handleRef(w, ref);      // line types
    }
    *handleBits = static_cast<duint32>(w.data.size() * 8) - *sizeInBits;
    return w;
}

static void testDimstyle(DRW::Version v, const std::string& release) {
    duint32 sizeInBits = 0;
    duint32 handleBits = 0;
    dimstyleObject(v, 0, &sizeInBits, &handleBits);
    BitWriter w = dimstyleObject(v, sizeInBits, &sizeInBits, &handleBits);

    DimstyleProbe d;
    dwgBuffer buf(w.data.data(), w.data.size());
    DRW_TextCodec codec;
    codec.setVersion(v, false);
    if (v > DRW::AC1018)        // as the readers do
        codec.setCodePage("UTF-16", false);
    buf.decoder = &codec;
    bool ok = d.parseDwg(v, &buf, handleBits);
    const bool r14 = v < DRW::AC1015;

    std::vector<std::string> wrong;
#define CHECK(field, value) if (!(d.field == value)) wrong.push_back(#field)
    CHECK(name, "custom");
    CHECK(flags, (64 | 16 | 1) - (v < DRW::AC1021 ? 0 : 64));
    CHECK(dimscale, 40.5); CHECK(dimasz, 41.5); CHECK(dimexo, 42.5);
    CHECK(dimdli, 43.5); CHECK(dimexe, 44.5); CHECK(dimrnd, 45.5);
    CHECK(dimdle, 46.5); CHECK(dimtp, 47.5); CHECK(dimtm, 48.5);
    CHECK(dimtxt, 140.5); CHECK(dimcen, 141.5); CHECK(dimtsz, 142.5);
    CHECK(dimaltf, 143.5); CHECK(dimlfac, 144.5); CHECK(dimtvp, 145.5);
    CHECK(dimtfac, 146.5); CHECK(dimgap, 147.5);
    CHECK(dimpost, "post"); CHECK(dimapost, "apost");
    CHECK(dimtol, 1); CHECK(dimlim, 0); CHECK(dimtih, 1); CHECK(dimtoh, 0);
    CHECK(dimse1, 1); CHECK(dimse2, 1);
    CHECK(dimclrd, 21); CHECK(dimclre, 22); CHECK(dimclrt, 23);
    CHECK(dimsd1, 1); CHECK(dimsd2, 0); CHECK(dimupt, 1);
    CHECK(dimtxstyH, 0x11u);
    if (r14) {
        CHECK(dimalt, 1); CHECK(dimtofl, 0); CHECK(dimsah, 1);
        CHECK(dimtix, 0); CHECK(dimsoxd, 1);
        CHECK(dimaltd, 3); CHECK(dimzin, 8); CHECK(dimtolj, 2);
        CHECK(dimjust, 4); CHECK(dimfit, 5); CHECK(dimtzin, 6);
        CHECK(dimaltz, 7); CHECK(dimaltttz, 9); CHECK(dimtad, 11);
        CHECK(dimunit, 12); CHECK(dimaunit, 13); CHECK(dimdec, 14);
        CHECK(dimtdec, 15); CHECK(dimaltu, 16); CHECK(dimalttd, 17);
        CHECK(dimblk, "blk"); CHECK(dimblk1, "blk1"); CHECK(dimblk2, "blk2");
    } else {
        CHECK(dimtad, 11); CHECK(dimzin, 8); CHECK(dimazin, 3);
        CHECK(dimaltrnd, 148.5); CHECK(dimalt, 1); CHECK(dimaltd, 24);
        CHECK(dimtofl, 0); CHECK(dimsah, 1); CHECK(dimtix, 0);
        CHECK(dimsoxd, 1);
        CHECK(dimadec, 31); CHECK(dimdec, 32); CHECK(dimtdec, 33);
        CHECK(dimaltu, 34); CHECK(dimalttd, 35); CHECK(dimaunit, 36);
        CHECK(dimfrac, 37); CHECK(dimlunit, 38); CHECK(dimdsep, ',');
        CHECK(dimtmove, 39); CHECK(dimjust, 4); CHECK(dimtolj, 2);
        CHECK(dimtzin, 6); CHECK(dimaltz, 7); CHECK(dimaltttz, 9);
        CHECK(dimfit, 5); CHECK(dimatfit, 5);
        CHECK(dimlwd, 25); CHECK(dimlwe, 30);
        CHECK(dimldrblkH, 0x12u); CHECK(dimblkH, 0x13u);
        CHECK(dimblk1H, 0x14u); CHECK(dimblk2H, 0x15u);
    }
    if (v > DRW::AC1018) {
        CHECK(dimfxl, 49.5); CHECK(dimfxlon, 1);
    }
#undef CHECK
    for (const std::string& field : wrong)
        std::cout << release << " dimstyle field " << field << std::endl;
    expect((release + " dimstyle").c_str(), ok && wrong.empty());
}

// The handles of a DIMSTYLE are given to callers as names, as in DXF files.
static void testDimstyleNames() {
    std::ifstream stream;
    ChainReader reader(&stream);
    // the reader owns and deletes the table entries
    DRW_Textstyle* style = new DRW_Textstyle();
    style->name = "notes";
    reader.stylemap[0x11] = style;
    DRW_Block_Record* block = new DRW_Block_Record();
    block->name = "_Dot";
    reader.blockRecordmap[0x13] = block;

    DimstyleProbe* dim = new DimstyleProbe();
    dim->dimtxstyH = 0x11;
    dim->dimblkH = 0x13;
    dim->dimblk1 = "kept";      // R14 stores this one as a name
    reader.dimstylemap[1] = dim;
    reader.nameReferences();

    expect("dimstyle text style and arrow block names",
           dim->dimtxsty == "notes" && dim->dimblk == "_Dot"
           && dim->dimblk1 == "kept" && dim->dimldrblk.empty());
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
    // newest first: see the static version in DRW_TextCodec::setCodePage
    testDimstyle(DRW::AC1027, "R2013");
    testDimstyle(DRW::AC1024, "R2010");
    testDimstyle(DRW::AC1021, "R2007");
    testDimstyle(DRW::AC1018, "R2004");
    testDimstyle(DRW::AC1015, "R2000");
    testDimstyle(DRW::AC1014, "R14");
    testDimstyleNames();
    testBigEndianShort();

    std::cout << "Tests: " << totalTests - failedTests << "/" << totalTests
              << " passed" << std::endl;
    return failedTests == 0 ? 0 : 1;
}
