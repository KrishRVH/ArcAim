#include "ArcAimTestDriver.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArcFramePartition, "ArcAim.Input.FramePartition",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FArcFramePartition::RunTest(const FString&)
{
    using namespace ArcAimTests;
    TArray<FArcAimPulse> Reference;
    for (const int32 FPS : {30,60,128,144,240})
    {
        FDriver D;
        D.Input.Move = {1.,1.};
        D.Input.bJumpPressed = D.Input.bFireHeld = true;
        TArray<FArcAimPulse> Fired;
        for (int32 I=0; I<FPS; ++I)
        {
            D.Base = D.Aim->AdvancePlayer(1.f/FPS,D.Base,D.Input,D.Shots);
            D.Input.bJumpPressed = false;
            Fired.Append(D.Shots);
        }
        if (!TestEqual(TEXT("first second of sustained jump fire"),Fired.Num(),10)) return false;
        Near(*this,128,TEXT("jump diagonal travel X"),D.Aim->Motion.Feet.X,84.91643834);
        Near(*this,128,TEXT("jump diagonal travel Y"),D.Aim->Motion.Feet.Y,84.91643834);
        Near(*this,128,TEXT("jump diagonal speed"),D.Aim->Motion.Velocity.X,192.7027118);
        Near(*this,128,TEXT("moving burst spread"),D.Aim->Spread,4.);
        if (Reference.IsEmpty()) Reference = Fired;
        for (int32 I=0; I<Fired.Num(); ++I)
        {
            TestEqual(TEXT("same firing tick"),Fired[I].Tick,Reference[I].Tick);
            TestTrue(TEXT("shot origin sampled inside frame"),Fired[I].Origin.Equals(Reference[I].Origin,.00001));
            TestTrue(TEXT("same moving cone"),Fired[I].Direction.Equals(Reference[I].Direction,.000001));
        }
    }
    FDriver Hitch, Eight;
    Hitch.Input.Move.X = Eight.Input.Move.X = 1.;
    Hitch.Aim->AdvancePlayer(.5f,Hitch.Base,Hitch.Input,Hitch.Shots);
    Eight.Until(8);
    TestTrue(TEXT("render stall catch-up limited to eight steps"),Hitch.Aim->Motion.Feet.Equals(Eight.Aim->Motion.Feet));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArcClickAndPreview, "ArcAim.Input.ClickAndPreview",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FArcClickAndPreview::RunTest(const FString&)
{
    using namespace ArcAimTests;
    FDriver D;
    D.Input.MouseCounts = {100.,-50.};
    D.Input.bFirePressed = D.Input.bJumpPressed = true;
    D.Base = D.Aim->AdvancePlayer(1.f/512,D.Base,D.Input,D.Shots);
    TestTrue(TEXT("no simulation before first tick"),D.Shots.IsEmpty() && D.Aim->Motion.bGrounded);
    TestTrue(TEXT("render preview includes pending look"),D.Aim->CameraRotation(D.Base).Equals({-1.225,2.45,0.},.00001));
    D.Input = {};
    D.Input.MouseCounts = {900.,-450.};
    D.Base = D.Aim->AdvancePlayer(3.f/512,D.Base,D.Input,D.Shots);
    if (!TestEqual(TEXT("quick click fires once"),D.Shots.Num(),1)) return false;
    const auto& Shot = D.Shots[0];
    TestTrue(TEXT("shot uses click angle"),Shot.Direction.Equals(Shot.DirectionFor({-1.225,2.45,0.}),.000001));
    TestTrue(TEXT("captured jump and shot together"),!D.Aim->Motion.bGrounded && Shot.Origin.Z > 180.);
    TestTrue(TEXT("view already includes follow-up flick"),D.Aim->CameraRotation(D.Base).Equals({-12.25,24.5,0.},.00001));
    D.Input = {};
    D.Step();
    TestTrue(TEXT("flick applied exactly once"),D.Base.Equals({-12.25,24.5,0.},.00001));
    D.Until(50);
    TestEqual(TEXT("no held trigger after release"),D.Aim->Ammo,24);
    D.Input.MouseCounts = {.4,0.};
    D.Step();
    Near(*this,D.Tick,TEXT("fractional count retained"),D.Base.Yaw,24.5);
    Near(*this,D.Tick,TEXT("fractional preview"),D.Aim->CameraRotation(D.Base).Yaw,24.5098);
    D.Input.MouseCounts = {.6,0.};
    D.Step();
    Near(*this,D.Tick,TEXT("whole count drained"),D.Base.Yaw,24.5245);
    D.Aim->bInvertY = true;
    D.Input.MouseCounts = {0.,10000.};
    D.Step();
    Near(*this,D.Tick,TEXT("inverted clamp"),D.Base.Pitch,-89.9);
    D.Input.MouseCounts = {0.,-1.};
    D.Step();
    Near(*this,D.Tick,TEXT("back from clamp"),D.Base.Pitch,-89.8755);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArcModelSprings, "ArcAim.Input.ModelSprings",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FArcModelSprings::RunTest(const FString&)
{
    using namespace ArcAimTests;
    FDriver D;
    D.Step();
    D.Input.MouseCounts = {1000.,-500.};
    struct FSpring { int32 Age; double Fast, Slow; };
    constexpr FSpring Impulse[] = {
        {1, 18.069453435, 18.257996065},
        {4, 14.741306442, 16.785452772},
        {8, 8.692960970, 13.311337345},
        {16, 1.072015571, 5.815457315},
        {32, -0.280724906, -0.784535718},
        {64, 0.001610132, -0.003638200},
        {96, 0.000000000, 0.005596673},
        {128, 0.000000000, -0.000796599},
        {172, 0.000000000, 0.000000000}
    };
    for (const FSpring& S : Impulse)
    {
        D.Until(1+S.Age);
        const auto View = D.Aim->BuildView(D.Base);
        Near(*this,D.Tick,TEXT("600 spring"),View.PrimaryLag.X,S.Fast,.00001);
        Near(*this,D.Tick,TEXT("220 spring"),View.SecondaryLag.X,S.Slow,.00001);
        Near(*this,D.Tick,TEXT("vertical component"),View.PrimaryLag.Y,-.5*S.Fast,.00001);
        TestTrue(TEXT("no spring in camera"),View.Rotation.Equals({-12.25,24.5,0.},.00001));
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArcFocusAndReload, "ArcAim.Input.FocusAndReload",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FArcFocusAndReload::RunTest(const FString&)
{
    using namespace ArcAimTests;
    FDriver D;
    D.Input.bFocusPressed = true;
    D.Input.MouseCounts = {100.,100.};
    D.Step();
    Near(*this,1,TEXT("immediate ADS multiplier"),D.Base.Yaw,1.96);
    D.Until(11);
    Near(*this,11,TEXT("world hold"),D.Aim->HorizontalFOV(),103.);
    Near(*this,11,TEXT("separate model transition"),D.Aim->ModelFOV(),61.52083333);
    D.Until(20);
    TestTrue(TEXT("toggle survives button release"),D.Aim->IsFocused());
    D.Input.bFocusPressed = true;
    D.Step();
    TestFalse(TEXT("toggle again"),D.Aim->IsFocused());
    D.Aim->FocusMode = EArcFocusMode::Hold;
    D.Input.bFocusHeld = true;
    D.Until(44);
    TestTrue(TEXT("held"),D.Aim->IsFocused());
    D.Input.bFocusHeld = false;
    D.Until(57);
    Near(*this,57,TEXT("release returns to hip"),D.Aim->HorizontalFOV(),103.);

    // Reload after one ADS shot. A toggle queues only in the last 32 ticks of the lock.
    for (const int32 Press : {288,289})
    {
        FDriver R;
        R.Input.bFocusPressed = R.Input.bFirePressed = true;
        R.Step();
        R.Input.bReloadPressed = true;
        R.Step();
        TestFalse(TEXT("no focus while reloading"),R.Aim->IsFocused());
        R.Until(Press);
        R.Input.bFocusPressed = true;
        R.Step();
        R.Until(320);
        TestEqual(TEXT("no early refill"),R.Aim->Ammo,24);
        int32 Magazine, Reserve;
        R.Aim->GetAmmoReadout(Magazine,Reserve);
        TestEqual(TEXT("partial reload shown"),Magazine,25);
        TestEqual(TEXT("only missing round reserved"),Reserve,49);
        R.Step();
        TestFalse(TEXT("focus locked through completion step"),R.Aim->IsFocused());
        TestEqual(TEXT("refills missing round only"),R.Aim->Spare,49);
        R.Step();
        TestEqual(TEXT("buffer boundary"),R.Aim->IsFocused(),Press==289);
    }
    FDriver Auto;
    Auto.Input.bFireHeld = true;
    Auto.Until(509);
    for (int32 I=510; I<637; ++I)
    {
        Auto.Step();
        TestEqual(TEXT("no shots during recovery"),Auto.Shots.Num(),0);
    }
    Auto.Until(637);
    TestEqual(TEXT("automatic reload completed while held"),Auto.Aim->Ammo,25);
    Auto.Until(644);
    TestEqual(TEXT("next cadence deadline retained across reload"),Auto.Aim->Ammo,25);
    Auto.Step();
    TestEqual(TEXT("fire resumes on tick 645"),Auto.Shots.Num(),1);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArcSpreadBoundaries, "ArcAim.Input.SpreadBoundaries",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FArcSpreadBoundaries::RunTest(const FString&)
{
    using namespace ArcAimTests;
    const auto Check = [this](float Speed, bool Low, double Expected)
    {
        FDriver D;
        FArcAimFrame Sample;
        Sample.GroundSpeed = Speed;
        Sample.bCrouched = Low;
        D.Aim->AdvanceAim(1.f/128,Sample,D.Shots);
        Near(*this,1,TEXT("speed-dependent spread"),D.Aim->MoveError,Expected,.00001);
    };
    Check(148.49f,false,0.);
    Check(148.50f,false,3.);
    Check(324.50f,false,3.);
    Check(324.55f,false,5.);
    Check(325.f,false,5.);
    Check(325.01f,false,6.);
    Check(37.8f,true,.00011722);
    Check(54.81f,true,0.);
    Check(55.755f,true,.4);
    Check(56.7f,true,.8);
    return true;
}
#endif
