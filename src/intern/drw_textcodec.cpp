#include "drw_textcodec.h"
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <cstring>
#include <cerrno>
#include <iconv.h>
#include "../drw_base.h"
#include "drw_cptables.h"
#include "drw_cptable932.h"
#include "drw_cptable936.h"
#include "drw_cptable949.h"
#include "drw_cptable950.h"

DRW_TextCodec::DRW_TextCodec() {
    version = DRW::AC1021;
    conv = new DRW_Converter(NULL, 0);
}

DRW_TextCodec::~DRW_TextCodec() {
    delete conv;
}

void DRW_TextCodec::setVersion(int v, bool dxfFormat){
    if (v == DRW::AC1009 || v == DRW::AC1006) {
        version = DRW::AC1009;
        useDefaultCodePage();
    } else if (v == DRW::AC1012 || v == DRW::AC1014
             || v == DRW::AC1015 || v == DRW::AC1018) {
        version = DRW::AC1015;
        useDefaultCodePage();
    } else {
        version = DRW::AC1021;
        if (dxfFormat)
            cp = "UTF-8";//RLZ: can be UCS2 or UTF-16 16bits per char
        else
            cp = "UTF-16";//RLZ: can be UCS2 or UTF-16 16bits per char
        setCodePage(&cp, dxfFormat);
    }
}

//used for pre-2007 files until they declare a codepage
void DRW_TextCodec::useDefaultCodePage() {
    cp = "ANSI_932";
    delete conv;
    conv = new DRW_ExtConverter("CP932");
}

void DRW_TextCodec::setVersion(std::string *v, bool dxfFormat){
    std::string versionStr = *v;
    if (versionStr == "AC1009" || versionStr == "AC1006") {
        setVersion(DRW::AC1009, dxfFormat);
    } else if (versionStr == "AC1012" || versionStr == "AC1014"
             || versionStr == "AC1015" || versionStr == "AC1018") {
        setVersion(DRW::AC1015, dxfFormat);
    } else {
        setVersion(DRW::AC1021, dxfFormat);
    }
}

void DRW_TextCodec::setCodePage(std::string *c, bool dxfFormat){
    cp = correctCodePage(*c);
    delete conv;
    if (version == DRW::AC1009 || version == DRW::AC1015) {
        if (cp == "UTF-8" || cp == "UTF-16") //DXF older than 2007 are write in win codepages
            cp = "ANSI_932";
        if (cp == "ANSI_874")
            conv = new DRW_ConvTable(DRW_Table874, CPLENGHTCOMMON);
        else if (cp == "ANSI_936")
            conv = new DRW_ConvDBCSTable(DRW_Table936, DRW_LeadTable936,
                                         DRW_DoubleTable936, CPLENGHT936);
        else if (cp == "ANSI_949")
            conv = new DRW_ConvDBCSTable(DRW_Table949, DRW_LeadTable949,
                                         DRW_DoubleTable949, CPLENGHT949);
        else if (cp == "ANSI_950")
            conv = new DRW_ConvDBCSTable(DRW_Table950, DRW_LeadTable950,
                                         DRW_DoubleTable950, CPLENGHT950);
        else if (cp == "ANSI_1250")
            conv = new DRW_ConvTable(DRW_Table1250, CPLENGHTCOMMON);
        else if (cp == "ANSI_1251")
            conv = new DRW_ConvTable(DRW_Table1251, CPLENGHTCOMMON);
        else if (cp == "ANSI_1252")
            conv = new DRW_ConvTable(DRW_Table1252, CPLENGHTCOMMON);
        else if (cp == "ANSI_1253")
            conv = new DRW_ConvTable(DRW_Table1253, CPLENGHTCOMMON);
        else if (cp == "ANSI_1254")
            conv = new DRW_ConvTable(DRW_Table1254, CPLENGHTCOMMON);
        else if (cp == "ANSI_1255")
            conv = new DRW_ConvTable(DRW_Table1255, CPLENGHTCOMMON);
        else if (cp == "ANSI_1256")
            conv = new DRW_ConvTable(DRW_Table1256, CPLENGHTCOMMON);
        else if (cp == "ANSI_1257")
            conv = new DRW_ConvTable(DRW_Table1257, CPLENGHTCOMMON);
        else if (cp == "ANSI_1258")
            conv = new DRW_ConvTable(DRW_Table1258, CPLENGHTCOMMON);
        else //ANSI_932
            conv = new DRW_Conv932Table(DRW_Table932, DRW_LeadTable932,
                                         DRW_DoubleTable932, CPLENGHT932);
    } else {
        if (dxfFormat)
            conv = new DRW_Converter(NULL, 0);//utf16 to utf8
        else
            conv = new DRW_ConvUTF16();//utf16 to utf8
    }
}

