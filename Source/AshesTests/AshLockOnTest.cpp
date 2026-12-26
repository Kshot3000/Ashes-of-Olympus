#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "AshLockOnComponent.h"
#include "AshPlayerCharacter.h"
#include "AshTestHelpers.h"

namespace
{
UAshLockOnComponent* MakeLockOn()
{
	return NewObject<UAshLockOnComponent>();
}

FAshLockOnCandidate Candidate(FName Id, FVector Location, bool bBoss = false, bool bHasLineOfSight = true)
{
	FAshLockOnCandidate CandidateData;
	CandidateData.Id = Id;
	CandidateData.Location = Location;
	CandidateData.bIsBoss = bBoss;
	CandidateData.bHasLineOfSight = bHasLineOfSight;
	return CandidateData;
}

// Owner at the origin, facing +X, as SetOwnerState leaves it.
UAshLockOnComponent* MakeFacingLockOn()
{
	UAshLockOnComponent* LockOn = MakeLockOn();
	LockOn->SetOwnerState(FVector::ZeroVector, FVector(1.f, 0.f, 0.f));
	return LockOn;
}
} // namespace

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshLockOnAcquisitionTest,
	"System.Ashes.LockOn.Acquisition",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshLockOnAcquisitionTest::RunTest(const FString& Parameters)
{
	// The candidate closest to the facing wins, even when another
	// one is nearer but well off to the side.
	{
		UAshLockOnComponent* LockOn = MakeFacingLockOn();
		TArray<FAshLockOnCandidate> Candidates;
		Candidates.Add(Candidate(TEXT("Side"), FVector(1000.f, 1000.f, 0.f))); // nearer, ~45 degrees off
		Candidates.Add(Candidate(TEXT("Ahead"), FVector(2000.f, 100.f, 0.f))); // farther, ~3 degrees off
		TestTrue(TEXT("Lock-on acquired"), LockOn->TryLockOn(Candidates));
		TestTrue(TEXT("Locked"), LockOn->IsLocked());
		TestEqual(TEXT("Most centred candidate wins"), LockOn->GetLockedId(), FName(TEXT("Ahead")));
	}

	// An exact angle tie goes to the nearer candidate.
	{
		UAshLockOnComponent* LockOn = MakeFacingLockOn();
		TArray<FAshLockOnCandidate> Candidates;
		Candidates.Add(Candidate(TEXT("Far"), FVector(2000.f, 0.f, 0.f)));
		Candidates.Add(Candidate(TEXT("Near"), FVector(1000.f, 0.f, 0.f)));
		TestTrue(TEXT("Lock-on acquired on tie"), LockOn->TryLockOn(Candidates));
		TestEqual(TEXT("Nearer candidate wins the tie"), LockOn->GetLockedId(), FName(TEXT("Near")));
	}

	// Range is 25 m (document 02), inclusive at 2500 cm.
	{
		UAshLockOnComponent* LockOn = MakeFacingLockOn();
		TArray<FAshLockOnCandidate> Candidates;
		Candidates.Add(Candidate(TEXT("Edge"), FVector(2500.f, 0.f, 0.f)));
		TestTrue(TEXT("2500 cm is in range"), LockOn->TryLockOn(Candidates));
	}
	{
		UAshLockOnComponent* LockOn = MakeFacingLockOn();
		TArray<FAshLockOnCandidate> Candidates;
		Candidates.Add(Candidate(TEXT("Beyond"), FVector(2501.f, 0.f, 0.f)));
		TestFalse(TEXT("2501 cm is out of range"), LockOn->TryLockOn(Candidates));
		TestFalse(TEXT("Out of range leaves it unlocked"), LockOn->IsLocked());
	}

	// Behind the owner (more than 90 degrees off) is not a target.
	{
		UAshLockOnComponent* LockOn = MakeFacingLockOn();
		TArray<FAshLockOnCandidate> Candidates;
		Candidates.Add(Candidate(TEXT("Behind"), FVector(-1000.f, 0.f, 0.f)));
		TestFalse(TEXT("Candidate behind is refused"), LockOn->TryLockOn(Candidates));
	}

	// No line of sight is not a target, and an empty list is not
	// either; a refused attempt changes nothing.
	{
		UAshLockOnComponent* LockOn = MakeFacingLockOn();
		TArray<FAshLockOnCandidate> Candidates;
		Candidates.Add(Candidate(TEXT("Hidden"), FVector(1000.f, 0.f, 0.f), false, false));
		TestFalse(TEXT("Hidden candidate is refused"), LockOn->TryLockOn(Candidates));
		TestFalse(TEXT("Empty list is refused"), LockOn->TryLockOn(TArray<FAshLockOnCandidate>()));
		TestFalse(TEXT("Still unlocked after refusals"), LockOn->IsLocked());
	}

	// A second acquire while locked is refused and keeps the lock.
	{
		UAshLockOnComponent* LockOn = MakeFacingLockOn();
		TArray<FAshLockOnCandidate> First;
		First.Add(Candidate(TEXT("First"), FVector(1000.f, 0.f, 0.f)));
		TestTrue(TEXT("First lock acquired"), LockOn->TryLockOn(First));
		TArray<FAshLockOnCandidate> Second;
		Second.Add(Candidate(TEXT("Second"), FVector(500.f, 0.f, 0.f)));
		TestFalse(TEXT("Acquire while locked is refused"), LockOn->TryLockOn(Second));
		TestEqual(TEXT("Original lock kept"), LockOn->GetLockedId(), FName(TEXT("First")));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshLockOnSwitchTest,
	"System.Ashes.LockOn.Switch",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshLockOnSwitchTest::RunTest(const FString& Parameters)
{
	UAshLockOnComponent* LockOn = MakeFacingLockOn();
	TArray<FAshLockOnCandidate> Candidates;
	Candidates.Add(Candidate(TEXT("Ahead"), FVector(1000.f, 0.f, 0.f)));
	Candidates.Add(Candidate(TEXT("Side"), FVector(1000.f, 1000.f, 0.f)));
	Candidates.Add(Candidate(TEXT("Hidden"), FVector(500.f, 0.f, 0.f), false, false));

	// Switching while unlocked does nothing.
	TestFalse(TEXT("Switch while unlocked is refused"), LockOn->TrySwitchTarget(Candidates));
	TestFalse(TEXT("Still unlocked"), LockOn->IsLocked());

	TestTrue(TEXT("Lock acquired"), LockOn->TryLockOn(Candidates));
	TestEqual(TEXT("First lock is most centred"), LockOn->GetLockedId(), FName(TEXT("Ahead")));

	// The next switch moves to the next eligible candidate; the
	// hidden one is never chosen.
	TestTrue(TEXT("Switch moves to the next candidate"), LockOn->TrySwitchTarget(Candidates));
	TestEqual(TEXT("Switched target"), LockOn->GetLockedId(), FName(TEXT("Side")));

	// With only the current target eligible, switching is refused
	// and the lock stays put.
	TArray<FAshLockOnCandidate> OnlyCurrent;
	OnlyCurrent.Add(Candidate(TEXT("Side"), FVector(1000.f, 1000.f, 0.f)));
	TestFalse(TEXT("No other candidate, no switch"), LockOn->TrySwitchTarget(OnlyCurrent));
	TestEqual(TEXT("Lock kept when no switch possible"), LockOn->GetLockedId(), FName(TEXT("Side")));

	// Release clears the lock and the locked id.
	LockOn->ReleaseLock();
	TestFalse(TEXT("Released"), LockOn->IsLocked());
	TestTrue(TEXT("Locked id is empty after release"), LockOn->GetLockedId().IsNone());
	TestTrue(TEXT("No locked candidate after release"), LockOn->GetLockedCandidate() == nullptr);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshLockOnLossOfSightTest,
	"System.Ashes.LockOn.LossOfSight",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshLockOnLossOfSightTest::RunTest(const FString& Parameters)
{
	UAshLockOnComponent* LockOn = MakeFacingLockOn();
	TArray<FAshLockOnCandidate> Candidates;
	Candidates.Add(Candidate(TEXT("Target"), FVector(1000.f, 0.f, 0.f)));
	TestTrue(TEXT("Lock acquired"), LockOn->TryLockOn(Candidates));

	// Drops after 1.5 seconds without sight (document 02):
	// still locked at 1.49, dropped at 1.50.
	LockOn->Advance(1.49f, false);
	TestTrue(TEXT("Still locked at 1.49 s without sight"), LockOn->IsLocked());
	LockOn->Advance(0.01f, false);
	TestFalse(TEXT("Dropped at 1.50 s without sight"), LockOn->IsLocked());

	// Restoring sight resets the clock.
	TestTrue(TEXT("Re-lock acquired"), LockOn->TryLockOn(Candidates));
	LockOn->Advance(1.0f, false);
	LockOn->Advance(0.5f, true);
	LockOn->Advance(1.49f, false);
	TestTrue(TEXT("Sight reset the loss-of-sight clock"), LockOn->IsLocked());
	LockOn->Advance(0.01f, false);
	TestFalse(TEXT("Dropped after a fresh 1.50 s"), LockOn->IsLocked());

	// Advance is a no-op when unlocked or given non-positive time.
	LockOn->Advance(10.f, false);
	TestFalse(TEXT("Advance while unlocked changes nothing"), LockOn->IsLocked());
	TestTrue(TEXT("Re-lock for negative-time check"), LockOn->TryLockOn(Candidates));
	LockOn->Advance(-5.f, false);
	TestTrue(TEXT("Negative time does not drop the lock"), LockOn->IsLocked());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshLockOnFocusTest,
	"System.Ashes.LockOn.Focus",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshLockOnFocusTest::RunTest(const FString& Parameters)
{
	UAshLockOnComponent* LockOn = MakeFacingLockOn();

	// Unlocked: the focus is the owner itself.
	TestTrue(TEXT("Unlocked focus is the owner"),
		LockOn->GetFocusLocation().Equals(FVector::ZeroVector, 1e-4f));

	// A normal target is framed at its own location.
	TArray<FAshLockOnCandidate> Normal;
	Normal.Add(Candidate(TEXT("Enemy"), FVector(1000.f, 500.f, 0.f)));
	TestTrue(TEXT("Enemy lock acquired"), LockOn->TryLockOn(Normal));
	TestTrue(TEXT("Normal target framed at its location"),
		LockOn->GetFocusLocation().Equals(FVector(1000.f, 500.f, 0.f), 1e-4f));

	// A large boss is framed by the chest (document 02): the
	// default chest height is 150 cm above its feet.
	LockOn->ReleaseLock();
	TArray<FAshLockOnCandidate> Boss;
	Boss.Add(Candidate(TEXT("Boss"), FVector(1000.f, 0.f, 0.f), true));
	TestTrue(TEXT("Boss lock acquired"), LockOn->TryLockOn(Boss));
	TestTrue(TEXT("Boss framed by the chest"),
		LockOn->GetFocusLocation().Equals(FVector(1000.f, 0.f, 150.f), 1e-4f));

	// A custom chest height flows through.
	LockOn->ReleaseLock();
	LockOn->ChestHeightCm = 200.f;
	TestTrue(TEXT("Boss re-lock acquired"), LockOn->TryLockOn(Boss));
	TestTrue(TEXT("Custom chest height used"),
		LockOn->GetFocusLocation().Equals(FVector(1000.f, 0.f, 200.f), 1e-4f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshLockOnEventTest,
	"System.Ashes.LockOn.Event",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshLockOnEventTest::RunTest(const FString& Parameters)
{
	UAshLockOnComponent* LockOn = MakeFacingLockOn();
	ULockOnRecorder* Recorder = NewObject<ULockOnRecorder>();
	LockOn->OnLockChanged.AddDynamic(Recorder, &ULockOnRecorder::HandleLockChanged);

	TArray<FAshLockOnCandidate> Candidates;
	Candidates.Add(Candidate(TEXT("Ahead"), FVector(1000.f, 0.f, 0.f)));
	Candidates.Add(Candidate(TEXT("Side"), FVector(1000.f, 1000.f, 0.f)));

	TestTrue(TEXT("Lock acquired"), LockOn->TryLockOn(Candidates));
	TestEqual(TEXT("Lock event fired once"), Recorder->EventCount, 1);
	TestTrue(TEXT("Lock event carries locked=true"), Recorder->LastLocked);
	TestEqual(TEXT("Lock event carries the id"), Recorder->LastLockedId, FName(TEXT("Ahead")));

	TestTrue(TEXT("Switch fired"), LockOn->TrySwitchTarget(Candidates));
	TestEqual(TEXT("Switch event fired"), Recorder->EventCount, 2);
	TestEqual(TEXT("Switch event carries the new id"), Recorder->LastLockedId, FName(TEXT("Side")));

	LockOn->Advance(1.5f, false);
	TestEqual(TEXT("Drop event fired"), Recorder->EventCount, 3);
	TestFalse(TEXT("Drop event carries locked=false"), Recorder->LastLocked);
	TestTrue(TEXT("Drop event carries no id"), Recorder->LastLockedId.IsNone());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FAshLockOnPlayerWiringTest,
	"System.Ashes.Player.LockOnWiring",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter);

bool FAshLockOnPlayerWiringTest::RunTest(const FString& Parameters)
{
	AAshPlayerCharacter* Player = NewObject<AAshPlayerCharacter>();
	TestNotNull(TEXT("Player has a lock-on component"), Player->GetAshLockOnComponent());
	TestFalse(TEXT("Lock-on starts unlocked"), Player->GetAshLockOnComponent()->IsLocked());
	return true;
}
