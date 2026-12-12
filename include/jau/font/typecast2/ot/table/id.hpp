/*
 * Author: Sven Gothel <sgothel@jausoft.com>
 * Copyright © 2023-2026 Gothel Software e.K.
 *
 * Author: David Schweinsberg <david.schweinsberg@gmail.com>
 * Copyright © 2004-2019 David Schweinsberg
 *
 * SPDX-License-Identifier: Apache-2.0 OR MIT
 *
 * This Source Code Form is subject to the terms of the MIT or Apache-2.0 License.
 * - A copy of the MIT License can be obtained at https://opensource.org/license/mit/
 * - A copy of the Apache-2.0 License can be obtained at http://www.apache.org/licenses/LICENSE-2.0
 *
 * jau::font::typecast2 is derived from David Schweinsberg's `Typecast - The Font Development Environment`,
 * written for the Java programming language.
 */

#ifndef JAU_FONT_TYPECAST_OT_TABLE_ID_HPP_
#define JAU_FONT_TYPECAST_OT_TABLE_ID_HPP_

#include <cstdint>
#include <string_view>

/**
 * The 'name' table Platform, Encoding, Language and Name IDs,
 * providing the ID constants and human-readable name lookups.
 * @see https://learn.microsoft.com/en-us/typography/opentype/spec/name
 */
namespace jau::font::typecast2::ot::table::id {

    // Platform IDs

    inline constexpr uint8_t platformUnicode = 0;
    inline constexpr uint8_t platformMacintosh = 1;
    inline constexpr uint8_t platformISO = 2;
    inline constexpr uint8_t platformMicrosoft = 3;

    // Unicode Encoding IDs

    inline constexpr uint8_t encodingUnicode10Semantics = 0;
    inline constexpr uint8_t encodingUnicode11Semantics = 1;
    inline constexpr uint8_t encodingISO10646Semantics = 2;
    inline constexpr uint8_t encodingUnicode20SemanticsBMPOnly = 3;
    inline constexpr uint8_t encodingUnicode20Semantics = 4;
    inline constexpr uint8_t encodingUnicodeVariationSequences = 5;
    inline constexpr uint8_t encodingFullUnicodeCoverage = 6;

    // Microsoft Encoding IDs
    // inline constexpr uint8_t encodingUndefined = 0;
    // inline constexpr uint8_t encodingUGL = 1;

    inline constexpr uint8_t encodingSymbol = 0;
    inline constexpr uint8_t encodingUnicode = 1;

    inline constexpr uint8_t encodingShiftJIS = 2;
    inline constexpr uint8_t encodingPRC = 3;
    inline constexpr uint8_t encodingBig5 = 4;
    inline constexpr uint8_t encodingWansung = 5;
    inline constexpr uint8_t encodingJohab = 6;
    inline constexpr uint8_t encodingUCS4 = 10;

    // Macintosh Encoding IDs

    inline constexpr uint8_t encodingRoman = 0;

    inline constexpr uint8_t encodingJapanese = 1;
    inline constexpr uint8_t encodingChinese = 2;
    inline constexpr uint8_t encodingKorean = 3;
    inline constexpr uint8_t encodingArabic = 4;
    inline constexpr uint8_t encodingHebrew = 5;
    inline constexpr uint8_t encodingGreek = 6;
    inline constexpr uint8_t encodingRussian = 7;
    inline constexpr uint8_t encodingRSymbol = 8;
    inline constexpr uint8_t encodingDevanagari = 9;
    inline constexpr uint8_t encodingGurmukhi = 10;
    inline constexpr uint8_t encodingGujarati = 11;
    inline constexpr uint8_t encodingOriya = 12;
    inline constexpr uint8_t encodingBengali = 13;
    inline constexpr uint8_t encodingTamil = 14;
    inline constexpr uint8_t encodingTelugu = 15;
    inline constexpr uint8_t encodingKannada = 16;
    inline constexpr uint8_t encodingMalayalam = 17;
    inline constexpr uint8_t encodingSinhalese = 18;
    inline constexpr uint8_t encodingBurmese = 19;
    inline constexpr uint8_t encodingKhmer = 20;
    inline constexpr uint8_t encodingThai = 21;
    inline constexpr uint8_t encodingLaotian = 22;
    inline constexpr uint8_t encodingGeorgian = 23;
    inline constexpr uint8_t encodingArmenian = 24;
    inline constexpr uint8_t encodingMaldivian = 25;
    inline constexpr uint8_t encodingTibetan = 26;
    inline constexpr uint8_t encodingMongolian = 27;
    inline constexpr uint8_t encodingGeez = 28;
    inline constexpr uint8_t encodingSlavic = 29;
    inline constexpr uint8_t encodingVietnamese = 30;
    inline constexpr uint8_t encodingSindhi = 31;
    inline constexpr uint8_t encodingUninterp = 32;

