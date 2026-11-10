#include "ReflectionCycleGuard.h"

#include "CoreMinimal.h"
#include "Engine/Blueprint.h"
#include "Engine/BlueprintGeneratedClass.h"
#include "Engine/SimpleConstructionScript.h"
#include "HAL/PlatformAtomics.h"
#include "HAL/ThreadSafeCounter.h"
#include "Kismet2/CompilerResultsLog.h"
#include "Modules/ModuleManager.h"
#include "UObject/Class.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UObjectHash.h"
#include "Windows/WindowsHWrapper.h"

DEFINE_LOG_CATEGORY_STATIC(LogReflectionCycleGuard, Log, All);

namespace ReflectionCycleGuard
{
// These non-virtual Win64 member functions use the same ABI as a free function
// with an explicit first ('this') argument. Resolve exact engine exports and
// replace only their imports in KismetCompiler; executable code is untouched.
using FValidateNames = void (*)(USimpleConstructionScript*, FCompilerResultsLog&);
using FSetUpReplication = void (*)(UClass*);
static FValidateNames OriginalValidate = nullptr;
static FSetUpReplication OriginalReplication = nullptr;
static void** ValidateSlot = nullptr;
static void** ReplicationSlot = nullptr;
static FThreadSafeCounter Checks;
static FThreadSafeCounter Repairs;

static bool RepairClass(UClass* Class)
{
    if (!IsValid(Class))
    {
        return false;
    }
    Checks.Increment();
    TSet<UField*> Seen;
    TArray<UField*> Ordered;
    UField* Cycle = nullptr;
    for (UField* Field = Class->Children; Field; Field = Field->Next)
    {
        if (Seen.Contains(Field))
        {
            Cycle = Field;
            break;
        }
        Seen.Add(Field);
        Ordered.Add(Field);
    }
    if (!Cycle)
    {
        return false;
    }

    // A repeated link may also hide the remaining functions. Recover only
    // authoritative direct-owned UFunctions from the class's function map,
    // preserving existing objects, signatures, native pointers and bytecode.
    TArray<UObject*> Owned;
    GetObjectsWithOuter(Class, Owned, EGetObjectsFlags::None);
    TArray<UFunction*> Missing;
    for (UObject* Object : Owned)
    {
        UFunction* Function = Cast<UFunction>(Object);
        if (Function && !Seen.Contains(Function) &&
            Class->FindFunctionByName(Function->GetFName(), EIncludeSuperFlag::ExcludeSuper) == Function)
        {
            Missing.Add(Function);
        }
    }
    Missing.Sort([](const UFunction& Left, const UFunction& Right)
    {
        return Left.GetFName().LexicalLess(Right.GetFName());
    });
    for (UFunction* Function : Missing)
    {
        Ordered.Add(Function);
    }
    for (int32 Index = 0; Index < Ordered.Num(); ++Index)
    {
        Ordered[Index]->Next = Index + 1 < Ordered.Num() ? Ordered[Index + 1] : nullptr;
    }
    Class->Children = Ordered.IsEmpty() ? nullptr : Ordered[0];
    Repairs.Increment();
    UE_LOG(LogReflectionCycleGuard, Warning,
           TEXT("LC_REFLECTION_CYCLE_REPAIRED class=%s repeated=%s fields=%d recovered_functions=%d"),
           *Class->GetPathName(), *Cycle->GetName(), Ordered.Num(), Missing.Num());
    return true;
}

static void RepairHierarchy(UClass* Class, TSet<UClass*>& Seen)
{
    while (Class && !Seen.Contains(Class))
    {
        Seen.Add(Class);
        RepairClass(Class);
        Class = Class->GetSuperClass();
    }
}

static void ValidateNames(USimpleConstructionScript* Script, FCompilerResultsLog& Results)
{
    if (IsInGameThread() && Script)
    {
        if (UBlueprint* Blueprint = Script->GetBlueprint())
        {
            TSet<UClass*> Seen;
            RepairHierarchy(Blueprint->SkeletonGeneratedClass, Seen);
            RepairHierarchy(Blueprint->GeneratedClass, Seen);
            RepairHierarchy(Blueprint->ParentClass, Seen);
        }
    }
    OriginalValidate(Script, Results);
}

static void SetUpReplication(UClass* Class)
{
    if (IsInGameThread())
    {
        TSet<UClass*> Seen;
        RepairHierarchy(Class, Seen);
    }
    OriginalReplication(Class);
}

static void* FindExport(HMODULE Module, const ANSICHAR* Prefix)
{
    if (!Module)
    {
        return nullptr;
    }
    const uint8* Image = reinterpret_cast<const uint8*>(Module);
    const auto* Dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(Image);
    const auto* Headers = reinterpret_cast<const IMAGE_NT_HEADERS64*>(Image + Dos->e_lfanew);
    const DWORD ExportRva = Headers->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXPORT].VirtualAddress;
    if (!ExportRva)
    {
        return nullptr;
    }
    const auto* Exports = reinterpret_cast<const IMAGE_EXPORT_DIRECTORY*>(Image + ExportRva);
    const auto* Names = reinterpret_cast<const DWORD*>(Image + Exports->AddressOfNames);
    for (DWORD Index = 0; Index < Exports->NumberOfNames; ++Index)
    {
        const ANSICHAR* Name = reinterpret_cast<const ANSICHAR*>(Image + Names[Index]);
        if (FCStringAnsi::Strncmp(Name, Prefix, FCStringAnsi::Strlen(Prefix)) == 0)
        {
            return reinterpret_cast<void*>(GetProcAddress(Module, Name));
        }
    }
    return nullptr;
}

