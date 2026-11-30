#include "types.h"
#include "pml/pml_country_region.h"

// The countries a player can say they live in, and the regions of the 18 countries that are divided into regions: the
// message file with their names, and the order a choice lists them in. The file's name is a guess: the ROM has no
// string for it. sRussiaDistrictsList, sPolandProvincesList, sSwedenCountyList and sStateNumberList are swan's
// names, and the other lists are named after them.

typedef struct {
    u8 country;
    // Which country's place data, 18 for the world
    u8 placeDataId;
    // The message file with the names of the regions
    u16 messageFileId;
    const u8 *regionOrder;
    u8 regionCount;
    // The highest region number. Sweden's regions skip a number
    u8 regionMax;
} SubdividedCountry;

static const u8 sArgentinaProvincesList[] = {
    1, 3, 4, 5, 2, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24,
};

static const u8 sAustraliaStatesList[] = {
    1, 2, 3, 4, 5, 6, 7, 8,
};

static const u8 sBrazilStatesList[] = {
    1, 3, 4, 5, 6, 7, 9, 8, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 22, 21, 2, 23, 24, 25, 26, 27,
};

static const u8 sCanadaProvincesList[] = {
    1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13,
};

static const u8 sChinaProvincesList[] = {
    1,  2,  3,  4,  5,  6,  7,  8,  9,  10, 11, 12, 32, 13, 14, 19, 15,
    16, 17, 18, 33, 20, 21, 22, 23, 24, 25, 26, 27, 29, 28, 30, 31,
};

static const u8 sGermanyStatesList[] = {
    1, 2, 3, 4, 5, 6, 7, 9, 8, 10, 11, 12, 13, 14, 15, 16,
};

static const u8 sSpainCommunitiesList[] = {
    1, 2, 3, 4, 5, 6, 7, 9, 8, 10, 11, 12, 16, 13, 14, 15, 17,
};

static const u8 sFinlandProvincesList[] = {
    1, 3, 2, 5, 4, 6,
};

static const u8 sFranceRegionsList[] = {
    2, 1, 4, 13, 12, 22, 6, 5, 11, 3, 18, 19, 21, 8, 17, 7, 15, 10, 16, 14, 20, 9,
};

static const u8 sUKRegionsList[] = {
    2, 1, 3, 4, 6, 5, 7, 8, 9, 10, 11, 12,
};

static const u8 sIndiaStatesList[] = {
    1,  2,  3,  4,  5,  6,  7,  8,  9,  10, 11, 12, 13, 14, 15, 16, 17, 18,
    19, 20, 21, 24, 22, 23, 25, 26, 27, 28, 29, 30, 31, 32, 34, 33, 35,
};

static const u8 sItalyRegionsList[] = {
    1, 13, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 14, 15, 17, 16, 18, 19, 20,
};

static const u8 sJapanPrefecturesList[] = {
    26, 8, 5,  15, 41, 21, 43, 10, 24, 13, 37, 2,  4,  1,  3,  31, 11, 20, 6,  40, 49, 17, 42, 46, 29,
    27, 7, 48, 23, 45, 32, 18, 47, 36, 50, 30, 44, 14, 28, 35, 25, 12, 39, 16, 34, 19, 33, 9,  38, 22,
};

static const u8 sNorwayCountiesList[] = {
    1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 22, 14, 15, 16, 17, 18, 19, 20, 21,
};

static const u8 sPolandProvincesList[] = {
    15, 13, 2, 6, 5, 1, 3, 4, 7, 8, 10, 11, 12, 9, 14, 16,
};

static const u8 sRussiaDistrictsList[] = {
    1, 2, 8, 3, 5, 6, 7, 4,
};

static const u8 sSwedenCountyList[] = {
    1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22,
};

static const u8 sStateNumberList[] = {
    1,  2,  3,  4,  5,  6,  7,  8,  9,  10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26,
    27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51,
};

// The first entry stands for a country that isn't divided
static const SubdividedCountry sSubdividedCountries[] = {
    { COUNTRY_NONE, 18, 0x1b6, NULL, 0, 0 },
    { 9, 0, 0x1a3, sArgentinaProvincesList, NELEMS(sArgentinaProvincesList), 24 },
    { 12, 1, 0x1a4, sAustraliaStatesList, NELEMS(sAustraliaStatesList), 8 },
    { 28, 2, 0x1a5, sBrazilStatesList, NELEMS(sBrazilStatesList), 27 },
    { 36, 3, 0x1a6, sCanadaProvincesList, NELEMS(sCanadaProvincesList), 13 },
    { 43, 4, 0x1a7, sChinaProvincesList, NELEMS(sChinaProvincesList), 33 },
    { 79, 5, 0x1a8, sGermanyStatesList, NELEMS(sGermanyStatesList), 16 },
    { 195, 6, 0x1a9, sSpainCommunitiesList, NELEMS(sSpainCommunitiesList), 17 },
    { 72, 7, 0x1aa, sFinlandProvincesList, NELEMS(sFinlandProvincesList), 6 },
    { 73, 8, 0x1ab, sFranceRegionsList, NELEMS(sFranceRegionsList), 22 },
    { 218, 9, 0x1ac, sUKRegionsList, NELEMS(sUKRegionsList), 12 },
    { 95, 10, 0x1ad, sIndiaStatesList, NELEMS(sIndiaStatesList), 35 },
    { 102, 11, 0x1ae, sItalyRegionsList, NELEMS(sItalyRegionsList), 20 },
    { COUNTRY_JAPAN, 12, 0x1af, sJapanPrefecturesList, NELEMS(sJapanPrefecturesList), 50 },
    { 155, 13, 0x1b0, sNorwayCountiesList, NELEMS(sNorwayCountiesList), 22 },
    { 166, 14, 0x1b1, sPolandProvincesList, NELEMS(sPolandProvincesList), 16 },
    { 174, 15, 0x1b2, sRussiaDistrictsList, NELEMS(sRussiaDistrictsList), 8 },
    { 200, 16, 0x1b3, sSwedenCountyList, NELEMS(sSwedenCountyList), 22 },
    { 220, 17, 0x1b5, sStateNumberList, NELEMS(sStateNumberList), 51 },
};