    // ISO Encoding IDs
    inline constexpr uint8_t encodingASCII = 0;
    inline constexpr uint8_t encodingISO10646 = 1;
    inline constexpr uint8_t encodingISO8859_1 = 2;

    // Microsoft Language IDs (LCIDs, exceed uint8_t range)
    inline constexpr uint16_t languageSQI = 0x041c;
    inline constexpr uint16_t languageEUQ = 0x042d;
    inline constexpr uint16_t languageBEL = 0x0423;
    inline constexpr uint16_t languageBGR = 0x0402;
    inline constexpr uint16_t languageCAT = 0x0403;
    inline constexpr uint16_t languageSHL = 0x041a;
    inline constexpr uint16_t languageCSY = 0x0405;
    inline constexpr uint16_t languageDAN = 0x0406;
    inline constexpr uint16_t languageNLD = 0x0413;
    inline constexpr uint16_t languageNLB = 0x0813;
    inline constexpr uint16_t languageENU = 0x0409;
    inline constexpr uint16_t languageENG = 0x0809;
    inline constexpr uint16_t languageENA = 0x0c09;
    inline constexpr uint16_t languageENC = 0x1009;
    inline constexpr uint16_t languageENZ = 0x1409;
    inline constexpr uint16_t languageENI = 0x1809;
    inline constexpr uint16_t languageETI = 0x0425;
    inline constexpr uint16_t languageFIN = 0x040b;
    inline constexpr uint16_t languageFRA = 0x040c;
    inline constexpr uint16_t languageFRB = 0x080c;
    inline constexpr uint16_t languageFRC = 0x0c0c;
    inline constexpr uint16_t languageFRS = 0x100c;
    inline constexpr uint16_t languageFRL = 0x140c;
    inline constexpr uint16_t languageDEU = 0x0407;
    inline constexpr uint16_t languageDES = 0x0807;
    inline constexpr uint16_t languageDEA = 0x0c07;
    inline constexpr uint16_t languageDEL = 0x1007;
    inline constexpr uint16_t languageDEC = 0x1407;
    inline constexpr uint16_t languageELL = 0x0408;
    inline constexpr uint16_t languageHUN = 0x040e;
    inline constexpr uint16_t languageISL = 0x040f;
    inline constexpr uint16_t languageITA = 0x0410;
    inline constexpr uint16_t languageITS = 0x0810;
    inline constexpr uint16_t languageLVI = 0x0426;
    inline constexpr uint16_t languageLTH = 0x0427;
    inline constexpr uint16_t languageNOR = 0x0414;
    inline constexpr uint16_t languageNON = 0x0814;
    inline constexpr uint16_t languagePLK = 0x0415;
    inline constexpr uint16_t languagePTB = 0x0416;
    inline constexpr uint16_t languagePTG = 0x0816;
    inline constexpr uint16_t languageROM = 0x0418;
    inline constexpr uint16_t languageRUS = 0x0419;
    inline constexpr uint16_t languageSKY = 0x041b;
    inline constexpr uint16_t languageSLV = 0x0424;
    inline constexpr uint16_t languageESP = 0x040a;
    inline constexpr uint16_t languageESM = 0x080a;
    inline constexpr uint16_t languageESN = 0x0c0a;
    inline constexpr uint16_t languageSVE = 0x041d;
    inline constexpr uint16_t languageTRK = 0x041f;
    inline constexpr uint16_t languageUKR = 0x0422;

