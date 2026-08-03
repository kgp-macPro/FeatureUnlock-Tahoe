// Public, synthetic tests for the production Sidecar split-cache predicates.
// No Apple binary or private runtime evidence is required.

#include "sidecar_cache_metadata.hpp"

#include <cstdio>
#include <cstring>
#include <limits>

using namespace SidecarCacheMetadata;

static unsigned passed;

static bool resultIs(const Validation &value, Result result, Field field) {
    return value.result == result && value.field == field;
}

#define EXPECT(condition) do { \
    if (!(condition)) { \
        std::fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #condition); \
        return 1; \
    } \
    passed++; \
} while (0)

static CacheHeaderV1 header(bool mainCache = true) {
    CacheHeaderV1 value {};
    const char magic[16] {
        'd','y','l','d','_','v','1',' ','x','8','6','_','6','4','h','\0'
    };
    std::memcpy(value.magic, magic, sizeof(magic));
    value.mappingOffset = 0x400;
    value.mappingCount = 1;
    value.platform = 1;
    value.sharedRegionStart = mainCache ? 0x180000000ULL : 0x280000000ULL;
    value.subCacheArrayOffset = mainCache ? 0x800 : 0;
    value.subCacheArrayCount = mainCache ? 1 : 0;
    value.imagesOffset = 0x1000;
    value.imagesCount = 1;
    return value;
}

