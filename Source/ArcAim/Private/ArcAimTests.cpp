#include "ArcAimComponent.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArcTiming, "ArcAim.InputAndCadence",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FArcTiming::RunTest(const FString&)
{
    auto* Aim = NewObject<UArcAimComponent>();
    Aim->ResetAim();
    TArray<FArcAimPulse> Out;
    FArcAimFrame Frame;
    TestTrue(TEXT("103 horizontal"), FMath::IsNearlyEqual(Aim->HorizontalFOV(),103.f,.001f));
    TestTrue(TEXT("Mouse counts"), Aim->LookDelta({1000,-1000}).Equals({24.5,-24.5},.0001));
    Frame.bFocus = true;
    Aim->AdvanceAim(20.f/128, Frame, Out);
    TestTrue(TEXT("Zoom angle"), FMath::IsNearlyEqual(Aim->HorizontalFOV(),82.4f,.001f));
    TestTrue(TEXT("Focused counts"), Aim->LookDelta({1000,0}).Equals({19.6,0},.0001));
    TestTrue(TEXT("Focused spread"), FMath::IsNearlyEqual(Aim->Spread,.1575f,.0001f));
    TestTrue(TEXT("Focused speed"), FMath::IsNearlyEqual(Aim->MaxMoveSpeed(),410.4f,.001f));
    Frame.bTrigger = true;
    int32 Count = 0;
    for (int32 I=0; I<128; ++I) { Aim->AdvanceAim(1.f/128, Frame, Out); Count+=Out.Num(); }
    TestEqual(TEXT("Focused cadence"),Count,9);
    Frame.bFocus = false;
    TArray<FArcAimPulse> Reference;
    for (const int32 FPS : {30, 60, 128, 144, 240})
    {
        Aim->ResetAim(37);
        TArray<FArcAimPulse> Shots;
        for (int32 I=0; I<FPS; ++I) { Aim->AdvanceAim(1.f/FPS, Frame, Out); Shots.Append(Out); }
        TestEqual(TEXT("First second"),Shots.Num(),10);
        if (FPS==30) Reference = Shots;
        for (int32 I=0; I<FMath::Min(Shots.Num(),Reference.Num()); ++I)
            TestTrue(TEXT("Repeatable across frame rates"), Shots[I].Offset.Equals(Reference[I].Offset,.001));
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArcView, "ArcAim.CameraAndLook",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FArcView::RunTest(const FString&)
{
    auto* Aim = NewObject<UArcAimComponent>();
    TArray<FArcAimPulse> Out;
    FArcAimFrame Frame;
    FVector2D LastSway;
    for (int32 FPS : {30,60,128,144,240})
    {
        Aim->ResetAim();
        FRotator View = FRotator::ZeroRotator;
        for (int32 I=0;I<FPS;++I)
            View = Aim->ApplyLook(View,FVector2D(4200,-1400)/FPS,1.f/FPS,false);
        TestTrue(TEXT("Raw travel"),View.Equals(FRotator(-34.3,102.9,0.),.0001));
        if (FPS>30) TestTrue(TEXT("Same model response"),Aim->ModelSway().Equals(LastSway,.0001));
        LastSway=Aim->ModelSway();
        for (int32 I=0;I<FPS;++I)
            View = Aim->ApplyLook(View,FVector2D::ZeroVector,1.f/FPS,false);
        TestTrue(TEXT("No camera tail"),View.Equals(FRotator(-34.3,102.9,0.),.0001));
        TestTrue(TEXT("Weapon settles"),Aim->ModelSway().IsNearlyZero(.001));
    }
    const auto Edge = Aim->ApplyLook(FRotator(0,179,0),{100,9000},.01f,false);
    TestTrue(TEXT("Pitch limit and wrap"),Edge.Equals(FRotator(89.9,-178.55,0),.0001));
    TestTrue(TEXT("Reverse without a dead zone"),
        Aim->ApplyLook(Edge,{0,-10},.01f,false).Pitch < 89.7);
    Aim->ResetAim();
    Frame.bFocus=true;
    Aim->AdvanceAim(11.f/128,Frame,Out);
    TestTrue(TEXT("Model moves before camera"), Aim->ModelFOV()<62.f && FMath::IsNearlyEqual(Aim->HorizontalFOV(),103.f,.001f));
    TestTrue(TEXT("Zoom sensitivity takes effect immediately"),Aim->LookDelta({100,0}).Equals({1.96,0},.0001));
    Aim->AdvanceAim(4.f/128,Frame,Out);
    TestTrue(TEXT("15 ticks into zoom"),FMath::IsNearlyEqual(Aim->HorizontalFOV(),93.665625f,.001f));
    Aim->AdvanceAim(5.f/128,Frame,Out);
    TestTrue(TEXT("First tick at full zoom"),FMath::IsNearlyEqual(Aim->HorizontalFOV(),82.4f,.001f));
    Frame.bFocus=false;
    Aim->AdvanceAim(6.f/128,Frame,Out);
    TestTrue(TEXT("Zoom out"),FMath::IsNearlyEqual(Aim->HorizontalFOV(),92.05625f,.001f));
    Frame.bFocus=true;
    Aim->AdvanceAim(6.f/128,Frame,Out);
    TestTrue(TEXT("Interrupted aim is continuous"),FMath::IsNearlyEqual(Aim->HorizontalFOV(),92.05625f,.001f));
    Aim->ResetAim();
    TestTrue(TEXT("Narrow display crops sides"), Aim->HorizontalFOV(1.6f)<100.f && Aim->HorizontalFOV(1.6f)>96.f);
    Frame.bFocus=false;
    Frame.bTrigger=true;
    Aim->AdvanceAim(225.f/128,Frame,Out);
    TestEqual(TEXT("18 shots by tick 225"),Out.Num(),18);
    Frame.bTrigger=false;
    Aim->AdvanceAim(13.f/128,Frame,Out);
    const double Top=Aim->AimOffset().Y;
    Aim->AdvanceAim(.1875f,Frame,Out);
    TestTrue(TEXT("Halfway through recovery"),FMath::IsNearlyEqual(Aim->AimOffset().Y,Top*.5,.001));
    Aim->AdvanceAim(.1875f,Frame,Out);
    TestTrue(TEXT("Returns to input angle"),Aim->ViewOffset().IsNearlyZero(.001));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArcPresentation, "ArcAim.Presentation",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FArcPresentation::RunTest(const FString&)
{
    auto* Aim = NewObject<UArcAimComponent>();
    Aim->ResetAim();
    const FRotator Base(13.,-67.,0.);
    FArcAimFrame Frame;
    TArray<FArcAimPulse> Out;
    const auto Idle = Aim->BuildView(Base);
    TestTrue(TEXT("Hip model pose"), Idle.ModelPosition.Equals(Aim->Profile.HipPosition));
    TestTrue(TEXT("Centered reticle"), Idle.ReticleUV.Equals({.5,.5}));
    TestTrue(TEXT("Default model lens"), FMath::IsNearlyEqual(Idle.ModelFOV,70.f,.001f));
    Frame.GroundSpeed = Frame.StrafeSpeed = 540.f;
    Aim->AdvanceAim(.1f,Frame,Out);
    const auto Strafe = Aim->BuildView(Base);
    TestFalse(TEXT("Motion only on model"),Idle.ModelPosition.Equals(Strafe.ModelPosition));
    TestTrue(TEXT("No head bob or roll"),Strafe.Rotation.Equals(Base));
    Frame.GroundSpeed = Frame.StrafeSpeed = 0.f;
    Frame.bFocus = true;
    Aim->AdvanceAim(.15f,Frame,Out);
    const auto Focused = Aim->BuildView(Base);
    TestTrue(TEXT("Focus pose overrides sway"),Focused.ModelPosition.Equals(Aim->Profile.FocusPosition,.0001));
    TestTrue(TEXT("Separate sight lens"),FMath::IsNearlyEqual(Focused.ModelFOV,55.2f,.001f));
    Frame.bTrigger = true;
    for (int32 I=0;I<6;++I) Aim->AdvanceAim(1.f/Aim->Profile.FocusRate,Frame,Out);
    const auto Burst = Aim->BuildView(Base);
    TestTrue(TEXT("Sight moves up in focus"),Burst.ReticleUV.Y<.5);
    TestTrue(TEXT("No roll in a burst"),FMath::IsNearlyZero(Burst.Rotation.Roll));
    Frame.bTrigger=false;
    Aim->AdvanceAim(.4f,Frame,Out);
    const auto Rest = Aim->BuildView(Base);
    TestTrue(TEXT("Camera returns to base"),Rest.Rotation.Equals(Base));
    TestTrue(TEXT("Reticle returns to center"),Rest.ReticleUV.Equals({.5,.5},.0001));
    Aim->ResetAim();
    TestTrue(TEXT("No hidden game dependency"),Aim->BuildView(Base).ModelPosition.Equals(Idle.ModelPosition));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArcStrafe, "ArcAim.StrafeAndStop",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FArcStrafe::RunTest(const FString&)
{
    auto* Aim = NewObject<UArcAimComponent>();
    Aim->ResetAim();
    const FVector2D Right(0.,1.);
    FVector2D Speed = Aim->GroundVelocity({},Right,.125f,false,false,0.f);
    TestTrue(TEXT("Speed after 16 ticks"),Speed.Equals({0,268.056},.01));
    Speed = Aim->GroundVelocity(Speed,Right,.25f,false,false,0.f);
    TestTrue(TEXT("Speed after 48 ticks"),Speed.Equals({0,514.323},.01));
    Speed = Aim->GroundVelocity(Speed,{},8.f/128,false,false,0.f);
    TestTrue(TEXT("Braking"),Speed.Equals({0,248.161},.01));
    Speed = Aim->GroundVelocity(Speed,{},5.f/128,false,false,0.f);
    TestTrue(TEXT("Below accuracy threshold"),Speed.Size()<Aim->Profile.MoveSpeed*Aim->Profile.AccurateSpeedFraction);
    Speed = Aim->GroundVelocity(Speed,{},.08f,false,false,0.f);
    TestTrue(TEXT("Stops without drifting"),Speed.IsNearlyZero());
    for (int32 I=0;I<128;++I) Speed = Aim->GroundVelocity(Speed,{1.,1.},1.f/128,true,false,0.f);
    TestTrue(TEXT("Diagonal walking cap"),FMath::IsNearlyEqual(Speed.Size(),324.,.01));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArcTuning, "ArcAim.SpreadAndRecovery",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FArcTuning::RunTest(const FString&)
{
    UArcAimComponent* Aim = NewObject<UArcAimComponent>();
    Aim->ResetAim();
    FArcAimFrame Frame;
    TArray<FArcAimPulse> Out;
    Frame.bTrigger = true;
    const float Pitch[] = {.4f,.9f,2.24f,3.58f,4.92f,6.26f,7.6f};
    const float Errors[] = {.25f,.3f,.35f,.56667f,.78333f,1.f,1.f};
    Aim->AdvanceAim(93.f/128,Frame,Out);
    if (!TestEqual(TEXT("Eight shots through tick 93"),Out.Num(),8)) return false;
    for (int32 I=0; I<7; ++I)
    {
        TestTrue(TEXT("Web spread anchor"),FMath::IsNearlyEqual(Out[I].Spread,Errors[I],.0001f));
        TestTrue(TEXT("Web rise at next deadline"),FMath::IsNearlyEqual(float(Out[I+1].Recoil.Y),Pitch[I],.0001f));
    }
    Frame.bTrigger = false;
    Aim->AdvanceAim(14.f/128+.375f,Frame,Out);
    TestTrue(TEXT("Full recovery"), Aim->AimOffset().IsNearlyZero(.001) && Aim->Spread < .251f);
    Frame.GroundSpeed = 147.f;
    Aim->AdvanceAim(.01f,Frame,Out);
    TestEqual(TEXT("Still accurate"),Aim->MoveError,0.f);
    Frame.GroundSpeed = 149.f;
    Aim->AdvanceAim(.01f,Frame,Out);
    TestEqual(TEXT("Walk threshold"),Aim->MoveError,3.f);
    Frame.GroundSpeed = 540.f;
    Aim->AdvanceAim(.01f,Frame,Out);
    TestEqual(TEXT("Run threshold"),Aim->MoveError,6.f);
    Frame.GroundSpeed = 0.f;
    Frame.bAirborne = true;
    Aim->AdvanceAim(.1f,Frame,Out);
    TestEqual(TEXT("Air"),Aim->MoveError,10.f);
    Frame.bAirborne = false;
    Aim->AdvanceAim(.1f,Frame,Out);
    TestEqual(TEXT("Landing factor times air error"),Aim->MoveError,7.f);
    Frame.bCrouched = true;
    Aim->AdvanceAim(.15f,Frame,Out);
    TestTrue(TEXT("Crouch"), FMath::IsNearlyEqual(Aim->Spread,.2125f,.0001f));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArcReload, "ArcAim.MagazineAndOverride",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FArcReload::RunTest(const FString&)
{
    auto* Aim = NewObject<UArcAimComponent>();
    Aim->ResetAim();
    TArray<FArcAimPulse> Out;
    FArcAimFrame Frame;
    Aim->Profile.bAutoReload=false; // Manual reload override. Automatic empty reload has a separate test.
    for (int32 Mag=0; Mag<3; ++Mag)
    {
        Frame.bTrigger=true;
        int32 Count=0;
        for (int32 I=0; I<12; ++I) { Aim->AdvanceAim(.25f,Frame,Out); Count+=Out.Num(); }
        TestEqual(TEXT("Capacity"),Count,25);
        Frame.bTrigger=false;
        Frame.bReload=true;
        Aim->AdvanceAim(.1f,Frame,Out);
        Frame.bReload=false;
        Aim->AdvanceAim(2.39f,Frame,Out);
        TestEqual(TEXT("No early refill"),Aim->Ammo,0);
        Aim->AdvanceAim(.02f,Frame,Out);
        TestEqual(TEXT("Limited reserve"),Aim->Ammo, Mag==2 ? 0 : 25);
    }
    Aim->Profile.ReloadSeconds=.5f;
    Aim->Profile.ReloadDisplaySeconds=.375f;
    Aim->Profile.Reserve=2;
    Aim->ResetAim();
    Aim->Ammo=18;
    Frame.bReload=true;
    Aim->AdvanceAim(47.f/128,Frame,Out);
    int32 Magazine, Reserve;
    Aim->GetAmmoReadout(Magazine,Reserve);
    TestEqual(TEXT("custom cue not reached"),Magazine,18);
    Frame.bReload=false;
    Aim->AdvanceAim(1.f/128,Frame,Out);
    Aim->GetAmmoReadout(Magazine,Reserve);
    TestEqual(TEXT("partial refill on custom cue"),Magazine,20);
    TestEqual(TEXT("partial refill exhausts reserve"),Reserve,0);
    TestEqual(TEXT("display does not consume rounds"),Aim->Spare,2);
    Aim->AdvanceAim(16.f/128,Frame,Out);
    TestEqual(TEXT("commit on completion"),Aim->Ammo,20);
    Aim->Profile.bAutomatic=false;
    Aim->Profile.Capacity=4;
    Aim->ResetAim(1);
    Frame.bTrigger=true;
    Aim->AdvanceAim(.25f,Frame,Out);
    Aim->AdvanceAim(.25f,Frame,Out);
    TestEqual(TEXT("Custom tap-only profile"),Aim->Ammo,3);
    return true;
}
#endif