    // Macintosh Language IDs
    inline constexpr uint16_t languageEnglish = 0;
    inline constexpr uint16_t languageFrench = 1;
    inline constexpr uint16_t languageGerman = 2;
    inline constexpr uint16_t languageItalian = 3;
    inline constexpr uint16_t languageDutch = 4;
    inline constexpr uint16_t languageSwedish = 5;
    inline constexpr uint16_t languageSpanish = 6;
    inline constexpr uint16_t languageDanish = 7;
    inline constexpr uint16_t languagePortuguese = 8;
    inline constexpr uint16_t languageNorwegian = 9;
    inline constexpr uint16_t languageHebrew = 10;
    inline constexpr uint16_t languageJapanese = 11;
    inline constexpr uint16_t languageArabic = 12;
    inline constexpr uint16_t languageFinnish = 13;
    inline constexpr uint16_t languageGreek = 14;
    inline constexpr uint16_t languageIcelandic = 15;
    inline constexpr uint16_t languageMaltese = 16;
    inline constexpr uint16_t languageTurkish = 17;
    inline constexpr uint16_t languageYugoslavian = 18;
    inline constexpr uint16_t languageChinese = 19;
    inline constexpr uint16_t languageUrdu = 20;
    inline constexpr uint16_t languageHindi = 21;
    inline constexpr uint16_t languageThai = 22;

    // Name IDs
    inline constexpr uint8_t nameCopyrightNotice = 0;
    inline constexpr uint8_t nameFontFamilyName = 1;
    inline constexpr uint8_t nameFontSubfamilyName = 2;
    inline constexpr uint8_t nameUniqueFontIdentifier = 3;
    inline constexpr uint8_t nameFullFontName = 4;
    inline constexpr uint8_t nameVersionString = 5;
    inline constexpr uint8_t namePostscriptName = 6;
    inline constexpr uint8_t nameTrademark = 7;
    inline constexpr uint8_t nameManufacturerName = 8;
    inline constexpr uint8_t nameDesigner = 9;
    inline constexpr uint8_t nameDescription = 10;
    inline constexpr uint8_t nameURLVendor = 11;
    inline constexpr uint8_t nameURLDesigner = 12;
    inline constexpr uint8_t nameLicenseDescription = 13;
    inline constexpr uint8_t nameLicenseInfoURL = 14;
    inline constexpr uint8_t namePreferredFamily = 16;
    inline constexpr uint8_t namePreferredSubfamily = 17;
    inline constexpr uint8_t nameCompatibleFull = 18;
    inline constexpr uint8_t nameSampleText = 19;
    inline constexpr uint8_t namePostScriptCIDFindfontName = 20;

    /// Returns the platform name for the given platform ID.
    constexpr std::string_view platformName(const uint8_t platformId) noexcept {
        switch (platformId) {
            case platformUnicode:   return "Unicode";
            case platformMacintosh: return "Macintosh";
            case platformISO:       return "ISO";
            case platformMicrosoft: return "Microsoft";
            default:                return "Custom";
        }
    }