std::string DRW_TextCodec::dwgCodePageName(int number) {
    switch (number) {
    case 22: case 38: return "ANSI_932";
    case 24: case 41: return "ANSI_950";
    case 25: case 40: return "ANSI_949";
    case 31: case 39: return "ANSI_936";
    case 28: return "ANSI_1250";
    case 29: return "ANSI_1251";
    case 30: return "ANSI_1252";
    case 32: return "ANSI_1253";
    case 33: return "ANSI_1254";
    case 34: return "ANSI_1255";
    case 35: return "ANSI_1256";
    case 36: return "ANSI_1257";
    case 37: return "ANSI_874";
    case 44: return "ANSI_1258";
    default: return "";
    }
}

std::string DRW_TextCodec::toUtf8(std::string s) {
    return conv->toUtf8(&s);
}

std::string DRW_TextCodec::fromUtf8(std::string s) {
    return conv->fromUtf8(&s);
}

std::string DRW_Converter::toUtf8(std::string *s) {
    std::string result;
    int j = 0;
    unsigned int i= 0;
    for (i=0; i < s->length(); i++) {
        unsigned char c = s->at(i);
        if (c < 0x80) { //ascii check for /U+????
            if (c == '\\' && i+6 < s->length() && s->at(i+1) == 'U' && s->at(i+2) == '+') {
                result += s->substr(j,i-j);
                result += encodeText(s->substr(i,7));
                i +=6;
                j = i+1;
            }
        } else if (c < 0xE0 ) {//2 bits
            i++;
        } else if (c < 0xF0 ) {//3 bits
            i +=2;
        } else if (c < 0xF8 ) {//4 bits
            i +=3;
        }
    }
    result += s->substr(j);

    return result;
}

std::string DRW_ConvTable::fromUtf8(std::string *s) {
    std::string result;
    bool notFound;
    int code;

    int j = 0;
    for (unsigned int i=0; i < s->length(); i++) {
        unsigned char c = s->at(i);
        if (c > 0x7F) { //need to decode
            result += s->substr(j,i-j);
            std::string part1 = s->substr(i,4);
            int l;
            code = decodeNum(part1, &l);
            j = i+l;
            i = j - 1;
            notFound = true;
            for (int k=0; k<cpLenght; k++){
                if(table[k] == code) {
                    result += CPOFFSET + k; //translate from table
                    notFound = false;
                    break;
                }
            }
            if (notFound)
                result += decodeText(code);
        }
    }
    result += s->substr(j);

    return result;
}

std::string DRW_ConvTable::toUtf8(std::string *s) {
    std::string res;
    std::string::iterator it;
    for ( it=s->begin() ; it < s->end(); ++it ) {
        unsigned char c = *it;
        if (c < 0x80) {
            //check for \U+ encoded text
            if (c == '\\') {
                if (it+6 < s->end() && *(it+1) == 'U' && *(it+2) == '+')  {
                    res += encodeText(std::string(it, it+7));
                    it +=6;
                } else {
                    res +=c; //no \U+ encoded text write
                }
            } else
                res +=c; //c!='\' ascii char write
        } else {//end c < 0x80
            res += encodeNum(table[c-0x80]); //translate from table
        }
    } //end for

    return res;
}

