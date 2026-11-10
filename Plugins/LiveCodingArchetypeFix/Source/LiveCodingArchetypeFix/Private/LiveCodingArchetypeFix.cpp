#include "CoreMinimal.h"
#include "ReflectionCycleGuard.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformAtomics.h"
#include "HAL/ThreadSafeCounter.h"
#include "Misc/EngineVersion.h"
#include "Modules/ModuleManager.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/ObjectRedirector.h"
#include "UObject/UObjectHash.h"
#include "Windows/WindowsHWrapper.h"
#include <intrin.h>

DEFINE_LOG_CATEGORY_STATIC(LogLiveCodingArchetypeFix, Log, All);

namespace LiveCodingArchetypeFix
{
using FVisitFunction = void (*)(const UObjectBase*, TFunctionRef<bool(UObject*)>,
                               EGetObjectsFlags, EObjectFlags, EInternalObjectFlags);
static FVisitFunction OriginalVisit = nullptr;
static void** ImportSlot = nullptr;
static UPTRINT CacheFunctionBegin = 0;
static UPTRINT CacheFunctionEnd = 0;
static FThreadSafeCounter SnapshotCalls;

// GetObjectsWithOuter finishes its hash-table traversal before returning.
// Creating a CDO inside Operation is therefore safe here. Keep the same
// nesting/filter flags and early-break behavior as the original visitor.
static void VisitSnapshot(const UObjectBase* Outer, TFunctionRef<bool(UObject*)> Operation,
                          EGetObjectsFlags Flags, EObjectFlags ExclusionFlags,
                          EInternalObjectFlags ExclusionInternalFlags)
{
    TArray<UObject*> Objects;
    GetObjectsWithOuter(Outer, Objects, Flags, ExclusionFlags, ExclusionInternalFlags);
    TArray<TStrongObjectPtr<UObject>> KeepAlive;
    KeepAlive.Reserve(Objects.Num());
    for (UObject* Object : Objects)
    {
        KeepAlive.Emplace(Object);
    }
    for (const TStrongObjectPtr<UObject>& Object : KeepAlive)
    {
        if (!Operation(Object.Get()))
        {
            break;
        }
    }
}

static FORCENOINLINE void Visit(const UObjectBase* Outer, TFunctionRef<bool(UObject*)> Operation,
                               EGetObjectsFlags Flags, EObjectFlags ExclusionFlags,
                               EInternalObjectFlags ExclusionInternalFlags)
{
    const UPTRINT Caller = reinterpret_cast<UPTRINT>(_ReturnAddress());
    if (Caller >= CacheFunctionBegin && Caller < CacheFunctionEnd && IsInGameThread())
    {
        SnapshotCalls.Increment();
        VisitSnapshot(Outer, Operation, Flags, ExclusionFlags, ExclusionInternalFlags);
        return;
    }
    OriginalVisit(Outer, Operation, Flags, ExclusionFlags, ExclusionInternalFlags);
}

// Resolve the exported function and its unwind range rather than hard-coding
// an ASLR address or replacing executable instructions.
static bool FindCacheFunctionRange(uint8* Image, const IMAGE_NT_HEADERS64& Headers)
{
    const auto& ExportInfo = Headers.OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXPORT];
    const auto& UnwindInfo = Headers.OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXCEPTION];
    if (!ExportInfo.VirtualAddress || !UnwindInfo.VirtualAddress)
    {
        return false;
    }
    const auto* Exports = reinterpret_cast<const IMAGE_EXPORT_DIRECTORY*>(Image + ExportInfo.VirtualAddress);
    const auto* Names = reinterpret_cast<const DWORD*>(Image + Exports->AddressOfNames);
    const auto* Ordinals = reinterpret_cast<const WORD*>(Image + Exports->AddressOfNameOrdinals);
    const auto* Functions = reinterpret_cast<const DWORD*>(Image + Exports->AddressOfFunctions);
    DWORD FunctionRva = 0;
    for (DWORD Index = 0; Index < Exports->NumberOfNames; ++Index)
    {
        const ANSICHAR* Name = reinterpret_cast<const ANSICHAR*>(Image + Names[Index]);
        static constexpr ANSICHAR Prefix[] = "?CacheArchetypes@FBlueprintCompileReinstancer@@";
        if (FCStringAnsi::Strncmp(Name, Prefix, sizeof(Prefix) - 1) == 0)
        {
            FunctionRva = Functions[Ordinals[Index]];
            break;
        }
    }
    if (!FunctionRva)
    {
        return false;
    }
    const auto* Entries = reinterpret_cast<const IMAGE_RUNTIME_FUNCTION_ENTRY*>(Image + UnwindInfo.VirtualAddress);
    for (DWORD Index = 0; Index < UnwindInfo.Size / sizeof(IMAGE_RUNTIME_FUNCTION_ENTRY); ++Index)
    {
        const auto& Entry = Entries[Index];
        if (Entry.BeginAddress == FunctionRva && Entry.EndAddress > FunctionRva)
        {
            CacheFunctionBegin = reinterpret_cast<UPTRINT>(Image + Entry.BeginAddress);
            CacheFunctionEnd = reinterpret_cast<UPTRINT>(Image + Entry.EndAddress);
            return true;
        }
    }
    return false;
}

