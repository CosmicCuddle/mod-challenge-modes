#pragma once
#include <cstdint>
#include <optional>

namespace NaxxChallenge::SharedLoadAdmission
{
enum class Schema { Unchecked, Absent, Ready, Unsafe };
enum class Run { Unavailable, Absent, Present };
enum class Fence { Unknown, Clear, Pending };
enum class Decision { Ordinary, Unavailable, ManagedHold };

constexpr std::optional<bool> DecodeMarker(std::uint64_t rows,std::uint64_t exact)
{
    if(rows==0 && exact==0) return false;
    if(rows==1 && exact==1) return true;
    return std::nullopt;
}

// Transitional shared-core admission. Managed runs cannot attach before
// actual shared owner admission and reward/marker reconciliation exist.
constexpr Decision Inspect(Schema schema,std::optional<bool> marker,Run run,Fence fence)
{
    if(!marker || schema==Schema::Unchecked || schema==Schema::Unsafe)
        return Decision::Unavailable;
    if(schema==Schema::Absent)
        return *marker?Decision::ManagedHold:Decision::Ordinary;
    if(schema!=Schema::Ready || run==Run::Unavailable || fence==Fence::Unknown)
        return Decision::Unavailable;
    if(*marker || run==Run::Present || fence==Fence::Pending)
        return Decision::ManagedHold;
    return Decision::Ordinary;
}
}