    /// Returns the encoding name for the given platform and encoding ID, empty string_view if unknown.
    constexpr std::string_view encodingName(const uint8_t platformId, const uint8_t encodingId) noexcept {
        if (platformId == platformUnicode) {
            // Unicode specific encodings
            switch (encodingId) {
                case encodingUnicode10Semantics:        return "Unicode 1.0 semantics";
                case encodingUnicode11Semantics:        return "Unicode 1.1 semantics";
                case encodingISO10646Semantics:         return "ISO 10646:1993 semantics";
                case encodingUnicode20SemanticsBMPOnly: return "Unicode 2.0 and onwards semantics (BMP only)";
                case encodingUnicode20Semantics:        return "Unicode 2.0 and onwards semantics (non-BMP allowed)";
                case encodingUnicodeVariationSequences: return "Unicode Variation Sequences";
                case encodingFullUnicodeCoverage:       return "Full Unicode coverage";
                default:                                return {};
            }
        } else if (platformId == platformMacintosh) {
            // Macintosh specific encodings
            switch (encodingId) {
                case encodingRoman:      return "Roman";
                case encodingJapanese:   return "Japanese";
                case encodingChinese:    return "Chinese";
                case encodingKorean:     return "Korean";
                case encodingArabic:     return "Arabi";
                case encodingHebrew:     return "Hebrew";
                case encodingGreek:      return "Greek";
                case encodingRussian:    return "Russian";
                case encodingRSymbol:    return "RSymbol";
                case encodingDevanagari: return "Devanagari";
                case encodingGurmukhi:   return "Gurmukhi";
                case encodingGujarati:   return "Gujarati";
                case encodingOriya:      return "Oriya";
                case encodingBengali:    return "Bengali";
                case encodingTamil:      return "Tamil";
                case encodingTelugu:     return "Telugu";
                case encodingKannada:    return "Kannada";
                case encodingMalayalam:  return "Malayalam";
                case encodingSinhalese:  return "Sinhalese";
                case encodingBurmese:    return "Burmese";
                case encodingKhmer:      return "Khmer";
                case encodingThai:       return "Thai";
                case encodingLaotian:    return "Laotian";
                case encodingGeorgian:   return "Georgian";
                case encodingArmenian:   return "Armenian";
                case encodingMaldivian:  return "Maldivian";
                case encodingTibetan:    return "Tibetan";
                case encodingMongolian:  return "Mongolian";
                case encodingGeez:       return "Geez";
                case encodingSlavic:     return "Slavic";
                case encodingVietnamese: return "Vietnamese";
                case encodingSindhi:     return "Sindhi";
                case encodingUninterp:   return "Uninterpreted";
                default:                 return {};
            }
        } else if (platformId == platformISO) {
            // ISO specific encodings
            switch (encodingId) {
                case encodingASCII:     return "7-bit ASCII";
                case encodingISO10646:  return "ISO 10646";
                case encodingISO8859_1: return "ISO 8859-1";
                default:                return {};
            }
        } else if (platformId == platformMicrosoft) {
            // Windows specific encodings
            switch (encodingId) {
                case encodingSymbol:   return "Symbol";
                case encodingUnicode:  return "Unicode";
                case encodingShiftJIS: return "ShiftJIS";
                case encodingPRC:      return "PRC";
                case encodingBig5:     return "Big5";
                case encodingWansung:  return "Wansung";
                case encodingJohab:    return "Johab";
                case 7:                return "Reserved";
                case 8:                return "Reserved";
                case 9:                return "Reserved";
                case encodingUCS4:     return "UCS-4";
                default:               return {};
            }
        }
        return {};
    }