std::string DRW_Converter::encodeText(std::string stmp){
    //anything but four hex digits after U+ is not an escape
    if (stmp.find_first_not_of("0123456789ABCDEFabcdef", 3) != std::string::npos)
        return stmp;
    int code;
#if defined(__APPLE__)
    int Succeeded = sscanf (&( stmp.substr(3,4)[0]), "%x", &code );
    if ( !Succeeded || Succeeded == EOF )
        code = 0;
#else
    std::istringstream sd(stmp.substr(3,4));
    sd >> std::hex >> code;
#endif
    return encodeNum(code);
}

std::string DRW_Converter::decodeText(int c){
    if (c > 0xFFFF)
        return "?";
    std::string res = "\\U+";
    std::string num;
#if defined(__APPLE__)
    std::string str(16, '\0');
    snprintf (&(str[0]), 16, "%04X", c );
    num = str.c_str();
#else
    std::stringstream ss;
    ss << std::uppercase << std::setfill('0') << std::setw(4) << std::hex << c;
    ss >> num;
#endif
    res += num;
    return res;
}

std::string DRW_Converter::encodeNum(int c){
    unsigned char ret[5];
    if (c >= 0xD800 && c < 0xE000) //a surrogate is not a character
        c = 0xFFFD;
    if (c < 128) { // 0-7F US-ASCII 7 bits
        ret[0] = c;
        ret[1] = 0;
    } else if (c < 0x800) { //80-07FF 2 bytes
        ret[0] = 0xC0 | (c >> 6);
        ret[1] = 0x80 | (c & 0x3f);
        ret[2] = 0;
    } else if (c< 0x10000) { //800-FFFF 3 bytes
        ret[0] = 0xe0 | (c >> 12);
        ret[1] = 0x80 | ((c >> 6) & 0x3f);
        ret[2] = 0x80 | (c & 0x3f);
        ret[3] = 0;
    } else { //10000-10FFFF 4 bytes
        ret[0] = 0xf0 | (c >> 18);
        ret[1] = 0x80 | ((c >> 12) & 0x3f);
        ret[2] = 0x80 | ((c >> 6) & 0x3f);
        ret[3] = 0x80 | (c & 0x3f);
        ret[4] = 0;
    }
    return std::string((char*)ret);
}

/** 's' is a string with at least 4 bytes lenght
** returned 'b' is byte lenght of encoded char: 2,3 or 4
**/
int DRW_Converter::decodeNum(std::string s, int *b){
    const unsigned char c = s.at(0);
    const int length = (c & 0xE0) == 0xC0 ? 2 : (c & 0xF0) == 0xE0 ? 3
                     : (c & 0xF8) == 0xF0 ? 4 : 1;
    int code = length == 1 ? 0xFFFD : c & (0x7F >> length);
    for (int i = 1; i < length; ++i) {
        if (i >= static_cast<int>(s.size()) || (s[i] & 0xC0) != 0x80) {
            *b = i;
            return 0xFFFD;
        }
        code = (code << 6) | (s[i] & 0x3F);
    }
    *b = length;
    return code;
}


std::string DRW_ConvDBCSTable::fromUtf8(std::string *s) {
    std::string result;
    bool notFound;
    int code;

    int j = 0;
    for (unsigned int i=0; i < s->length(); i++) {
        unsigned char c = s->at(i);
        if (c > 0x7F) { //need to decode
            result += s->substr(j,i-j);
            std::string part1 = s->substr(i,4);
            int l;
            code = decodeNum(part1, &l);
            j = i+l;
            i = j - 1;
            notFound = true;
                for (int k=0; k<cpLenght; k++){
                    if(doubleTable[k][1] == code) {
                        int data = doubleTable[k][0];
                        char d[3];
                        d[0] = data >> 8;
                        d[1] = data & 0xFF;
                        d[2]= '\0';
                        result += d; //translate from table
                        notFound = false;
                        break;
                    }
                }
            if (notFound)
                result += decodeText(code);
        } //direct conversion
    }
    result += s->substr(j);

    return result;
}