static bool ExchangeImport(void* Expected, void* Replacement)
{
    DWORD Protection = 0;
    if (!VirtualProtect(ImportSlot, sizeof(void*), PAGE_READWRITE, &Protection))
    {
        return false;
    }
    void* Previous = FPlatformAtomics::InterlockedCompareExchangePointer(ImportSlot, Replacement, Expected);
    DWORD Unused = 0;
    const bool bRestored = VirtualProtect(ImportSlot, sizeof(void*), Protection, &Unused) != 0;
    if (!bRestored)
    {
        UE_LOG(LogLiveCodingArchetypeFix, Error, TEXT("Could not restore import-page protection (Windows error %lu)."), GetLastError());
    }
    return Previous == Expected;
}

static bool Install()
{
    const FEngineVersion& Version = FEngineVersion::Current();
    if (Version.GetMajor() != 5 || Version.GetMinor() != 8 || Version.GetPatch() != 4 ||
        Version.GetChangelist() != 58902052)
    {
        UE_LOG(LogLiveCodingArchetypeFix, Warning,
               TEXT("Unsupported engine %s; compatibility fix was not installed. Revalidate this plugin after an engine upgrade."), *Version.ToString());
        return false;
    }
    auto* Image = reinterpret_cast<uint8*>(GetModuleHandleW(L"UnrealEditor-UnrealEd.dll"));
    if (!Image)
    {
        return false;
    }
    const auto* Dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(Image);
    if (Dos->e_magic != IMAGE_DOS_SIGNATURE)
    {
        return false;
    }
    const auto* Headers = reinterpret_cast<const IMAGE_NT_HEADERS64*>(Image + Dos->e_lfanew);
    if (Headers->Signature != IMAGE_NT_SIGNATURE ||
        Headers->OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR64_MAGIC ||
        !FindCacheFunctionRange(Image, *Headers))
    {
        return false;
    }
    const auto& Imports = Headers->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    if (!Imports.VirtualAddress)
    {
        return false;
    }
    const auto* Descriptors = reinterpret_cast<const IMAGE_IMPORT_DESCRIPTOR*>(Image + Imports.VirtualAddress);
    OriginalVisit = static_cast<FVisitFunction>(&ForEachObjectWithOuterBreakable);
    for (DWORD Index = 0; Index < Imports.Size / sizeof(IMAGE_IMPORT_DESCRIPTOR) && Descriptors[Index].Name; ++Index)
    {
        auto* Thunk = reinterpret_cast<IMAGE_THUNK_DATA64*>(Image + Descriptors[Index].FirstThunk);
        for (; Thunk->u1.Function; ++Thunk)
        {
            if (Thunk->u1.Function == reinterpret_cast<UPTRINT>(OriginalVisit))
            {
                ImportSlot = reinterpret_cast<void**>(&Thunk->u1.Function);
                return ExchangeImport(reinterpret_cast<void*>(OriginalVisit), reinterpret_cast<void*>(&Visit));
            }
        }
    }
    return false;
}

static void Status()
{
    const bool bInstalled = ImportSlot && *ImportSlot == reinterpret_cast<void*>(&Visit);
    UE_LOG(LogLiveCodingArchetypeFix, Display, TEXT("LC_ARCHETYPE_FIX status=%s snapshot_calls=%d"),
           bInstalled ? TEXT("installed") : TEXT("inactive"), SnapshotCalls.GetValue());
    ReflectionCycleGuard::Status();
}