    /// Returns the language name for the given platform and language ID, empty string_view if unknown.
    constexpr std::string_view languageName(const uint8_t platformId, const uint16_t languageId) noexcept {
        if (platformId == platformMacintosh) {
            switch (languageId) {
                case languageEnglish:     return "English";
                case languageFrench:      return "French";
                case languageGerman:      return "German";
                case languageItalian:     return "Italian";
                case languageDutch:       return "Dutch";
                case languageSwedish:     return "Swedish";
                case languageSpanish:     return "Spanish";
                case languageDanish:      return "Danish";
                case languagePortuguese:  return "Portuguese";
                case languageNorwegian:   return "Norwegian";
                case languageHebrew:      return "Hebrew";
                case languageJapanese:    return "Japanese";
                case languageArabic:      return "Arabic";
                case languageFinnish:     return "Finnish";
                case languageGreek:       return "Greek";
                case languageIcelandic:   return "Icelandic";
                case languageMaltese:     return "Maltese";
                case languageTurkish:     return "Turkish";
                case languageYugoslavian: return "Yugoslavian";
                case languageChinese:     return "Chinese";
                case languageUrdu:        return "Urdu";
                case languageHindi:       return "Hindi";
                case languageThai:        return "Thai";
                default:                  return {};
            }
        } else if (platformId == platformMicrosoft) {
            switch (languageId) {
                case languageSQI: return "Albanian (Albania)";
                case languageEUQ: return "Basque (Basque)";
                case languageBEL: return "Byelorussian (Byelorussia)";
                case languageBGR: return "Bulgarian (Bulgaria)";
                case languageCAT: return "Catalan (Catalan)";
                case languageSHL: return "Croatian (Croatian)";
                case languageCSY: return "Czech (Czech)";
                case languageDAN: return "Danish (Danish)";
                case languageNLD: return "Dutch (Dutch (Standard))";
                case languageNLB: return "Dutch (Belgian (Flemish))";
                case languageENU: return "English (American)";
                case languageENG: return "English (British)";
                case languageENA: return "English (Australian)";
                case languageENC: return "English (Canadian)";
                case languageENZ: return "English (New Zealand)";
                case languageENI: return "English (Ireland)";
                case languageETI: return "Estonian (Estonia)";
                case languageFIN: return "Finnish (Finnish)";
                case languageFRA: return "French (French (Standard))";
                case languageFRB: return "French (Belgian)";
                case languageFRC: return "French (Canadian)";
                case languageFRS: return "French (Swiss)";
                case languageFRL: return "French (Luxembourg)";
                case languageDEU: return "German (German (Standard))";
                case languageDES: return "German (Swiss)";
                case languageDEA: return "German (Austrian)";
                case languageDEL: return "German (Luxembourg)";
                case languageDEC: return "German (Liechtenstein)";
                case languageELL: return "Greek (Greek)";
                case languageHUN: return "Hungarian (Hungarian)";
                case languageISL: return "Icelandic (Icelandic)";
                case languageITA: return "Italian (Italian (Standard))";
                case languageITS: return "Italian (Swiss)";
                case languageLVI: return "Latvian (Latvia)";
                case languageLTH: return "Lithuanian (Lithuania)";
                case languageNOR: return "Norwegian (Norwegian (Bokmal))";
                case languageNON: return "Norwegian (Norwegian (Nynorsk))";
                case languagePLK: return "Polish (Polish)";
                case languagePTB: return "Portuguese (Portuguese (Brazilian))";
                case languagePTG: return "Portuguese (Portuguese (Standard))";
                case languageROM: return "Romanian (Romania)";
                case languageRUS: return "Russian (Russian)";
                case languageSKY: return "Slovak (Slovak)";
                case languageSLV: return "Slovenian (Slovenia)";
                case languageESP: return "Spanish (Spanish (Traditional Sort))";
                case languageESM: return "Spanish (Mexican)";
                case languageESN: return "Spanish (Spanish (Modern Sort))";
                case languageSVE: return "Swedish (Swedish)";
                case languageTRK: return "Turkish (Turkish)";
                case languageUKR: return "Ukrainian (Ukraine)";
                default:          return {};
            }
        }
        return {};
    }

    /// Returns the name ID description for the given name ID, empty string_view if unknown.
    constexpr std::string_view nameName(const uint8_t nameId) noexcept {
        switch (nameId) {
            case nameCopyrightNotice:           return "Copyright notice";
            case nameFontFamilyName:            return "Font Family name";
            case nameFontSubfamilyName:         return "Font Subfamily name";
            case nameUniqueFontIdentifier:      return "Unique font identifier";
            case nameFullFontName:              return "Full font name";
            case nameVersionString:             return "Version string";
            case namePostscriptName:            return "Postscript name";
            case nameTrademark:                 return "Trademark";
            case nameManufacturerName:          return "Manufacturer Name";
            case nameDesigner:                  return "Designer";
            case nameDescription:               return "Description";
            case nameURLVendor:                 return "URL Vendor";
            case nameURLDesigner:               return "URL Designer";
            case nameLicenseDescription:        return "License Description";
            case nameLicenseInfoURL:            return "License Info URL";
            case namePreferredFamily:           return "Preferred Family";
            case namePreferredSubfamily:        return "Preferred Subfamily";
            case nameCompatibleFull:            return "Compatible Full";
            case nameSampleText:                return "Sample text";
            case namePostScriptCIDFindfontName: return "PostScript CID findfont name";
            default:                            return {};
        }
    }

}  // namespace jau::font::typecast2::ot::table::id

#endif  // JAU_FONT_TYPECAST_OT_TABLE_ID_HPP_
