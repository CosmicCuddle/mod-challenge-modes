#include "ChallengeHardcoreRecoveryPolicy.h"
#include <cassert>
#include <iostream>
using namespace NaxxChallenge::HardcoreRecovery;

int main()
{
    constexpr auto dead = RuleLifecycle::Failed;
    constexpr DeathEvidence ten{10, 100};
    constexpr DeathEvidence eleven{11, 100};
    assert(Evaluate(dead, 100, ten, {}) == State::PermanentDeath);
    assert(Evaluate(dead, 100, eleven, {}) == State::EligibleGhost);
    for (unsigned level = 1; level <= 255; ++level)
        assert(MayOffer(Evaluate(dead, 100, DeathEvidence{static_cast<std::uint8_t>(level),100},{})) == (level >= 11));
    assert(Evaluate(dead, 100, {}, {}) == State::Invalid);
    assert(Evaluate(dead, 100, DeathEvidence{0,100}, {}) == State::Invalid);
    assert(Evaluate(dead, 100, DeathEvidence{11,0}, {}) == State::Invalid);
    assert(Evaluate(dead, 101, eleven, {}) == State::Invalid);
    assert(Evaluate(RuleLifecycle::Active, 0, {}, {}) == State::NotFailed);
    assert(Evaluate(RuleLifecycle::Active, 0, eleven, {}) == State::Invalid);
    assert(Evaluate(RuleLifecycle::Completed, 100, {}, {}) == State::NotFailed);
    assert(Evaluate(RuleLifecycle::Absent, 0, {}, {}) == State::NotFailed);
    assert(Evaluate(static_cast<RuleLifecycle>(99), 0, {}, {}) == State::Invalid);
    assert(!MayAccept(State::EligibleGhost, false, true));
    assert(!MayAccept(State::EligibleGhost, true, false));
    assert(MayAccept(State::EligibleGhost, true, true));
    assert(!MayAccept(State::PermanentDeath, true, true));
    RecoveryReceipt pending{eleven,101,RecoveryPhase::AcceptedPending,{}};
    assert(Evaluate(dead,100,eleven,pending) == State::AcceptedPending);
    assert(BlocksFailedHardcoreResurrection(State::AcceptedPending));
    assert(!MayAccept(State::AcceptedPending,true,true));
    assert(!RecoveryRecorded(State::AcceptedPending));
    assert(Evaluate(dead,100,ten,pending) == State::Invalid);
    assert(Evaluate(dead,100,DeathEvidence{12,100},pending) == State::Invalid);
    assert(Evaluate(dead,101,DeathEvidence{11,101},pending) == State::Invalid);
    auto invalid = pending;
    invalid.acceptedAt=99;
    assert(Evaluate(dead,100,eleven,invalid) == State::Invalid);
    invalid=pending; invalid.deliveredAt=102;
    assert(Evaluate(dead,100,eleven,invalid) == State::Invalid);
    auto delivered=pending; delivered.phase=RecoveryPhase::Delivered;
    assert(Evaluate(dead,100,eleven,delivered) == State::Invalid);
    delivered.deliveredAt=100;
    assert(Evaluate(dead,100,eleven,delivered) == State::Invalid);
    delivered.deliveredAt=102;
    assert(Evaluate(dead,100,eleven,delivered) == State::Recovered);
    assert(!MayAccept(State::Recovered,true,true));
    assert(RecoveryRecorded(State::Recovered));
    assert(!BlocksFailedHardcoreResurrection(State::Recovered));
    assert(BlocksFailedHardcoreResurrection(State::Invalid));
    assert(BlocksFailedHardcoreResurrection(State::PermanentDeath));
    assert(BlocksFailedHardcoreResurrection(State::EligibleGhost));
    assert(Evaluate(RuleLifecycle::Completed,100,eleven,delivered) == State::Invalid);
    invalid=pending; invalid.phase=static_cast<RecoveryPhase>(99);
    assert(Evaluate(dead,100,eleven,invalid) == State::Invalid);
    ReceiptColumns row{};
    assert(DecodeReceipt(402,row).valid && !DecodeReceipt(402,row).receipt);
    assert(!DecodeReceipt(0,row).valid);
    row.level=11;
    assert(!DecodeReceipt(402,row).valid); // partial LEFT JOIN
    row={402,11,100,101,1,{}};
    assert(DecodeReceipt(402,row).valid);
    assert(DecodeReceipt(402,row).receipt == pending);
    assert(!DecodeReceipt(403,row).valid);
    auto corrupt=row; corrupt.level=256;
    assert(!DecodeReceipt(402,corrupt).valid);
    corrupt=row; corrupt.level=10;
    assert(!DecodeReceipt(402,corrupt).valid);
    corrupt=row; corrupt.diedAt={};
    assert(!DecodeReceipt(402,corrupt).valid);
    corrupt=row; corrupt.acceptedAt=99;
    assert(!DecodeReceipt(402,corrupt).valid);
    corrupt=row; corrupt.phase=0;
    assert(!DecodeReceipt(402,corrupt).valid);
    corrupt=row; corrupt.deliveredAt=102;
    assert(!DecodeReceipt(402,corrupt).valid);
    row.phase=2;
    assert(!DecodeReceipt(402,row).valid);
    row.deliveredAt=102;
    assert(DecodeReceipt(402,row).valid && DecodeReceipt(402,row).receipt == delivered);
    assert(Evaluate(dead,100,DeathEvidence{12,100},DecodeReceipt(402,row).receipt) == State::Invalid);
    assert(Evaluate(RuleLifecycle::Absent,0,{},DecodeReceipt(402,row).receipt) == State::Invalid);
    std::cout << "PASS Hardcore recovery threshold, durable identity, pending and delivered policy, exact nullable SQL receipt decoding\n";
}