std::string DRW_ConvDBCSTable::toUtf8(std::string *s) {
    std::string res;
    std::string::iterator it;
    for ( it=s->begin() ; it < s->end(); ++it ) {
        bool notFound = true;
        unsigned char c = *it;
        if (c < 0x80) {
            notFound = false;
            //check for \U+ encoded text
            if (c == '\\') {
                if (it+6 < s->end() && *(it+1) == 'U' && *(it+2) == '+')  {
                    res += encodeText(std::string(it, it+7));
                    it +=6;
                } else {
                    res +=c; //no \U+ encoded text write
                }
            } else
                res +=c; //c!='\' ascii char write
        } else if(c == 0x80 ){//1 byte table
            notFound = false;
            res += encodeNum(0x20AC);//euro sign
        } else if (it+1 < s->end()) {//2 bytes
            ++it;
            int code = (c << 8) | (unsigned char )(*it);
            //the lead table ends at 0xFE
            int sta = c < 0xFF ? leadTable[c-0x81] : 0;
            int end = c < 0xFF ? leadTable[c-0x80] : 0;
            for (int k=sta; k<end; k++){
                if(doubleTable[k][0] == code) {
                    res += encodeNum(doubleTable[k][1]); //translate from table
                    notFound = false;
                    break;
                }
            }
        }
        //not found
        if (notFound) res += encodeNum(NOTFOUND936);
    } //end for

    return res;
}

//characters that other Shift-JIS variants use, and their CP932 counterparts
static std::string toCp932Characters(std::string text) {
    static const char* const pairs[][2] = {
        {"\xC2\xA2", "\xEF\xBF\xA0"},         //cent
        {"\xC2\xA3", "\xEF\xBF\xA1"},         //pound
        {"\xC2\xA5", "\xEF\xBF\xA5"},         //yen
        {"\xC2\xAC", "\xEF\xBF\xA2"},         //not
        {"\xE2\x80\x94", "\xE2\x80\x95"},     //em dash
        {"\xE2\x80\x96", "\xE2\x88\xA5"},     //double vertical line
        {"\xE2\x80\xBE", "\xEF\xBF\xA3"},     //overline
        {"\xE2\x88\x92", "\xEF\xBC\x8D"},     //minus
        {"\xE3\x80\x9C", "\xEF\xBD\x9E"}      //wave dash
    };
    for (const auto& pair : pairs) {
        const size_t length = std::strlen(pair[0]);
        for (size_t pos = text.find(pair[0]); pos != std::string::npos;
                pos = text.find(pair[0], pos)) {
            text.replace(pos, length, pair[1]);
        }
    }
    return text;
}

std::string DRW_Conv932Table::fromUtf8(std::string *s) {
    const std::string text = toCp932Characters(*s);
    std::string result;
    bool notFound;
    int code;

    int j = 0;
    for (unsigned int i=0; i < text.length(); i++) {
        unsigned char c = text.at(i);
        if (c > 0x7F) { //need to decode
            result += text.substr(j,i-j);
            std::string part1 = text.substr(i,4);
            int l;
            code = decodeNum(part1, &l);
            j = i+l;
            i = j - 1;
            notFound = true;
            // 1 byte table
            if (code > 0xff60 && code < 0xFFA0) {
                result += code - CPOFFSET932; //translate from table
                notFound = false;
            }
            if (notFound && ( code<0xF8 || (code>0x390 && code<0x542) ||
                    (code>0x200F && code<0x9FA1) || code>0xF928 )) {
                for (int k=0; k<cpLenght; k++){
                    if(doubleTable[k][1] == code) {
                        int data = doubleTable[k][0];
                        char d[3];
                        d[0] = data >> 8;
                        d[1] = data & 0xFF;
                        d[2]= '\0';
                        result += d; //translate from table
                        notFound = false;
                        break;
                    }
                }
            }
            if (notFound)
                result += decodeText(code);
        } //direct conversion
    }
    result += text.substr(j);

    return result;
}

