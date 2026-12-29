/******************************************************************************
**  libDXFrw - Text Entity Tests                                            **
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
#include "intern/drw_textcodec.h"
#include "intern/dwgbuffer.h"
#include <algorithm>
#include <fstream>
#include <iterator>
#include <vector>
#include <iostream>
#include <cstdio>
#include <string>

bool testSingleLineText() {
    std::cout << "\n=== Test: Single Line Text ===" << std::endl;

    const char* filename = "test_text.dxf";

    // Write text
    {
        dxfRW dxf(filename);
        class TextWriter : public TestInterface {
        public:
            virtual void writeEntities() {
                DRW_Text text;
                text.basePoint.x = 10.0;
                text.basePoint.y = 20.0;
                text.basePoint.z = 0.0;
                text.text = "Hello, DXF World!";
                text.height = 5.0;
                text.angle = 0.0;
                dxfWriter->writeText(&text);
            }
            dxfRW* dxfWriter;
        };

        TextWriter writer;
        writer.dxfWriter = &dxf;
        if (!dxf.write(&writer, DRW::AC1015, false)) {
            std::cout << "✗ Failed to write text" << std::endl;
            return false;
        }
    }

    // Read and verify
    {
        dxfRW dxf(filename);
        TestInterface reader;
        if (!dxf.read(&reader, false)) {
            std::cout << "✗ Failed to read text" << std::endl;
            std::remove(filename);
            return false;
        }

        if (reader.textCount != 1) {
            std::cout << "✗ Expected 1 text entity, got " << reader.textCount << std::endl;
            std::remove(filename);
            return false;
        }

        std::cout << "✓ Single line text test passed" << std::endl;
    }

    std::remove(filename);
    return true;
}

bool testMultiLineText() {
    std::cout << "\n=== Test: Multi-Line Text (MText) ===" << std::endl;

    const char* filename = "test_mtext.dxf";

    // Write MText
    {
        dxfRW dxf(filename);
        class MTextWriter : public TestInterface {
        public:
            virtual void writeEntities() {
                DRW_MText mtext;
                mtext.basePoint.x = 50.0;
                mtext.basePoint.y = 50.0;
                mtext.basePoint.z = 0.0;
                mtext.text = "Line 1\\PLine 2\\PLine 3";  // \\P is paragraph break
                mtext.height = 3.0;
                mtext.widthscale = 1.0;
                dxfWriter->writeMText(&mtext);
            }
            dxfRW* dxfWriter;
        };

        MTextWriter writer;
        writer.dxfWriter = &dxf;
        if (!dxf.write(&writer, DRW::AC1015, false)) {
            std::cout << "✗ Failed to write MText" << std::endl;
            return false;
        }
    }

    // Read and verify
    {
        dxfRW dxf(filename);
        TestInterface reader;
        if (!dxf.read(&reader, false)) {
            std::cout << "✗ Failed to read MText" << std::endl;
            std::remove(filename);
            return false;
        }

        if (reader.mtextCount != 1) {
            std::cout << "✗ Expected 1 MText entity, got " << reader.mtextCount << std::endl;
            std::remove(filename);
            return false;
        }

        std::cout << "✓ Multi-line text test passed" << std::endl;
    }

    std::remove(filename);
    return true;
}

bool testRotatedText() {
    std::cout << "\n=== Test: Rotated Text ===" << std::endl;

    const char* filename = "test_rotated_text.dxf";

    // Write rotated text
    {
        dxfRW dxf(filename);
        class RotatedTextWriter : public TestInterface {
        public:
            virtual void writeEntities() {
                // Text at 0 degrees
                DRW_Text text1;
                text1.basePoint.x = 0.0;
                text1.basePoint.y = 0.0;
                text1.basePoint.z = 0.0;
                text1.text = "0 degrees";
                text1.height = 5.0;
                text1.angle = 0.0;
                dxfWriter->writeText(&text1);

                // Text at 45 degrees
                DRW_Text text2;
                text2.basePoint.x = 0.0;
                text2.basePoint.y = 20.0;
                text2.basePoint.z = 0.0;
                text2.text = "45 degrees";
                text2.height = 5.0;
                text2.angle = M_PI / 4.0;  // 45 degrees in radians
                dxfWriter->writeText(&text2);

                // Text at 90 degrees
                DRW_Text text3;
                text3.basePoint.x = 0.0;
                text3.basePoint.y = 40.0;
                text3.basePoint.z = 0.0;
                text3.text = "90 degrees";
                text3.height = 5.0;
                text3.angle = M_PI / 2.0;  // 90 degrees in radians
                dxfWriter->writeText(&text3);
            }
            dxfRW* dxfWriter;
        };

        RotatedTextWriter writer;
        writer.dxfWriter = &dxf;
        if (!dxf.write(&writer, DRW::AC1015, false)) {
            std::cout << "✗ Failed to write rotated text" << std::endl;
            return false;
        }
    }

    // Read and verify
    {
        dxfRW dxf(filename);
        TestInterface reader;
        if (!dxf.read(&reader, false)) {
            std::cout << "✗ Failed to read rotated text" << std::endl;
            std::remove(filename);
            return false;
        }

        if (reader.textCount != 3) {
            std::cout << "✗ Expected 3 text entities, got " << reader.textCount << std::endl;
            std::remove(filename);
            return false;
        }

        std::cout << "✓ Rotated text test passed" << std::endl;
    }

    std::remove(filename);
    return true;
}

bool testTextWithDifferentHeights() {
    std::cout << "\n=== Test: Text with Different Heights ===" << std::endl;

    const char* filename = "test_text_heights.dxf";

    // Write text with different heights
    {
        dxfRW dxf(filename);
        class TextHeightWriter : public TestInterface {
        public:
            virtual void writeEntities() {
                for (int i = 1; i <= 5; i++) {
                    DRW_Text text;
                    text.basePoint.x = 0.0;
                    text.basePoint.y = i * 15.0;
                    text.basePoint.z = 0.0;
                    text.text = "Height " + std::to_string(i * 2);
                    text.height = i * 2.0;
                    text.angle = 0.0;
                    dxfWriter->writeText(&text);
                }
            }
            dxfRW* dxfWriter;
        };

        TextHeightWriter writer;
        writer.dxfWriter = &dxf;
        if (!dxf.write(&writer, DRW::AC1015, false)) {
            std::cout << "✗ Failed to write text with different heights" << std::endl;
            return false;
        }
    }

    // Read and verify
    {
        dxfRW dxf(filename);
        TestInterface reader;
        if (!dxf.read(&reader, false)) {
            std::cout << "✗ Failed to read text with different heights" << std::endl;
            std::remove(filename);
            return false;
        }

        if (reader.textCount != 5) {
            std::cout << "✗ Expected 5 text entities, got " << reader.textCount << std::endl;
            std::remove(filename);
            return false;
        }

        std::cout << "✓ Text with different heights test passed" << std::endl;
    }

    std::remove(filename);
    return true;
}

static bool check(const char* what, const std::string& actual, const std::string& expected) {
    if (actual == expected)
        return true;
    std::cout << "✗ " << what << ": got " << actual.size() << " bytes, expected "
              << expected.size() << std::endl;
    return false;
}

// Handling a pre-2007 file must not change how a 2007+ file is encoded.
bool testCodecsAreIndependent() {
    std::cout << "\n=== Test: Codecs Are Independent ===" << std::endl;

    DRW_TextCodec old;
    old.setVersion(DRW::AC1015, false);
    DRW_TextCodec modern;
    modern.setVersion(DRW::AC1021, true);

    const std::string utf8 = "\xE5\xB0\xBA";  // U+5C3A
    bool success = check("write", modern.fromUtf8(utf8), utf8);
    success = check("read", modern.toUtf8(utf8), utf8) && success;
    if (success) std::cout << "✓ Codec independence test passed" << std::endl;
    return success;
}

// Pre-2007 text of any length is converted completely.
bool testLongShiftJisText() {
    std::cout << "\n=== Test: Long Shift-JIS Text ===" << std::endl;

    DRW_TextCodec codec;
    codec.setVersion(DRW::AC1015, false);
    std::string utf8, sjis;
    for (int i = 0; i < 1000; ++i) {
        utf8 += "\xE5\xB0\xBA";
        sjis += "\x8E\xDA";
    }

    bool success = check("write", codec.fromUtf8(utf8), sjis);
    success = check("read", codec.toUtf8(sjis), utf8) && success;
    if (success) std::cout << "✓ Long Shift-JIS text test passed" << std::endl;
    return success;
}

// A byte that cannot be converted is replaced, without losing the rest of the
// string or picking up characters of the previous one.
bool testUnconvertibleShiftJisText() {
    std::cout << "\n=== Test: Unconvertible Shift-JIS Text ===" << std::endl;

    DRW_TextCodec codec;
    codec.setVersion(DRW::AC1015, false);

    codec.toUtf8("abcdefgh");
    bool success = check("invalid byte", codec.toUtf8("x\xFFy"), "x?y");
    success = check("cut off character", codec.toUtf8("ab\x8E"), "ab?") && success;
    codec.fromUtf8("abcdefgh");
    success = check("unmappable character", codec.fromUtf8("a\xF0\x9F\x98\x80z"), "a?z") && success;
    if (success) std::cout << "✓ Unconvertible Shift-JIS text test passed" << std::endl;
    return success;
}

// A double byte string may be cut off after a lead byte.
bool testLeadByteAtEnd() {
    std::cout << "\n=== Test: Lead Byte At End ===" << std::endl;

    bool success = true;
    for (const char* cp : {"ANSI_932", "ANSI_936", "ANSI_949", "ANSI_950"}) {
        DRW_TextCodec codec;
        codec.setVersion(DRW::AC1015, false);
        codec.setCodePage(cp, false);
        std::string result = codec.toUtf8("a\x81");
        // "a" and one replacement character
        success = check(cp, result.substr(0, 1), "a") && result.size() > 1
            && result.find('\0') == std::string::npos && success;
    }
    if (success) std::cout << "✓ Lead byte at end test passed" << std::endl;
    return success;
}

// The codepage number of a DWG file header selects the conversion table.
bool testDwgCodePageNumbers() {
    std::cout << "\n=== Test: DWG Codepage Numbers ===" << std::endl;

    bool success = check("22", DRW_TextCodec::dwgCodePageName(22), "ANSI_932");
    success = check("29", DRW_TextCodec::dwgCodePageName(29), "ANSI_1251") && success;
    success = check("30", DRW_TextCodec::dwgCodePageName(30), "ANSI_1252") && success;
    success = check("38", DRW_TextCodec::dwgCodePageName(38), "ANSI_932") && success;
    success = check("39", DRW_TextCodec::dwgCodePageName(39), "ANSI_936") && success;
    success = check("44", DRW_TextCodec::dwgCodePageName(44), "ANSI_1258") && success;
    success = check("unknown", DRW_TextCodec::dwgCodePageName(0), "") && success;
    if (success) std::cout << "✓ DWG codepage number test passed" << std::endl;
    return success;
}

// An 8 bit string of a DWG file ends at its first NUL with every codepage.
bool testDwgTextEndsAtNul() {
    std::cout << "\n=== Test: DWG Text Ends At NUL ===" << std::endl;

    DRW_TextCodec codec;
    codec.setVersion(DRW::AC1015, false);
    codec.setCodePage("ANSI_1251", false);

    // bit short 3 (code 00, little-endian), "A", CP1251 0xC0, NUL; 2 bits shifted
    const unsigned char plain[] = { 3, 0, 'A', 0xC0, 0 };
    std::vector<unsigned char> data(sizeof(plain) + 1, 0);
    for (size_t i = 0; i < sizeof(plain); ++i) {
        data[i] |= plain[i] >> 2;
        data[i + 1] |= static_cast<unsigned char>(plain[i] << 6);
    }
    dwgBuffer buf(data.data(), data.size(), &codec);

    bool success = check("text", buf.getCP8Text(), "A\xD0\x90");
    if (success) std::cout << "✓ DWG text ends at NUL test passed" << std::endl;
    return success;
}

// 0xFF is not a lead byte of the double byte codepages.
bool testInvalidDoubleByteLead() {
    std::cout << "\n=== Test: Invalid Double Byte Lead ===" << std::endl;

    bool success = true;
    for (const char* cp : {"ANSI_936", "ANSI_949", "ANSI_950"}) {
        DRW_TextCodec codec;
        codec.setVersion(DRW::AC1015, false);
        codec.setCodePage(cp, false);
        std::string result = codec.toUtf8("a\xFF\x41z");
        success = check(cp, result.substr(0, 1) + result.substr(result.size() - 1), "az") && success;
    }
    if (success) std::cout << "✓ Invalid double byte lead test passed" << std::endl;
    return success;
}

// Backslash and tilde are MTEXT control characters: they must stay ASCII, and
// the Windows extensions of Shift-JIS must be converted.
bool testShiftJisAsciiAndExtensions() {
    std::cout << "\n=== Test: Shift-JIS ASCII And Extensions ===" << std::endl;

    DRW_TextCodec codec;
    codec.setVersion(DRW::AC1015, false);

    const std::string ascii = "a\\Pb~c";
    bool success = check("write ascii", codec.fromUtf8(ascii), ascii);
    success = check("read ascii", codec.toUtf8(ascii), ascii) && success;
    // U+2460, circled digit one
    success = check("write extension", codec.fromUtf8("\xE2\x91\xA0"), "\x87\x40") && success;
    success = check("read extension", codec.toUtf8("\x87\x40"), "\xE2\x91\xA0") && success;
    if (success) std::cout << "✓ Shift-JIS ASCII and extension test passed" << std::endl;
    return success;
}

// Characters that other Shift-JIS variants use are written as their CP932 form.
bool testShiftJisVariantCharacters() {
    std::cout << "\n=== Test: Shift-JIS Variant Characters ===" << std::endl;

    DRW_TextCodec codec;
    codec.setVersion(DRW::AC1015, false);
    codec.setCodePage("ANSI_932", false);

    const struct { const char* utf8; const char* cp932; } cases[] = {
        {"\xC2\xA2", "\x81\x91"},      // cent
        {"\xC2\xA3", "\x81\x92"},      // pound
        {"\xC2\xA5", "\x81\x8F"},      // yen, not the backslash
        {"\xC2\xAC", "\x81\xCA"},      // not
        {"\xE2\x80\x94", "\x81\x5C"},  // em dash
        {"\xE2\x80\x96", "\x81\x61"},  // double vertical line
        {"\xE2\x80\xBE", "\x81\x50"},  // overline
        {"\xE2\x88\x92", "\x81\x7C"},  // minus
        {"\xE3\x80\x9C", "\x81\x60"},  // wave dash
    };
    bool success = true;
    for (const auto& c : cases) {
        const std::string in = std::string("a") + c.utf8 + c.utf8 + "z";
        const std::string out = std::string("a") + c.cp932 + c.cp932 + "z";
        success = check(c.utf8, codec.fromUtf8(in), out) && success;
    }
    if (success) std::cout << "✓ Shift-JIS variant character test passed" << std::endl;
    return success;
}

// A declared Western codepage is converted with its own table, an unknown one
// is taken as Shift-JIS like a file without any.
bool testDeclaredWesternCodePage() {
    std::cout << "\n=== Test: Declared Western Codepage ===" << std::endl;

    DRW_TextCodec codec;
    codec.setVersion(DRW::AC1015, false);
    codec.setCodePage("ANSI_1252", false);
    const std::string utf8 = "Caf\xC3\xA9 \xC3\x98" "25 \xC2\xB1";
    const std::string cp1252 = "Caf\xE9 \xD8" "25 \xB1";
    bool success = check("write", codec.fromUtf8(utf8), cp1252);
    success = check("read", codec.toUtf8(cp1252), utf8) && success;

    codec.setCodePage("ANSI_999", false);
    success = check("unknown codepage", codec.toUtf8("\x8E\xDA"), "\xE5\xB0\xBA") && success;
    if (success) std::cout << "✓ Declared Western codepage test passed" << std::endl;
    return success;
}

// What a table cannot encode is escaped, and malformed input does not throw.
bool testTableEscapes() {
    std::cout << "\n=== Test: Table Escapes ===" << std::endl;

    bool success = true;
    const struct { const char* cp; const char* utf8; const char* escaped; } cases[] = {
        {"ANSI_932", "a\xC3\xA9z", "a\\U+00E9z"},
        {"ANSI_1252", "a\xE5\xB0\xBAz", "a\\U+5C3Az"},
        {"ANSI_936", "a\xC3\x98z", "a\\U+00D8z"},
    };
    for (const auto& c : cases) {
        DRW_TextCodec codec;
        codec.setVersion(DRW::AC1015, false);
        codec.setCodePage(c.cp, false);
        success = check(c.cp, codec.fromUtf8(c.utf8), c.escaped) && success;
        success = check("read back", codec.toUtf8(c.escaped), c.utf8) && success;
        try {
            success = check("above U+FFFF", codec.fromUtf8("a\xF0\x9F\x98\x80z"), "a?z") && success;
            success = check("cut off", codec.fromUtf8("a\xC3"), "a\\U+FFFD") && success;
            success = check("stray byte", codec.fromUtf8("a\x80z"), "a\\U+FFFDz") && success;
        } catch (const std::exception&) {
            std::cout << "✗ " << c.cp << ": exception on malformed input" << std::endl;
            success = false;
        }
    }
    if (success) std::cout << "✓ Table escape test passed" << std::endl;
    return success;
}

// The codepage written to the header is the one the text is encoded with.
static bool roundTripOldDxf(const char* codePage, const std::string& text,
                            const std::string& expectedName, const std::string& expectedBytes) {
    const char* filename = "test_codepage.dxf";
    class CodePageWriter : public TestInterface {
    public:
        virtual void writeHeader(DRW_Header& data) {
            if (codePage)
                data.addStr("$DWGCODEPAGE", codePage, 3);
        }
        virtual void writeEntities() {
            DRW_Text entity;
            entity.text = text;
            dxfWriter->writeText(&entity);
        }
        dxfRW* dxfWriter;
        const char* codePage;
        std::string text;
    };
    class TextReader : public TestInterface {
    public:
        virtual void addText(const DRW_Text& data) { text = data.text; }
        std::string text;
    };

    dxfRW out(filename);
    CodePageWriter writer;
    writer.dxfWriter = &out;
    writer.codePage = codePage;
    writer.text = text;
    if (!out.write(&writer, DRW::AC1015, false))
        return false;

    std::ifstream file(filename, std::ios::binary);
    std::string content((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    file.close();
    content.erase(std::remove(content.begin(), content.end(), '\r'), content.end());

    dxfRW in(filename);
    TextReader reader;
    bool success = in.read(&reader, false);
    std::remove(filename);
    success = check("text", reader.text, text) && success;
    if (content.find("$DWGCODEPAGE\n  3\n" + expectedName + "\n") == std::string::npos) {
        std::cout << "✗ header does not declare " << expectedName << std::endl;
        success = false;
    }
    if (content.find("\n" + expectedBytes + "\n") == std::string::npos) {
        std::cout << "✗ text is not encoded as " << expectedName << std::endl;
        success = false;
    }
    return success;
}

bool testOldDxfCodePage() {
    std::cout << "\n=== Test: Old DXF Codepage ===" << std::endl;

    // U+5C3A and U+00E9
    bool success = roundTripOldDxf(nullptr, "\xE5\xB0\xBA \xC3\xA9", "ANSI_932", "\x8E\xDA \\U+00E9");
    success = roundTripOldDxf("ANSI_1252", "\xE5\xB0\xBA \xC3\xA9", "ANSI_1252", "\\U+5C3A \xE9") && success;
    if (success) std::cout << "✓ Old DXF codepage test passed" << std::endl;
    return success;
}

// A pre-2007 file that names a Unicode codepage is still written in a Windows one.
bool testUnicodeCodePageOfOldFile() {
    std::cout << "\n=== Test: Unicode Codepage Of Old File ===" << std::endl;

    bool success = true;
    for (const char* cp : {"UTF-8", "UTF-16"}) {
        DRW_TextCodec codec;
        codec.setVersion(DRW::AC1015, false);
        codec.setCodePage(cp, false);
        success = check(cp, codec.getCodePage(), "ANSI_932") && success;
        success = check("write", codec.fromUtf8("\xE5\xB0\xBA \xC3\xA9"), "\x8E\xDA \\U+00E9") && success;
        success = check("read", codec.toUtf8("\x8E\xDA"), "\xE5\xB0\xBA") && success;
    }
    if (success) std::cout << "✓ Unicode codepage of old file test passed" << std::endl;
    return success;
}

// Text read from a file is UTF-8: escapes are decoded and UTF-16 pairs joined.
bool testReadTextIsUtf8() {
    std::cout << "\n=== Test: Read Text Is UTF-8 ===" << std::endl;

    DRW_TextCodec undeclared;
    undeclared.setVersion(DRW::AC1015, false);
    bool success = check("escape without codepage",
                         undeclared.toUtf8("\x8E\xDA \\U+5716"), "\xE5\xB0\xBA \xE5\x9C\x96");

    DRW_TextCodec dwg;
    dwg.setVersion(DRW::AC1021, false);
    // U+20BB7 as a surrogate pair, then "a", then an unpaired surrogate
    const std::string utf16("\x42\xD8\xB7\xDF\x61\x00\x42\xD8", 8);
    success = check("surrogates", dwg.toUtf8(utf16), "\xF0\xA0\xAE\xB7" "a\xEF\xBF\xBD") && success;
    success = check("surrogate escape", undeclared.toUtf8("\\U+D842"), "\xEF\xBF\xBD") && success;
    // anything but four hex digits is not an escape and stays as it is
    for (const char* text : {"a\\U+-001b", "a\\U+ZZZZb", "a\\U+12 4b"})
        success = check("not an escape", undeclared.toUtf8(text), text) && success;
    if (success) std::cout << "✓ Read text is UTF-8 test passed" << std::endl;
    return success;
}

int main(int argc, char* argv[]) {
    std::cout << "libdxfrw Text Entity Tests" << std::endl;
    std::cout << "==========================" << std::endl;

    int failedTests = 0;
    int totalTests = 0;

    totalTests++;
    if (!testSingleLineText()) failedTests++;

    totalTests++;
    if (!testMultiLineText()) failedTests++;

    totalTests++;
    if (!testRotatedText()) failedTests++;

    totalTests++;
    if (!testTextWithDifferentHeights()) failedTests++;

    totalTests++;
    if (!testLongShiftJisText()) failedTests++;

    totalTests++;
    if (!testUnconvertibleShiftJisText()) failedTests++;

    totalTests++;
    if (!testCodecsAreIndependent()) failedTests++;

    totalTests++;
    if (!testLeadByteAtEnd()) failedTests++;

    totalTests++;
    if (!testDwgCodePageNumbers()) failedTests++;

    totalTests++;
    if (!testDwgTextEndsAtNul()) failedTests++;

    totalTests++;
    if (!testInvalidDoubleByteLead()) failedTests++;

    totalTests++;
    if (!testShiftJisAsciiAndExtensions()) failedTests++;

    totalTests++;
    if (!testShiftJisVariantCharacters()) failedTests++;

    totalTests++;
    if (!testDeclaredWesternCodePage()) failedTests++;

    totalTests++;
    if (!testTableEscapes()) failedTests++;

    totalTests++;
    if (!testOldDxfCodePage()) failedTests++;

    totalTests++;
    if (!testUnicodeCodePageOfOldFile()) failedTests++;

    totalTests++;
    if (!testReadTextIsUtf8()) failedTests++;

    std::cout << "\n==========================" << std::endl;
    std::cout << "Tests: " << (totalTests - failedTests) << "/" << totalTests << " passed" << std::endl;

    if (failedTests > 0) {
        std::cout << "✗ " << failedTests << " test(s) failed" << std::endl;
        return 1;
    } else {
        std::cout << "✓ All text entity tests passed!" << std::endl;
        return 0;
    }
}