static void SelfTest()
{
    TStrongObjectPtr<UObject> Outer(NewObject<UObjectRedirector>());
    UObject* First = NewObject<UObjectRedirector>(Outer.Get());
    UObject* Nested = NewObject<UObjectRedirector>(First);
    UObject* Excluded = NewObject<UObjectRedirector>(Outer.Get(), NAME_None, RF_Transient);
    int32 Visited = 0;
    UObject* Created = nullptr;
    VisitSnapshot(Outer.Get(), [&Visited, &Created, &Outer](UObject*)
    {
        ++Visited;
        if (!Created)
        {
            // Regression: this allocation would assert inside the locked
            // ForEachObjectWithOuter callback used by CacheArchetypes.
            Created = NewObject<UObjectRedirector>(Outer.Get());
        }
        return true;
    }, EGetObjectsFlags::IncludeNestedObjects, RF_Transient, EInternalObjectFlags::None);
    bool bPassed = Visited == 2 && IsValid(Created) && IsValid(Nested) && IsValid(Excluded);
    int32 EarlyBreakCount = 0;
    VisitSnapshot(Outer.Get(), [&EarlyBreakCount](UObject*)
    {
        ++EarlyBreakCount;
        return false;
    }, EGetObjectsFlags::None, RF_NoFlags, EInternalObjectFlags::None);
    bPassed &= EarlyBreakCount == 1;
    bPassed &= ReflectionCycleGuard::SelfTest();
    UE_LOG(LogLiveCodingArchetypeFix, Display, TEXT("LC_ARCHETYPE_FIX_SELFTEST %s visited=%d early_break=%d"),
           bPassed ? TEXT("PASS") : TEXT("FAIL"), Visited, EarlyBreakCount);
}
}

class FLiveCodingArchetypeFixModule : public IModuleInterface
{
public:
    virtual void StartupModule() override
    {
        if (!LiveCodingArchetypeFix::Install())
        {
            UE_LOG(LogLiveCodingArchetypeFix, Error, TEXT("Archetype compatibility fix is inactive; engine layout/version validation failed."));
        }
        else if (!ReflectionCycleGuard::Install())
        {
            UE_LOG(LogLiveCodingArchetypeFix, Error, TEXT("Reflection cycle guard import validation failed."));
        }
        LiveCodingArchetypeFix::Status();
        StatusCommand = MakeUnique<FAutoConsoleCommand>(TEXT("AshFarm.LiveCodingFix.Status"),
            TEXT("Show installation state and number of protected CacheArchetypes traversals."),
            FConsoleCommandDelegate::CreateStatic(&LiveCodingArchetypeFix::Status));
        SelfTestCommand = MakeUnique<FAutoConsoleCommand>(TEXT("AshFarm.LiveCodingFix.SelfTest"),
            TEXT("Exercise allocation, filtering, nesting and early break in snapshot traversal."),
            FConsoleCommandDelegate::CreateStatic(&LiveCodingArchetypeFix::SelfTest));
    }

    virtual void ShutdownModule() override
    {
        ReflectionCycleGuard::Uninstall();
        SelfTestCommand.Reset();
        StatusCommand.Reset();
        if (LiveCodingArchetypeFix::ImportSlot &&
            *LiveCodingArchetypeFix::ImportSlot == reinterpret_cast<void*>(&LiveCodingArchetypeFix::Visit))
        {
            LiveCodingArchetypeFix::ExchangeImport(reinterpret_cast<void*>(&LiveCodingArchetypeFix::Visit),
                reinterpret_cast<void*>(LiveCodingArchetypeFix::OriginalVisit));
        }
    }

    // This adapter must outlive the import that points to it. Gameplay modules
    // retain normal Live Coding/reinstancing; this non-UObject adapter is stable.
    virtual bool SupportsDynamicReloading() override { return false; }

private:
    TUniquePtr<FAutoConsoleCommand> StatusCommand;
    TUniquePtr<FAutoConsoleCommand> SelfTestCommand;
};

IMPLEMENT_MODULE(FLiveCodingArchetypeFixModule, LiveCodingArchetypeFix)