std::string DRW_Conv932Table::toUtf8(std::string *s) {
    std::string res;
    std::string::iterator it;
    for ( it=s->begin() ; it < s->end(); ++it ) {
        bool notFound = true;
        unsigned char c = *it;
        if (c < 0x80) {
            notFound = false;
            //check for \U+ encoded text
            if (c == '\\') {
                if (it+6 < s->end() && *(it+1) == 'U' && *(it+2) == '+')  {
                    res += encodeText(std::string(it, it+7));
                    it +=6;
                } else {
                    res +=c; //no \U+ encoded text write
                }
            } else
                res +=c; //c!='\' ascii char write
        } else if(c > 0xA0 && c < 0xE0 ){//1 byte table
            notFound = false;
            res += encodeNum(c + CPOFFSET932); //translate from table
        } else if (it+1 < s->end()) {//2 bytes
            ++it;
            int code = (c << 8) | (unsigned char )(*it);
            int sta;
            int end=0;
            if (c > 0x80 && c < 0xA0) {
                sta = DRW_LeadTable932[c-0x81];
                end = DRW_LeadTable932[c-0x80];
            } else if (c > 0xDF && c < 0xFD){
                sta = DRW_LeadTable932[c-0xC1];
                end = DRW_LeadTable932[c-0xC0];
            }
            if (end > 0) {
                for (int k=sta; k<end; k++){
                    if(DRW_DoubleTable932[k][0] == code) {
                        res += encodeNum(DRW_DoubleTable932[k][1]); //translate from table
                        notFound = false;
                        break;
                    }
                }
            }
        }
        //not found
        if (notFound) res += encodeNum(NOTFOUND932);
    } //end for

    return res;
}

std::string DRW_ConvUTF16::fromUtf8(std::string *s){
    DRW_UNUSED(s);
    //RLZ: to be writen (only needed for write dwg 2007+)
    return std::string();
}

std::string DRW_ConvUTF16::toUtf8(std::string *s){//RLZ: pending to write
    std::string res;
    const size_t units = s->size() / 2;
    const auto unit = [s](size_t i) {
        return static_cast<unsigned char>((*s)[2*i])
               | (static_cast<unsigned char>((*s)[2*i + 1]) << 8);
    };
    for (size_t i = 0; i < units; ++i) {
        int code = unit(i);
        if (code >= 0xD800 && code < 0xDC00 && i + 1 < units
                && unit(i + 1) >= 0xDC00 && unit(i + 1) < 0xE000) {
            code = 0x10000 + ((code - 0xD800) << 10) + (unit(i + 1) - 0xDC00);
            ++i;
        }
        res += encodeNum(code);
    } //end for

    return res;
}

namespace {

//iconv() takes "char **" or "const char **", depending on the library
class IconvInput {
public:
    explicit IconvInput(char **p) : ptr(p) {}
    operator char**() const { return ptr; }
    operator const char**() const { return const_cast<const char**>(ptr); }
private:
    char **ptr;
};

}

std::string DRW_ExtConverter::convertByiconv(const char *in_encode,
                                             const char *out_encode,
                                             const std::string *s) {
    iconv_t ic = iconv_open(out_encode, in_encode);
    if (ic == reinterpret_cast<iconv_t>(-1))
        return *s;

    const bool fromUtf8 = std::strcmp(in_encode, "UTF-8") == 0;
    std::string in = s->c_str(); //the text ends at the first NUL
    std::string result;
    char *in_ptr = &in[0];
    size_t il = in.size();
    while (il > 0) {
        char out_buf[256];
        char *out_ptr = out_buf;
        size_t ol = sizeof(out_buf);
        size_t rc = iconv(ic, IconvInput(&in_ptr), &il, &out_ptr, &ol);
        const int error = errno;
        result.append(out_buf, sizeof(out_buf) - ol);
        if (rc != static_cast<size_t>(-1) || error == E2BIG)
            continue;
        //replace what cannot be converted and go on with the next character
        result += '?';
        do {
            ++in_ptr;
            --il;
        } while (fromUtf8 && il > 0 && (*in_ptr & 0xC0) == 0x80);
    }
    iconv_close(ic);
    return result;
}

std::string DRW_ExtConverter::fromUtf8(std::string *s){
    return convertByiconv("UTF-8", this->encoding, s);
}

std::string DRW_ExtConverter::toUtf8(std::string *s){
    std::string result = convertByiconv(this->encoding, "UTF-8", s);
    return DRW_Converter::toUtf8(&result); //decode \U+XXXX
}