static void** FindImport(HMODULE Module, void* Function)
{
    uint8* Image = reinterpret_cast<uint8*>(Module);
    const auto* Dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(Image);
    const auto* Headers = reinterpret_cast<const IMAGE_NT_HEADERS64*>(Image + Dos->e_lfanew);
    const auto& Info = Headers->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    const auto* Imports = reinterpret_cast<const IMAGE_IMPORT_DESCRIPTOR*>(Image + Info.VirtualAddress);
    for (DWORD Index = 0; Index < Info.Size / sizeof(IMAGE_IMPORT_DESCRIPTOR) && Imports[Index].Name; ++Index)
    {
        auto* Thunk = reinterpret_cast<IMAGE_THUNK_DATA64*>(Image + Imports[Index].FirstThunk);
        for (; Thunk->u1.Function; ++Thunk)
        {
            if (Thunk->u1.Function == reinterpret_cast<UPTRINT>(Function))
            {
                return reinterpret_cast<void**>(&Thunk->u1.Function);
            }
        }
    }
    return nullptr;
}

static bool Exchange(void** Slot, void* Expected, void* Replacement)
{
    if (!Slot)
    {
        return false;
    }
    DWORD Protection = 0;
    if (!VirtualProtect(Slot, sizeof(void*), PAGE_READWRITE, &Protection))
    {
        return false;
    }
    void* Previous = FPlatformAtomics::InterlockedCompareExchangePointer(Slot, Replacement, Expected);
    DWORD Unused = 0;
    if (!VirtualProtect(Slot, sizeof(void*), Protection, &Unused))
    {
        UE_LOG(LogReflectionCycleGuard, Error, TEXT("Failed to restore import-page protection."));
    }
    return Previous == Expected;
}

bool Install()
{
    FModuleManager::LoadModuleChecked<IModuleInterface>(TEXT("KismetCompiler"));
    HMODULE Compiler = GetModuleHandleW(L"UnrealEditor-KismetCompiler.dll");
    OriginalValidate = reinterpret_cast<FValidateNames>(FindExport(GetModuleHandleW(L"UnrealEditor-Engine.dll"),
        "?ValidateNodeVariableNames@USimpleConstructionScript@@"));
    OriginalReplication = reinterpret_cast<FSetUpReplication>(FindExport(GetModuleHandleW(L"UnrealEditor-CoreUObject.dll"),
        "?SetUpRuntimeReplicationData@UClass@@"));
    if (!Compiler || !OriginalValidate || !OriginalReplication)
    {
        return false;
    }
    ValidateSlot = FindImport(Compiler, reinterpret_cast<void*>(OriginalValidate));
    ReplicationSlot = FindImport(Compiler, reinterpret_cast<void*>(OriginalReplication));
    if (!Exchange(ValidateSlot, reinterpret_cast<void*>(OriginalValidate), reinterpret_cast<void*>(&ValidateNames)))
    {
        return false;
    }
    if (!Exchange(ReplicationSlot, reinterpret_cast<void*>(OriginalReplication), reinterpret_cast<void*>(&SetUpReplication)))
    {
        Uninstall();
        return false;
    }
    return true;
}

