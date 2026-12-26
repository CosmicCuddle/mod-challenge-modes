#include "ChallengeSharedLoadAdmission.h"
#include <cassert>
#include <iostream>
using namespace NaxxChallenge::SharedLoadAdmission;
int main()
{
    unsigned cases=0;
    for(unsigned rows=0;rows<5;++rows)
        for(unsigned exact=0;exact<5;++exact)
        {
            auto actual=DecodeMarker(rows,exact);
            if(rows==0 && exact==0) assert(actual && !*actual);
            else if(rows==1 && exact==1) assert(actual && *actual);
            else assert(!actual);
            ++cases;
        }
    for(auto schema:{Schema::Unchecked,Schema::Absent,Schema::Ready,Schema::Unsafe})
        for(auto marker:{std::optional<bool>{},std::optional<bool>{false},std::optional<bool>{true}})
            for(auto run:{Run::Unavailable,Run::Absent,Run::Present})
                for(auto fence:{Fence::Unknown,Fence::Clear,Fence::Pending})
                {
                    bool ordinary=marker && !*marker &&
                        (schema==Schema::Absent ||
                         (schema==Schema::Ready && run==Run::Absent && fence==Fence::Clear));
                    assert((Inspect(schema,marker,run,fence)==Decision::Ordinary)==ordinary);
                    ++cases;
                }
    std::cout<<"PASS "<<cases<<" shared-load marker and admission combinations\n";
}