std::string DRW_TextCodec::correctCodePage(const std::string& s) {
    //stringstream cause crash in OS/X, bug#3597944
    std::string cp=s;
    transform(cp.begin(), cp.end(), cp.begin(), toupper);
    //Latin/Thai
    if (cp=="ANSI_874" || cp=="CP874" || cp=="ISO8859-11" || cp=="TIS-620") {
        return "ANSI_874";
        //Central Europe and Eastern Europe
    } else if (cp=="ANSI_1250" || cp=="CP1250" || cp=="ISO8859-2") {
        return "ANSI_1250";
        //Cyrillic script
    } else if (cp=="ANSI_1251" || cp=="CP1251" || cp=="ISO8859-5" || cp=="KOI8-R" ||
               cp=="KOI8-U" || cp=="IBM 866") {
        return "ANSI_1251";
        //Western Europe
    } else if (cp=="ANSI_1252" || cp=="CP1252" || cp=="LATIN1" || cp=="ISO-8859-1" ||
               cp=="CP819" || cp=="CSISO" || cp=="IBM819" || cp=="ISO_8859-1" || cp=="APPLE ROMAN" ||
               cp=="ISO8859-1" || cp=="ISO8859-15" || cp=="ISO-IR-100" || cp=="L1" || cp=="IBM 850") {
        return "ANSI_1252";
        //Greek
    } else if (cp=="ANSI_1253" || cp=="CP1253" || cp=="iso8859-7") {
        return "ANSI_1253";
        //Turkish
    } else if (cp=="ANSI_1254" || cp=="CP1254" || cp=="iso8859-9" || cp=="iso8859-3") {
        return "ANSI_1254";
        //Hebrew
    } else if (cp=="ANSI_1255" || cp=="CP1255" || cp=="iso8859-8") {
        return "ANSI_1255";
        //Arabic
    } else if (cp=="ANSI_1256" || cp=="CP1256" || cp=="ISO8859-6") {
        return "ANSI_1256";
        //Baltic
    } else if (cp=="ANSI_1257" || cp=="CP1257" || cp=="ISO8859-4" || cp=="ISO8859-10" || cp=="ISO8859-13") {
        return "ANSI_1257";
        //Vietnamese
    } else if (cp=="ANSI_1258" || cp=="CP1258") {
        return "ANSI_1258";

        //Japanese
    } else if (cp=="ANSI_932" || cp=="SHIFT-JIS" || cp=="SHIFT_JIS" || cp=="CSSHIFTJIS" ||
               cp=="CSWINDOWS31J" || cp=="MS_KANJI" || cp=="X-MS-CP932" || cp=="X-SJIS" ||
               cp=="EUCJP" || cp=="EUC-JP" || cp=="CSEUCPKDFMTJAPANESE" || cp=="X-EUC" ||
               cp=="X-EUC-JP" || cp=="JIS7") {
        return "ANSI_932";
        //Chinese PRC GBK (XGB) simplified
    } else if (cp=="ANSI_936" || cp=="GBK" || cp=="GB2312" || cp=="CHINESE" || cp=="CN-GB" ||
               cp=="CSGB2312" || cp=="CSGB231280" || cp=="CSISO58BG231280" ||
               cp=="GB_2312-80" || cp=="GB231280" || cp=="GB2312-80" ||
               cp=="ISO-IR-58" || cp=="GB18030") {
        return "ANSI_936";
        //Korean
    } else if (cp=="ANSI_949" || cp=="EUCKR") {
        return "ANSI_949";
        //Chinese Big5 (Taiwan, Hong Kong SAR)
    } else if (cp=="ANSI_950" || cp=="BIG5" || cp=="CN-BIG5" || cp=="CSBIG5" ||
               cp=="X-X-BIG5" || cp=="BIG5-HKSCS") {
        return "ANSI_950";

//celtic
/*    } else if (cp=="ISO8859-14") {
       return "ISO8859-14";
    } else if (cp=="TSCII") {
        return "TSCII"; //tamil
    }*/

    } else if (cp=="UTF-8" || cp=="UTF8" || cp=="UTF8-BIT") {
        return "UTF-8";
    } else if (cp=="UTF-16" || cp=="UTF16" || cp=="UTF16-BIT") {
        return "UTF-16";
    }

    return "ANSI_932";
}