void Uninstall()
{
    if (ValidateSlot && *ValidateSlot == reinterpret_cast<void*>(&ValidateNames))
    {
        Exchange(ValidateSlot, reinterpret_cast<void*>(&ValidateNames), reinterpret_cast<void*>(OriginalValidate));
    }
    if (ReplicationSlot && *ReplicationSlot == reinterpret_cast<void*>(&SetUpReplication))
    {
        Exchange(ReplicationSlot, reinterpret_cast<void*>(&SetUpReplication), reinterpret_cast<void*>(OriginalReplication));
    }
}

void Status()
{
    const bool bInstalled = ValidateSlot && ReplicationSlot &&
        *ValidateSlot == reinterpret_cast<void*>(&ValidateNames) &&
        *ReplicationSlot == reinterpret_cast<void*>(&SetUpReplication);
    UE_LOG(LogReflectionCycleGuard, Display,
           TEXT("LC_REFLECTION_CYCLE_GUARD status=%s checks=%d cycles_repaired=%d"),
           bInstalled ? TEXT("installed") : TEXT("inactive"), Checks.GetValue(), Repairs.GetValue());
}

bool SelfTest()
{
    if (!ValidateSlot || *ValidateSlot != reinterpret_cast<void*>(&ValidateNames))
    {
        return false;
    }
    TStrongObjectPtr<UBlueprint> Blueprint(NewObject<UBlueprint>());
    UBlueprintGeneratedClass* Class = NewObject<UBlueprintGeneratedClass>(GetTransientPackage());
    Class->SetSuperStruct(UObject::StaticClass());
    Class->ClassGeneratedBy = Blueprint.Get();
    Blueprint->ParentClass = UObject::StaticClass();
    Blueprint->SkeletonGeneratedClass = Class;
    Blueprint->GeneratedClass = Class;
    USimpleConstructionScript* Script = NewObject<USimpleConstructionScript>(Class);
    Blueprint->SimpleConstructionScript = Script;
    UFunction* First = NewObject<UFunction>(Class, TEXT("First"));
    UFunction* Second = NewObject<UFunction>(Class, TEXT("Second"));
    UFunction* Third = NewObject<UFunction>(Class, TEXT("Third"));
    for (UFunction* Function : {First, Second, Third})
    {
        Class->AddFunctionToFunctionMap(Function, Function->GetFName());
    }
    Class->Children = First;
    First->Next = First;
    FCompilerResultsLog Results;
    // Exercise the installed import adapter and the real engine name validator.
    // Without the guard, GetFunctionNameList never returns for this fixture.
    reinterpret_cast<FValidateNames>(*ValidateSlot)(Script, Results);
    TSet<UField*> Seen;
    for (UField* Field = Class->Children; Field && Seen.Num() < 8; Field = Field->Next)
    {
        if (Seen.Contains(Field))
        {
            break;
        }
        Seen.Add(Field);
    }
    bool bPassed = Seen.Num() == 3 && Seen.Contains(First) && Seen.Contains(Second) && Seen.Contains(Third);
    for (UFunction* Function : {First, Second, Third})
    {
        bPassed &= Class->FindFunctionByName(Function->GetFName(), EIncludeSuperFlag::ExcludeSuper) == Function;
    }
    First->Next = Second;
    Second->Next = First;
    Third->Next = nullptr;
    bPassed &= RepairClass(Class);
    bPassed &= !RepairClass(Class); // A healthy chain must remain untouched.
    // Leave the temporary class in a valid state even if an assertion above failed.
    First->Next = Second;
    Second->Next = Third;
    Third->Next = nullptr;
    Class->Children = First;
    UE_LOG(LogReflectionCycleGuard, Display, TEXT("LC_REFLECTION_CYCLE_SELFTEST %s functions=%d"),
           bPassed ? TEXT("PASS") : TEXT("FAIL"), Seen.Num());
    return bPassed;
}
}