int main() {
    constexpr uint64_t fileSize = 0x10000;
    EXPECT(sizeof(CacheHeaderV1) == 0x200);
    EXPECT(sizeof(CacheSubcacheEntryV2) == 56);

    auto mainHeader = header();
    auto childHeader = header(false);
    EXPECT(cacheMagicValid(mainHeader.magic));
    auto badMagic = mainHeader;
    badMagic.magic[0] = 'x';
    EXPECT(!cacheMagicValid(badMagic.magic));
    EXPECT(resultIs(validateHeader(mainHeader, fileSize, true), Result::Success, Field::None));
    EXPECT(resultIs(validateHeader(childHeader, fileSize, false), Result::Success, Field::None));
    EXPECT(resultIs(validateHeader(mainHeader, 0x1FF, true), Result::ShortRead, Field::HeaderSize));
    EXPECT(resultIs(validateHeader(badMagic, fileSize, true), Result::InvalidStructure, Field::HeaderMagic));
    auto changed = mainHeader;
    changed.mappingCount = 0;
    EXPECT(resultIs(validateHeader(changed, fileSize, true), Result::InvalidStructure, Field::MappingCount));
    changed = mainHeader;
    changed.mappingCount = kMaxMappingsPerFile + 1;
    EXPECT(resultIs(validateHeader(changed, fileSize, true), Result::InvalidStructure, Field::MappingCount));
    changed = mainHeader;
    changed.mappingOffset = fileSize - 8;
    EXPECT(resultIs(validateHeader(changed, fileSize, true), Result::InvalidStructure, Field::MappingTableRange));
    changed = mainHeader;
    changed.platform = 2;
    EXPECT(resultIs(validateHeader(changed, fileSize, true), Result::InvalidStructure, Field::Platform));
    changed = mainHeader;
    changed.sharedRegionStart = 0;
    EXPECT(resultIs(validateHeader(changed, fileSize, true), Result::InvalidStructure, Field::MainSharedRegionStart));
    changed = mainHeader;
    changed.subCacheArrayCount = 0;
    EXPECT(resultIs(validateHeader(changed, fileSize, true), Result::InvalidStructure, Field::SubcacheCount));
    changed = mainHeader;
    changed.subCacheArrayCount = kMaxSubcaches + 1;
    EXPECT(resultIs(validateHeader(changed, fileSize, true), Result::InvalidStructure, Field::SubcacheCount));
    changed = mainHeader;
    changed.subCacheArrayOffset = fileSize - 1;
    EXPECT(resultIs(validateHeader(changed, fileSize, true), Result::InvalidStructure, Field::SubcacheTableRange));
    changed = childHeader;
    changed.subCacheArrayCount = 1;
    EXPECT(resultIs(validateHeader(changed, fileSize, false), Result::InvalidStructure, Field::SubcacheRole));

    CacheMapping mappings[2] {{0x280000000ULL, 0x1000, 0, 7, 5}, {0x280002000ULL, 0x1000, 0x2000, 7, 3}};
    EXPECT(resultIs(validateMappings(mappings, 2, fileSize), Result::Success, Field::None));
    EXPECT(resultIs(validateMappings(nullptr, 1, fileSize), Result::InvalidStructure, Field::MappingCount));
    CacheMapping badMappings[2];
    std::memcpy(badMappings, mappings, sizeof(mappings));
    badMappings[0].size = 0;
    EXPECT(resultIs(validateMappings(badMappings, 2, fileSize), Result::InvalidStructure, Field::MappingSize));
    std::memcpy(badMappings, mappings, sizeof(mappings));
    badMappings[0].address = std::numeric_limits<uint64_t>::max() - 4;
    badMappings[0].size = 8;
    EXPECT(resultIs(validateMappings(badMappings, 2, fileSize), Result::ArithmeticOverflow, Field::MappingVmOverflow));
    std::memcpy(badMappings, mappings, sizeof(mappings));
    badMappings[0].fileOffset = fileSize - 8;
    EXPECT(resultIs(validateMappings(badMappings, 2, fileSize), Result::InvalidStructure, Field::MappingFileRange));
    std::memcpy(badMappings, mappings, sizeof(mappings));
    badMappings[1].address = mappings[0].address + 0x800;
    EXPECT(resultIs(validateMappings(badMappings, 2, fileSize), Result::InvalidStructure, Field::MappingOverlap));

    char suffix[32] {};
    std::memcpy(suffix, ".01", 4);
    size_t suffixLength = 0;
    EXPECT(resultIs(validateSuffix(suffix, suffixLength), Result::Success, Field::None) && suffixLength == 3);
    char emptySuffix[32] {};
    EXPECT(resultIs(validateSuffix(emptySuffix, suffixLength), Result::InvalidStructure, Field::SubcacheSuffix));
    char unterminated[32];
    std::memset(unterminated, 'a', sizeof(unterminated));
    EXPECT(resultIs(validateSuffix(unterminated, suffixLength), Result::InvalidStructure, Field::SubcacheSuffix));
    char wrongPrefix[32] {};
    std::memcpy(wrongPrefix, "x01", 4);
    EXPECT(resultIs(validateSuffix(wrongPrefix, suffixLength), Result::InvalidStructure, Field::SubcacheSuffix));
    char invalidSuffix[32] {};
    std::memcpy(invalidSuffix, ".0/", 4);
    EXPECT(resultIs(validateSuffix(invalidSuffix, suffixLength), Result::InvalidStructure, Field::SubcacheSuffix));

    CacheSubcacheEntryV2 entry {};
    entry.cacheVMOffset = 0x100000000ULL;
    std::memcpy(entry.uuid, "0123456789abcdef", 16);
    std::memcpy(childHeader.uuid, entry.uuid, 16);
    CacheMapping first {0x280000000ULL, 0x1000, 0, 7, 5};
    EXPECT(resultIs(validateSubcacheRelation(mainHeader, entry, childHeader, first), Result::Success, Field::None));
    auto badEntry = entry;
    badEntry.uuid[0] ^= 1;
    EXPECT(resultIs(validateSubcacheRelation(mainHeader, badEntry, childHeader, first), Result::UuidMismatch, Field::SubcacheUuid));
    auto badChild = childHeader;
    badChild.platform = 2;
    EXPECT(resultIs(validateSubcacheRelation(mainHeader, entry, badChild, first), Result::InvalidStructure, Field::Platform));
    badChild = childHeader;
    badChild.subCacheArrayCount = 1;
    EXPECT(resultIs(validateSubcacheRelation(mainHeader, entry, badChild, first), Result::InvalidStructure, Field::SubcacheRole));
    auto overflowMain = mainHeader;
    overflowMain.sharedRegionStart = std::numeric_limits<uint64_t>::max() - 4;
    badEntry = entry;
    badEntry.cacheVMOffset = 8;
    EXPECT(resultIs(validateSubcacheRelation(overflowMain, badEntry, childHeader, first), Result::ArithmeticOverflow, Field::SubcacheVmOffsetOverflow));
    badChild = childHeader;
    badChild.sharedRegionStart++;
    EXPECT(resultIs(validateSubcacheRelation(mainHeader, entry, badChild, first), Result::InvalidStructure, Field::SubcacheHeaderStart));
    auto badFirst = first;
    badFirst.address++;
    EXPECT(resultIs(validateSubcacheRelation(mainHeader, entry, childHeader, badFirst), Result::InvalidStructure, Field::SubcacheFirstMappingStart));

    uint64_t bytes = 0;
    EXPECT(resultIs(validateImageTable(mainHeader, fileSize, bytes), Result::Success, Field::None));
    changed = mainHeader;
    changed.imagesCount = 0;
    EXPECT(resultIs(validateImageTable(changed, fileSize, bytes), Result::InvalidStructure, Field::ImagesCount));
    changed = mainHeader;
    changed.imagesCount = kMaxImages + 1;
    EXPECT(resultIs(validateImageTable(changed, fileSize, bytes), Result::InvalidStructure, Field::ImagesCount));
    changed = mainHeader;
    changed.imagesOffset = fileSize - 1;
    EXPECT(resultIs(validateImageTable(changed, fileSize, bytes), Result::InvalidStructure, Field::ImageTableRange));

    CacheImageInfo images[2] {{0, 0, 0, 0x2000, 0}, {0, 0, 0, 0x3000, 0}};
    uint64_t minimum = 0, end = 0;
    EXPECT(resultIs(imagePathPool(images, 2, fileSize, minimum, end), Result::Success, Field::None));
    EXPECT(resultIs(imagePathPool(nullptr, 2, fileSize, minimum, end), Result::InvalidStructure, Field::ImagesCount));
    images[1].pathFileOffset = fileSize;
    EXPECT(resultIs(imagePathPool(images, 2, fileSize, minimum, end), Result::InvalidStructure, Field::ImagePathOffset));

    uint64_t length = 0;
    const char installName[] = "/System/Library/PrivateFrameworks/VideoProcessing.framework/Versions/A/VideoProcessing";
    EXPECT(resultIs(validateImagePath(installName, sizeof(installName), length), Result::Success, Field::None));
    EXPECT(resultIs(validateImagePath(nullptr, 0, length), Result::ShortRead, Field::ImagePathTermination));
    char noTerminator[8];
    std::memset(noTerminator, 'a', sizeof(noTerminator));
    EXPECT(resultIs(validateImagePath(noTerminator, sizeof(noTerminator), length), Result::InvalidStructure, Field::ImagePathTermination));

    FileView view {fileSize, mappings, 2};
    uint32_t fileIndex = 0;
    uint64_t fileOffset = 0;
    EXPECT(resultIs(locateVmRange(&view, 1, mappings[0].address + 8, 16, 1, fileIndex, fileOffset), Result::Success, Field::None));
    EXPECT(fileIndex == 0 && fileOffset == 8);
    EXPECT(resultIs(locateVmRange(&view, 1, mappings[0].address, 0, 1, fileIndex, fileOffset), Result::InvalidStructure, Field::VmRangeLength));
    EXPECT(resultIs(locateVmRange(&view, 1, std::numeric_limits<uint64_t>::max() - 4, 8, 1, fileIndex, fileOffset), Result::ArithmeticOverflow, Field::VmRangeOverflow));
    EXPECT(resultIs(locateVmRange(&view, 1, 0x1000, 8, 1, fileIndex, fileOffset), Result::InvalidStructure, Field::VmRangeAmbiguous));
    FileView duplicateViews[2] {view, view};
    EXPECT(resultIs(locateVmRange(duplicateViews, 2, mappings[0].address, 8, 1, fileIndex, fileOffset), Result::InvalidStructure, Field::VmRangeAmbiguous));
    EXPECT(resultIs(locateVmRange(&view, 1, mappings[1].address, 8, 1, fileIndex, fileOffset), Result::InvalidStructure, Field::VmRangeAmbiguous));
    auto badViewMapping = mappings[0];
    badViewMapping.fileOffset = fileSize - 4;
    FileView badView {fileSize, &badViewMapping, 1};
    EXPECT(resultIs(locateVmRange(&badView, 1, badViewMapping.address, 8, 1, fileIndex, fileOffset), Result::InvalidStructure, Field::VmFileRange));

    std::printf("Sidecar cache metadata production predicates: %u/%u PASS\n", passed, passed);
    return 0;
}
