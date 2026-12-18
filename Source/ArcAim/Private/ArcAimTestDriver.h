#pragma once

#include "ArcAimComponent.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

namespace ArcAimTests
{
    // Exercise the same input path as the pawn, one 128 Hz tick per sample.
    struct FDriver
    {
        UArcAimComponent* Aim;
        FRotator Base = FRotator::ZeroRotator;
        FArcPlayerInput Input;
        TArray<FArcAimPulse> Shots;
        int32 Tick = 0;

        explicit FDriver(UArcAimComponent* Component = nullptr)
            : Aim(Component ? Component : NewObject<UArcAimComponent>())
        {
            Aim->ResetAim(19);
        }

        void Step()
        {
            Base = Aim->AdvancePlayer(1.f/128.f,Base,Input,Shots);
            ++Tick;
            Input.MouseCounts = FVector2D::ZeroVector;
            Input.bJumpPressed = Input.bReloadPressed = Input.bFirePressed = Input.bFocusPressed = false;
        }

        void Until(int32 End)
        {
            while (Tick < End) Step();
        }
    };

    inline bool Near(FAutomationTestBase& Test, int32 Tick, const TCHAR* Quantity,
        double Actual, double Expected, double Tolerance = .0001)
    {
        if (FMath::IsNearlyEqual(Actual,Expected,Tolerance)) return true;
        Test.AddError(FString::Printf(TEXT("Tick %d %s expected %.9g, got %.9g"),Tick,Quantity,Expected,Actual));
        return false;
    }
}
#endif
