//
//  sidecar_cache_metadata.hpp
//  FeatureUnlock.kext
//
//  Sidecar-private, allocation-free dyld split-cache metadata validation.
//  The same functions are compiled into the kext and the private host-side
//  native-cache probe so production parser predicates are not reimplemented
//  in Python.
//

#ifndef sidecar_cache_metadata_hpp
#define sidecar_cache_metadata_hpp

#include <stddef.h>
#include <stdint.h>
#include <string.h>

namespace SidecarCacheMetadata {

static constexpr uint32_t kMaxMappingsPerFile = 16;
static constexpr uint32_t kMaxSubcaches = 16;
static constexpr uint32_t kMaxImages = 20000;
static constexpr uint64_t kHeaderSize = 0x200;
static constexpr uint64_t kMaxImagePathPool = 4 * 1024 * 1024;
static constexpr uint64_t kMaxInstallName = 256;

enum class Result : uint32_t {
    NotStarted = 0,
    Success,
    Unavailable,
    ShortRead,
    InvalidStructure,
    ArithmeticOverflow,
    MissingSubcache,
    UuidMismatch,
    ImageMissing,
    ImageAmbiguous
};

enum class Field : uint32_t {
    None = 0,
    FileOpen,
    FileReference,
    FileIo,
    FileSize,
    HeaderSize,
    HeaderMagic,
    Platform,
    MainSharedRegionStart,
    MappingOffset,
    MappingCount,
    MappingTableRange,
    MappingSize,
    MappingVmOverflow,
    MappingFileRange,
    MappingOverlap,
    MappingWithSlideOffset,
    MappingWithSlideCount,
    SubcacheArrayOffset,
    SubcacheCount,
    SubcacheTableRange,
    SubcacheEntrySize,
    SubcacheSuffix,
    SubcacheSuffixDuplicate,
    SubcacheUuidDuplicate,
    SubcacheUuid,
    SubcacheRole,
    SubcacheVmOffsetOverflow,
    SubcacheHeaderStart,
    SubcacheFirstMappingStart,
    ImagesOffset,
    ImagesCount,
    ImageTableRange,
    ImagePathOffset,
    ImagePathPoolRange,
    ImagePathTermination,
    ImageCardinality,
    VmRangeLength,
    VmRangeOverflow,
    VmRangeAmbiguous,
    VmFileOffsetOverflow,
    VmFileRange
};

struct Validation {
    Result result;
    Field field;
    uint64_t expected;
    uint64_t observed;
};

struct __attribute__((packed)) CacheHeaderV1 {
    char magic[16];
    uint32_t mappingOffset;
    uint32_t mappingCount;
    uint32_t imagesOffsetOld;
    uint32_t imagesCountOld;
    uint64_t dyldBaseAddress;
    uint64_t codeSignatureOffset;
    uint64_t codeSignatureSize;
    uint64_t slideInfoOffsetUnused;
    uint64_t slideInfoSizeUnused;
    uint64_t localSymbolsOffset;
    uint64_t localSymbolsSize;
    uint8_t uuid[16];
    uint64_t cacheType;
    uint32_t branchPoolsOffset;
    uint32_t branchPoolsCount;
    uint64_t dyldInCacheMH;
    uint64_t dyldInCacheEntry;
    uint64_t imagesTextOffset;
    uint64_t imagesTextCount;
    uint64_t patchInfoAddr;
    uint64_t patchInfoSize;
    uint64_t otherImageGroupAddrUnused;
    uint64_t otherImageGroupSizeUnused;
    uint64_t progClosuresAddr;
    uint64_t progClosuresSize;
    uint64_t progClosuresTrieAddr;
    uint64_t progClosuresTrieSize;
    uint32_t platform;
    uint32_t flags;
    uint64_t sharedRegionStart;
    uint64_t sharedRegionSize;
    uint64_t maxSlide;
    uint64_t dylibsImageArrayAddr;
    uint64_t dylibsImageArraySize;
    uint64_t dylibsTrieAddr;
    uint64_t dylibsTrieSize;
    uint64_t otherImageArrayAddr;
    uint64_t otherImageArraySize;
    uint64_t otherTrieAddr;
    uint64_t otherTrieSize;
    uint32_t mappingWithSlideOffset;
    uint32_t mappingWithSlideCount;
    uint64_t dylibsPBLStateArrayAddrUnused;
    uint64_t dylibsPBLSetAddr;
    uint64_t programsPBLSetPoolAddr;
    uint64_t programsPBLSetPoolSize;
    uint64_t programTrieAddr;
    uint32_t programTrieSize;
    uint32_t osVersion;
    uint32_t altPlatform;
    uint32_t altOsVersion;
    uint64_t swiftOptsOffset;
    uint64_t swiftOptsSize;
    uint32_t subCacheArrayOffset;
    uint32_t subCacheArrayCount;
    uint8_t symbolFileUUID[16];
    uint64_t rosettaReadOnlyAddr;
    uint64_t rosettaReadOnlySize;
    uint64_t rosettaReadWriteAddr;
    uint64_t rosettaReadWriteSize;
    uint32_t imagesOffset;
    uint32_t imagesCount;
    uint32_t cacheSubType;
    uint32_t padding;
    uint64_t objcOptsOffset;
    uint64_t objcOptsSize;
    uint64_t cacheAtlasOffset;
    uint64_t cacheAtlasSize;
    uint64_t dynamicDataOffset;
    uint64_t dynamicDataMaxSize;
};

struct __attribute__((packed)) CacheMapping {
    uint64_t address;
    uint64_t size;
    uint64_t fileOffset;
    uint32_t maxProt;
    uint32_t initProt;
};

struct __attribute__((packed)) CacheImageInfo {
    uint64_t address;
    uint64_t modTime;
    uint64_t inode;
    uint32_t pathFileOffset;
    uint32_t pad;
};

struct __attribute__((packed)) CacheSubcacheEntryV2 {
    uint8_t uuid[16];
    uint64_t cacheVMOffset;
    char fileSuffix[32];
};

struct FileView {
    uint64_t size;
    const CacheMapping *mappings;
    uint32_t mappingCount;
};

static_assert(sizeof(CacheHeaderV1) == 0x200, "cache header prefix");
static_assert(offsetof(CacheHeaderV1, subCacheArrayOffset) == 0x188, "subcache fields");
static_assert(offsetof(CacheHeaderV1, imagesOffset) == 0x1C0, "image fields");
static_assert(sizeof(CacheMapping) == 32, "cache mapping size");
static_assert(sizeof(CacheImageInfo) == 32, "cache image size");
static_assert(sizeof(CacheSubcacheEntryV2) == 56, "subcache entry size");

inline Validation success() {
    return {Result::Success, Field::None, 0, 0};
}

inline Validation failure(
    Result result,
    Field field,
    uint64_t expected,
    uint64_t observed
) {
    return {result, field, expected, observed};
}

inline bool addOverflow(uint64_t a, uint64_t b, uint64_t &result) {
    result = a + b;
    return result < a;
}

inline bool mulOverflow(uint64_t a, uint64_t b, uint64_t &result) {
    if (a != 0 && b > UINT64_MAX / a)
        return true;
    result = a * b;
    return false;
}

inline bool rangeWithin(uint64_t offset, uint64_t length, uint64_t size) {
    uint64_t end;
    return !addOverflow(offset, length, end) && end <= size;
}

inline bool cacheMagicValid(const char magic[16]) {
    static constexpr char expected[16] {
        'd','y','l','d','_','v','1',' ','x','8','6','_','6','4','h','\0'
    };
    return memcmp(magic, expected, sizeof(expected)) == 0;
}

inline Validation validateHeader(
    const CacheHeaderV1 &header,
    uint64_t fileSize,
    bool mainCache
) {
    if (fileSize < sizeof(CacheHeaderV1))
        return failure(Result::ShortRead, Field::HeaderSize, sizeof(CacheHeaderV1), fileSize);
    if (!cacheMagicValid(header.magic))
        return failure(Result::InvalidStructure, Field::HeaderMagic, 1, 0);
    if (header.mappingCount == 0 || header.mappingCount > kMaxMappingsPerFile)
        return failure(Result::InvalidStructure, Field::MappingCount, kMaxMappingsPerFile, header.mappingCount);
    uint64_t mappingBytes;
    if (mulOverflow(header.mappingCount, sizeof(CacheMapping), mappingBytes))
        return failure(Result::ArithmeticOverflow, Field::MappingTableRange, UINT64_MAX / sizeof(CacheMapping), header.mappingCount);
    if (!rangeWithin(header.mappingOffset, mappingBytes, fileSize)) {
        uint64_t end;
        const bool overflow = addOverflow(header.mappingOffset, mappingBytes, end);
        return failure(overflow ? Result::ArithmeticOverflow : Result::InvalidStructure, Field::MappingTableRange, fileSize, overflow ? UINT64_MAX : end);
    }
    // The legacy mapping table above is the table consumed by this parser.
    // Preserve mapping-with-slide metadata diagnostically, but do not guess a
    // structure revision or authorize from a table that is not consumed.
    if (header.platform != 1)
        return failure(Result::InvalidStructure, Field::Platform, 1, header.platform);
    if (header.sharedRegionStart == 0)
        return failure(Result::InvalidStructure, Field::MainSharedRegionStart, 1, 0);
    if (mainCache) {
        if (header.subCacheArrayCount == 0 || header.subCacheArrayCount > kMaxSubcaches)
            return failure(Result::InvalidStructure, Field::SubcacheCount, kMaxSubcaches, header.subCacheArrayCount);
        uint64_t tableBytes;
        if (mulOverflow(header.subCacheArrayCount, sizeof(CacheSubcacheEntryV2), tableBytes))
            return failure(Result::ArithmeticOverflow, Field::SubcacheEntrySize, UINT64_MAX / sizeof(CacheSubcacheEntryV2), header.subCacheArrayCount);
        if (!rangeWithin(header.subCacheArrayOffset, tableBytes, fileSize)) {
            uint64_t end;
            const bool overflow = addOverflow(header.subCacheArrayOffset, tableBytes, end);
            return failure(overflow ? Result::ArithmeticOverflow : Result::InvalidStructure, Field::SubcacheTableRange, fileSize, overflow ? UINT64_MAX : end);
        }
    } else if (header.subCacheArrayCount != 0) {
        return failure(Result::InvalidStructure, Field::SubcacheRole, 0, header.subCacheArrayCount);
    }
    return success();
}

inline Validation validateMappings(
    const CacheMapping *mappings,
    uint32_t count,
    uint64_t fileSize
) {
    if (mappings == nullptr || count == 0 || count > kMaxMappingsPerFile)
        return failure(Result::InvalidStructure, Field::MappingCount, kMaxMappingsPerFile, count);
    for (uint32_t index = 0; index < count; index++) {
        const auto &mapping = mappings[index];
        if (mapping.size == 0)
            return failure(Result::InvalidStructure, Field::MappingSize, 1, 0);
        uint64_t vmEnd;
        if (addOverflow(mapping.address, mapping.size, vmEnd))
            return failure(Result::ArithmeticOverflow, Field::MappingVmOverflow, UINT64_MAX - mapping.address, mapping.size);
        if (!rangeWithin(mapping.fileOffset, mapping.size, fileSize)) {
            uint64_t fileEnd;
            const bool overflow = addOverflow(mapping.fileOffset, mapping.size, fileEnd);
            return failure(overflow ? Result::ArithmeticOverflow : Result::InvalidStructure, Field::MappingFileRange, fileSize, overflow ? UINT64_MAX : fileEnd);
        }
        for (uint32_t prior = 0; prior < index; prior++) {
            uint64_t priorEnd;
            if (addOverflow(mappings[prior].address, mappings[prior].size, priorEnd))
                return failure(Result::ArithmeticOverflow, Field::MappingVmOverflow, UINT64_MAX - mappings[prior].address, mappings[prior].size);
            if (mapping.address < priorEnd && mappings[prior].address < vmEnd)
                return failure(Result::InvalidStructure, Field::MappingOverlap, priorEnd, mapping.address);
        }
    }
    return success();
}

inline Validation validateSuffix(const char suffix[32], size_t &length) {
    length = 0;
    while (length < 32 && suffix[length] != '\0')
        length++;
    if (length == 0 || length == 32 || suffix[0] != '.')
        return failure(Result::InvalidStructure, Field::SubcacheSuffix, 1, length);
    for (size_t index = 1; index < length; index++) {
        const char value = suffix[index];
        if (!((value >= '0' && value <= '9') ||
              (value >= 'A' && value <= 'Z') ||
              (value >= 'a' && value <= 'z') ||
              value == '_' || value == '.'))
            return failure(Result::InvalidStructure, Field::SubcacheSuffix, 1, static_cast<uint8_t>(value));
    }
    return success();
}

inline Validation validateSubcacheRelation(
    const CacheHeaderV1 &mainHeader,
    const CacheSubcacheEntryV2 &entry,
    const CacheHeaderV1 &subHeader,
    const CacheMapping &firstMapping
) {
    if (memcmp(subHeader.uuid, entry.uuid, 16) != 0)
        return failure(Result::UuidMismatch, Field::SubcacheUuid, 1, 0);
    if (subHeader.platform != mainHeader.platform)
        return failure(Result::InvalidStructure, Field::Platform, mainHeader.platform, subHeader.platform);
    if (subHeader.subCacheArrayCount != 0)
        return failure(Result::InvalidStructure, Field::SubcacheRole, 0, subHeader.subCacheArrayCount);
    uint64_t expectedStart;
    if (addOverflow(mainHeader.sharedRegionStart, entry.cacheVMOffset, expectedStart))
        return failure(Result::ArithmeticOverflow, Field::SubcacheVmOffsetOverflow, UINT64_MAX - mainHeader.sharedRegionStart, entry.cacheVMOffset);
    if (subHeader.sharedRegionStart != expectedStart)
        return failure(Result::InvalidStructure, Field::SubcacheHeaderStart, expectedStart, subHeader.sharedRegionStart);
    if (firstMapping.address != expectedStart)
        return failure(Result::InvalidStructure, Field::SubcacheFirstMappingStart, expectedStart, firstMapping.address);
    return success();
}

inline Validation validateImageTable(
    const CacheHeaderV1 &header,
    uint64_t mainFileSize,
    uint64_t &bytes
) {
    if (header.imagesCount == 0 || header.imagesCount > kMaxImages)
        return failure(Result::InvalidStructure, Field::ImagesCount, kMaxImages, header.imagesCount);
    if (mulOverflow(header.imagesCount, sizeof(CacheImageInfo), bytes))
        return failure(Result::ArithmeticOverflow, Field::ImageTableRange, UINT64_MAX / sizeof(CacheImageInfo), header.imagesCount);
    if (!rangeWithin(header.imagesOffset, bytes, mainFileSize)) {
        uint64_t end;
        const bool overflow = addOverflow(header.imagesOffset, bytes, end);
        return failure(overflow ? Result::ArithmeticOverflow : Result::InvalidStructure, Field::ImageTableRange, mainFileSize, overflow ? UINT64_MAX : end);
    }
    return success();
}

inline Validation imagePathPool(
    const CacheImageInfo *images,
    uint32_t count,
    uint64_t fileSize,
    uint64_t &minimum,
    uint64_t &end
) {
    if (images == nullptr || count == 0)
        return failure(Result::InvalidStructure, Field::ImagesCount, 1, count);
    minimum = UINT64_MAX;
    uint64_t maximum = 0;
    for (uint32_t index = 0; index < count; index++) {
        const uint64_t path = images[index].pathFileOffset;
        if (path >= fileSize)
            return failure(Result::InvalidStructure, Field::ImagePathOffset, fileSize, path);
        if (path < minimum)
            minimum = path;
        if (path > maximum)
            maximum = path;
    }
    if (addOverflow(maximum, kMaxInstallName, end))
        return failure(Result::ArithmeticOverflow, Field::ImagePathPoolRange, UINT64_MAX - maximum, kMaxInstallName);
    if (end > fileSize)
        end = fileSize;
    if (minimum >= end || end - minimum > kMaxImagePathPool)
        return failure(Result::InvalidStructure, Field::ImagePathPoolRange, kMaxImagePathPool, end >= minimum ? end - minimum : UINT64_MAX);
    return success();
}

inline Validation validateImagePath(
    const char *path,
    uint64_t available,
    uint64_t &length
) {
    if (path == nullptr || available == 0)
        return failure(Result::ShortRead, Field::ImagePathTermination, 1, 0);
    length = 0;
    while (length < available && path[length] != '\0')
        length++;
    if (length == 0 || length == available || length >= kMaxInstallName)
        return failure(Result::InvalidStructure, Field::ImagePathTermination, kMaxInstallName - 1, length);
    return success();
}

inline Validation locateVmRange(
    const FileView *files,
    uint32_t fileCount,
    uint64_t address,
    uint64_t length,
    int requiredExecutable,
    uint32_t &fileIndex,
    uint64_t &fileOffset
) {
    if (files == nullptr || length == 0)
        return failure(Result::InvalidStructure, Field::VmRangeLength, 1, length);
    uint64_t end;
    if (addOverflow(address, length, end))
        return failure(Result::ArithmeticOverflow, Field::VmRangeOverflow, UINT64_MAX - address, length);
    uint32_t matches = 0;
    for (uint32_t index = 0; index < fileCount; index++) {
        for (uint32_t mappingIndex = 0; mappingIndex < files[index].mappingCount; mappingIndex++) {
            const auto &mapping = files[index].mappings[mappingIndex];
            uint64_t mappingEnd;
            if (addOverflow(mapping.address, mapping.size, mappingEnd))
                return failure(Result::ArithmeticOverflow, Field::MappingVmOverflow, UINT64_MAX - mapping.address, mapping.size);
            if (address < mapping.address || end > mappingEnd)
                continue;
            const bool executable = (mapping.initProt & 0x4U) != 0;
            if (requiredExecutable >= 0 && executable != (requiredExecutable != 0))
                continue;
            const uint64_t relative = address - mapping.address;
            uint64_t resolved;
            if (addOverflow(mapping.fileOffset, relative, resolved))
                return failure(Result::ArithmeticOverflow, Field::VmFileOffsetOverflow, UINT64_MAX - mapping.fileOffset, relative);
            if (!rangeWithin(resolved, length, files[index].size))
                return failure(Result::InvalidStructure, Field::VmFileRange, files[index].size, resolved + length);
            fileIndex = index;
            fileOffset = resolved;
            matches++;
        }
    }
    if (matches != 1)
        return failure(Result::InvalidStructure, Field::VmRangeAmbiguous, 1, matches);
    return success();
}

} // namespace SidecarCacheMetadata

#endif /* sidecar_cache_metadata_hpp */
