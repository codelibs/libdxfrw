/******************************************************************************
**  libDXFrw - Table Objects Tests (Layers, LineTypes, etc.)               **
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
#include <cstdlib>
#include <fstream>

bool testLayerDefinitions() {
    std::cout << "\n=== Test: Layer Definitions ===" << std::endl;

    const char* filename = "test_layers.dxf";

    // Write layers
    {
        dxfRW dxf(filename);
        class LayerWriter : public TestInterface {
        public:
            virtual void writeLayers() {
                // Layer 0 (default layer)
                DRW_Layer layer0;
                layer0.name = "0";
                layer0.color = 7;  // White
                layer0.lWeight = DRW_LW_Conv::width00;
                dxfWriter->writeLayer(&layer0);

                // Construction layer
                DRW_Layer construction;
                construction.name = "Construction";
                construction.color = 8;  // Dark gray
                construction.lineType = "DASHED";
                construction.lWeight = DRW_LW_Conv::width01;
                dxfWriter->writeLayer(&construction);

                // Dimension layer
                DRW_Layer dimensions;
                dimensions.name = "Dimensions";
                dimensions.color = 1;  // Red
                dimensions.lineType = "CONTINUOUS";
                dimensions.lWeight = DRW_LW_Conv::width02;
                dxfWriter->writeLayer(&dimensions);

                // Hidden layer
                DRW_Layer hidden;
                hidden.name = "Hidden";
                hidden.color = 9;
                hidden.lineType = "HIDDEN";
                hidden.flags = 1;  // Frozen
                hidden.lWeight = DRW_LW_Conv::width03;
                dxfWriter->writeLayer(&hidden);
            }

            virtual void writeEntities() {
                // Add a line on layer "Construction"
                DRW_Line line;
                line.basePoint.x = 0.0;
                line.basePoint.y = 0.0;
                line.basePoint.z = 0.0;
                line.secPoint.x = 100.0;
                line.secPoint.y = 100.0;
                line.secPoint.z = 0.0;
                line.layer = "Construction";
                line.color = 256;  // ByLayer
                dxfWriter->writeLine(&line);
            }

            dxfRW* dxfWriter;
        };

        LayerWriter writer;
        writer.dxfWriter = &dxf;
        if (!dxf.write(&writer, DRW::AC1015, false)) {
            std::cout << "✗ Failed to write layers" << std::endl;
            return false;
        }
    }

    // Read and verify
    {
        dxfRW dxf(filename);
        TestInterface reader;
        if (!dxf.read(&reader, false)) {
            std::cout << "✗ Failed to read layers" << std::endl;
            std::remove(filename);
            return false;
        }

        if (reader.layerCount < 3) {  // At least 3 custom layers
            std::cout << "✗ Expected at least 3 layers, got " << reader.layerCount << std::endl;
            std::remove(filename);
            return false;
        }

        std::cout << "✓ Layer definitions test passed (" << reader.layerCount << " layers)" << std::endl;
    }

    std::remove(filename);
    return true;
}

bool testLineTypes() {
    std::cout << "\n=== Test: Line Type Definitions ===" << std::endl;

    const char* filename = "test_linetypes.dxf";

    // Write line types
    {
        dxfRW dxf(filename);
        class LineTypeWriter : public TestInterface {
        public:
            virtual void writeLTypes() {
                // Continuous (standard)
                DRW_LType continuous;
                continuous.name = "CONTINUOUS";
                continuous.desc = "Solid line";
                dxfWriter->writeLineType(&continuous);

                // Dashed
                DRW_LType dashed;
                dashed.name = "DASHED";
                dashed.desc = "Dashed line";
                dashed.path.push_back(0.5);   // dash
                dashed.path.push_back(-0.25); // gap
                dxfWriter->writeLineType(&dashed);

                // Dotted
                DRW_LType dotted;
                dotted.name = "DOTTED";
                dotted.desc = "Dotted line";
                dotted.path.push_back(0.0);   // dot
                dotted.path.push_back(-0.25); // gap
                dxfWriter->writeLineType(&dotted);
            }

            virtual void writeEntities() {
                // Line with dashed linetype
                DRW_Line line;
                line.basePoint.x = 0.0;
                line.basePoint.y = 0.0;
                line.basePoint.z = 0.0;
                line.secPoint.x = 100.0;
                line.secPoint.y = 0.0;
                line.secPoint.z = 0.0;
                line.lineType = "DASHED";
                dxfWriter->writeLine(&line);
            }

            dxfRW* dxfWriter;
        };

        LineTypeWriter writer;
        writer.dxfWriter = &dxf;
        if (!dxf.write(&writer, DRW::AC1015, false)) {
            std::cout << "✗ Failed to write line types" << std::endl;
            return false;
        }
    }

    // Read and verify
    {
        dxfRW dxf(filename);
        TestInterface reader;
        if (!dxf.read(&reader, false)) {
            std::cout << "✗ Failed to read line types" << std::endl;
            std::remove(filename);
            return false;
        }

        if (reader.ltypeCount < 2) {  // At least 2 line types
            std::cout << "✗ Expected at least 2 line types, got " << reader.ltypeCount << std::endl;
            std::remove(filename);
            return false;
        }

        std::cout << "✓ Line type definitions test passed (" << reader.ltypeCount << " line types)" << std::endl;
    }

    std::remove(filename);
    return true;
}

bool testLayersAndLineTypes() {
    std::cout << "\n=== Test: Layers and Line Types Together ===" << std::endl;

    const char* filename = "test_layers_linetypes.dxf";

    // Write both layers and line types
    {
        dxfRW dxf(filename);
        class LayerLineTypeWriter : public TestInterface {
        public:
            virtual void writeLayers() {
                DRW_Layer layer1;
                layer1.name = "Outline";
                layer1.color = 1;  // Red
                layer1.lineType = "CONTINUOUS";
                dxfWriter->writeLayer(&layer1);

                DRW_Layer layer2;
                layer2.name = "Centerline";
                layer2.color = 2;  // Yellow
                layer2.lineType = "CENTER";
                dxfWriter->writeLayer(&layer2);
            }

            virtual void writeLTypes() {
                DRW_LType continuous;
                continuous.name = "CONTINUOUS";
                continuous.desc = "Solid";
                dxfWriter->writeLineType(&continuous);

                DRW_LType center;
                center.name = "CENTER";
                center.desc = "Center line";
                center.path.push_back(1.25);
                center.path.push_back(-0.25);
                center.path.push_back(0.25);
                center.path.push_back(-0.25);
                dxfWriter->writeLineType(&center);
            }

            virtual void writeEntities() {
                // Line on Outline layer
                DRW_Line line1;
                line1.basePoint.x = 0.0;
                line1.basePoint.y = 0.0;
                line1.basePoint.z = 0.0;
                line1.secPoint.x = 100.0;
                line1.secPoint.y = 100.0;
                line1.secPoint.z = 0.0;
                line1.layer = "Outline";
                line1.color = 256;  // ByLayer
                dxfWriter->writeLine(&line1);

                // Line on Centerline layer
                DRW_Line line2;
                line2.basePoint.x = 50.0;
                line2.basePoint.y = 0.0;
                line2.basePoint.z = 0.0;
                line2.secPoint.x = 50.0;
                line2.secPoint.y = 100.0;
                line2.secPoint.z = 0.0;
                line2.layer = "Centerline";
                line2.color = 256;  // ByLayer
                dxfWriter->writeLine(&line2);
            }

            dxfRW* dxfWriter;
        };

        LayerLineTypeWriter writer;
        writer.dxfWriter = &dxf;
        if (!dxf.write(&writer, DRW::AC1015, false)) {
            std::cout << "✗ Failed to write layers and line types" << std::endl;
            return false;
        }
    }

    // Read and verify
    {
        dxfRW dxf(filename);
        TestInterface reader;
        if (!dxf.read(&reader, false)) {
            std::cout << "✗ Failed to read layers and line types" << std::endl;
            std::remove(filename);
            return false;
        }

        if (reader.layerCount < 2 || reader.ltypeCount < 2 || reader.lineCount != 2) {
            std::cout << "✗ Expected at least 2 layers, 2 line types, and 2 lines" << std::endl;
            std::cout << "  Got: " << reader.layerCount << " layers, "
                      << reader.ltypeCount << " line types, "
                      << reader.lineCount << " lines" << std::endl;
            std::remove(filename);
            return false;
        }

        std::cout << "✓ Layers and line types test passed" << std::endl;
    }

    std::remove(filename);
    return true;
}

bool testBinaryLayerColors() {
    std::cout << "\n=== Test: Binary Layer Colors ===" << std::endl;

    const char* filename = "test_binary_layer_colors.dxf";

    {
        dxfRW dxf(filename);
        class LayerWriter : public TestInterface {
        public:
            virtual void writeLayers() {
                DRW_Layer off;
                off.name = "OFF";
                off.color = -3;
                dxfWriter->writeLayer(&off);

                DRW_Layer high;
                high.name = "HIGH";
                high.color = 200;
                dxfWriter->writeLayer(&high);
            }
            dxfRW* dxfWriter;
        };

        LayerWriter writer;
        writer.dxfWriter = &dxf;
        if (!dxf.write(&writer, DRW::AC1009, true)) {
            std::cout << "✗ Failed to write binary layers" << std::endl;
            return false;
        }
    }

    {
        class LayerReader : public TestInterface {
        public:
            LayerReader() : offColor(0), highColor(0) {}
            int offColor;
            int highColor;
            virtual void addLayer(const DRW_Layer& data) {
                layerCount++;
                if (data.name == "OFF") offColor = data.color;
                if (data.name == "HIGH") highColor = data.color;
            }
        };

        dxfRW dxf(filename);
        LayerReader reader;
        if (!dxf.read(&reader, false)) {
            std::cout << "✗ Failed to read binary layers" << std::endl;
            std::remove(filename);
            return false;
        }

        if (reader.offColor != -3 || reader.highColor != 200) {
            std::cout << "✗ Expected colors -3 and 200, got " << reader.offColor
                      << " and " << reader.highColor << std::endl;
            std::remove(filename);
            return false;
        }

        std::cout << "✓ Binary layer colors test passed" << std::endl;
    }

    std::remove(filename);
    return true;
}

// ---------------------------------------------------------------------------
// DIMSTYLE references to STYLE and BLOCK_RECORD entries

class DimstyleWriter : public TestInterface {
public:
    dxfRW* dxfWriter;
    std::vector<DRW_Dimstyle> styles;

    virtual void writeTextstyles() {
        DRW_Textstyle text;
        text.name = "DimText";
        dxfWriter->writeTextstyle(&text);
    }
    virtual void writeBlockRecords() {
        for (const char* name : {"_OPEN", "_DOT", "_OBLIQUE", "_SMALL"})
            dxfWriter->writeBlockRecord(name);
    }
    virtual void writeBlocks() {
        for (const char* name : {"_OPEN", "_DOT", "_OBLIQUE", "_SMALL"}) {
            DRW_Block block;
            block.name = name;
            dxfWriter->writeBlock(&block);
        }
    }
    virtual void writeDimstyles() {
        for (DRW_Dimstyle& style : styles)
            dxfWriter->writeDimstyle(&style);
    }
};

class DimstyleReader : public TestInterface {
public:
    std::vector<DRW_Dimstyle> styles;
    virtual void addDimStyle(const DRW_Dimstyle& data) { styles.push_back(data); }
};

typedef std::vector<std::pair<int, std::string> > Tags;

// Tags of the first table record of the given type and name in an ASCII DXF
Tags findRecord(const char* filename, const std::string& type, const std::string& name) {
    std::ifstream file(filename);
    std::string code, value;
    Tags record;
    bool inType = false, named = false;
    while (std::getline(file, code) && std::getline(file, value)) {
        int c = std::atoi(code.c_str());
        if (c == 0) {
            if (inType && named)
                return record;
            record.clear();
            inType = (value == type);
            named = false;
        } else if (inType) {
            record.push_back(std::make_pair(c, value));
            if (c == 2 && value == name)
                named = true;
        }
    }
    return Tags();
}

std::string tagValue(const Tags& tags, int code) {
    for (const std::pair<int, std::string>& tag : tags)
        if (tag.first == code)
            return tag.second;
    return "<none>";
}

bool check(bool& ok, const std::string& what, const std::string& got, const std::string& expected) {
    if (got != expected) {
        std::cout << "✗ Expected " << what << " '" << expected << "', got '" << got << "'" << std::endl;
        ok = false;
    }
    return ok;
}

bool writeDimstyles(const char* filename, DRW::Version version, bool binary) {
    dxfRW dxf(filename);
    DimstyleWriter writer;
    writer.dxfWriter = &dxf;

    DRW_Dimstyle arrows;
    arrows.name = "Arrows";
    arrows.dimpost = "<> mm";
    arrows.dimapost = "[]";
    arrows.dimtxsty = "DimText";
    arrows.dimblk = "_OPEN";
    arrows.dimblk1 = "_dot";  // symbol names are case insensitive
    arrows.dimblk2 = "_OBLIQUE";
    arrows.dimldrblk = "_SMALL";
    writer.styles.push_back(arrows);

    DRW_Dimstyle plain;
    plain.name = "Plain";
    writer.styles.push_back(plain);

    return dxf.write(&writer, version, binary);
}

bool readDimstyles(const char* filename, DimstyleReader& reader) {
    dxfRW dxf(filename);
    return dxf.read(&reader, false) && reader.styles.size() >= 2;
}

bool testDimstyleHandles() {
    std::cout << "\n=== Test: Dimstyle References Written As Handles ===" << std::endl;

    const char* filename = "test_dimstyle_handles.dxf";
    bool ok = true;

    for (DRW::Version version : {DRW::AC1012, DRW::AC1014, DRW::AC1015, DRW::AC1024}) {
        if (!writeDimstyles(filename, version, false))
            return false;

        Tags style = findRecord(filename, "DIMSTYLE", "Arrows");
        check(ok, "340", tagValue(style, 340),
              tagValue(findRecord(filename, "STYLE", "DimText"), 5));
        if (version > DRW::AC1014) {
            check(ok, "341", tagValue(style, 341),
                  tagValue(findRecord(filename, "BLOCK_RECORD", "_SMALL"), 5));
            check(ok, "342", tagValue(style, 342),
                  tagValue(findRecord(filename, "BLOCK_RECORD", "_OPEN"), 5));
            check(ok, "343", tagValue(style, 343),
                  tagValue(findRecord(filename, "BLOCK_RECORD", "_DOT"), 5));
            check(ok, "344", tagValue(style, 344),
                  tagValue(findRecord(filename, "BLOCK_RECORD", "_OBLIQUE"), 5));
            for (int code : {5, 6, 7})
                check(ok, "obsolete code", tagValue(style, code), "<none>");
        } else {
            check(ok, "R14 code 5", tagValue(style, 5), "_OPEN");
            check(ok, "R14 code 6", tagValue(style, 6), "_dot");
            check(ok, "R14 code 7", tagValue(style, 7), "_OBLIQUE");
            for (int code : {341, 342, 343, 344})
                check(ok, "R14 block handle", tagValue(style, code), "<none>");
        }

        Tags plain = findRecord(filename, "DIMSTYLE", "Plain");
        check(ok, "default 340", tagValue(plain, 340),
              tagValue(findRecord(filename, "STYLE", "Standard"), 5));
        for (int code : {341, 342, 343, 344})
            check(ok, "unset block handle", tagValue(plain, code), "<none>");
    }

    std::remove(filename);
    if (ok)
        std::cout << "✓ Dimstyle handle test passed" << std::endl;
    return ok;
}

bool testDimstyleRoundTrip() {
    std::cout << "\n=== Test: Dimstyle Round Trip ===" << std::endl;

    const char* filename = "test_dimstyle_roundtrip.dxf";
    bool ok = true;

    for (DRW::Version version : {DRW::AC1009, DRW::AC1014, DRW::AC1015, DRW::AC1024}) {
        for (bool binary : {false, true}) {
            DimstyleReader reader;
            if (!writeDimstyles(filename, version, binary) || !readDimstyles(filename, reader))
                return false;

            const DRW_Dimstyle& arrows = reader.styles[0];
            const DRW_Dimstyle& plain = reader.styles[1];
            bool handles = version > DRW::AC1014;  // else arrows are stored by name
            check(ok, "dimblk", arrows.dimblk, "_OPEN");
            check(ok, "dimblk1", arrows.dimblk1, handles ? "_DOT" : "_dot");
            check(ok, "dimblk2", arrows.dimblk2, "_OBLIQUE");
            if (version > DRW::AC1009)  // R12 has no text style code
                check(ok, "dimtxsty", arrows.dimtxsty, "DimText");
            // the leader block code is R2000+
            check(ok, "dimldrblk", arrows.dimldrblk, handles ? "_SMALL" : "");
            // nothing may leak into the next dimstyle
            check(ok, "plain dimpost", plain.dimpost, "");
            check(ok, "plain dimapost", plain.dimapost, "");
            check(ok, "plain dimblk", plain.dimblk, "");
            check(ok, "plain dimblk1", plain.dimblk1, "");
            check(ok, "plain dimblk2", plain.dimblk2, "");
            check(ok, "plain dimldrblk", plain.dimldrblk, "");
        }
    }

    std::remove(filename);
    if (ok)
        std::cout << "✓ Dimstyle round trip test passed" << std::endl;
    return ok;
}

bool testDimstyleUnknownNames() {
    std::cout << "\n=== Test: Dimstyle Names Without Table Entry ===" << std::endl;

    const char* filename = "test_dimstyle_unknown.dxf";
    bool ok = true;
    {
        dxfRW dxf(filename);
        DimstyleWriter writer;
        writer.dxfWriter = &dxf;
        DRW_Dimstyle style;
        style.name = "Unknown";
        style.dimtxsty = "NoSuchStyle";
        style.dimblk = "NoSuchBlock";
        style.dimldrblk = "NoSuchLeader";
        writer.styles.push_back(style);
        writer.styles.push_back(style);
        if (!dxf.write(&writer, DRW::AC1015, false))
            return false;
    }

    Tags style = findRecord(filename, "DIMSTYLE", "Unknown");
    for (int code : {340, 341, 342})
        check(ok, "unresolved handle", tagValue(style, code), "<none>");

    // the arrow name is kept in the old code, as before
    DimstyleReader reader;
    if (!readDimstyles(filename, reader))
        return false;
    check(ok, "dimblk", reader.styles[0].dimblk, "NoSuchBlock");

    std::remove(filename);
    if (ok)
        std::cout << "✓ Dimstyle unknown name test passed" << std::endl;
    return ok;
}

class HexBlockNameWriter : public TestInterface {
public:
    dxfRW* dxfWriter;

    virtual void writeBlockRecords() {
        for (const char* name : {"_OPEN", "33", "36", "39"})
            dxfWriter->writeBlockRecord(name);
    }
    virtual void writeDimstyles() {
        DRW_Dimstyle style;
        style.name = "Standard";
        style.dimblk = "_OPEN";
        style.dimblk1 = "33";
        style.dimblk2 = "36";
        style.dimldrblk = "39";
        dxfWriter->writeDimstyle(&style);
    }
};

bool testDimstyleBlockNamedLikeHandle() {
    std::cout << "\n=== Test: Dimstyle Block Names Like Handles ===" << std::endl;

    const char* filename = "test_dimstyle_hexnames.dxf";
    bool ok = true;

    for (DRW::Version version : {DRW::AC1015, DRW::AC1024}) {
        for (bool binary : {false, true}) {
            {
                dxfRW dxf(filename);
                HexBlockNameWriter writer;
                writer.dxfWriter = &dxf;
                if (!dxf.write(&writer, version, binary))
                    return false;
            }
            // the handle of _OPEN must be the name of another block
            if (!binary)
                check(ok, "342", tagValue(findRecord(filename, "DIMSTYLE", "Standard"), 342), "33");

            dxfRW dxf(filename);
            DimstyleReader reader;
            if (!dxf.read(&reader, false) || reader.styles.size() != 1)
                return false;
            check(ok, "dimblk", reader.styles[0].dimblk, "_OPEN");
            check(ok, "dimblk1", reader.styles[0].dimblk1, "33");
            check(ok, "dimblk2", reader.styles[0].dimblk2, "36");
            check(ok, "dimldrblk", reader.styles[0].dimldrblk, "39");
        }
    }

    std::remove(filename);
    if (ok)
        std::cout << "✓ Dimstyle handle-like block name test passed" << std::endl;
    return ok;
}

// Third party and older files: any table order, names or dangling handles
bool testDimstyleForeignFile() {
    std::cout << "\n=== Test: Dimstyle Reading Other Writers ===" << std::endl;

    const char* filename = "test_dimstyle_foreign.dxf";
    bool ok = true;
    {
        std::ofstream file(filename);
        file << "0\nSECTION\n2\nTABLES\n"
                "0\nTABLE\n2\nBLOCK_RECORD\n5\n1\n70\n1\n"
                "0\nBLOCK_RECORD\n5\n8a\n2\n_OPEN\n"
                "0\nBLOCK_RECORD\n5\n8B\n2\nA1\n"
                "0\nBLOCK_RECORD\n5\nA1\n2\n_OTHER\n"
                "0\nBLOCK_RECORD\n5\n8C\n2\nC2\n0\nENDTAB\n"
                "0\nTABLE\n2\nDIMSTYLE\n5\nA\n70\n3\n"
                // handles, BLOCK_RECORD before and STYLE after this table
                "0\nDIMSTYLE\n105\nB0\n2\nHandles\n340\n9B\n342\n8A\n"
                // handles pointing nowhere, or the null handle
                "0\nDIMSTYLE\n105\nB1\n2\nDangling\n340\nFF\n341\n0\n342\nFE\n343\nFD\n"
                // older libdxfrw output: names everywhere
                "0\nDIMSTYLE\n105\nB2\n2\nLegacy\n5\n_DOT\n340\nRomans\n341\n_SMALL\n"
                // names that also read as hex numbers (340, 341), and a handle
                // in use that is also the name of another block (342)
                "0\nDIMSTYLE\n105\nB3\n2\nHexNames\n340\nacad\n341\nc2\n342\nA1\n"
                "0\nDIMSTYLE\n105\nB4\n2\nNoTextStyle\n"
                "0\nENDTAB\n"
                "0\nTABLE\n2\nSTYLE\n5\n3\n70\n1\n"
                "0\nSTYLE\n5\n9B\n2\nDimText\n70\n0\n"
                "0\nSTYLE\n5\n9C\n2\nACAD\n70\n0\n"
                // shape file entries have an empty name
                "0\nSTYLE\n5\n9D\n2\n\n70\n1\n0\nENDTAB\n"
                "0\nENDSEC\n0\nEOF\n";
    }

    DimstyleReader reader;
    if (!readDimstyles(filename, reader) || reader.styles.size() != 5)
        return false;

    check(ok, "handle dimtxsty", reader.styles[0].dimtxsty, "DimText");
    check(ok, "handle dimblk", reader.styles[0].dimblk, "_OPEN");
    check(ok, "dangling dimtxsty", reader.styles[1].dimtxsty, "Standard");
    check(ok, "dangling dimldrblk", reader.styles[1].dimldrblk, "");
    check(ok, "dangling dimblk", reader.styles[1].dimblk, "");
    check(ok, "dangling dimblk1", reader.styles[1].dimblk1, "");
    check(ok, "legacy dimblk", reader.styles[2].dimblk, "_DOT");
    check(ok, "legacy dimtxsty", reader.styles[2].dimtxsty, "Romans");
    check(ok, "legacy dimldrblk", reader.styles[2].dimldrblk, "_SMALL");
    check(ok, "hex legacy dimtxsty", reader.styles[3].dimtxsty, "acad");
    check(ok, "hex legacy dimldrblk", reader.styles[3].dimldrblk, "c2");
    check(ok, "handle before name", reader.styles[3].dimblk, "_OTHER");
    check(ok, "missing 340", reader.styles[4].dimtxsty, "Standard");

    std::remove(filename);
    if (ok)
        std::cout << "✓ Dimstyle foreign file test passed" << std::endl;
    return ok;
}

// AutoCAD leaves out DIMSTYLE groups that have their built-in imperial value,
// which is "on" for DIMTIH (73) and DIMTOH (74), also in metric drawings.
bool testDimstyleOmittedGroups() {
    std::cout << "\n=== Test: Dimstyle Omitted Groups ===" << std::endl;

    const char* filename = "test_dimstyle_omitted.dxf";
    std::ofstream(filename) <<
        "0\nSECTION\n2\nHEADER\n9\n$ACADVER\n1\nAC1015\n0\nENDSEC\n"
        "0\nSECTION\n2\nTABLES\n0\nTABLE\n2\nDIMSTYLE\n70\n2\n"
        "0\nDIMSTYLE\n2\nStandard\n70\n0\n"
        "0\nDIMSTYLE\n2\nISO-25\n70\n0\n73\n0\n74\n0\n"
        "0\nENDTAB\n0\nENDSEC\n0\nEOF\n";

    DimstyleReader reader;
    dxfRW dxf(filename);
    bool ok = dxf.read(&reader, false);
    std::remove(filename);

    if (!ok || reader.styles.size() != 2
        || reader.styles[0].dimtih != 1 || reader.styles[0].dimtoh != 1
        || reader.styles[1].dimtih != 0 || reader.styles[1].dimtoh != 0) {
        std::cout << "✗ Omitted or written DIMTIH/DIMTOH read wrongly" << std::endl;
        return false;
    }
    std::cout << "✓ Omitted and written DIMTIH/DIMTOH read correctly" << std::endl;
    return true;
}

int main(int argc, char* argv[]) {
    std::cout << "libdxfrw Table Objects Tests" << std::endl;
    std::cout << "=============================" << std::endl;

    int failedTests = 0;
    int totalTests = 0;

    totalTests++;
    if (!testDimstyleOmittedGroups()) failedTests++;

    totalTests++;
    if (!testLayerDefinitions()) failedTests++;

    totalTests++;
    if (!testLineTypes()) failedTests++;

    totalTests++;
    if (!testLayersAndLineTypes()) failedTests++;

    totalTests++;
    if (!testBinaryLayerColors()) failedTests++;

    totalTests++;
    if (!testDimstyleHandles()) failedTests++;

    totalTests++;
    if (!testDimstyleRoundTrip()) failedTests++;

    totalTests++;
    if (!testDimstyleUnknownNames()) failedTests++;

    totalTests++;
    if (!testDimstyleForeignFile()) failedTests++;

    totalTests++;
    if (!testDimstyleBlockNamedLikeHandle()) failedTests++;

    std::cout << "\n=============================" << std::endl;
    std::cout << "Tests: " << (totalTests - failedTests) << "/" << totalTests << " passed" << std::endl;

    if (failedTests > 0) {
        std::cout << "✗ " << failedTests << " test(s) failed" << std::endl;
        return 1;
    } else {
        std::cout << "✓ All table object tests passed!" << std::endl;
        return 0;
    }
}
