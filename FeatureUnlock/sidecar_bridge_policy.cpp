//
//  sidecar_bridge_policy.cpp
//  FeatureUnlock.kext
//
//  Fail-closed Darwin-25 x86_64 VideoProcessing policy preflight.  This is a
//  private MacPro7,1 Hackintosh research experiment, is not intrinsically
//  Sidecar-only, must not be enabled on genuine Apple MacPro7,1 hardware, and
//  is not a Sidecar fix.
//

#include "sidecar_bridge_policy.hpp"
#include "sidecar_cache_metadata.hpp"

#include <Headers/kern_file.hpp>
#include <Headers/kern_util.hpp>
#include <IOKit/IORegistryEntry.h>
#include <libkern/c++/OSBoolean.h>
#include <libkern/c++/OSNumber.h>
#include <libkern/c++/OSString.h>
#include <mach-o/loader.h>
#include <mach/clock_types.h>
#include <kern/clock.h>
#include <kern/thread_call.h>
#include <stddef.h>
#include <stdint.h>
#include <stdatomic.h>
#include <string.h>
#include <sys/fcntl.h>
#include <sys/syslimits.h>
#include <sys/vnode.h>

namespace SidecarBridgePolicy {
namespace {

static constexpr char kVersion[] = "2.3.1";
static constexpr char kCacheEntryPath[] =
    "/System/Volumes/Preboot/Cryptexes/OS/System/Library/dyld/"
    "dyld_shared_cache_x86_64h";
static constexpr char kInstallName[] =
    "/System/Library/PrivateFrameworks/VideoProcessing.framework/Versions/A/"
    "VideoProcessing";
static constexpr char kCodecPropertiesExport[] =
    "_VCPCodecCopyProperties";
static constexpr char kCompressionSessionExport[] =
    "_VCPCompressionSessionCreate";
static constexpr char kMacProBoard[] = "Mac-27AD2F918AE68F61";
static constexpr char kIMacProBoard[] = "Mac-7BA5B2D9E42DDD94";
static constexpr char kBridgeEncodeKey[] = "BridgeEncode";
static constexpr char kPreferenceDomain[] = "com.apple.VideoProcessing";
static constexpr char kMissingBridgeWarning[] =
    "Remote encode requested on mac w/o bridge co-processor; ignoring";
static constexpr char kScope[] =
    "Darwin-25-x86_64-MacPro7,1-Hackintosh-semantic-VideoProcessing-"
    "BridgeEncode-policy-research;not-Sidecar-only;"
    "do-not-enable-on-genuine-MacPro7,1";
static constexpr char kResearchStatus[] =
    "generic-locator-only;unresolved-receiver-RTCP-presentation-boundary;"
    "not-a-Sidecar-fix";
static constexpr char kSemantics[] =
    "neutralize-only-MacPro7,1-immediate-true-branch;"
    "fall-through-to-native-BridgeEncode-policy";
static constexpr char kConsumers[] =
    "_VCPCodecCopyProperties-and-_VCPCompressionSessionCreate;"
    "exactly-one-helper-call-each;two-image-wide-callers";

static constexpr size_t kPageSize = 4096;
static constexpr size_t kHelperLength = 0xA0;
static constexpr size_t kMaxHelperFunctionLength = 0x200;
static constexpr size_t kBranchOffset = 0x3D;
static constexpr size_t kBranchLength = 2;
static constexpr size_t kStreamChunk = 64 * 1024;
static constexpr size_t kMaxMappingsPerFile =
    SidecarCacheMetadata::kMaxMappingsPerFile;
static constexpr size_t kMaxSubcaches =
    SidecarCacheMetadata::kMaxSubcaches;
static constexpr size_t kMaxFamilyFiles = kMaxSubcaches + 1;
static constexpr size_t kMaxInstallName =
    SidecarCacheMetadata::kMaxInstallName;
static constexpr size_t kMaxLoadCommands = 512;
static constexpr size_t kMaxLoadCommandBytes = 64 * 1024;
static constexpr size_t kMaxFunctionStartsBytes = 1024 * 1024;
static constexpr size_t kMaxExportTrieBytes = 1024 * 1024;
static constexpr size_t kMaxConsumerBytes = 1024 * 1024;
static constexpr uint32_t kPreflightRetryCount = 20;
static constexpr uint32_t kPreflightRetryMilliseconds = 250;

static constexpr uint8_t kOriginalBranch[kBranchLength] {0x74, 0x37};
static constexpr uint8_t kReplacementBranch[kBranchLength] {0x90, 0x90};

// One native semantic form is present in 25F71, 25F84, and 25G72.  Exactly
// twenty complete fields are relocation-tolerant: five RIP-relative LEA
// disp32 fields, eight CALL rel32 fields, and seven short-branch disp8
// fields.  The remaining 101 bytes, including every opcode, stay invariant.
static constexpr uint8_t kHelperPattern[kHelperLength] {
    0x55,0x48,0x89,0xE5,0x53,0x50,0xE8,0x00,0x00,0x00,0x00,0x48,0x85,0xC0,0x74,0x00,
    0x48,0x89,0xC3,0x48,0x8D,0x35,0x00,0x00,0x00,0x00,0x48,0x89,0xC7,0x31,0xD2,0xE8,
    0x00,0x00,0x00,0x00,0x48,0x85,0xC0,0x74,0x00,0x48,0x8D,0x35,0x00,0x00,0x00,0x00,
    0x48,0x89,0xDF,0x31,0xD2,0xE8,0x00,0x00,0x00,0x00,0x48,0x85,0xC0,0x74,0x00,0x48,
    0x89,0xDF,0xE8,0x00,0x00,0x00,0x00,0x48,0x8D,0x3D,0x00,0x00,0x00,0x00,0x48,0x8D,
    0x35,0x00,0x00,0x00,0x00,0x31,0xDB,0x31,0xD2,0xE8,0x00,0x00,0x00,0x00,0x84,0xC0,
    0x74,0x00,0xBF,0x03,0x00,0x00,0x00,0xE8,0x00,0x00,0x00,0x00,0x48,0x85,0xC0,0x74,
    0x00,0x48,0x89,0xC7,0xEB,0x00,0x48,0x89,0xDF,0xE8,0x00,0x00,0x00,0x00,0xB3,0x01,
    0x89,0xD8,0x48,0x83,0xC4,0x08,0x5B,0x5D,0xC3,0x48,0x8D,0x35,0x00,0x00,0x00,0x00,
    0x31,0xDB,0xBF,0x04,0x00,0x00,0x00,0x31,0xC0,0xE8,0x00,0x00,0x00,0x00,0xEB,0x00,
};

static constexpr uint8_t kHelperMask[kHelperLength] {
    0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0x00,0x00,0x00,0x00,0xFF,0xFF,0xFF,0xFF,0x00,
    0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0x00,0x00,0x00,0x00,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,
    0x00,0x00,0x00,0x00,0xFF,0xFF,0xFF,0xFF,0x00,0xFF,0xFF,0xFF,0x00,0x00,0x00,0x00,
    0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0x00,0x00,0x00,0x00,0xFF,0xFF,0xFF,0xFF,0x00,0xFF,
    0xFF,0xFF,0xFF,0x00,0x00,0x00,0x00,0xFF,0xFF,0xFF,0x00,0x00,0x00,0x00,0xFF,0xFF,
    0xFF,0x00,0x00,0x00,0x00,0xFF,0xFF,0xFF,0xFF,0xFF,0x00,0x00,0x00,0x00,0xFF,0xFF,
    0xFF,0x00,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0x00,0x00,0x00,0x00,0xFF,0xFF,0xFF,0xFF,
    0x00,0xFF,0xFF,0xFF,0xFF,0x00,0xFF,0xFF,0xFF,0xFF,0x00,0x00,0x00,0x00,0xFF,0xFF,
    0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0x00,0x00,0x00,0x00,
    0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0xFF,0x00,0x00,0x00,0x00,0xFF,0x00,
};

struct MaskedField {
    uint16_t offset;
    uint8_t length;
};

static constexpr MaskedField kMaskedFields[] {
    {0x16,4},{0x2C,4},{0x4A,4},{0x51,4},{0x8C,4},
    {0x07,4},{0x20,4},{0x36,4},{0x43,4},{0x5A,4},{0x68,4},{0x7A,4},{0x9A,4},
    {0x0F,1},{0x28,1},{0x3E,1},{0x61,1},{0x70,1},{0x75,1},{0x9F,1}
};

static_assert(sizeof(kHelperPattern) == kHelperLength, "Sidecar helper length");
static_assert(sizeof(kHelperMask) == kHelperLength, "Sidecar mask length");
static_assert(sizeof(kMaskedFields) / sizeof(kMaskedFields[0]) == 20, "masked field count");
static_assert(ATOMIC_INT_LOCK_FREE == 2, "32-bit state atomics");

enum class Gate : uint32_t {
    Unrequested = 0,
    Ineligible,
    Pending,
    TargetArrivedBeforeAuthorization,
    Authorized,
    Applying,
    Applied,
    FailedClosed
};

enum class Stage : uint32_t {
    Unrequested = 0,
    Unsupported,
    WrongModel,
    ObserverInstalled,
    PreflightPending,
    CacheFamilyResolved,
    ImageResolved,
    HelperUnique,
    FunctionBoundaryVerified,
    PlatformWitnessesVerified,
    PolicyWitnessesVerified,
    ConsumersVerified,
    TargetAuthorized,
    TargetPageObserved,
    OriginalMatched,
    MutationApplied,
    PostWriteVerified,
    PostWriteFailedRestored,
    RestoreFailed,
    FailedClosed
};

enum class FailReason : uint32_t {
    None = 0,
    UnsupportedDarwinOrArchitecture,
    WrongSmbios,
    ObserverRouteFailed,
    CacheEntryUnavailable,
    UnsupportedCacheFormat,
    MalformedCacheMetadata,
    MissingSubcache,
    ShortRead,
    ArithmeticOverflow,
    ImageMissing,
    ImageAmbiguous,
    MachOInvalid,
    InstallNameMismatch,
    FunctionStartsInvalid,
    ExportTrieInvalid,
    ExportMissing,
    OriginalMissing,
    OriginalDuplicate,
    ReplacementPresent,
    MixedState,
    FunctionBoundaryMismatch,
    PlatformWitnessMissing,
    PlatformComparisonChanged,
    BranchChanged,
    BranchTargetChanged,
    RemotePolicyChanged,
    LocalPolicyChanged,
    ConsumerChanged,
    ConsumerCallerCount,
    PageGeometry,
    TargetArrivedEarly,
    AuthorizationIdentityMismatch,
    ExactOriginalMismatch,
    AlreadyReplaced,
    PostWriteMismatch,
    RestoreMismatch,
    AuthorizationRace
};

enum class CacheSubstage : uint32_t {
    NotStarted = 0,
    MainEntryProbe,
    MainFileRetained,
    MainHeaderRead,
    MainHeaderValidated,
    MainMappingsValidated,
    MainFamilyFieldsValidated,
    SubcacheTableRead,
    SubcacheTableValidated,
    SubcacheEntrySelected,
    SubcacheFileRetained,
    SubcacheHeaderRead,
    SubcacheHeaderValidated,
    SubcacheMappingsValidated,
    SubcacheRelationValidated,
    CacheFamilyComplete,
    ImageTableRead,
    ImageTableValidated,
    ImagePathPoolRead,
    VideoProcessingResolved
};

enum class CacheReadResult : uint32_t {
    NotAttempted = 0,
    Success,
    InvalidRange,
    VnodeReferenceFailed,
    FileIoFailed
};

using CacheHeaderV1 = SidecarCacheMetadata::CacheHeaderV1;
using CacheMapping = SidecarCacheMetadata::CacheMapping;
using CacheImageInfo = SidecarCacheMetadata::CacheImageInfo;
using CacheSubcacheEntryV2 =
    SidecarCacheMetadata::CacheSubcacheEntryV2;

struct __attribute__((packed)) CacheCfString {
    uint64_t isa;
    uint64_t flags;
    uint64_t pointer;
    uint64_t length;
};

static_assert(sizeof(CacheCfString) == 32, "CFString cache object size");

struct FamilyFile {
    vnode_t vnode;
    uint32_t vid;
    uint64_t size;
    uint8_t uuid[16];
    char suffix[33];
    char path[PATH_MAX];
    CacheMapping mappings[kMaxMappingsPerFile];
    uint32_t mappingCount;
    bool retained;
};

struct CacheFamily {
    FamilyFile files[kMaxFamilyFiles];
    uint32_t fileCount;
    CacheHeaderV1 mainHeader;
};

struct ImageLayout {
    uint64_t imageAddress;
    uint64_t textAddress;
    uint64_t textSize;
    uint64_t textFileOffset;
    uint64_t linkeditFileOffset;
    uint64_t linkeditSize;
    uint64_t functionStartsFileOffset;
    uint64_t functionStartsSize;
    uint64_t exportFileOffset;
    uint64_t exportSize;
    uint8_t uuid[16];
    uint32_t sourceIndex;
};

struct MatchResult {
    uint32_t count;
    uint64_t fileOffset;
    uint64_t vmAddress;
    uint8_t bytes[kHelperLength];
};

struct Authorization {
    vnode_t vnode;
    uint32_t vid;
    uint64_t sourceFileSize;
    uint64_t validationPageOffset;
    uint32_t helperPageOffset;
    uint32_t branchPageOffset;
    uint64_t imageAddress;
    uint64_t imageTextAddress;
    uint64_t imageTextSize;
    uint64_t helperAddress;
    uint64_t codecConsumerAddress;
    uint64_t compressionConsumerAddress;
    uint8_t cacheUuid[16];
    uint8_t sourceUuid[16];
    uint8_t imageUuid[16];
    char sourceSuffix[33];
    char installName[kMaxInstallName];
    uint8_t nativeWindow[kHelperLength];
    uint8_t replacementWindow[kHelperLength];
    uint32_t generation;
};

static CacheFamily gFamily {};
static Authorization gAuthorization {};
static _Atomic(uint32_t) gGate =
    ATOMIC_VAR_INIT(static_cast<uint32_t>(Gate::Unrequested));
static _Atomic(uint32_t) gStage =
    ATOMIC_VAR_INIT(static_cast<uint32_t>(Stage::Unrequested));
static _Atomic(uint32_t) gFailReason =
    ATOMIC_VAR_INIT(static_cast<uint32_t>(FailReason::None));
static _Atomic(uint32_t) gOriginalCount = ATOMIC_VAR_INIT(0);
static _Atomic(uint32_t) gReplacementCount = ATOMIC_VAR_INIT(0);
static _Atomic(uint32_t) gHelperCallerCount = ATOMIC_VAR_INIT(0);
static _Atomic(uint32_t) gTargetPageObserved = ATOMIC_VAR_INIT(0);
static _Atomic(uint32_t) gExactOriginalMatched = ATOMIC_VAR_INIT(0);
static _Atomic(uint32_t) gMutationApplied = ATOMIC_VAR_INIT(0);
static _Atomic(uint32_t) gPostWriteVerified = ATOMIC_VAR_INIT(0);
static _Atomic(uint32_t) gRetryCount = ATOMIC_VAR_INIT(0);
static _Atomic(uint32_t) gCacheSubstage =
    ATOMIC_VAR_INIT(static_cast<uint32_t>(CacheSubstage::NotStarted));
static _Atomic(uint32_t) gCacheParserResult =
    ATOMIC_VAR_INIT(static_cast<uint32_t>(
        SidecarCacheMetadata::Result::NotStarted
    ));
static _Atomic(uint32_t) gCacheFailureField =
    ATOMIC_VAR_INIT(static_cast<uint32_t>(
        SidecarCacheMetadata::Field::None
    ));
static _Atomic(uint64_t) gCacheExpected = ATOMIC_VAR_INIT(0);
static _Atomic(uint64_t) gCacheObserved = ATOMIC_VAR_INIT(0);
static _Atomic(uint32_t) gCacheFileIndex = ATOMIC_VAR_INIT(UINT32_MAX);
static _Atomic(uint32_t) gCacheSubcacheIndex =
    ATOMIC_VAR_INIT(UINT32_MAX);
static _Atomic(uint32_t) gCacheFileOpenResult = ATOMIC_VAR_INIT(0);
static _Atomic(uint32_t) gCacheFileReferenceResult = ATOMIC_VAR_INIT(0);
static _Atomic(uint32_t) gCacheReadReferenceResult = ATOMIC_VAR_INIT(0);
static _Atomic(uint32_t) gCacheReadResult =
    ATOMIC_VAR_INIT(static_cast<uint32_t>(
        CacheReadResult::NotAttempted
    ));
static _Atomic(uint32_t) gCacheFileIoResult = ATOMIC_VAR_INIT(0);
static _Atomic(uint64_t) gCacheFileSize = ATOMIC_VAR_INIT(0);
static _Atomic(uint64_t) gCacheReadOffset = ATOMIC_VAR_INIT(0);
static _Atomic(uint64_t) gCacheReadLength = ATOMIC_VAR_INIT(0);
static _Atomic(uint32_t) gCacheHeaderMagicValid = ATOMIC_VAR_INIT(0);
static _Atomic(uint64_t) gCacheMappingOffset = ATOMIC_VAR_INIT(0);
static _Atomic(uint64_t) gCacheMappingCount = ATOMIC_VAR_INIT(0);
static _Atomic(uint64_t) gCacheMappingWithSlideOffset = ATOMIC_VAR_INIT(0);
static _Atomic(uint64_t) gCacheMappingWithSlideCount = ATOMIC_VAR_INIT(0);
static _Atomic(uint64_t) gCacheSubcacheArrayOffset = ATOMIC_VAR_INIT(0);
static _Atomic(uint64_t) gCacheSubcacheCount = ATOMIC_VAR_INIT(0);
static _Atomic(uint64_t) gCacheSubcacheEntrySize =
    ATOMIC_VAR_INIT(sizeof(CacheSubcacheEntryV2));
static _Atomic(uint64_t) gCacheMainStart = ATOMIC_VAR_INIT(0);
static _Atomic(uint64_t) gCacheVmOffset = ATOMIC_VAR_INIT(0);
static _Atomic(uint64_t) gCacheSubcacheHeaderStart = ATOMIC_VAR_INIT(0);
static _Atomic(uint64_t) gCacheFirstMappingStart = ATOMIC_VAR_INIT(0);
static _Atomic(uint32_t) gCacheUuidWords[4] {
    ATOMIC_VAR_INIT(0U), ATOMIC_VAR_INIT(0U),
    ATOMIC_VAR_INIT(0U), ATOMIC_VAR_INIT(0U)
};
static _Atomic(uint64_t) gCacheSuffixWords[4] {
    ATOMIC_VAR_INIT(0ULL), ATOMIC_VAR_INIT(0ULL),
    ATOMIC_VAR_INIT(0ULL), ATOMIC_VAR_INIT(0ULL)
};
static _Atomic(uint32_t) gCacheSuffixLength = ATOMIC_VAR_INIT(0);
static bool gRequested {};
static bool gEligible {};
static bool gExactMacPro71 {};
static thread_call_t gPreflightCall {};
static thread_call_t gPublisherCall {};
static uint32_t gPublisherPass {};

static void setCacheSubstage(CacheSubstage substage) {
    atomic_store_explicit(
        &gCacheSubstage,
        static_cast<uint32_t>(substage),
        memory_order_release
    );
}

static void storeCacheUuid(const uint8_t uuid[16]) {
    for (size_t index = 0; index < 4; index++) {
        uint32_t word = 0;
        if (uuid != nullptr)
            memcpy(&word, uuid + index * sizeof(word), sizeof(word));
        atomic_store_explicit(
            &gCacheUuidWords[index],
            word,
            memory_order_relaxed
        );
    }
}

static void storeCacheSuffix(const char *suffix) {
    uint8_t bytes[32] {};
    size_t length = 0;
    if (suffix != nullptr) {
        length = strnlen(suffix, sizeof(bytes) - 1);
        memcpy(bytes, suffix, length);
    }
    for (size_t index = 0; index < 4; index++) {
        uint64_t word = 0;
        memcpy(&word, bytes + index * sizeof(word), sizeof(word));
        atomic_store_explicit(
            &gCacheSuffixWords[index],
            word,
            memory_order_relaxed
        );
    }
    atomic_store_explicit(
        &gCacheSuffixLength,
        static_cast<uint32_t>(length),
        memory_order_release
    );
}

static void setCacheContext(
    uint32_t fileIndex,
    uint32_t subcacheIndex,
    const char *suffix
) {
    atomic_store_explicit(
        &gCacheFileIndex,
        fileIndex,
        memory_order_relaxed
    );
    atomic_store_explicit(
        &gCacheSubcacheIndex,
        subcacheIndex,
        memory_order_relaxed
    );
    storeCacheSuffix(suffix);
}

static void recordCacheValidation(
    const SidecarCacheMetadata::Validation &validation
) {
    atomic_store_explicit(
        &gCacheExpected,
        validation.expected,
        memory_order_relaxed
    );
    atomic_store_explicit(
        &gCacheObserved,
        validation.observed,
        memory_order_relaxed
    );
    atomic_store_explicit(
        &gCacheFailureField,
        static_cast<uint32_t>(validation.field),
        memory_order_relaxed
    );
    atomic_store_explicit(
        &gCacheParserResult,
        static_cast<uint32_t>(validation.result),
        memory_order_release
    );
}

static void resetCacheDiagnostics() {
    setCacheSubstage(CacheSubstage::NotStarted);
    recordCacheValidation({
        SidecarCacheMetadata::Result::NotStarted,
        SidecarCacheMetadata::Field::None,
        0,
        0
    });
    atomic_store_explicit(&gCacheFileIndex, UINT32_MAX, memory_order_relaxed);
    atomic_store_explicit(&gCacheSubcacheIndex, UINT32_MAX, memory_order_relaxed);
    atomic_store_explicit(&gCacheFileOpenResult, 0, memory_order_relaxed);
    atomic_store_explicit(&gCacheFileReferenceResult, 0, memory_order_relaxed);
    atomic_store_explicit(&gCacheReadReferenceResult, 0, memory_order_relaxed);
    atomic_store_explicit(
        &gCacheReadResult,
        static_cast<uint32_t>(CacheReadResult::NotAttempted),
        memory_order_relaxed
    );
    atomic_store_explicit(&gCacheFileIoResult, 0, memory_order_relaxed);
    atomic_store_explicit(&gCacheFileSize, 0, memory_order_relaxed);
    atomic_store_explicit(&gCacheReadOffset, 0, memory_order_relaxed);
    atomic_store_explicit(&gCacheReadLength, 0, memory_order_relaxed);
    atomic_store_explicit(&gCacheHeaderMagicValid, 0, memory_order_relaxed);
    atomic_store_explicit(&gCacheMappingOffset, 0, memory_order_relaxed);
    atomic_store_explicit(&gCacheMappingCount, 0, memory_order_relaxed);
    atomic_store_explicit(&gCacheMappingWithSlideOffset, 0, memory_order_relaxed);
    atomic_store_explicit(&gCacheMappingWithSlideCount, 0, memory_order_relaxed);
    atomic_store_explicit(&gCacheSubcacheArrayOffset, 0, memory_order_relaxed);
    atomic_store_explicit(&gCacheSubcacheCount, 0, memory_order_relaxed);
    atomic_store_explicit(&gCacheMainStart, 0, memory_order_relaxed);
    atomic_store_explicit(&gCacheVmOffset, 0, memory_order_relaxed);
    atomic_store_explicit(&gCacheSubcacheHeaderStart, 0, memory_order_relaxed);
    atomic_store_explicit(&gCacheFirstMappingStart, 0, memory_order_relaxed);
    storeCacheUuid(nullptr);
    storeCacheSuffix(nullptr);
}

static bool addOverflow(uint64_t a, uint64_t b, uint64_t &result) {
    return SidecarCacheMetadata::addOverflow(a, b, result);
}

static bool mulOverflow(uint64_t a, uint64_t b, uint64_t &result) {
    return SidecarCacheMetadata::mulOverflow(a, b, result);
}

static bool rangeWithin(uint64_t offset, uint64_t length, uint64_t size) {
    return SidecarCacheMetadata::rangeWithin(offset, length, size);
}

static bool bytesEqual(const uint8_t *a, const uint8_t *b, size_t length) {
    return a != nullptr && b != nullptr && memcmp(a, b, length) == 0;
}

static bool maskDefinitionsValid() {
    size_t invariant = 0;
    size_t masked = 0;
    for (size_t index = 0; index < kHelperLength; index++) {
        bool expectedMasked = false;
        for (const auto &field : kMaskedFields) {
            if (index >= field.offset &&
                index < static_cast<size_t>(field.offset + field.length)) {
                expectedMasked = true;
                break;
            }
        }
        if ((kHelperMask[index] == 0) != expectedMasked)
            return false;
        if (expectedMasked)
            masked++;
        else
            invariant++;
    }
    return invariant == 101 && masked == 59 &&
        kHelperPattern[kBranchOffset] == 0x74 &&
        kHelperMask[kBranchOffset] == 0xFF &&
        kHelperMask[kBranchOffset + 1] == 0x00;
}

static bool maskedEqual(
    const uint8_t *bytes,
    const uint8_t *pattern,
    bool replacement
) {
    if (bytes == nullptr || pattern == nullptr)
        return false;
    for (size_t index = 0; index < kHelperLength; index++) {
        if (replacement &&
            (index == kBranchOffset || index == kBranchOffset + 1)) {
            if (bytes[index] != 0x90)
                return false;
            continue;
        }
        if (kHelperMask[index] != 0 && bytes[index] != pattern[index])
            return false;
    }
    return true;
}

static void setStage(Stage stage) {
    atomic_store_explicit(
        &gStage,
        static_cast<uint32_t>(stage),
        memory_order_release
    );
}

static void failClosed(
    FailReason reason,
    Stage stage = Stage::FailedClosed
) {
    uint32_t gate = atomic_load_explicit(&gGate, memory_order_acquire);
    while (gate != static_cast<uint32_t>(Gate::FailedClosed) &&
           !atomic_compare_exchange_weak_explicit(
               &gGate,
               &gate,
               static_cast<uint32_t>(Gate::FailedClosed),
               memory_order_acq_rel,
               memory_order_acquire
           )) {}
    atomic_store_explicit(
        &gFailReason,
        static_cast<uint32_t>(reason),
        memory_order_release
    );
    setStage(stage);
}

static bool readFile(
    const FamilyFile &file,
    uint64_t offset,
    void *buffer,
    size_t length,
    vfs_context_t context
) {
    atomic_store_explicit(&gCacheReadOffset, offset, memory_order_relaxed);
    atomic_store_explicit(&gCacheReadLength, length, memory_order_relaxed);
    atomic_store_explicit(&gCacheFileSize, file.size, memory_order_relaxed);
    uint64_t end = 0;
    const bool overflow = addOverflow(offset, length, end);
    if (buffer == nullptr || length == 0 || overflow ||
        end > file.size ||
        offset > static_cast<uint64_t>(INT64_MAX)) {
        atomic_store_explicit(
            &gCacheReadResult,
            static_cast<uint32_t>(CacheReadResult::InvalidRange),
            memory_order_relaxed
        );
        recordCacheValidation({
            overflow ?
                SidecarCacheMetadata::Result::ArithmeticOverflow :
                SidecarCacheMetadata::Result::ShortRead,
            SidecarCacheMetadata::Field::FileSize,
            file.size,
            overflow ? UINT64_MAX : end
        });
        return false;
    }
    const int referenceError = vnode_getwithref(file.vnode);
    atomic_store_explicit(
        &gCacheReadReferenceResult,
        static_cast<uint32_t>(referenceError),
        memory_order_relaxed
    );
    if (referenceError != 0) {
        atomic_store_explicit(
            &gCacheReadResult,
            static_cast<uint32_t>(CacheReadResult::VnodeReferenceFailed),
            memory_order_relaxed
        );
        recordCacheValidation({
            SidecarCacheMetadata::Result::Unavailable,
            SidecarCacheMetadata::Field::FileReference,
            0,
            static_cast<uint32_t>(referenceError)
        });
        return false;
    }
    const int error = FileIO::readFileData(
        buffer,
        static_cast<off_t>(offset),
        length,
        file.vnode,
        context
    );
    vnode_put(file.vnode);
    atomic_store_explicit(
        &gCacheFileIoResult,
        static_cast<uint32_t>(error),
        memory_order_relaxed
    );
    atomic_store_explicit(
        &gCacheReadResult,
        static_cast<uint32_t>(
            error == 0 ?
                CacheReadResult::Success :
                CacheReadResult::FileIoFailed
        ),
        memory_order_relaxed
    );
    if (error != 0) {
        recordCacheValidation({
            SidecarCacheMetadata::Result::Unavailable,
            SidecarCacheMetadata::Field::FileIo,
            0,
            static_cast<uint32_t>(error)
        });
    }
    return error == 0;
}

static bool retainFile(
    FamilyFile &file,
    const char *path,
    vfs_context_t context
) {
    bzero(&file, sizeof(file));
    vnode_t vnode = nullptr;
    const int lookupError = vnode_lookup(
        path,
        VNODE_LOOKUP_NOFOLLOW,
        &vnode,
        context
    );
    atomic_store_explicit(
        &gCacheFileOpenResult,
        static_cast<uint32_t>(lookupError),
        memory_order_relaxed
    );
    if (lookupError != 0) {
        recordCacheValidation({
            SidecarCacheMetadata::Result::Unavailable,
            SidecarCacheMetadata::Field::FileOpen,
            0,
            static_cast<uint32_t>(lookupError)
        });
        return false;
    }
    const int referenceError = vnode_ref(vnode);
    atomic_store_explicit(
        &gCacheFileReferenceResult,
        static_cast<uint32_t>(referenceError),
        memory_order_relaxed
    );
    if (referenceError != 0) {
        recordCacheValidation({
            SidecarCacheMetadata::Result::Unavailable,
            SidecarCacheMetadata::Field::FileReference,
            0,
            static_cast<uint32_t>(referenceError)
        });
        vnode_put(vnode);
        return false;
    }
    file.vnode = vnode;
    file.vid = vnode_vid(vnode);
    file.size = FileIO::readFileSize(vnode, context);
    atomic_store_explicit(&gCacheFileSize, file.size, memory_order_relaxed);
    file.retained = file.size != 0;
    strlcpy(file.path, path, sizeof(file.path));
    vnode_put(vnode);
    if (!file.retained) {
        recordCacheValidation({
            SidecarCacheMetadata::Result::Unavailable,
            SidecarCacheMetadata::Field::FileSize,
            1,
            0
        });
        vnode_rele(vnode);
        file.vnode = nullptr;
        return false;
    }
    return true;
}

static void releaseFile(FamilyFile &file) {
    if (file.retained && file.vnode != nullptr)
        vnode_rele(file.vnode);
    bzero(&file, sizeof(file));
}

static void releaseFamilyExcept(CacheFamily &family, vnode_t keep) {
    for (uint32_t index = 0; index < family.fileCount; index++) {
        if (family.files[index].vnode != keep)
            releaseFile(family.files[index]);
    }
}

static bool parseMappings(
    FamilyFile &file,
    const CacheHeaderV1 &header,
    vfs_context_t context
) {
    uint64_t bytes = 0;
    if (mulOverflow(header.mappingCount, sizeof(CacheMapping), bytes)) {
        recordCacheValidation({
            SidecarCacheMetadata::Result::ArithmeticOverflow,
            SidecarCacheMetadata::Field::MappingTableRange,
            UINT64_MAX / sizeof(CacheMapping),
            header.mappingCount
        });
        return false;
    }
    if (!readFile(
            file,
            header.mappingOffset,
            file.mappings,
            static_cast<size_t>(bytes),
            context
        ))
        return false;
    file.mappingCount = header.mappingCount;
    const auto validation = SidecarCacheMetadata::validateMappings(
        file.mappings,
        file.mappingCount,
        file.size
    );
    if (validation.result != SidecarCacheMetadata::Result::Success) {
        recordCacheValidation(validation);
        return false;
    }
    return true;
}

static bool readCacheHeader(
    FamilyFile &file,
    CacheHeaderV1 &header,
    vfs_context_t context,
    bool mainCache
) {
    if (file.size < sizeof(header)) {
        recordCacheValidation({
            SidecarCacheMetadata::Result::ShortRead,
            SidecarCacheMetadata::Field::HeaderSize,
            sizeof(header),
            file.size
        });
        return false;
    }
    if (!readFile(file, 0, &header, sizeof(header), context))
        return false;
    setCacheSubstage(
        mainCache ?
            CacheSubstage::MainHeaderRead :
            CacheSubstage::SubcacheHeaderRead
    );
    atomic_store_explicit(
        &gCacheHeaderMagicValid,
        SidecarCacheMetadata::cacheMagicValid(header.magic) ? 1U : 0U,
        memory_order_relaxed
    );
    atomic_store_explicit(
        &gCacheMappingOffset,
        header.mappingOffset,
        memory_order_relaxed
    );
    atomic_store_explicit(
        &gCacheMappingCount,
        header.mappingCount,
        memory_order_relaxed
    );
    atomic_store_explicit(
        &gCacheMappingWithSlideOffset,
        header.mappingWithSlideOffset,
        memory_order_relaxed
    );
    atomic_store_explicit(
        &gCacheMappingWithSlideCount,
        header.mappingWithSlideCount,
        memory_order_relaxed
    );
    atomic_store_explicit(
        &gCacheSubcacheArrayOffset,
        header.subCacheArrayOffset,
        memory_order_relaxed
    );
    atomic_store_explicit(
        &gCacheSubcacheCount,
        header.subCacheArrayCount,
        memory_order_relaxed
    );
    const auto headerValidation = SidecarCacheMetadata::validateHeader(
        header,
        file.size,
        mainCache
    );
    if (headerValidation.result != SidecarCacheMetadata::Result::Success) {
        recordCacheValidation(headerValidation);
        return false;
    }
    memcpy(file.uuid, header.uuid, sizeof(file.uuid));
    if (mainCache) {
        storeCacheUuid(header.uuid);
        atomic_store_explicit(
            &gCacheMainStart,
            header.sharedRegionStart,
            memory_order_relaxed
        );
        setCacheSubstage(CacheSubstage::MainHeaderValidated);
    } else {
        atomic_store_explicit(
            &gCacheSubcacheHeaderStart,
            header.sharedRegionStart,
            memory_order_relaxed
        );
        setCacheSubstage(CacheSubstage::SubcacheHeaderValidated);
    }
    if (!parseMappings(file, header, context))
        return false;
    setCacheSubstage(
        mainCache ?
            CacheSubstage::MainMappingsValidated :
            CacheSubstage::SubcacheMappingsValidated
    );
    return true;
}

static bool resolveCacheFamily(vfs_context_t context) {
    bzero(&gFamily, sizeof(gFamily));
    resetCacheDiagnostics();
    setCacheContext(0, UINT32_MAX, nullptr);
    setCacheSubstage(CacheSubstage::MainEntryProbe);
    if (!retainFile(gFamily.files[0], kCacheEntryPath, context))
        return false;
    setCacheSubstage(CacheSubstage::MainFileRetained);
    gFamily.fileCount = 1;
    if (!readCacheHeader(
            gFamily.files[0],
            gFamily.mainHeader,
            context,
            true
        )) {
        return false;
    }
    setCacheSubstage(CacheSubstage::MainFamilyFieldsValidated);
    uint64_t tableBytes;
    if (mulOverflow(
            gFamily.mainHeader.subCacheArrayCount,
            sizeof(CacheSubcacheEntryV2),
            tableBytes
        )) {
        recordCacheValidation({
            SidecarCacheMetadata::Result::ArithmeticOverflow,
            SidecarCacheMetadata::Field::SubcacheEntrySize,
            UINT64_MAX / sizeof(CacheSubcacheEntryV2),
            gFamily.mainHeader.subCacheArrayCount
        });
        return false;
    }
    auto entries = Buffer::create<CacheSubcacheEntryV2>(
        gFamily.mainHeader.subCacheArrayCount
    );
    if (entries == nullptr) {
        recordCacheValidation({
            SidecarCacheMetadata::Result::Unavailable,
            SidecarCacheMetadata::Field::SubcacheTableRange,
            1,
            0
        });
        return false;
    }
    setCacheSubstage(CacheSubstage::SubcacheTableRead);
    if (!readFile(
            gFamily.files[0],
            gFamily.mainHeader.subCacheArrayOffset,
            entries,
            static_cast<size_t>(tableBytes),
            context
        )) {
        Buffer::deleter(entries);
        return false;
    }
    setCacheSubstage(CacheSubstage::SubcacheTableValidated);
    bool valid = true;
    for (uint32_t index = 0;
         valid && index < gFamily.mainHeader.subCacheArrayCount;
         index++) {
        setCacheContext(gFamily.fileCount, index, nullptr);
        setCacheSubstage(CacheSubstage::SubcacheEntrySelected);
        size_t suffixLength;
        const auto suffixValidation =
            SidecarCacheMetadata::validateSuffix(
                entries[index].fileSuffix,
                suffixLength
            );
        if (suffixValidation.result !=
                SidecarCacheMetadata::Result::Success) {
            recordCacheValidation(suffixValidation);
            valid = false;
            break;
        }
        setCacheContext(
            gFamily.fileCount,
            index,
            entries[index].fileSuffix
        );
        for (uint32_t prior = 0; prior < index; prior++) {
            if (strcmp(
                    entries[index].fileSuffix,
                    entries[prior].fileSuffix
                ) == 0) {
                recordCacheValidation({
                    SidecarCacheMetadata::Result::InvalidStructure,
                    SidecarCacheMetadata::Field::SubcacheSuffixDuplicate,
                    prior,
                    index
                });
                valid = false;
                break;
            }
            if (memcmp(
                    entries[index].uuid,
                    entries[prior].uuid,
                    16
                ) == 0) {
                recordCacheValidation({
                    SidecarCacheMetadata::Result::InvalidStructure,
                    SidecarCacheMetadata::Field::SubcacheUuidDuplicate,
                    prior,
                    index
                });
                valid = false;
                break;
            }
        }
        if (!valid)
            break;
        char path[PATH_MAX];
        if (strlcpy(path, kCacheEntryPath, sizeof(path)) >= sizeof(path) ||
            strlcat(path, entries[index].fileSuffix, sizeof(path)) >=
                sizeof(path)) {
            recordCacheValidation({
                SidecarCacheMetadata::Result::InvalidStructure,
                SidecarCacheMetadata::Field::SubcacheSuffix,
                sizeof(path) - 1,
                strlen(kCacheEntryPath) + suffixLength
            });
            valid = false;
            break;
        }
        FamilyFile &file = gFamily.files[gFamily.fileCount];
        CacheHeaderV1 header {};
        if (!retainFile(file, path, context)) {
            recordCacheValidation({
                SidecarCacheMetadata::Result::MissingSubcache,
                SidecarCacheMetadata::Field::FileOpen,
                0,
                atomic_load_explicit(
                    &gCacheFileOpenResult,
                    memory_order_relaxed
                )
            });
            valid = false;
            break;
        }
        setCacheSubstage(CacheSubstage::SubcacheFileRetained);
        if (!readCacheHeader(file, header, context, false)) {
            releaseFile(file);
            valid = false;
            break;
        }
        atomic_store_explicit(
            &gCacheVmOffset,
            entries[index].cacheVMOffset,
            memory_order_relaxed
        );
        atomic_store_explicit(
            &gCacheSubcacheHeaderStart,
            header.sharedRegionStart,
            memory_order_relaxed
        );
        atomic_store_explicit(
            &gCacheFirstMappingStart,
            file.mappings[0].address,
            memory_order_relaxed
        );
        const auto relation =
            SidecarCacheMetadata::validateSubcacheRelation(
                gFamily.mainHeader,
                entries[index],
                header,
                file.mappings[0]
            );
        if (relation.result != SidecarCacheMetadata::Result::Success) {
            recordCacheValidation(relation);
            releaseFile(file);
            valid = false;
            break;
        }
        setCacheSubstage(CacheSubstage::SubcacheRelationValidated);
        strlcpy(file.suffix, entries[index].fileSuffix, sizeof(file.suffix));
        gFamily.fileCount++;
    }
    Buffer::deleter(entries);
    if (!valid)
        return false;
    if (gFamily.fileCount !=
            gFamily.mainHeader.subCacheArrayCount + 1) {
        recordCacheValidation({
            SidecarCacheMetadata::Result::MissingSubcache,
            SidecarCacheMetadata::Field::SubcacheCount,
            gFamily.mainHeader.subCacheArrayCount + 1,
            gFamily.fileCount
        });
        return false;
    }
    setCacheSubstage(CacheSubstage::CacheFamilyComplete);
    recordCacheValidation(SidecarCacheMetadata::success());
    return true;
}

static bool locateVmRange(
    uint64_t address,
    uint64_t length,
    uint32_t &fileIndex,
    uint64_t &fileOffset,
    int requiredExecutable
) {
    SidecarCacheMetadata::FileView views[kMaxFamilyFiles] {};
    for (uint32_t index = 0; index < gFamily.fileCount; index++) {
        views[index].size = gFamily.files[index].size;
        views[index].mappings = gFamily.files[index].mappings;
        views[index].mappingCount = gFamily.files[index].mappingCount;
    }
    const auto validation = SidecarCacheMetadata::locateVmRange(
        views,
        gFamily.fileCount,
        address,
        length,
        requiredExecutable,
        fileIndex,
        fileOffset
    );
    if (validation.result != SidecarCacheMetadata::Result::Success) {
        recordCacheValidation(validation);
        return false;
    }
    return true;
}

static bool readVm(
    uint64_t address,
    void *buffer,
    size_t length,
    vfs_context_t context,
    int requiredExecutable = -1
) {
    uint32_t fileIndex;
    uint64_t fileOffset;
    return locateVmRange(
            address,
            length,
            fileIndex,
            fileOffset,
            requiredExecutable
        ) &&
        readFile(
            gFamily.files[fileIndex],
            fileOffset,
            buffer,
            length,
            context
        );
}

static bool resolveImageIdentity(
    uint64_t &imageAddress,
    vfs_context_t context
) {
    const auto &header = gFamily.mainHeader;
    uint64_t bytes = 0;
    const auto tableValidation =
        SidecarCacheMetadata::validateImageTable(
            header,
            gFamily.files[0].size,
            bytes
        );
    if (tableValidation.result !=
            SidecarCacheMetadata::Result::Success) {
        recordCacheValidation(tableValidation);
        return false;
    }
    auto images = Buffer::create<CacheImageInfo>(header.imagesCount);
    if (images == nullptr ||
        !readFile(
            gFamily.files[0],
            header.imagesOffset,
            images,
            static_cast<size_t>(bytes),
            context
        )) {
        if (images != nullptr)
            Buffer::deleter(images);
        return false;
    }
    setCacheSubstage(CacheSubstage::ImageTableRead);
    uint64_t minimumPath = 0;
    uint64_t pathPoolEnd = 0;
    const auto poolValidation = SidecarCacheMetadata::imagePathPool(
        images,
        header.imagesCount,
        gFamily.files[0].size,
        minimumPath,
        pathPoolEnd
    );
    if (poolValidation.result != SidecarCacheMetadata::Result::Success) {
        recordCacheValidation(poolValidation);
        Buffer::deleter(images);
        return false;
    }
    setCacheSubstage(CacheSubstage::ImageTableValidated);
    const size_t poolSize =
        static_cast<size_t>(pathPoolEnd - minimumPath);
    auto pool = Buffer::create<uint8_t>(poolSize);
    if (pool == nullptr ||
        !readFile(
            gFamily.files[0],
            minimumPath,
            pool,
            poolSize,
            context
        )) {
        if (pool != nullptr)
            Buffer::deleter(pool);
        Buffer::deleter(images);
        return false;
    }
    setCacheSubstage(CacheSubstage::ImagePathPoolRead);
    uint32_t matches = 0;
    for (uint32_t index = 0; index < header.imagesCount; index++) {
        const size_t relative = static_cast<size_t>(
            images[index].pathFileOffset - minimumPath
        );
        if (relative >= poolSize) {
            recordCacheValidation({
                SidecarCacheMetadata::Result::InvalidStructure,
                SidecarCacheMetadata::Field::ImagePathOffset,
                poolSize,
                relative
            });
            matches = UINT32_MAX;
            break;
        }
        const char *path =
            reinterpret_cast<const char *>(pool + relative);
        const size_t available = poolSize - relative;
        uint64_t length = 0;
        const auto pathValidation =
            SidecarCacheMetadata::validateImagePath(
                path,
                available,
                length
            );
        if (pathValidation.result !=
                SidecarCacheMetadata::Result::Success) {
            recordCacheValidation(pathValidation);
            matches = UINT32_MAX;
            break;
        }
        if (strcmp(path, kInstallName) == 0) {
            imageAddress = images[index].address;
            matches++;
        }
    }
    Buffer::deleter(pool);
    Buffer::deleter(images);
    if (matches == 0) {
        recordCacheValidation({
            SidecarCacheMetadata::Result::ImageMissing,
            SidecarCacheMetadata::Field::ImageCardinality,
            1,
            0
        });
        atomic_store_explicit(
            &gFailReason,
            static_cast<uint32_t>(FailReason::ImageMissing),
            memory_order_release
        );
    } else if (matches != 1) {
        recordCacheValidation({
            SidecarCacheMetadata::Result::ImageAmbiguous,
            SidecarCacheMetadata::Field::ImageCardinality,
            1,
            matches
        });
        atomic_store_explicit(
            &gFailReason,
            static_cast<uint32_t>(FailReason::ImageAmbiguous),
            memory_order_release
        );
    } else {
        setCacheSubstage(CacheSubstage::VideoProcessingResolved);
        recordCacheValidation(SidecarCacheMetadata::success());
    }
    return matches == 1;
}

static bool parseImageLayout(
    uint64_t imageAddress,
    ImageLayout &layout,
    vfs_context_t context
) {
    uint32_t headerFileIndex;
    uint64_t headerFileOffset;
    if (!locateVmRange(
            imageAddress,
            sizeof(mach_header_64),
            headerFileIndex,
            headerFileOffset,
            1
        ))
        return false;
    mach_header_64 header {};
    if (!readFile(
            gFamily.files[headerFileIndex],
            headerFileOffset,
            &header,
            sizeof(header),
            context
        ) ||
        header.magic != MH_MAGIC_64 ||
        header.cputype != CPU_TYPE_X86_64 ||
        header.filetype != MH_DYLIB ||
        header.ncmds == 0 ||
        header.ncmds > kMaxLoadCommands ||
        header.sizeofcmds == 0 ||
        header.sizeofcmds > kMaxLoadCommandBytes)
        return false;
    uint64_t commandsOffset;
    if (addOverflow(
            headerFileOffset,
            sizeof(header),
            commandsOffset
        ) ||
        !rangeWithin(
            commandsOffset,
            header.sizeofcmds,
            gFamily.files[headerFileIndex].size
        ))
        return false;
    auto commands = Buffer::create<uint8_t>(header.sizeofcmds);
    if (commands == nullptr ||
        !readFile(
            gFamily.files[headerFileIndex],
            commandsOffset,
            commands,
            header.sizeofcmds,
            context
        )) {
        if (commands != nullptr)
            Buffer::deleter(commands);
        return false;
    }
    bzero(&layout, sizeof(layout));
    layout.imageAddress = imageAddress;
    uint32_t textCount = 0;
    uint32_t linkeditCount = 0;
    uint32_t idCount = 0;
    uint32_t uuidCount = 0;
    uint32_t startsCount = 0;
    uint32_t exportsCount = 0;
    bool valid = true;
    size_t cursor = 0;
    for (uint32_t index = 0;
         valid && index < header.ncmds;
         index++) {
        if (cursor > header.sizeofcmds - sizeof(load_command)) {
            valid = false;
            break;
        }
        const auto command =
            reinterpret_cast<const load_command *>(commands + cursor);
        if (command->cmdsize < sizeof(load_command) ||
            command->cmdsize > header.sizeofcmds - cursor) {
            valid = false;
            break;
        }
        if (command->cmd == LC_SEGMENT_64) {
            if (command->cmdsize < sizeof(segment_command_64)) {
                valid = false;
                break;
            }
            const auto segment =
                reinterpret_cast<const segment_command_64 *>(command);
            uint64_t sectionBytes;
            if (mulOverflow(
                    segment->nsects,
                    sizeof(section_64),
                    sectionBytes
                ) ||
                sizeof(segment_command_64) + sectionBytes >
                    command->cmdsize) {
                valid = false;
                break;
            }
            if (segment->filesize != 0) {
                uint32_t segmentFile;
                uint64_t segmentOffset;
                if (!locateVmRange(
                        segment->vmaddr,
                        segment->filesize,
                        segmentFile,
                        segmentOffset,
                        (segment->initprot & 0x4) != 0 ? 1 : -1
                    ) ||
                    segmentOffset != segment->fileoff) {
                    valid = false;
                    break;
                }
            }
            if (strncmp(segment->segname, "__TEXT", 16) == 0) {
                layout.textAddress = segment->vmaddr;
                layout.textSize = segment->filesize;
                layout.textFileOffset = segment->fileoff;
                layout.sourceIndex = headerFileIndex;
                textCount++;
            } else if (strncmp(segment->segname, "__LINKEDIT", 16) == 0) {
                layout.linkeditFileOffset = segment->fileoff;
                layout.linkeditSize = segment->filesize;
                linkeditCount++;
            }
        } else if (command->cmd == LC_ID_DYLIB) {
            if (command->cmdsize < sizeof(dylib_command)) {
                valid = false;
                break;
            }
            const auto dylib =
                reinterpret_cast<const dylib_command *>(command);
            const uint32_t nameOffset = dylib->dylib.name.offset;
            if (nameOffset >= command->cmdsize) {
                valid = false;
                break;
            }
            const char *name =
                reinterpret_cast<const char *>(command) + nameOffset;
            const size_t maximum = command->cmdsize - nameOffset;
            if (strnlen(name, maximum) == maximum ||
                strcmp(name, kInstallName) != 0) {
                valid = false;
                break;
            }
            idCount++;
        } else if (command->cmd == LC_UUID) {
            if (command->cmdsize != sizeof(uuid_command)) {
                valid = false;
                break;
            }
            memcpy(
                layout.uuid,
                reinterpret_cast<const uuid_command *>(command)->uuid,
                16
            );
            uuidCount++;
        } else if (command->cmd == LC_FUNCTION_STARTS) {
            if (command->cmdsize != sizeof(linkedit_data_command)) {
                valid = false;
                break;
            }
            const auto data =
                reinterpret_cast<const linkedit_data_command *>(command);
            layout.functionStartsFileOffset = data->dataoff;
            layout.functionStartsSize = data->datasize;
            startsCount++;
        } else if (command->cmd == LC_DYLD_EXPORTS_TRIE) {
            if (command->cmdsize != sizeof(linkedit_data_command)) {
                valid = false;
                break;
            }
            const auto data =
                reinterpret_cast<const linkedit_data_command *>(command);
            layout.exportFileOffset = data->dataoff;
            layout.exportSize = data->datasize;
            exportsCount++;
        } else if (command->cmd == LC_DYLD_INFO_ONLY) {
            if (command->cmdsize != sizeof(dyld_info_command)) {
                valid = false;
                break;
            }
            const auto info =
                reinterpret_cast<const dyld_info_command *>(command);
            layout.exportFileOffset = info->export_off;
            layout.exportSize = info->export_size;
            exportsCount++;
        }
        cursor += command->cmdsize;
    }
    const auto &source = gFamily.files[layout.sourceIndex];
    if (cursor != header.sizeofcmds ||
        textCount != 1 || linkeditCount != 1 ||
        idCount != 1 || uuidCount != 1 ||
        startsCount != 1 || exportsCount != 1 ||
        layout.textAddress != imageAddress ||
        layout.textSize < kHelperLength ||
        layout.functionStartsSize == 0 ||
        layout.functionStartsSize > kMaxFunctionStartsBytes ||
        layout.exportSize == 0 ||
        layout.exportSize > kMaxExportTrieBytes ||
        layout.functionStartsFileOffset < layout.linkeditFileOffset ||
        layout.exportFileOffset < layout.linkeditFileOffset ||
        !rangeWithin(
            layout.functionStartsFileOffset -
                layout.linkeditFileOffset,
            layout.functionStartsSize,
            layout.linkeditSize
        ) ||
        !rangeWithin(
            layout.exportFileOffset -
                layout.linkeditFileOffset,
            layout.exportSize,
            layout.linkeditSize
        ) ||
        !rangeWithin(layout.textFileOffset, layout.textSize, source.size) ||
        !rangeWithin(
            layout.functionStartsFileOffset,
            layout.functionStartsSize,
            source.size
        ) ||
        !rangeWithin(
            layout.exportFileOffset,
            layout.exportSize,
            source.size
        ))
        valid = false;
    Buffer::deleter(commands);
    return valid;
}

static bool readUleb(
    const uint8_t *bytes,
    size_t size,
    size_t &cursor,
    uint64_t &value
) {
    value = 0;
    uint32_t shift = 0;
    for (uint32_t count = 0; count < 10; count++) {
        if (cursor >= size)
            return false;
        const uint8_t byte = bytes[cursor++];
        if (shift == 63 && (byte & 0xFE) != 0)
            return false;
        value |= static_cast<uint64_t>(byte & 0x7F) << shift;
        if ((byte & 0x80) == 0)
            return true;
        shift += 7;
    }
    return false;
}

static bool functionBoundary(
    const uint8_t *starts,
    size_t size,
    uint64_t imageAddress,
    uint64_t textEnd,
    uint64_t target,
    uint64_t &functionEnd
) {
    size_t cursor = 0;
    uint64_t address = imageAddress;
    bool found = false;
    bool terminated = false;
    while (cursor < size) {
        uint64_t delta;
        if (!readUleb(starts, size, cursor, delta))
            return false;
        if (delta == 0) {
            terminated = true;
            while (cursor < size) {
                if (starts[cursor++] != 0)
                    return false;
            }
            break;
        }
        uint64_t next;
        if (addOverflow(address, delta, next) ||
            next < imageAddress || next >= textEnd)
            return false;
        if (found) {
            functionEnd = next;
            return terminated || functionEnd > target;
        }
        if (next == target)
            found = true;
        else if (next > target)
            return false;
        address = next;
    }
    if (found && terminated) {
        functionEnd = textEnd;
        return functionEnd > target;
    }
    return false;
}

static bool parseTrieNode(
    const uint8_t *trie,
    size_t size,
    uint32_t nodeOffset,
    size_t &childrenCursor,
    uint8_t &childCount,
    uint64_t *terminalAddress
) {
    if (nodeOffset >= size)
        return false;
    size_t cursor = nodeOffset;
    uint64_t terminalSize;
    if (!readUleb(trie, size, cursor, terminalSize) ||
        terminalSize > size - cursor)
        return false;
    const size_t terminalEnd =
        cursor + static_cast<size_t>(terminalSize);
    if (terminalSize != 0) {
        uint64_t flags;
        uint64_t address = 0;
        if (!readUleb(trie, terminalEnd, cursor, flags))
            return false;
        if ((flags & 0x08U) != 0) {
            uint64_t ordinal;
            if (!readUleb(trie, terminalEnd, cursor, ordinal))
                return false;
            while (cursor < terminalEnd && trie[cursor] != '\0')
                cursor++;
            if (cursor >= terminalEnd)
                return false;
            cursor++;
        } else {
            if (!readUleb(trie, terminalEnd, cursor, address))
                return false;
            if ((flags & 0x10U) != 0) {
                uint64_t resolver;
                if (!readUleb(
                        trie,
                        terminalEnd,
                        cursor,
                        resolver
                    ))
                    return false;
            }
        }
        if (cursor != terminalEnd)
            return false;
        if (terminalAddress != nullptr) {
            if ((flags & (0x08U | 0x10U)) != 0)
                return false;
            *terminalAddress = address;
        }
    } else if (terminalAddress != nullptr) {
        *terminalAddress = 0;
    }
    cursor = terminalEnd;
    if (cursor >= size)
        return false;
    childCount = trie[cursor++];
    childrenCursor = cursor;
    return true;
}

static bool validateExportTrie(const uint8_t *trie, size_t size) {
    auto visited = Buffer::create<uint8_t>(size);
    auto stack = Buffer::create<uint32_t>(size);
    if (visited == nullptr || stack == nullptr) {
        if (visited != nullptr)
            Buffer::deleter(visited);
        if (stack != nullptr)
            Buffer::deleter(stack);
        return false;
    }
    bzero(visited, size);
    size_t stackCount = 1;
    stack[0] = 0;
    bool valid = true;
    while (valid && stackCount != 0) {
        const uint32_t node = stack[--stackCount];
        if (node >= size) {
            valid = false;
            break;
        }
        if (visited[node])
            continue;
        visited[node] = 1;
        size_t cursor;
        uint8_t children;
        if (!parseTrieNode(
                trie,
                size,
                node,
                cursor,
                children,
                nullptr
            )) {
            valid = false;
            break;
        }
        for (uint32_t child = 0;
             valid && child < children;
             child++) {
            size_t label = 0;
            while (cursor + label < size &&
                   trie[cursor + label] != '\0')
                label++;
            if (label == 0 || cursor + label >= size) {
                valid = false;
                break;
            }
            cursor += label + 1;
            uint64_t childOffset;
            if (!readUleb(trie, size, cursor, childOffset) ||
                childOffset >= size || stackCount >= size) {
                valid = false;
                break;
            }
            stack[stackCount++] =
                static_cast<uint32_t>(childOffset);
        }
    }
    Buffer::deleter(stack);
    Buffer::deleter(visited);
    return valid;
}

static bool resolveExport(
    const uint8_t *trie,
    size_t size,
    const char *name,
    uint64_t &address
) {
    uint32_t node = 0;
    const char *remaining = name;
    for (size_t depth = 0; depth < size; depth++) {
        size_t cursor;
        uint8_t childCount;
        uint64_t terminalAddress;
        if (!parseTrieNode(
                trie,
                size,
                node,
                cursor,
                childCount,
                &terminalAddress
            ))
            return false;
        if (*remaining == '\0') {
            address = terminalAddress;
            return address != 0;
        }
        uint32_t matches = 0;
        uint32_t nextNode = 0;
        size_t consumed = 0;
        for (uint32_t child = 0; child < childCount; child++) {
            const size_t labelStart = cursor;
            while (cursor < size && trie[cursor] != '\0')
                cursor++;
            if (cursor == size || cursor == labelStart)
                return false;
            const size_t labelLength = cursor - labelStart;
            cursor++;
            uint64_t childOffset;
            if (!readUleb(trie, size, cursor, childOffset) ||
                childOffset >= size)
                return false;
            if (strncmp(
                    remaining,
                    reinterpret_cast<const char *>(
                        trie + labelStart
                    ),
                    labelLength
                ) == 0) {
                matches++;
                nextNode = static_cast<uint32_t>(childOffset);
                consumed = labelLength;
            }
        }
        if (matches != 1)
            return false;
        remaining += consumed;
        node = nextNode;
    }
    return false;
}

static bool scanMasked(
    const FamilyFile &file,
    uint64_t rangeOffset,
    uint64_t rangeSize,
    uint64_t rangeAddress,
    bool replacement,
    MatchResult &result,
    vfs_context_t context
) {
    bzero(&result, sizeof(result));
    if (rangeSize < kHelperLength ||
        !rangeWithin(rangeOffset, rangeSize, file.size))
        return false;
    const size_t bufferSize = kStreamChunk + kHelperLength - 1;
    auto buffer = Buffer::create<uint8_t>(bufferSize);
    if (buffer == nullptr)
        return false;
    bool valid = true;
    for (uint64_t relative = 0;
         valid && relative < rangeSize;
         relative += kStreamChunk) {
        const uint64_t remaining = rangeSize - relative;
        const size_t starts = static_cast<size_t>(
            remaining > kStreamChunk ? kStreamChunk : remaining
        );
        const size_t readLength = static_cast<size_t>(
            remaining > bufferSize ? bufferSize : remaining
        );
        if (!readFile(
                file,
                rangeOffset + relative,
                buffer,
                readLength,
                context
            )) {
            valid = false;
            break;
        }
        const size_t possible =
            readLength >= kHelperLength ?
                readLength - kHelperLength + 1 : 0;
        const size_t scanStarts =
            starts < possible ? starts : possible;
        for (size_t local = 0; local < scanStarts; local++) {
            if (maskedEqual(
                    buffer + local,
                    kHelperPattern,
                    replacement
                )) {
                result.count++;
                if (result.count == 1) {
                    result.fileOffset =
                        rangeOffset + relative + local;
                    result.vmAddress =
                        rangeAddress + relative + local;
                    memcpy(
                        result.bytes,
                        buffer + local,
                        kHelperLength
                    );
                }
            }
        }
    }
    Buffer::deleter(buffer);
    return valid;
}

static bool decodeRel32Target(
    const uint8_t *bytes,
    size_t length,
    size_t offset,
    uint64_t address,
    uint64_t &target
) {
    if (offset + 5 > length || bytes[offset] != 0xE8)
        return false;
    int32_t displacement;
    memcpy(&displacement, bytes + offset + 1, sizeof(displacement));
    const int64_t value =
        static_cast<int64_t>(address + offset + 5) +
        static_cast<int64_t>(displacement);
    if (value < 0)
        return false;
    target = static_cast<uint64_t>(value);
    return true;
}

static bool decodeShortBranchTarget(
    const uint8_t *bytes,
    size_t offset,
    uint64_t address,
    uint8_t opcode,
    uint64_t &target
) {
    if (offset + 2 > kHelperLength || bytes[offset] != opcode)
        return false;
    const int8_t displacement =
        static_cast<int8_t>(bytes[offset + 1]);
    const int64_t value =
        static_cast<int64_t>(address + offset + 2) +
        static_cast<int64_t>(displacement);
    if (value < 0)
        return false;
    target = static_cast<uint64_t>(value);
    return true;
}

static bool decodeRipTarget(
    const uint8_t *bytes,
    size_t offset,
    uint64_t address,
    const uint8_t prefix[3],
    uint64_t &target
) {
    if (offset + 7 > kHelperLength ||
        memcmp(bytes + offset, prefix, 3) != 0)
        return false;
    int32_t displacement;
    memcpy(&displacement, bytes + offset + 3, sizeof(displacement));
    const int64_t value =
        static_cast<int64_t>(address + offset + 7) +
        static_cast<int64_t>(displacement);
    if (value < 0)
        return false;
    target = static_cast<uint64_t>(value);
    return true;
}

static bool validateCfString(
    uint64_t objectAddress,
    const char *expected,
    bool utf16,
    vfs_context_t context
) {
    CacheCfString object {};
    if (!readVm(
            objectAddress,
            &object,
            sizeof(object),
            context,
            0
        ))
        return false;
    const size_t expectedLength = strlen(expected);
    if (expectedLength == 0 || expectedLength > 128 ||
        object.flags != (utf16 ? 0x7D0ULL : 0x7C8ULL) ||
        object.length !=
            (utf16 ? expectedLength + 1 : expectedLength))
        return false;
    const uint64_t pointerOffset =
        object.pointer & ((1ULL << 40) - 1);
    uint64_t stringAddress;
    if (addOverflow(
            gFamily.mainHeader.sharedRegionStart,
            pointerOffset,
            stringAddress
        ))
        return false;
    if (utf16) {
        uint8_t storage[(128 + 1) * 2] {};
        const size_t bytes =
            static_cast<size_t>(object.length) * 2;
        if (!readVm(stringAddress, storage, bytes, context))
            return false;
        for (size_t index = 0; index < expectedLength; index++) {
            if (storage[index * 2] !=
                    static_cast<uint8_t>(expected[index]) ||
                storage[index * 2 + 1] != 0)
                return false;
        }
        return storage[expectedLength * 2] == 0 &&
            storage[expectedLength * 2 + 1] == 0;
    }
    uint8_t storage[128] {};
    if (!readVm(
            stringAddress,
            storage,
            expectedLength,
            context
        ))
        return false;
    return memcmp(storage, expected, expectedLength) == 0;
}

static bool addressRangeWithin(
    uint64_t address,
    size_t length,
    uint64_t start,
    uint64_t end
) {
    uint64_t rangeEnd;
    return address >= start &&
        !addOverflow(address, length, rangeEnd) &&
        rangeEnd <= end;
}

static bool helperWitnessesValid(
    const MatchResult &helper,
    uint64_t functionEnd,
    vfs_context_t context
) {
    if (helper.count != 1 ||
        !maskDefinitionsValid() ||
        !bytesEqual(
            helper.bytes + 0x3F,
            reinterpret_cast<const uint8_t *>("\x48\x89\xDF"),
            3
        ) ||
        !bytesEqual(
            helper.bytes + 0x55,
            reinterpret_cast<const uint8_t *>("\x31\xDB\x31\xD2"),
            4
        ) ||
        !bytesEqual(
            helper.bytes + 0x62,
            reinterpret_cast<const uint8_t *>(
                "\xBF\x03\x00\x00\x00"
            ),
            5
        ) ||
        !bytesEqual(
            helper.bytes + 0x7E,
            reinterpret_cast<const uint8_t *>("\xB3\x01"),
            2
        ) ||
        !bytesEqual(
            helper.bytes + 0x80,
            reinterpret_cast<const uint8_t *>(
                "\x89\xD8\x48\x83\xC4\x08\x5B\x5D\xC3"
            ),
            9
        ) ||
        !bytesEqual(
            helper.bytes + 0x90,
            reinterpret_cast<const uint8_t *>(
                "\x31\xDB\xBF\x04\x00\x00\x00\x31\xC0"
            ),
            9
        ))
        return false;

    uint64_t target;
    uint64_t iMacTarget;
    uint64_t macProTarget;
    uint64_t preferenceTarget;
    uint64_t localFalseTarget;
    uint64_t warningTarget;
    uint64_t releaseTailTarget;
    uint64_t commonReturnTarget;
    if (!decodeShortBranchTarget(
            helper.bytes, 0x0E, helper.vmAddress, 0x74, preferenceTarget
        ) ||
        !decodeShortBranchTarget(
            helper.bytes, 0x27, helper.vmAddress, 0x74, iMacTarget
        ) ||
        !decodeShortBranchTarget(
            helper.bytes, 0x3D, helper.vmAddress, 0x74, macProTarget
        ) ||
        !decodeShortBranchTarget(
            helper.bytes, 0x60, helper.vmAddress, 0x74, localFalseTarget
        ) ||
        !decodeShortBranchTarget(
            helper.bytes, 0x6F, helper.vmAddress, 0x74, warningTarget
        ) ||
        !decodeShortBranchTarget(
            helper.bytes, 0x74, helper.vmAddress, 0xEB, releaseTailTarget
        ) ||
        !decodeShortBranchTarget(
            helper.bytes, 0x9E, helper.vmAddress, 0xEB, commonReturnTarget
        ) ||
        iMacTarget != macProTarget ||
        !addressRangeWithin(
            preferenceTarget, 31, helper.vmAddress, functionEnd
        ) ||
        !addressRangeWithin(
            iMacTarget, 10, helper.vmAddress, functionEnd
        ) ||
        !addressRangeWithin(
            localFalseTarget, 9, helper.vmAddress, functionEnd
        ) ||
        !addressRangeWithin(
            warningTarget, 23, helper.vmAddress, functionEnd
        ) ||
        !addressRangeWithin(
            releaseTailTarget, 16, helper.vmAddress, functionEnd
        ) ||
        !addressRangeWithin(
            commonReturnTarget, 9, helper.vmAddress, functionEnd
        ))
        return false;

    static constexpr uint8_t leaRsi[3] {0x48,0x8D,0x35};
    static constexpr uint8_t leaRdi[3] {0x48,0x8D,0x3D};
    if (!decodeRipTarget(
            helper.bytes, 0x13, helper.vmAddress, leaRsi, target
        ) ||
        !validateCfString(target, kIMacProBoard, true, context) ||
        !decodeRipTarget(
            helper.bytes, 0x29, helper.vmAddress, leaRsi, target
        ) ||
        !validateCfString(target, kMacProBoard, true, context) ||
        !decodeRipTarget(
            helper.bytes, 0x47, helper.vmAddress, leaRdi, target
        ) ||
        !validateCfString(target, kBridgeEncodeKey, false, context) ||
        !decodeRipTarget(
            helper.bytes, 0x4E, helper.vmAddress, leaRsi, target
        ) ||
        !validateCfString(target, kPreferenceDomain, false, context) ||
        !decodeRipTarget(
            helper.bytes, 0x89, helper.vmAddress, leaRsi, target
        ) ||
        !validateCfString(
            target,
            kMissingBridgeWarning,
            false,
            context
        ))
        return false;

    uint64_t calls[8] {};
    static constexpr size_t callOffsets[8] {
        0x06,0x1F,0x35,0x42,0x59,0x67,0x79,0x99
    };
    for (size_t index = 0; index < 8; index++) {
        if (!decodeRel32Target(
                helper.bytes,
                kHelperLength,
                callOffsets[index],
                helper.vmAddress,
                calls[index]
            ))
            return false;
    }
    if (calls[1] != calls[2] ||
        calls[3] != calls[6])
        return false;
    static constexpr size_t distinctRoles[6] {0,1,3,4,5,7};
    for (size_t left = 0; left < 6; left++) {
        for (size_t right = left + 1; right < 6; right++) {
            if (calls[distinctRoles[left]] ==
                calls[distinctRoles[right]])
                return false;
        }
    }

    uint8_t preferenceBlock[31] {};
    uint8_t trueBlock[10] {};
    uint8_t returnBlock[9] {};
    uint8_t warningBlock[23] {};
    uint8_t releaseTail[16] {};
    uint8_t commonReturn[9] {};
    if (!readVm(
            preferenceTarget,
            preferenceBlock,
            sizeof(preferenceBlock),
            context,
            1
        ) ||
        !readVm(
            iMacTarget,
            trueBlock,
            sizeof(trueBlock),
            context,
            1
        ) ||
        !readVm(
            localFalseTarget,
            returnBlock,
            sizeof(returnBlock),
            context,
            1
        ) ||
        !readVm(
            warningTarget,
            warningBlock,
            sizeof(warningBlock),
            context,
            1
        ) ||
        !readVm(
            releaseTailTarget,
            releaseTail,
            sizeof(releaseTail),
            context,
            1
        ) ||
        !readVm(
            commonReturnTarget,
            commonReturn,
            sizeof(commonReturn),
            context,
            1
        ))
        return false;

    uint64_t semanticTarget;
    uint64_t warningReturnTarget;
    if (!decodeRipTarget(
            preferenceBlock, 0, preferenceTarget, leaRdi, semanticTarget
        ) ||
        !validateCfString(
            semanticTarget, kBridgeEncodeKey, false, context
        ) ||
        !decodeRipTarget(
            preferenceBlock, 7, preferenceTarget, leaRsi, semanticTarget
        ) ||
        !validateCfString(
            semanticTarget, kPreferenceDomain, false, context
        ) ||
        !bytesEqual(
            preferenceBlock + 14,
            reinterpret_cast<const uint8_t *>("\x31\xDB\x31\xD2"),
            4
        ) ||
        !decodeRel32Target(
            preferenceBlock,
            sizeof(preferenceBlock),
            18,
            preferenceTarget,
            semanticTarget
        ) ||
        semanticTarget != calls[4] ||
        !bytesEqual(
            preferenceBlock + 23,
            reinterpret_cast<const uint8_t *>("\x84\xC0\x74"),
            3
        ) ||
        !bytesEqual(
            trueBlock,
            reinterpret_cast<const uint8_t *>("\x48\x89\xDF\xE8"),
            4
        ) ||
        !decodeRel32Target(
            trueBlock,
            sizeof(trueBlock),
            3,
            iMacTarget,
            semanticTarget
        ) ||
        semanticTarget != calls[3] ||
        !bytesEqual(
            trueBlock + 8,
            reinterpret_cast<const uint8_t *>("\xB3\x01"),
            2
        ) ||
        !bytesEqual(
            returnBlock,
            reinterpret_cast<const uint8_t *>(
                "\x89\xD8\x48\x83\xC4\x08\x5B\x5D\xC3"
            ),
            9
        ) ||
        !decodeRipTarget(
            warningBlock, 0, warningTarget, leaRsi, semanticTarget
        ) ||
        !validateCfString(
            semanticTarget, kMissingBridgeWarning, false, context
        ) ||
        !bytesEqual(
            warningBlock + 7,
            reinterpret_cast<const uint8_t *>(
                "\x31\xDB\xBF\x04\x00\x00\x00\x31\xC0\xE8"
            ),
            10
        ) ||
        !decodeRel32Target(
            warningBlock,
            sizeof(warningBlock),
            16,
            warningTarget,
            semanticTarget
        ) ||
        semanticTarget != calls[7] ||
        warningBlock[21] != 0xEB ||
        !decodeShortBranchTarget(
            warningBlock,
            21,
            warningTarget,
            0xEB,
            warningReturnTarget
        ) ||
        warningReturnTarget != commonReturnTarget ||
        !bytesEqual(
            releaseTail,
            reinterpret_cast<const uint8_t *>("\xE8"),
            1
        ) ||
        !decodeRel32Target(
            releaseTail,
            sizeof(releaseTail),
            0,
            releaseTailTarget,
            semanticTarget
        ) ||
        semanticTarget != calls[3] ||
        !bytesEqual(
            releaseTail + 5,
            reinterpret_cast<const uint8_t *>("\xB3\x01"),
            2
        ) ||
        !bytesEqual(
            releaseTail + 7,
            commonReturn,
            sizeof(commonReturn)
        ) ||
        !bytesEqual(
            commonReturn,
            returnBlock,
            sizeof(commonReturn)
        ))
        return false;
    return true;
}

static bool countCallsToTarget(
    const FamilyFile &file,
    uint64_t rangeOffset,
    uint64_t rangeSize,
    uint64_t rangeAddress,
    uint64_t target,
    uint32_t &count,
    vfs_context_t context
) {
    count = 0;
    if (rangeSize < 5 ||
        !rangeWithin(rangeOffset, rangeSize, file.size))
        return false;
    const size_t bufferSize = kStreamChunk + 4;
    auto buffer = Buffer::create<uint8_t>(bufferSize);
    if (buffer == nullptr)
        return false;
    bool valid = true;
    for (uint64_t relative = 0;
         valid && relative < rangeSize;
         relative += kStreamChunk) {
        const uint64_t remaining = rangeSize - relative;
        const size_t starts = static_cast<size_t>(
            remaining > kStreamChunk ? kStreamChunk : remaining
        );
        const size_t readLength = static_cast<size_t>(
            remaining > bufferSize ? bufferSize : remaining
        );
        if (!readFile(
                file,
                rangeOffset + relative,
                buffer,
                readLength,
                context
            )) {
            valid = false;
            break;
        }
        const size_t scanStarts =
            starts < readLength - 4 ? starts : readLength - 4;
        for (size_t local = 0; local < scanStarts; local++) {
            if (buffer[local] != 0xE8)
                continue;
            int32_t displacement;
            memcpy(
                &displacement,
                buffer + local + 1,
                sizeof(displacement)
            );
            const int64_t resolved =
                static_cast<int64_t>(
                    rangeAddress + relative + local + 5
                ) +
                static_cast<int64_t>(displacement);
            if (resolved >= 0 &&
                static_cast<uint64_t>(resolved) == target)
                count++;
        }
    }
    Buffer::deleter(buffer);
    return valid;
}

static bool consumerWitnessesValid(
    const FamilyFile &source,
    const ImageLayout &layout,
    const uint8_t *functionStarts,
    size_t functionStartsSize,
    const uint8_t *trie,
    size_t trieSize,
    uint64_t helperAddress,
    uint64_t &codecConsumer,
    uint64_t &compressionConsumer,
    vfs_context_t context
) {
    uint64_t codecOffset;
    uint64_t compressionOffset;
    if (!resolveExport(
            trie,
            trieSize,
            kCodecPropertiesExport,
            codecOffset
        ) ||
        !resolveExport(
            trie,
            trieSize,
            kCompressionSessionExport,
            compressionOffset
        ) ||
        codecOffset >= layout.textSize ||
        compressionOffset >= layout.textSize ||
        addOverflow(layout.imageAddress, codecOffset, codecConsumer) ||
        addOverflow(
            layout.imageAddress,
            compressionOffset,
            compressionConsumer
        ))
        return false;
    uint64_t textEnd;
    if (addOverflow(layout.textAddress, layout.textSize, textEnd))
        return false;
    uint64_t codecEnd;
    uint64_t compressionEnd;
    if (!functionBoundary(
            functionStarts,
            functionStartsSize,
            layout.imageAddress,
            textEnd,
            codecConsumer,
            codecEnd
        ) ||
        !functionBoundary(
            functionStarts,
            functionStartsSize,
            layout.imageAddress,
            textEnd,
            compressionConsumer,
            compressionEnd
        ) ||
        codecEnd <= codecConsumer ||
        compressionEnd <= compressionConsumer ||
        codecEnd - codecConsumer > kMaxConsumerBytes ||
        compressionEnd - compressionConsumer > kMaxConsumerBytes)
        return false;
    uint32_t fileIndex;
    uint64_t codecFileOffset;
    uint64_t compressionFileOffset;
    if (!locateVmRange(
            codecConsumer,
            codecEnd - codecConsumer,
            fileIndex,
            codecFileOffset,
            1
        ) ||
        fileIndex != layout.sourceIndex)
        return false;
    uint32_t codecCalls;
    if (!countCallsToTarget(
            source,
            codecFileOffset,
            codecEnd - codecConsumer,
            codecConsumer,
            helperAddress,
            codecCalls,
            context
        ))
        return false;
    if (!locateVmRange(
            compressionConsumer,
            compressionEnd - compressionConsumer,
            fileIndex,
            compressionFileOffset,
            1
        ) ||
        fileIndex != layout.sourceIndex)
        return false;
    uint32_t compressionCalls;
    if (!countCallsToTarget(
            source,
            compressionFileOffset,
            compressionEnd - compressionConsumer,
            compressionConsumer,
            helperAddress,
            compressionCalls,
            context
        ))
        return false;
    uint32_t imageWideCalls;
    if (!countCallsToTarget(
            source,
            layout.textFileOffset,
            layout.textSize,
            layout.textAddress,
            helperAddress,
            imageWideCalls,
            context
        ))
        return false;
    atomic_store_explicit(
        &gHelperCallerCount,
        imageWideCalls,
        memory_order_release
    );
    return codecCalls == 1 &&
        compressionCalls == 1 &&
        imageWideCalls == 2;
}

static bool pageGeometryValid(
    const MatchResult &helper,
    uint64_t &pageOffset,
    uint32_t &helperPageOffset
) {
    pageOffset = helper.fileOffset & ~uint64_t(kPageSize - 1);
    helperPageOffset =
        static_cast<uint32_t>(helper.fileOffset - pageOffset);
    return helperPageOffset <= kPageSize - kHelperLength &&
        helperPageOffset + kBranchOffset + kBranchLength <=
            kPageSize;
}

static bool runPreflight(vfs_context_t context) {
    if (!maskDefinitionsValid()) {
        failClosed(FailReason::FunctionBoundaryMismatch);
        return false;
    }
    if (!resolveCacheFamily(context)) {
        const auto result = static_cast<SidecarCacheMetadata::Result>(
            atomic_load_explicit(
                &gCacheParserResult,
                memory_order_acquire
            )
        );
        FailReason reason = FailReason::MalformedCacheMetadata;
        if (result == SidecarCacheMetadata::Result::Unavailable)
            reason = FailReason::CacheEntryUnavailable;
        else if (result == SidecarCacheMetadata::Result::ShortRead)
            reason = FailReason::ShortRead;
        else if (result == SidecarCacheMetadata::Result::ArithmeticOverflow)
            reason = FailReason::ArithmeticOverflow;
        else if (result == SidecarCacheMetadata::Result::MissingSubcache)
            reason = FailReason::MissingSubcache;
        failClosed(reason);
        return false;
    }
    setStage(Stage::CacheFamilyResolved);

    uint64_t imageAddress = 0;
    if (!resolveImageIdentity(imageAddress, context)) {
        auto reason = static_cast<FailReason>(
            atomic_load_explicit(
                &gFailReason,
                memory_order_acquire
            )
        );
        if (reason == FailReason::None) {
            const auto result =
                static_cast<SidecarCacheMetadata::Result>(
                    atomic_load_explicit(
                        &gCacheParserResult,
                        memory_order_acquire
                    )
                );
            reason = result == SidecarCacheMetadata::Result::ShortRead ?
                FailReason::ShortRead :
                result == SidecarCacheMetadata::Result::ArithmeticOverflow ?
                    FailReason::ArithmeticOverflow :
                    FailReason::MalformedCacheMetadata;
        }
        failClosed(reason);
        return false;
    }
    ImageLayout layout {};
    if (!parseImageLayout(imageAddress, layout, context)) {
        failClosed(FailReason::MachOInvalid);
        return false;
    }
    setStage(Stage::ImageResolved);
    const auto &source = gFamily.files[layout.sourceIndex];

    MatchResult original {};
    MatchResult replacement {};
    if (!scanMasked(
            source,
            layout.textFileOffset,
            layout.textSize,
            layout.textAddress,
            false,
            original,
            context
        ) ||
        !scanMasked(
            source,
            layout.textFileOffset,
            layout.textSize,
            layout.textAddress,
            true,
            replacement,
            context
        )) {
        failClosed(FailReason::ShortRead);
        return false;
    }
    atomic_store_explicit(
        &gOriginalCount,
        original.count,
        memory_order_release
    );
    atomic_store_explicit(
        &gReplacementCount,
        replacement.count,
        memory_order_release
    );
    if (original.count != 0 && replacement.count != 0) {
        failClosed(FailReason::MixedState);
        return false;
    }
    if (replacement.count != 0) {
        failClosed(FailReason::ReplacementPresent);
        return false;
    }
    if (original.count == 0) {
        failClosed(FailReason::OriginalMissing);
        return false;
    }
    if (original.count != 1) {
        failClosed(FailReason::OriginalDuplicate);
        return false;
    }
    setStage(Stage::HelperUnique);

    auto functionStarts =
        Buffer::create<uint8_t>(layout.functionStartsSize);
    auto trie = Buffer::create<uint8_t>(layout.exportSize);
    if (functionStarts == nullptr || trie == nullptr ||
        !readFile(
            source,
            layout.functionStartsFileOffset,
            functionStarts,
            static_cast<size_t>(layout.functionStartsSize),
            context
        ) ||
        !readFile(
            source,
            layout.exportFileOffset,
            trie,
            static_cast<size_t>(layout.exportSize),
            context
        ) ||
        !validateExportTrie(
            trie,
            static_cast<size_t>(layout.exportSize)
        )) {
        if (functionStarts != nullptr)
            Buffer::deleter(functionStarts);
        if (trie != nullptr)
            Buffer::deleter(trie);
        failClosed(FailReason::ExportTrieInvalid);
        return false;
    }
    uint64_t textEnd;
    uint64_t helperEnd;
    if (addOverflow(layout.textAddress, layout.textSize, textEnd) ||
        !functionBoundary(
            functionStarts,
            static_cast<size_t>(layout.functionStartsSize),
            layout.imageAddress,
            textEnd,
            original.vmAddress,
            helperEnd
        ) ||
        helperEnd - original.vmAddress < kHelperLength ||
        helperEnd - original.vmAddress >
            kMaxHelperFunctionLength) {
        Buffer::deleter(trie);
        Buffer::deleter(functionStarts);
        failClosed(FailReason::FunctionBoundaryMismatch);
        return false;
    }
    setStage(Stage::FunctionBoundaryVerified);
    if (!helperWitnessesValid(original, helperEnd, context)) {
        Buffer::deleter(trie);
        Buffer::deleter(functionStarts);
        failClosed(FailReason::PlatformWitnessMissing);
        return false;
    }
    setStage(Stage::PlatformWitnessesVerified);
    setStage(Stage::PolicyWitnessesVerified);
    uint64_t codecConsumer;
    uint64_t compressionConsumer;
    if (!consumerWitnessesValid(
            source,
            layout,
            functionStarts,
            static_cast<size_t>(layout.functionStartsSize),
            trie,
            static_cast<size_t>(layout.exportSize),
            original.vmAddress,
            codecConsumer,
            compressionConsumer,
            context
        )) {
        Buffer::deleter(trie);
        Buffer::deleter(functionStarts);
        failClosed(FailReason::ConsumerChanged);
        return false;
    }
    Buffer::deleter(trie);
    Buffer::deleter(functionStarts);
    setStage(Stage::ConsumersVerified);

    uint64_t validationPageOffset;
    uint32_t helperPageOffset;
    if (!pageGeometryValid(
            original,
            validationPageOffset,
            helperPageOffset
        )) {
        failClosed(FailReason::PageGeometry);
        return false;
    }

    bzero(&gAuthorization, sizeof(gAuthorization));
    gAuthorization.vnode = source.vnode;
    gAuthorization.vid = source.vid;
    gAuthorization.sourceFileSize = source.size;
    gAuthorization.validationPageOffset = validationPageOffset;
    gAuthorization.helperPageOffset = helperPageOffset;
    gAuthorization.branchPageOffset =
        helperPageOffset + kBranchOffset;
    gAuthorization.imageAddress = layout.imageAddress;
    gAuthorization.imageTextAddress = layout.textAddress;
    gAuthorization.imageTextSize = layout.textSize;
    gAuthorization.helperAddress = original.vmAddress;
    gAuthorization.codecConsumerAddress = codecConsumer;
    gAuthorization.compressionConsumerAddress =
        compressionConsumer;
    memcpy(
        gAuthorization.cacheUuid,
        gFamily.mainHeader.uuid,
        16
    );
    memcpy(gAuthorization.sourceUuid, source.uuid, 16);
    memcpy(gAuthorization.imageUuid, layout.uuid, 16);
    strlcpy(
        gAuthorization.sourceSuffix,
        source.suffix,
        sizeof(gAuthorization.sourceSuffix)
    );
    strlcpy(
        gAuthorization.installName,
        kInstallName,
        sizeof(gAuthorization.installName)
    );
    memcpy(
        gAuthorization.nativeWindow,
        original.bytes,
        kHelperLength
    );
    memcpy(
        gAuthorization.replacementWindow,
        original.bytes,
        kHelperLength
    );
    memcpy(
        gAuthorization.replacementWindow + kBranchOffset,
        kReplacementBranch,
        kBranchLength
    );
    gAuthorization.generation = 1;

    uint32_t expected = static_cast<uint32_t>(Gate::Pending);
    if (!atomic_compare_exchange_strong_explicit(
            &gGate,
            &expected,
            static_cast<uint32_t>(Gate::Authorized),
            memory_order_release,
            memory_order_acquire
        )) {
        if (expected ==
            static_cast<uint32_t>(
                Gate::TargetArrivedBeforeAuthorization
            )) {
            failClosed(
                FailReason::TargetArrivedEarly,
                Stage::FailedClosed
            );
        } else {
            failClosed(FailReason::AuthorizationRace);
        }
        return false;
    }
    setStage(Stage::TargetAuthorized);
    releaseFamilyExcept(gFamily, source.vnode);
    return true;
}

static bool possibleTargetInPage(const uint8_t *bytes) {
    if (bytes == nullptr)
        return false;
    for (size_t offset = 0;
         offset <= kPageSize - kHelperLength;
         offset++) {
        if (maskedEqual(
                bytes + offset,
                kHelperPattern,
                false
            ) ||
            maskedEqual(
                bytes + offset,
                kHelperPattern,
                true
            ))
            return true;
    }
    return false;
}

static bool exactWindowAt(
    const uint8_t *page,
    uint32_t offset,
    const uint8_t *expected
) {
    return page != nullptr &&
        offset <= kPageSize - kHelperLength &&
        memcmp(page + offset, expected, kHelperLength) == 0;
}

static const char *cacheSubstageName(CacheSubstage value) {
    switch (value) {
        case CacheSubstage::NotStarted: return "not-started";
        case CacheSubstage::MainEntryProbe: return "main-entry-probe";
        case CacheSubstage::MainFileRetained: return "main-file-retained";
        case CacheSubstage::MainHeaderRead: return "main-header-read";
        case CacheSubstage::MainHeaderValidated: return "main-header-validated";
        case CacheSubstage::MainMappingsValidated: return "main-mappings-validated";
        case CacheSubstage::MainFamilyFieldsValidated: return "main-family-fields-validated";
        case CacheSubstage::SubcacheTableRead: return "subcache-table-read";
        case CacheSubstage::SubcacheTableValidated: return "subcache-table-validated";
        case CacheSubstage::SubcacheEntrySelected: return "subcache-entry-selected";
        case CacheSubstage::SubcacheFileRetained: return "subcache-file-retained";
        case CacheSubstage::SubcacheHeaderRead: return "subcache-header-read";
        case CacheSubstage::SubcacheHeaderValidated: return "subcache-header-validated";
        case CacheSubstage::SubcacheMappingsValidated: return "subcache-mappings-validated";
        case CacheSubstage::SubcacheRelationValidated: return "subcache-relation-validated";
        case CacheSubstage::CacheFamilyComplete: return "cache-family-complete";
        case CacheSubstage::ImageTableRead: return "image-table-read";
        case CacheSubstage::ImageTableValidated: return "image-table-validated";
        case CacheSubstage::ImagePathPoolRead: return "image-path-pool-read";
        case CacheSubstage::VideoProcessingResolved: return "VideoProcessing-resolved";
    }
    return "invalid-substage";
}

static const char *cacheResultName(SidecarCacheMetadata::Result value) {
    switch (value) {
        case SidecarCacheMetadata::Result::NotStarted: return "not-started";
        case SidecarCacheMetadata::Result::Success: return "success";
        case SidecarCacheMetadata::Result::Unavailable: return "unavailable";
        case SidecarCacheMetadata::Result::ShortRead: return "short-read";
        case SidecarCacheMetadata::Result::InvalidStructure: return "invalid-structure";
        case SidecarCacheMetadata::Result::ArithmeticOverflow: return "arithmetic-overflow";
        case SidecarCacheMetadata::Result::MissingSubcache: return "missing-subcache";
        case SidecarCacheMetadata::Result::UuidMismatch: return "uuid-mismatch";
        case SidecarCacheMetadata::Result::ImageMissing: return "image-missing";
        case SidecarCacheMetadata::Result::ImageAmbiguous: return "image-ambiguous";
    }
    return "invalid-result";
}

static const char *cacheFieldName(SidecarCacheMetadata::Field value) {
    switch (value) {
        case SidecarCacheMetadata::Field::None: return "none";
        case SidecarCacheMetadata::Field::FileOpen: return "file-open";
        case SidecarCacheMetadata::Field::FileReference: return "file-reference";
        case SidecarCacheMetadata::Field::FileIo: return "file-io";
        case SidecarCacheMetadata::Field::FileSize: return "file-size";
        case SidecarCacheMetadata::Field::HeaderSize: return "header-size";
        case SidecarCacheMetadata::Field::HeaderMagic: return "header-magic";
        case SidecarCacheMetadata::Field::Platform: return "platform";
        case SidecarCacheMetadata::Field::MainSharedRegionStart: return "main-shared-region-start";
        case SidecarCacheMetadata::Field::MappingOffset: return "mapping-offset";
        case SidecarCacheMetadata::Field::MappingCount: return "mapping-count";
        case SidecarCacheMetadata::Field::MappingTableRange: return "mapping-table-range";
        case SidecarCacheMetadata::Field::MappingSize: return "mapping-size";
        case SidecarCacheMetadata::Field::MappingVmOverflow: return "mapping-vm-overflow";
        case SidecarCacheMetadata::Field::MappingFileRange: return "mapping-file-range";
        case SidecarCacheMetadata::Field::MappingOverlap: return "mapping-overlap";
        case SidecarCacheMetadata::Field::MappingWithSlideOffset: return "mapping-with-slide-offset";
        case SidecarCacheMetadata::Field::MappingWithSlideCount: return "mapping-with-slide-count";
        case SidecarCacheMetadata::Field::SubcacheArrayOffset: return "subcache-array-offset";
        case SidecarCacheMetadata::Field::SubcacheCount: return "subcache-count";
        case SidecarCacheMetadata::Field::SubcacheTableRange: return "subcache-table-range";
        case SidecarCacheMetadata::Field::SubcacheEntrySize: return "subcache-entry-size";
        case SidecarCacheMetadata::Field::SubcacheSuffix: return "subcache-suffix";
        case SidecarCacheMetadata::Field::SubcacheSuffixDuplicate: return "subcache-suffix-duplicate";
        case SidecarCacheMetadata::Field::SubcacheUuidDuplicate: return "subcache-uuid-duplicate";
        case SidecarCacheMetadata::Field::SubcacheUuid: return "subcache-uuid";
        case SidecarCacheMetadata::Field::SubcacheRole: return "subcache-role";
        case SidecarCacheMetadata::Field::SubcacheVmOffsetOverflow: return "subcache-vm-offset-overflow";
        case SidecarCacheMetadata::Field::SubcacheHeaderStart: return "subcache-header-start";
        case SidecarCacheMetadata::Field::SubcacheFirstMappingStart: return "subcache-first-mapping-start";
        case SidecarCacheMetadata::Field::ImagesOffset: return "images-offset";
        case SidecarCacheMetadata::Field::ImagesCount: return "images-count";
        case SidecarCacheMetadata::Field::ImageTableRange: return "image-table-range";
        case SidecarCacheMetadata::Field::ImagePathOffset: return "image-path-offset";
        case SidecarCacheMetadata::Field::ImagePathPoolRange: return "image-path-pool-range";
        case SidecarCacheMetadata::Field::ImagePathTermination: return "image-path-termination";
        case SidecarCacheMetadata::Field::ImageCardinality: return "image-cardinality";
        case SidecarCacheMetadata::Field::VmRangeLength: return "vm-range-length";
        case SidecarCacheMetadata::Field::VmRangeOverflow: return "vm-range-overflow";
        case SidecarCacheMetadata::Field::VmRangeAmbiguous: return "vm-range-ambiguous";
        case SidecarCacheMetadata::Field::VmFileOffsetOverflow: return "vm-file-offset-overflow";
        case SidecarCacheMetadata::Field::VmFileRange: return "vm-file-range";
    }
    return "invalid-field";
}

static const char *cacheReadResultName(CacheReadResult value) {
    switch (value) {
        case CacheReadResult::NotAttempted: return "not-attempted";
        case CacheReadResult::Success: return "success";
        case CacheReadResult::InvalidRange: return "invalid-range";
        case CacheReadResult::VnodeReferenceFailed: return "vnode-reference-failed";
        case CacheReadResult::FileIoFailed: return "file-io-failed";
    }
    return "invalid-read-result";
}

static const char *stageName(Stage stage) {
    switch (stage) {
        case Stage::Unrequested: return "generic-sidecar-unrequested";
        case Stage::Unsupported: return "unsupported-Darwin-or-architecture";
        case Stage::WrongModel: return "unsupported-SMBIOS";
        case Stage::ObserverInstalled: return "observer-installed";
        case Stage::PreflightPending: return "preflight-pending";
        case Stage::CacheFamilyResolved: return "cache-family-resolved";
        case Stage::ImageResolved: return "VideoProcessing-image-resolved";
        case Stage::HelperUnique: return "policy-helper-unique-original";
        case Stage::FunctionBoundaryVerified: return "function-boundary-verified";
        case Stage::PlatformWitnessesVerified: return "platform-witnesses-verified";
        case Stage::PolicyWitnessesVerified: return "policy-witnesses-verified";
        case Stage::ConsumersVerified: return "consumer-value-flow-verified";
        case Stage::TargetAuthorized: return "immutable-target-authorized";
        case Stage::TargetPageObserved: return "authorized-page-observed";
        case Stage::OriginalMatched: return "exact-original-matched";
        case Stage::MutationApplied: return "mutation-applied";
        case Stage::PostWriteVerified: return "post-write-verified";
        case Stage::PostWriteFailedRestored: return "post-write-failed-restored";
        case Stage::RestoreFailed: return "rollback-failed";
        case Stage::FailedClosed: return "failed-closed";
    }
    return "invalid-stage";
}

static const char *reasonName(FailReason reason) {
    switch (reason) {
        case FailReason::None: return "none";
        case FailReason::UnsupportedDarwinOrArchitecture: return "unsupported-Darwin-or-architecture";
        case FailReason::WrongSmbios: return "SMBIOS-not-MacPro7,1";
        case FailReason::ObserverRouteFailed: return "observer-route-failed";
        case FailReason::CacheEntryUnavailable: return "cache-entry-unavailable";
        case FailReason::UnsupportedCacheFormat: return "unsupported-cache-format";
        case FailReason::MalformedCacheMetadata: return "malformed-cache-metadata";
        case FailReason::MissingSubcache: return "missing-subcache";
        case FailReason::ShortRead: return "short-read";
        case FailReason::ArithmeticOverflow: return "arithmetic-overflow";
        case FailReason::ImageMissing: return "VideoProcessing-image-missing";
        case FailReason::ImageAmbiguous: return "VideoProcessing-image-ambiguous";
        case FailReason::MachOInvalid: return "VideoProcessing-Mach-O-invalid";
        case FailReason::InstallNameMismatch: return "install-name-mismatch";
        case FailReason::FunctionStartsInvalid: return "function-starts-invalid";
        case FailReason::ExportTrieInvalid: return "export-trie-invalid";
        case FailReason::ExportMissing: return "required-export-missing";
        case FailReason::OriginalMissing: return "original-candidate-missing";
        case FailReason::OriginalDuplicate: return "original-candidate-duplicate";
        case FailReason::ReplacementPresent: return "replacement-candidate-present";
        case FailReason::MixedState: return "original-plus-replacement";
        case FailReason::FunctionBoundaryMismatch: return "function-boundary-mismatch";
        case FailReason::PlatformWitnessMissing: return "platform-witness-missing";
        case FailReason::PlatformComparisonChanged: return "platform-comparison-changed";
        case FailReason::BranchChanged: return "branch-type-or-width-changed";
        case FailReason::BranchTargetChanged: return "branch-target-changed";
        case FailReason::RemotePolicyChanged: return "remote-policy-meaning-changed";
        case FailReason::LocalPolicyChanged: return "local-policy-meaning-changed";
        case FailReason::ConsumerChanged: return "consumer-value-flow-changed";
        case FailReason::ConsumerCallerCount: return "helper-caller-count-changed";
        case FailReason::PageGeometry: return "unsafe-page-geometry";
        case FailReason::TargetArrivedEarly: return "target-arrived-before-authorization";
        case FailReason::AuthorizationIdentityMismatch: return "authorization-identity-mismatch";
        case FailReason::ExactOriginalMismatch: return "exact-original-mismatch";
        case FailReason::AlreadyReplaced: return "replacement-already-present";
        case FailReason::PostWriteMismatch: return "post-write-mismatch";
        case FailReason::RestoreMismatch: return "rollback-mismatch";
        case FailReason::AuthorizationRace: return "authorization-race";
    }
    return "invalid-reason";
}

static void setStringProperty(
    IORegistryEntry *root,
    const char *key,
    const char *value
) {
    if (root == nullptr || value == nullptr)
        return;
    OSString *string = OSString::withCString(value);
    if (string != nullptr) {
        root->setProperty(key, string);
        string->release();
    }
}

static void setNumberProperty(
    IORegistryEntry *root,
    const char *key,
    uint64_t value
) {
    if (root == nullptr)
        return;
    OSNumber *number = OSNumber::withNumber(value, 64);
    if (number != nullptr) {
        root->setProperty(key, number);
        number->release();
    }
}

static void formatUuid(const uint8_t uuid[16], char output[37]) {
    static constexpr char hex[] = "0123456789ABCDEF";
    size_t cursor = 0;
    for (size_t index = 0; index < 16; index++) {
        if (index == 4 || index == 6 ||
            index == 8 || index == 10)
            output[cursor++] = '-';
        output[cursor++] = hex[uuid[index] >> 4];
        output[cursor++] = hex[uuid[index] & 0x0F];
    }
    output[cursor] = '\0';
}

static void publishDiagnostics() {
    IORegistryEntry *root = IORegistryEntry::getRegistryRoot();
    if (root == nullptr)
        return;
    const Stage stage = static_cast<Stage>(
        atomic_load_explicit(&gStage, memory_order_acquire)
    );
    const FailReason reason = static_cast<FailReason>(
        atomic_load_explicit(&gFailReason, memory_order_acquire)
    );
    setStringProperty(root, "CDFXSidecarBridgePolicyCandidateVersion", kVersion);
    setStringProperty(root, "CDFXSidecarBridgePolicyScope", kScope);
    setStringProperty(root, "CDFXSidecarBridgePolicyResearchStatus", kResearchStatus);
    setStringProperty(root, "CDFXSidecarBridgePolicyPolicySemantics", kSemantics);
    setStringProperty(root, "CDFXSidecarBridgePolicyConsumers", kConsumers);
    setStringProperty(root, "CDFXSidecarBridgePolicyStage", stageName(stage));
    setStringProperty(root, "CDFXSidecarBridgePolicyFailClosedReason", reasonName(reason));
    const auto cacheSubstage = static_cast<CacheSubstage>(
        atomic_load_explicit(&gCacheSubstage, memory_order_acquire)
    );
    const auto cacheResult = static_cast<SidecarCacheMetadata::Result>(
        atomic_load_explicit(&gCacheParserResult, memory_order_acquire)
    );
    const auto cacheField = static_cast<SidecarCacheMetadata::Field>(
        atomic_load_explicit(&gCacheFailureField, memory_order_acquire)
    );
    const auto cacheReadResult = static_cast<CacheReadResult>(
        atomic_load_explicit(&gCacheReadResult, memory_order_acquire)
    );
    setStringProperty(
        root,
        "CDFXSidecarBridgePolicyCacheSourceKind",
        "active-cryptex-main"
    );
    setStringProperty(
        root,
        "CDFXSidecarBridgePolicyCacheHeaderSubstage",
        cacheSubstageName(cacheSubstage)
    );
    setStringProperty(
        root,
        "CDFXSidecarBridgePolicyCacheMetadataFailureField",
        cacheFieldName(cacheField)
    );
    setStringProperty(
        root,
        "CDFXSidecarBridgePolicyCacheValidationResult",
        cacheResultName(cacheResult)
    );
    setStringProperty(
        root,
        "CDFXSidecarBridgePolicyCacheBoundsResult",
        cacheResultName(cacheResult)
    );
    setStringProperty(
        root,
        "CDFXSidecarBridgePolicyProductionParserResult",
        cacheResultName(cacheResult)
    );
    setStringProperty(
        root,
        "CDFXSidecarBridgePolicyCacheReadResult",
        cacheReadResultName(cacheReadResult)
    );
    root->setProperty(
        "CDFXSidecarBridgePolicyRequested",
        gRequested ? kOSBooleanTrue : kOSBooleanFalse
    );
    root->setProperty(
        "CDFXSidecarBridgePolicyEligible",
        gEligible ? kOSBooleanTrue : kOSBooleanFalse
    );
    root->setProperty(
        "CDFXSidecarBridgePolicyExactMacPro71",
        gExactMacPro71 ? kOSBooleanTrue : kOSBooleanFalse
    );
    root->setProperty(
        "CDFXSidecarBridgePolicyExpectedT2AbsentManualContract",
        gRequested && gExactMacPro71 ?
            kOSBooleanTrue : kOSBooleanFalse
    );
    setNumberProperty(
        root,
        "CDFXSidecarBridgePolicyOriginalMatchCount",
        atomic_load_explicit(&gOriginalCount, memory_order_acquire)
    );
    setNumberProperty(
        root,
        "CDFXSidecarBridgePolicyReplacementMatchCount",
        atomic_load_explicit(&gReplacementCount, memory_order_acquire)
    );
    setNumberProperty(
        root,
        "CDFXSidecarBridgePolicyImageWideHelperCallerCount",
        atomic_load_explicit(&gHelperCallerCount, memory_order_acquire)
    );
    setNumberProperty(root, "CDFXSidecarBridgePolicyCacheFileIndex",
        atomic_load_explicit(&gCacheFileIndex, memory_order_acquire));
    setNumberProperty(root, "CDFXSidecarBridgePolicyCacheSubcacheIndex",
        atomic_load_explicit(&gCacheSubcacheIndex, memory_order_acquire));
    setNumberProperty(root, "CDFXSidecarBridgePolicyCacheFileOpenResult",
        atomic_load_explicit(&gCacheFileOpenResult, memory_order_acquire));
    setNumberProperty(root, "CDFXSidecarBridgePolicyCacheFileReferenceResult",
        atomic_load_explicit(&gCacheFileReferenceResult, memory_order_acquire));
    setNumberProperty(root, "CDFXSidecarBridgePolicyCacheReadReferenceResult",
        atomic_load_explicit(&gCacheReadReferenceResult, memory_order_acquire));
    setNumberProperty(root, "CDFXSidecarBridgePolicyCacheFileIOResult",
        atomic_load_explicit(&gCacheFileIoResult, memory_order_acquire));
    setNumberProperty(root, "CDFXSidecarBridgePolicyCacheFileSize",
        atomic_load_explicit(&gCacheFileSize, memory_order_acquire));
    setNumberProperty(root, "CDFXSidecarBridgePolicyCacheHeaderMagicValid",
        atomic_load_explicit(&gCacheHeaderMagicValid, memory_order_acquire));
    setNumberProperty(root, "CDFXSidecarBridgePolicyCacheMappingOffset",
        atomic_load_explicit(&gCacheMappingOffset, memory_order_acquire));
    setNumberProperty(root, "CDFXSidecarBridgePolicyCacheMappingCount",
        atomic_load_explicit(&gCacheMappingCount, memory_order_acquire));
    setNumberProperty(root, "CDFXSidecarBridgePolicyCacheMappingWithSlideOffset",
        atomic_load_explicit(&gCacheMappingWithSlideOffset, memory_order_acquire));
    setNumberProperty(root, "CDFXSidecarBridgePolicyCacheMappingWithSlideCount",
        atomic_load_explicit(&gCacheMappingWithSlideCount, memory_order_acquire));
    setNumberProperty(root, "CDFXSidecarBridgePolicyCacheSubcacheArrayOffset",
        atomic_load_explicit(&gCacheSubcacheArrayOffset, memory_order_acquire));
    setNumberProperty(root, "CDFXSidecarBridgePolicyCacheSubcacheCount",
        atomic_load_explicit(&gCacheSubcacheCount, memory_order_acquire));
    setNumberProperty(root, "CDFXSidecarBridgePolicyCacheSubcacheEntrySize",
        atomic_load_explicit(&gCacheSubcacheEntrySize, memory_order_acquire));
    setNumberProperty(root, "CDFXSidecarBridgePolicyCacheSubcacheSuffixLength",
        atomic_load_explicit(&gCacheSuffixLength, memory_order_acquire));
    setNumberProperty(root, "CDFXSidecarBridgePolicyCacheReadOffset",
        atomic_load_explicit(&gCacheReadOffset, memory_order_acquire));
    setNumberProperty(root, "CDFXSidecarBridgePolicyCacheReadLength",
        atomic_load_explicit(&gCacheReadLength, memory_order_acquire));
    setNumberProperty(root, "CDFXSidecarBridgePolicyCacheExpected",
        atomic_load_explicit(&gCacheExpected, memory_order_acquire));
    setNumberProperty(root, "CDFXSidecarBridgePolicyCacheObserved",
        atomic_load_explicit(&gCacheObserved, memory_order_acquire));
    setNumberProperty(root, "CDFXSidecarBridgePolicyCacheMainStart",
        atomic_load_explicit(&gCacheMainStart, memory_order_acquire));
    setNumberProperty(root, "CDFXSidecarBridgePolicyCacheVMOffset",
        atomic_load_explicit(&gCacheVmOffset, memory_order_acquire));
    setNumberProperty(root, "CDFXSidecarBridgePolicyCacheSubcacheHeaderStart",
        atomic_load_explicit(&gCacheSubcacheHeaderStart, memory_order_acquire));
    setNumberProperty(root, "CDFXSidecarBridgePolicyCacheFirstMappingStart",
        atomic_load_explicit(&gCacheFirstMappingStart, memory_order_acquire));
    setNumberProperty(root, "CDFXSidecarBridgePolicyCacheRetryCount",
        atomic_load_explicit(&gRetryCount, memory_order_acquire));
    setNumberProperty(
        root,
        "CDFXSidecarBridgePolicyTargetPage",
        gAuthorization.validationPageOffset
    );
    setNumberProperty(
        root,
        "CDFXSidecarBridgePolicyHelperPageOffset",
        gAuthorization.helperPageOffset
    );
    setNumberProperty(
        root,
        "CDFXSidecarBridgePolicyBranchPageOffset",
        gAuthorization.branchPageOffset
    );
    char uuid[37] {};
    uint8_t diagnosticCacheUuid[16] {};
    for (size_t index = 0; index < 4; index++) {
        const uint32_t word = atomic_load_explicit(
            &gCacheUuidWords[index],
            memory_order_acquire
        );
        memcpy(
            diagnosticCacheUuid + index * sizeof(word),
            &word,
            sizeof(word)
        );
    }
    formatUuid(diagnosticCacheUuid, uuid);
    setStringProperty(root, "CDFXSidecarBridgePolicyParserCacheUUID", uuid);
    char diagnosticSuffix[33] {};
    for (size_t index = 0; index < 4; index++) {
        const uint64_t word = atomic_load_explicit(
            &gCacheSuffixWords[index],
            memory_order_acquire
        );
        memcpy(
            diagnosticSuffix + index * sizeof(word),
            &word,
            sizeof(word)
        );
    }
    diagnosticSuffix[32] = '\0';
    setStringProperty(
        root,
        "CDFXSidecarBridgePolicyCacheSubcacheSuffix",
        diagnosticSuffix
    );
    formatUuid(gAuthorization.cacheUuid, uuid);
    setStringProperty(root, "CDFXSidecarBridgePolicyCacheUUID", uuid);
    formatUuid(gAuthorization.sourceUuid, uuid);
    setStringProperty(root, "CDFXSidecarBridgePolicySourceSubcacheUUID", uuid);
    formatUuid(gAuthorization.imageUuid, uuid);
    setStringProperty(root, "CDFXSidecarBridgePolicyVideoProcessingUUID", uuid);
    setStringProperty(
        root,
        "CDFXSidecarBridgePolicySourceSubcache",
        gAuthorization.sourceSuffix
    );
    root->setProperty(
        "CDFXSidecarBridgePolicyApplied",
        atomic_load_explicit(
            &gPostWriteVerified,
            memory_order_acquire
        ) ?
            kOSBooleanTrue : kOSBooleanFalse
    );
    setNumberProperty(
        root,
        "CDFXSidecarBridgePolicyPublisherPass",
        gPublisherPass
    );
}

static void scheduleCall(
    thread_call_t call,
    uint32_t milliseconds
) {
    if (call == nullptr)
        return;
    uint64_t deadline {};
    clock_interval_to_deadline(
        milliseconds,
        1000000,
        &deadline
    );
    thread_call_enter_delayed(call, deadline);
}

static void publisherWorker(
    thread_call_param_t,
    thread_call_param_t
) {
    if (gPublisherPass != UINT32_MAX)
        gPublisherPass++;
    publishDiagnostics();
    if (gPublisherCall != nullptr)
        scheduleCall(
            gPublisherCall,
            gPublisherPass < 180 ? 5000 : 60000
        );
}

static void preflightWorker(
    thread_call_param_t,
    thread_call_param_t
) {
    if (static_cast<Gate>(
            atomic_load_explicit(&gGate, memory_order_acquire)
        ) != Gate::Pending)
        return;
    vfs_context_t context = vfs_context_create(nullptr);
    if (context == nullptr) {
        failClosed(FailReason::CacheEntryUnavailable);
        return;
    }
    vnode_t probe = nullptr;
    const int lookup = vnode_lookup(
        kCacheEntryPath,
        VNODE_LOOKUP_NOFOLLOW,
        &probe,
        context
    );
    if (lookup != 0) {
        vfs_context_rele(context);
        const uint32_t retry = atomic_fetch_add_explicit(
            &gRetryCount,
            1,
            memory_order_acq_rel
        );
        if (retry + 1 < kPreflightRetryCount &&
            static_cast<Gate>(
                atomic_load_explicit(
                    &gGate,
                    memory_order_acquire
                )
            ) == Gate::Pending) {
            scheduleCall(
                gPreflightCall,
                kPreflightRetryMilliseconds
            );
        } else {
            failClosed(FailReason::CacheEntryUnavailable);
        }
        return;
    }
    vnode_put(probe);
    runPreflight(context);
    vfs_context_rele(context);
    if (static_cast<Gate>(
            atomic_load_explicit(&gGate, memory_order_acquire)
        ) != Gate::Authorized)
        releaseFamilyExcept(gFamily, nullptr);
}

} // anonymous namespace

void configure(
    bool requested,
    bool darwin25X86Eligible,
    bool exactMacPro71Identity
) {
    gRequested = requested;
    gExactMacPro71 = exactMacPro71Identity;
    gEligible =
        requested && darwin25X86Eligible && exactMacPro71Identity;
    if (!requested) {
        atomic_store_explicit(
            &gGate,
            static_cast<uint32_t>(Gate::Unrequested),
            memory_order_release
        );
        setStage(Stage::Unrequested);
        return;
    }
    if (!darwin25X86Eligible) {
        atomic_store_explicit(
            &gGate,
            static_cast<uint32_t>(Gate::Ineligible),
            memory_order_release
        );
        atomic_store_explicit(
            &gFailReason,
            static_cast<uint32_t>(
                FailReason::UnsupportedDarwinOrArchitecture
            ),
            memory_order_release
        );
        setStage(Stage::Unsupported);
        return;
    }
    if (!exactMacPro71Identity) {
        atomic_store_explicit(
            &gGate,
            static_cast<uint32_t>(Gate::Ineligible),
            memory_order_release
        );
        atomic_store_explicit(
            &gFailReason,
            static_cast<uint32_t>(FailReason::WrongSmbios),
            memory_order_release
        );
        setStage(Stage::WrongModel);
        return;
    }
    atomic_store_explicit(
        &gGate,
        static_cast<uint32_t>(Gate::Pending),
        memory_order_release
    );
    setStage(Stage::PreflightPending);
}

void observerInstalled(bool installed) {
    if (!gEligible)
        return;
    if (!installed) {
        failClosed(FailReason::ObserverRouteFailed);
        return;
    }
    setStage(Stage::ObserverInstalled);
}

void startPreflight() {
    if (!gEligible ||
        static_cast<Gate>(
            atomic_load_explicit(&gGate, memory_order_acquire)
        ) != Gate::Pending)
        return;
    gPreflightCall =
        thread_call_allocate(preflightWorker, nullptr);
    if (gPreflightCall == nullptr) {
        failClosed(FailReason::CacheEntryUnavailable);
        return;
    }
    setStage(Stage::PreflightPending);
    thread_call_enter(gPreflightCall);
}

void startDiagnostics() {
    gPublisherCall =
        thread_call_allocate(publisherWorker, nullptr);
    if (gPublisherCall != nullptr)
        scheduleCall(gPublisherCall, 2000);
}

void handleValidatedPage(
    vnode_t vnode,
    memory_object_offset_t pageOffset,
    const void *pageData
) {
    if (!gEligible || vnode == nullptr || pageData == nullptr)
        return;
    Gate gate = static_cast<Gate>(
        atomic_load_explicit(&gGate, memory_order_acquire)
    );
    const auto bytes = static_cast<const uint8_t *>(pageData);
    if (gate == Gate::Pending) {
        if (!possibleTargetInPage(bytes))
            return;
        uint32_t expected = static_cast<uint32_t>(Gate::Pending);
        if (atomic_compare_exchange_strong_explicit(
                &gGate,
                &expected,
                static_cast<uint32_t>(
                    Gate::TargetArrivedBeforeAuthorization
                ),
                memory_order_acq_rel,
                memory_order_acquire
            )) {
            atomic_store_explicit(
                &gFailReason,
                static_cast<uint32_t>(
                    FailReason::TargetArrivedEarly
                ),
                memory_order_release
            );
            setStage(Stage::FailedClosed);
            return;
        }
        gate = static_cast<Gate>(expected);
    }
    if (gate != Gate::Authorized && gate != Gate::Applied)
        return;
    const Authorization &authorization = gAuthorization;
    const bool possibleTarget =
        pageOffset == authorization.validationPageOffset &&
        possibleTargetInPage(bytes);
    if (authorization.generation != 1 ||
        authorization.validationPageOffset != pageOffset)
        return;
    if (authorization.vnode != vnode ||
        authorization.vid != vnode_vid(vnode)) {
        if (possibleTarget)
            failClosed(
                FailReason::AuthorizationIdentityMismatch
            );
        return;
    }
    atomic_store_explicit(
        &gTargetPageObserved,
        1,
        memory_order_release
    );
    if (gate == Gate::Authorized)
        setStage(Stage::TargetPageObserved);
    if (authorization.helperPageOffset >
            kPageSize - kHelperLength ||
        authorization.branchPageOffset !=
            authorization.helperPageOffset + kBranchOffset ||
        authorization.branchPageOffset >
            kPageSize - kBranchLength) {
        failClosed(FailReason::PageGeometry);
        return;
    }
    const bool exactOriginal = exactWindowAt(
        bytes,
        authorization.helperPageOffset,
        authorization.nativeWindow
    );
    const bool exactReplacement = exactWindowAt(
        bytes,
        authorization.helperPageOffset,
        authorization.replacementWindow
    );
    if (gate == Gate::Applied) {
        if (!exactReplacement)
            failClosed(FailReason::ExactOriginalMismatch);
        return;
    }
    if (exactReplacement) {
        failClosed(FailReason::AlreadyReplaced);
        return;
    }
    if (!exactOriginal ||
        memcmp(
            bytes + authorization.branchPageOffset,
            kOriginalBranch,
            kBranchLength
        ) != 0) {
        failClosed(FailReason::ExactOriginalMismatch);
        return;
    }
    uint32_t expected = static_cast<uint32_t>(Gate::Authorized);
    if (!atomic_compare_exchange_strong_explicit(
            &gGate,
            &expected,
            static_cast<uint32_t>(Gate::Applying),
            memory_order_acq_rel,
            memory_order_acquire
        ))
        return;
    atomic_store_explicit(
        &gExactOriginalMatched,
        1,
        memory_order_release
    );
    setStage(Stage::OriginalMatched);
    auto mutableBytes = const_cast<uint8_t *>(bytes);
    memcpy(
        mutableBytes + authorization.branchPageOffset,
        kReplacementBranch,
        kBranchLength
    );
    if (!exactWindowAt(
            bytes,
            authorization.helperPageOffset,
            authorization.replacementWindow
        )) {
        memcpy(
            mutableBytes + authorization.branchPageOffset,
            kOriginalBranch,
            kBranchLength
        );
        const bool restored = exactWindowAt(
            bytes,
            authorization.helperPageOffset,
            authorization.nativeWindow
        );
        atomic_store_explicit(
            &gFailReason,
            static_cast<uint32_t>(
                restored ?
                    FailReason::PostWriteMismatch :
                    FailReason::RestoreMismatch
            ),
            memory_order_release
        );
        atomic_store_explicit(
            &gGate,
            static_cast<uint32_t>(Gate::FailedClosed),
            memory_order_release
        );
        setStage(
            restored ?
                Stage::PostWriteFailedRestored :
                Stage::RestoreFailed
        );
        return;
    }
    atomic_store_explicit(
        &gMutationApplied,
        1,
        memory_order_release
    );
    setStage(Stage::MutationApplied);
    atomic_store_explicit(
        &gPostWriteVerified,
        1,
        memory_order_release
    );
    setStage(Stage::PostWriteVerified);
    atomic_store_explicit(
        &gGate,
        static_cast<uint32_t>(Gate::Applied),
        memory_order_release
    );
}

} // namespace SidecarBridgePolicy
