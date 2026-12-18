#include "ArcAimTestDriver.h"

#if WITH_DEV_AUTOMATION_TESTS
// Sampled independently from Aimpro's fixed-step simulation on flat ground. Times count from tick 1.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArcBrakeAndReverse, "ArcAim.Movement.BrakeAndReverse",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FArcBrakeAndReverse::RunTest(const FString&)
{
    using namespace ArcAimTests;
    struct FPoint { int32 Time; double X, Speed, Error; };
    constexpr FPoint Released[] = {
        {1, 0.17944336, 22.96875, 0},
        {9, 6.49291992, 161.71875, 3},
        {16, 18.78548082, 268.05646175, 3},
        {48, 123.60078751, 514.32253506, 6},
        {100, 342.36066562, 540, 6},
        {108, 366.09519466, 267.13514275, 6},
        {111, 371.04551765, 184.29703824, 6},
        {112, 372.28542305, 158.70789034, 3},
        {113, 373.33283195, 134.06833972, 0.625},
        {114, 374.18981117, 109.69333972, 0.10546875},
        {115, 374.8563607, 85.31833972, 0},
        {119, 375.71343116, 0, 0}
    };
    constexpr FPoint Reversed[] = {
        {108, 365.00589872, 237.45799816, 6},
        {110, 367.9805343, 175.07602308, 6},
        {111, 369.11811485, 145.61031129, 1.28125},
        {112, 370.03230674, 117.01656129, 0.24902344},
        {113, 370.72310995, 88.42281129, 0.02322388},
        {114, 371.19052449, 59.82906129, 0},
        {115, 371.43455036, 31.23531129, 0},
        {116, 371.45518756, 2.64156129, 0},
        {117, 371.2757442, -22.96875, 0},
        {118, 370.96080279, -40.3125, 0}
    };
    const auto Compare = [this](TConstArrayView<FPoint> Samples, double After)
    {
        FDriver D;
        D.Input.Move.X = 1.;
        for (const FPoint& P : Samples)
        {
            if (D.Tick < 100 && P.Time > 100) D.Until(100);
            if (D.Tick >= 100) D.Input.Move.X = After;
            D.Until(P.Time);
            Near(*this,P.Time,TEXT("position"),D.Aim->Motion.Feet.X,P.X);
            Near(*this,P.Time,TEXT("forward speed"),D.Aim->Motion.Velocity.X,P.Speed);
            Near(*this,P.Time,TEXT("movement error"),D.Aim->MoveError,P.Error);
        }
    };
    Compare(Released,0.);
    Compare(Reversed,-1.);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArcPaceAndStance, "ArcAim.Movement.PaceAndStance",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FArcPaceAndStance::RunTest(const FString&)
{
    using namespace ArcAimTests;
    FDriver Walk, Crouch, Focus;
    Walk.Input.Move = {1.,1.};
    Walk.Input.bWalk = true;
    Crouch.Input.Move.X = Focus.Input.Move.X = 1.;
    Crouch.Input.bCrouch = Focus.Input.bFocusPressed = true;
    struct FPoint { int32 Time; double Position, Speed, Eye, Spread; };
    const auto Compare = [this](FDriver& D, std::initializer_list<FPoint> Points)
    {
        for (const FPoint& P : Points)
        {
            D.Until(P.Time);
            Near(*this,P.Time,TEXT("distance"),D.Aim->Motion.Feet.Size2D(),P.Position);
            Near(*this,P.Time,TEXT("speed"),D.Aim->Motion.Velocity.Size2D(),P.Speed);
            Near(*this,P.Time,TEXT("eye"),D.Aim->EyeLocation().Z,P.Eye);
            Near(*this,P.Time,TEXT("spread"),D.Aim->Spread,P.Spread);
        }
    };
    Compare(Walk,{
        {1, 0.09869385, 12.6328125, 175, 0.25},
        {16, 5.77587891, 79.78125, 175, 0.25},
        {35, 24.26330566, 164.8359375, 175, 3.25},
        {95, 153.13882524, 324, 175, 3.25}
    });
    Compare(Crouch,{
        {1, 0.08972168, 11.484375, 173.86363636, 0.25},
        {16, 4.02832031, 52.96875, 156.81818182, 0.25},
        {35, 15.99609375, 105.515625, 135.22727273, 0.25},
        {36, 16.84204102, 108.28125, 135, 1.0125},
        {95, 94.22890161, 189, 135, 1.0125}
    });
    Compare(Focus,{
        {1, 0.13637695, 17.45625, 175, 0.1575},
        {16, 14.27696542, 203.72291093, 175, 3.1575},
        {48, 93.9365985, 390.88512665, 175, 6.1575},
        {100, 260.19410587, 410.4, 175, 6.1575}
    });
    TestEqual(TEXT("A moving crouch is fully crouched"),Crouch.Aim->Stance,EArcStance::Crouch);
    Crouch.Input.bCrouch = false;
    Crouch.Step();
    TestEqual(TEXT("Releasing crouch immediately changes the spread class"),Crouch.Aim->Stance,EArcStance::Walk);
    Near(*this,Crouch.Tick,TEXT("rising eye"),Crouch.Aim->Motion.EyeHeight,136.13636364);
    Crouch.Until(131);
    Near(*this,Crouch.Tick,TEXT("standing eye"),Crouch.Aim->Motion.EyeHeight,175.);
    Walk.Aim->bDefaultToWalk = true;
    Walk.Until(195);
    Near(*this,Walk.Tick,TEXT("shift to run"),Walk.Aim->Motion.Velocity.Size2D(),540.);
    Walk.Input.bWalk = false;
    Walk.Until(295);
    Near(*this,Walk.Tick,TEXT("default walk"),Walk.Aim->Motion.Velocity.Size2D(),324.);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArcJumpAndLanding, "ArcAim.Movement.JumpAndLanding",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FArcJumpAndLanding::RunTest(const FString&)
{
    using namespace ArcAimTests;
    FDriver D;
    D.Input.bJumpPressed = true;
    struct FPoint { int32 Time; double Height, Vertical, Error, Limit; };
    constexpr FPoint Flight[] = {
        {1, 5.26245285, 665.70644719, 10, 1},
        {43, 114.99753515, 3.15500686, 10, 1},
        {86, 2.11977023, -675.17146776, 10, 1},
        {87, 0, 0, 9.15625, 1},
        {88, 0, 0, 7.44042969, 1},
        {89, 0, 0, 7.06509399, 0.9975809},
        {90, 0, 0, 7, 0.91114635},
        {94, 0, 0, 7, 0.5},
        {115, 0, 0, 7, 0.5},
        {116, 0, 0, 0, 0.5},
        {135, 0, 0, 0, 0.61639375},
        {150, 0, 0, 0, 0.96721909},
        {151, 0, 0, 0, 1}
    };
    for (const FPoint& P : Flight)
    {
        // A second edge near the apex must neither jump again nor preload a jump upon landing.
        if (D.Tick == 43) D.Input.bJumpPressed = true;
        D.Until(P.Time);
        const auto& M = D.Aim->Motion;
        Near(*this,P.Time,TEXT("feet"),M.Feet.Z,P.Height);
        Near(*this,P.Time,TEXT("vertical speed"),M.Velocity.Z,P.Vertical);
        Near(*this,P.Time,TEXT("motion error"),D.Aim->MoveError,P.Error);
        Near(*this,P.Time,TEXT("landing multiplier"),M.LandingScale,P.Limit);
        TestEqual(TEXT("ground contact"),M.bGrounded,P.Time>=87);
    }
    FDriver Low;
    Low.Input.bCrouch = true;
    Low.Until(40);
    Low.Input.bJumpPressed = true;
    Low.Step();
    Near(*this,41,TEXT("crouch launch"),Low.Aim->Motion.Velocity.Z,648.66941015);
    Low.Until(82);
    Near(*this,82,TEXT("crouch apex"),Low.Aim->Motion.Feet.Z,109.32098765);
    Low.Until(124);
    TestFalse(TEXT("last crouch flight tick"),Low.Aim->Motion.bGrounded);
    Low.Step();
    TestTrue(TEXT("crouch landing"),Low.Aim->Motion.bGrounded);
    Near(*this,125,TEXT("crouch landing spread"),Low.Aim->Spread,9.36875);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArcAirSteering, "ArcAim.Movement.AirSteering",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FArcAirSteering::RunTest(const FString&)
{
    using namespace ArcAimTests;
    FDriver Rest;
    Rest.Input.bJumpPressed = true;
    Rest.Input.Move.X = 1.;
    Rest.Step();
    Near(*this,1,TEXT("low-speed jump boost"),Rest.Aim->Motion.Velocity.X,75.);
    for (const FVector2D Input : {FVector2D(0.,1.),FVector2D(1.,1.),FVector2D(-1.,0.)})
    {
        FDriver D;
        D.Input.Move.X = 1.;
        D.Until(100);
        D.Input.bJumpPressed = true;
        D.Input.Move = Input;
        D.Step();
        const auto& M = D.Aim->Motion;
        if (Input.X < 0.)
        {
            Near(*this,101,TEXT("reduced counter-steer"),M.Velocity.X,519.328125);
            D.Until(150);
            Near(*this,150,TEXT("reverse air speed"),M.Velocity.X,-75.);
        }
        else
        {
            Near(*this,101,TEXT("forward momentum"),M.Velocity.X,540.);
            Near(*this,101,TEXT("lateral push"),M.Velocity.Y,41.34375);
            D.Step();
            Near(*this,102,TEXT("directional cap"),M.Velocity.Y,Input.X > 0. ? 41.34375 : 75.);
            if (Input.X == 0.)
            {
                D.Until(194);
                Near(*this,194,TEXT("landing forward speed"),M.Velocity.X,387.10292344);
                Near(*this,194,TEXT("landing side speed"),M.Velocity.Y,163.91591305);
                Near(*this,194,TEXT("air landing plus run"),D.Aim->MoveError,13.);
            }
        }
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArcIncomingTags, "ArcAim.Movement.IncomingTags",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FArcIncomingTags::RunTest(const FString&)
{
    using namespace ArcAimTests;
    struct FCase { EArcTag Type; double Initial, At120; int32 End; };
    constexpr FCase Tags[] = {
        {EArcTag::Heavy,516.12109375,202.43440899,197},
        {EArcTag::Distant,525.8828125,391.01891358,165},
        {EArcTag::ThroughCover,527.03125,421.75648291,146}
    };
    for (const auto& C : Tags)
    {
        FDriver D;
        D.Input.Move.X = 1.;
        D.Until(100);
        D.Aim->ApplyTag(C.Type);
        D.Step();
        Near(*this,101,TEXT("tagged brake"),D.Aim->Motion.Velocity.X,C.Initial);
        Near(*this,101,TEXT("tag overrides run"),D.Aim->MoveError,5.);
        D.Until(120);
        Near(*this,120,TEXT("tag curve"),D.Aim->Motion.Velocity.X,C.At120);
        D.Until(C.End-1);
        TestEqual(TEXT("last tagged tick"),D.Aim->Motion.Tag,C.Type);
        D.Step();
        TestEqual(TEXT("tag cleared"),D.Aim->Motion.Tag,EArcTag::None);
        Near(*this,C.End,TEXT("run restored"),D.Aim->MoveError,6.);
    }
    FDriver Hop;
    Hop.Input.Move.X = 1.;
    Hop.Until(100);
    Hop.Aim->ApplyTag(EArcTag::Heavy);
    Hop.Step();
    Hop.Aim->ApplyTag(EArcTag::Distant);
    TestEqual(TEXT("weaker tag ignored"),Hop.Aim->Motion.Tag,EArcTag::Heavy);
    Hop.Input.bJumpPressed = true;
    Hop.Step();
    const double Held = Hop.Aim->Motion.TagScale;
    Near(*this,102,TEXT("tag drag"),Hop.Aim->Motion.Velocity.X,512.69372711);
    Hop.Until(188);
    Near(*this,188,TEXT("tag time paused during flight"),Hop.Aim->Motion.TagScale,Held);
    Near(*this,188,TEXT("momentum at touchdown"),Hop.Aim->Motion.Velocity.X,289.07328789);
    Near(*this,188,TEXT("tag plus landing"),Hop.Aim->MoveError,12.);
    return true;
}
#endif