const u8 gSelectableCountries[130] = {
    1,   2,   3,   6,   8,   9,   12,  13,  15,  16,  17,  18,  20,  21,  22,  23,  25,  27,  28,  29,  31,  33,
    34,  35,  36,  40,  42,  43,  45,  47,  48,  49,  51,  53,  54,  58,  60,  61,  62,  63,  64,  71,  72,  73,
    74,  76,  79,  80,  81,  82,  83,  84,  85,  87,  88,  90,  91,  92,  93,  94,  95,  96,  98,  99,  101, 102,
    103, 105, 106, 109, 111, 115, 117, 118, 121, 125, 128, 130, 132, 134, 138, 139, 141, 145, 147, 148, 149, 150,
    151, 155, 156, 157, 160, 161, 163, 164, 166, 167, 173, 174, 181, 185, 186, 188, 189, 190, 191, 194, 170, 195,
    196, 198, 199, 200, 201, 203, 219, 205, 206, 210, 211, 215, 217, 218, 220, 221, 222, 224, 226, 227,
};

const int gSelectableCountryCount = NELEMS(gSelectableCountries);

u32 Country_GetSubdividedCount(void) {
    return NELEMS(sSubdividedCountries);
}

u32 getSubdividedCountryArrayNumber(u32 country) {
    u32 i;

    for (i = 0; i < NELEMS(sSubdividedCountries); i++) {
        if (country == sSubdividedCountries[i].country) {
            return i;
        }
    }
    return 0;
}

u32 CountryHasProvinces(u32 country) {
    u32 i;

    for (i = 0; i < NELEMS(sSubdividedCountries); i++) {
        if (country == sSubdividedCountries[i].country) {
            return sSubdividedCountries[i].regionMax;
        }
    }
    return 0;
}

u32 fetchFileNumberOfDividedCountry(u32 country) {
    return getFileNumberForSubdividedRegion(getSubdividedCountryArrayNumber(country));
}

u32 getFileNumberForSubdividedRegion(u32 index) {
    if (index < NELEMS(sSubdividedCountries)) {
        return sSubdividedCountries[index].messageFileId;
    }
    return 0x1b6;
}

u32 Country_GetSubdividedCountryCode(u32 index) {
    if (index < NELEMS(sSubdividedCountries)) {
        return sSubdividedCountries[index].country;
    }
    return COUNTRY_NONE;
}

u32 Country_GetPlaceDataID(u32 index) {
    if (index < NELEMS(sSubdividedCountries)) {
        return sSubdividedCountries[index].placeDataId;
    }
    return 18;
}

u32 Country_GetJapan(void) {
    return COUNTRY_JAPAN;
}

BOOL Country_IsValidPlace(u32 country, u32 region, BOOL japanOnly) {
    int i;

    if (country >= COUNTRY_CODE_COUNT) {
        return FALSE;
    }
    if (country != COUNTRY_NONE) {
        if (region == 0 && CountryHasProvinces(country)) {
            return FALSE;
        }
        // The original tests the country again, and its loop test is a 0/1 value, which keeps the loop entered at
        // its test (docs/matching.md)
        if (country != COUNTRY_NONE) {
            for (i = 0; i < gSelectableCountryCount ? TRUE : FALSE; i++) {
                if (gSelectableCountries[i] == country) {
                    break;
                }
            }
            if (i >= gSelectableCountryCount) {
                return FALSE;
            }
        }
    }
    if (CountryHasProvinces(country) < region) {
        return FALSE;
    }
    if (japanOnly == TRUE && country != COUNTRY_JAPAN && country != COUNTRY_NONE) {
        return FALSE;
    }
    return TRUE;
}

u8 Country_GetValidCountry(u8 country, u8 region, u8 japanOnly) {
    if (!Country_IsValidPlace(country, region, japanOnly)) {
        country = COUNTRY_NONE;
    }
    return country;
}

u8 Country_GetValidRegion(u8 country, u8 region, u8 japanOnly) {
    if (!Country_IsValidPlace(country, region, japanOnly)) {
        region = 0;
    }
    return region;
}

BOOL Country_GetRegionOrder(u32 country, const u8 **order, u32 *count) {
    u32 index = getSubdividedCountryArrayNumber(country);

    if (index == 0) {
        return FALSE;
    }
    *order = sSubdividedCountries[index].regionOrder;
    *count = sSubdividedCountries[index].regionCount;
    return TRUE;
}
