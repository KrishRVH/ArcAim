#include "ArcAimTestDriver.h"

#if WITH_DEV_AUTOMATION_TESTS
// Golden samples from the Aimpro 128 Hz gun simulation. Seed 19, unchanged input aim.
// Values are captured before each impulse, including the cone projected into Unreal's axes.
namespace ArcAimTests
{
    struct FState
    {
        int32 Time;
        double Level, Spread, Pitch, Yaw, CameraPitch, CameraYaw;

        void Compare(FAutomationTestBase& Test, const FDriver& D) const
        {
            const FVector2D Aim = D.Aim->AimOffset();
            const FVector2D View = D.Aim->ViewOffset();
            Near(Test,Time,TEXT("stability"),D.Aim->Stability(),Level);
            Near(Test,Time,TEXT("spread"),D.Aim->Spread,Spread);
            Near(Test,Time,TEXT("pitch"),Aim.Y,Pitch);
            Near(Test,Time,TEXT("yaw"),Aim.X,Yaw);
            Near(Test,Time,TEXT("view pitch"),View.Y,CameraPitch);
            Near(Test,Time,TEXT("view yaw"),View.X,CameraYaw);
        }
    };
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArcFullMagazines, "ArcAim.Vandal.FullMagazines",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FArcFullMagazines::RunTest(const FString&)
{
    using namespace ArcAimTests;
    struct FRound { int32 Time; double Spread, Pitch, Yaw; FVector Ray; };
    const FRound Hip[] = {
        {1, 0.25, 0, 0, {0.999997102, -0.001118294, -0.002131865}},
        {15, 0.3, 0.4, 0.017858, {0.999971058, 0.002544594, 0.007169954}},
        {28, 0.35, 0.9, 0.062708, {0.99986128, -0.002625542, 0.016447695}},
        {41, 0.56666667, 2.24, 0.15, {0.999352209, 0.006973209, 0.035306325}},
        {54, 0.78333333, 3.58, 0.28529794, {0.998369509, -0.002276551, 0.057036319}},
        {67, 1, 4.92, 0.45781346, {0.996664788, 0.016577722, 0.079902942}},
        {80, 1, 6.26, 0.65846808, {0.992939586, 0.016416336, 0.117479707}},
        {93, 1, 7.6, 0.87818334, {0.991277388, 0.018749389, 0.130451523}},
        {107, 1, 7.66398875, 1.10788078, {0.991476881, 0.018131895, 0.12901484}},
        {120, 1, 7.50843724, 1.33848194, {0.993259608, 0.021032813, 0.113986722}},
        {133, 1, 7.96844124, 1.56090834, {0.990176825, 0.022736458, 0.13795981}},
        {146, 1, 8.01969429, 1.76608152, {0.988134533, 0.044109711, 0.147120622}},
        {159, 1, 7.68441548, 0.73950232, {0.990826391, 0.020037891, 0.133647093}},
        {172, 1, 7.55291529, -0.25526569, {0.990362465, 0.010812755, 0.138077051}},
        {185, 1, 7.91199256, -1.02259748, {0.990182456, -0.026310081, 0.137282494}},
        {198, 1, 8.16604296, -1.5347358, {0.990472402, -0.024287102, 0.135552784}},
        {212, 1, 8.02689847, -1.92922602, {0.989427203, -0.032024945, 0.141450392}},
        {225, 1, 7.81237133, -2.07887936, {0.989533931, -0.046620421, 0.136561837}},
        {238, 1, 7.83032013, -2.03141514, {0.989825055, -0.040800836, 0.136314534}},
        {251, 1, 8.1756987, -1.94439283, {0.987458416, -0.037827892, 0.15328055}},
        {264, 1, 8.35935893, -0.75116593, {0.986882752, -0.011086313, 0.161057531}},
        {277, 1, 8.13368366, 0.25958823, {0.989873226, 0.012027199, 0.141443777}},
        {290, 1, 7.92548565, 1.09004185, {0.990443637, 0.014818336, 0.137119727}},
        {303, 1, 7.93136, 1.59028588, {0.991803475, 0.018182032, 0.126472453}},
        {317, 1, 7.93136, 1.84420186, {0.991158127, 0.036433396, 0.127585948}}
    };
    const FRound ADS[] = {
        {1, 0.1575, 0, 0, {0.99999885, -0.000704525, -0.001343075}},
        {16, 0.215, 0.28, 0.0125006, {0.999985736, 0.001818435, 0.005022141}},
        {31, 0.2725, 0.63, 0.0438956, {0.999930775, -0.002130102, 0.011571866}},
        {45, 0.52166667, 1.568, 0.105, {0.99969768, 0.005842955, 0.023883213}},
        {60, 0.77083333, 2.506, 0.19970856, {0.999255788, -0.00364917, 0.038399929}},
        {74, 1.02, 3.444, 0.32046942, {0.998432974, 0.014370517, 0.054084046}},
        {89, 1.02, 4.382, 0.46092765, {0.996291008, 0.013119494, 0.08504179}},
        {104, 1.02, 5.32, 0.61472834, {0.995760025, 0.01430953, 0.090869188}},
        {118, 1.02, 5.36479212, 0.77551655, {0.995950528, 0.012418737, 0.089041116}},
        {133, 1.02, 5.25590607, 0.93693736, {0.997120313, 0.014088957, 0.07451565}},
        {147, 1.02, 5.57790887, 1.09263584, {0.995223688, 0.014651622, 0.096514981}},
        {162, 1.02, 5.61378601, 1.23625706, {0.993777176, 0.035357123, 0.105625743}},
        {177, 1.02, 5.37909084, 0.40168643, {0.995499102, 0.014372682, 0.093674773}},
        {191, 1.02, 5.2870407, -0.32212745, {0.995042917, 0.009935263, 0.098948891}},
        {206, 1.02, 5.53839479, -0.88202698, {0.995075767, -0.024127763, 0.096135676}},
        {220, 1.02, 5.71623007, -1.19472259, {0.995499639, -0.018466101, 0.09294876}},
        {235, 1.02, 5.61882893, -1.39918471, {0.994745596, -0.022968195, 0.099768034}},
        {249, 1.02, 5.46865993, -1.45521555, {0.994728202, -0.036181302, 0.095951644}},
        {264, 1.02, 5.48122409, -1.4219906, {0.994952701, -0.030502193, 0.095596756}},
        {279, 1.02, 5.72298909, -1.36107498, {0.993417831, -0.027992693, 0.111073953}},
        {293, 1.02, 5.85155125, -0.46645011, {0.992990219, -0.006194473, 0.118034119}},
        {308, 1.02, 5.69357856, 0.32758219, {0.994980622, 0.013382024, 0.099168964}},
        {322, 1.02, 5.54783995, 0.9067736, {0.995323548, 0.011646232, 0.095892645}},
        {337, 1.02, 5.551952, 1.23796583, {0.996313011, 0.0119914, 0.084950518}},
        {352, 1.02, 5.551952, 1.33752034, {0.995897712, 0.027861425, 0.086089995}}
    };
    const auto Compare = [this](bool bFocused,TConstArrayView<FRound> Expected)
    {
        FDriver D;
        D.Input.bFocusPressed = bFocused;
        D.Input.bFireHeld = true;
        int32 Index = 0;
        while (D.Tick < Expected.Last().Time)
        {
            D.Step();
            if (D.Shots.IsEmpty()) continue;
            if (!TestEqual(TEXT("one pulse per deadline"),D.Shots.Num(),1) || Index >= Expected.Num()) break;
            const auto& Shot = D.Shots[0];
            const auto& R = Expected[Index++];
            TestEqual(TEXT("deadline tick"),Shot.Tick,int64(R.Time));
            TestEqual(TEXT("round index"),Shot.Sequence,Index);
            TestEqual(TEXT("zoom on the firing tick"),Shot.bFocused,bFocused);
            Near(*this,D.Tick,TEXT("loaded spread"),Shot.Spread,R.Spread);
            Near(*this,D.Tick,TEXT("rise"),Shot.Recoil.Y,R.Pitch);
            Near(*this,D.Tick,TEXT("sweep"),Shot.Recoil.X,R.Yaw);
            Near(*this,D.Tick,TEXT("ray difference"),FVector::Distance(Shot.Direction,R.Ray),0.,.000001);
        }
        TestEqual(TEXT("complete magazine"),Index,25);
        TestEqual(TEXT("empty"),D.Aim->Ammo,0);
        TestEqual(TEXT("reserve unchanged at start of reload"),D.Aim->Spare,50);
        TestEqual(TEXT("automatic reload starts on final pulse"),D.Aim->ReloadLeft,2.5f);
        TestFalse(TEXT("reload releases focus"),D.Aim->IsFocused());
        D.Input.bFireHeld = false;
        const int32 StartReload = D.Tick;
        int32 Magazine, Reserve;
        D.Until(StartReload+191);
        D.Aim->GetAmmoReadout(Magazine,Reserve);
        TestEqual(TEXT("empty before HUD cue"),Magazine,0);
        TestEqual(TEXT("reserve before HUD cue"),Reserve,50);
        D.Step();
        D.Aim->GetAmmoReadout(Magazine,Reserve);
        TestEqual(TEXT("magazine shown at 1.5s"),Magazine,25);
        TestEqual(TEXT("reserve on same tick"),Reserve,25);
        D.Until(StartReload+319);
        TestEqual(TEXT("still reloading"),D.Aim->Ammo,0);
        TestEqual(TEXT("reserve spent only at completion"),D.Aim->Spare,50);
        D.Step();
        TestEqual(TEXT("reload completes after 320 ticks"),D.Aim->ReloadLeft,0.f);
        TestEqual(TEXT("magazine unchanged on release"),D.Aim->Ammo,25);
        TestEqual(TEXT("reserve spent once"),D.Aim->Spare,25);
    };
    Compare(false,Hip);
    Compare(true,ADS);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArcViewAndRecovery, "ArcAim.Vandal.ViewAndRecovery",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FArcViewAndRecovery::RunTest(const FString&)
{
    using namespace ArcAimTests;
    FDriver D;
    const FState Samples[] = {
        {1, 0, 0.25, 0, 0, 0, 0},
        {2, 0.07142857, 0.25357143, 0.02857143, 0.00127557, 0.74529395, 0.00324865},
        {3, 0.14285714, 0.25714286, 0.05714286, 0.00255114, 0.73522427, 0.00379945},
        {8, 0.5, 0.275, 0.2, 0.008929, 0.6269261, 0.00634647},
        {15, 1, 0.3, 0.4, 0.017858, 0.2, 0.008929},
        {16, 1.07692308, 0.30384615, 0.43846154, 0.021308, 0.94845914, 0.01979969},
        {19, 1.30769231, 0.31538462, 0.55384615, 0.031658, 0.91475407, 0.02382842},
        {23, 1.61538462, 0.33076923, 0.70769231, 0.045458, 0.79363926, 0.02824471},
        {41, 3, 0.56666667, 2.24, 0.15, 1.12, 0.075},
        {96, 7.21428571, 1, 7.61371187, 0.92740422, 4.7578232, 0.61421045},
        {106, 7.92857143, 1, 7.65941812, 1.09147382, 3.97219086, 0.56828732},
        {115, 8.61538462, 1, 7.56826474, 1.24978919, 4.39984272, 0.74262562},
        {147, 11.07692308, 1, 7.99390362, 1.68774215, 5.01787152, 1.11285198},
        {159, 12, 1, 7.68441548, 0.73950232, 3.84220774, 0.36975116},
        {172, 13, 1, 7.55291529, -0.25526569, 3.77645765, -0.12763284},
        {196, 6.5, 0.625, 3.77645765, -0.77272459, 1.88822882, -0.38636229},
        {218, 0.54166667, 0.28125, 0.3147048, -0.08446047, 0.1573524, -0.04223023},
        {220, 0, 0.25, 0, 0, 0, 0}
    };
    D.Input.bFireHeld = true;
    for (const auto& S : Samples)
    {
        D.Until(S.Time);
        S.Compare(*this,D);
        if (D.Tick == 1)
        {
            Near(*this,1,TEXT("immediate model kick"),D.Aim->ModelKickBack(),-.8);
            TestTrue(TEXT("first shot leaves camera centered"),D.Aim->ViewOffset().IsZero());
        }
        if (D.Tick == 96)
        {
            Near(*this,96,TEXT("sustained model kick"),D.Aim->ModelKickBack(),-4.);
            TestTrue(TEXT("hip reticle stays centered"),D.Aim->BuildView(D.Base).ReticleUV.Equals({.5,.5}));
        }
        if (D.Tick == 159) D.Input.bFireHeld = false;
    }
    TestTrue(TEXT("settled at tick 220"),D.Aim->CameraRotation(D.Base).Equals(D.Base));
    // The model uses the continuous 1/9.75 interval. The projectile used a 13 tick kernel.
    Near(*this,220,TEXT("last fraction of model kick"),D.Aim->ModelKickBack(),-.01676093);
    D.Step();
    Near(*this,221,TEXT("no residual kick"),D.Aim->ModelKickBack(),0.);
    D.Input.bFirePressed = true;
    D.Step();
    if (!TestEqual(TEXT("new tap"),D.Shots.Num(),1)) return false;
    TestEqual(TEXT("new chain"),D.Shots[0].Sequence,1);
    Near(*this,D.Tick,TEXT("first-shot spread restored"),D.Shots[0].Spread,.25);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArcTapBank, "ArcAim.Vandal.TapBank",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FArcTapBank::RunTest(const FString&)
{
    using namespace ArcAimTests;
    FDriver D;
    const FState Samples[] = {
        {1, 0, 0.25, 0, 0, 0, 0},
        {2, 0.07142857, 0.25357143, 0.02857143, 0.00127557, 0.74529395, 0.00324865},
        {15, 1, 0.3, 0.4, 0.017858, 0.2, 0.008929},
        {19, 0.625, 0.28125, 0.25, 0.01116125, 0.125, 0.00558062},
        {33, 1.6484375, 0.30885469, 0.72421875, 0.04289613, 0.36210938, 0.02144807},
        {41, 0.79808823, 0.2784944, 0.35062928, 0.02076809, 0.17531464, 0.01038405},
        {55, 1.86587622, 0.32924149, 0.83293811, 0.05456721, 0.41646906, 0.02728361},
        {66, 0.66783821, 0.27836228, 0.2981269, 0.01953081, 0.14906345, 0.0097654},
        {91, 0.61388278, 0.27448226, 0.27291876, 0.01737784, 0.13645938, 0.00868892},
        {99, 1.30476787, 0.30279074, 0.58065995, 0.03722817, 0.76537272, 0.02356554},
        {118, 0.41327152, 0.26678133, 0.18396505, 0.01181505, 0.09198253, 0.00590752},
        {145, 0, 0.25, 0, 0, 0, 0}
    };
    for (const auto& S : Samples)
    {
        D.Until(S.Time-1);
        D.Input.bFirePressed = S.Time==1 || S.Time==19 || S.Time==41 || S.Time==66 || S.Time==91;
        D.Step();
        S.Compare(*this,D);
    }
    TestEqual(TEXT("five taps"),D.Aim->Ammo,20);
    // A fresh first impulse has no residual tap penalty after the independent reset clock.
    D.Input.bFirePressed = true;
    D.Step();
    D.Until(160);
    Near(*this,160,TEXT("fresh stability"),D.Aim->Stability(),1.);
    Near(*this,160,TEXT("fresh rise"),D.Aim->AimOffset().Y,.4);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArcMovingFire, "ArcAim.Vandal.MovingFire",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FArcMovingFire::RunTest(const FString&)
{
    using namespace ArcAimTests;
    FDriver D;
    const FState Samples[] = {
        {51, 0, 6.25, 0, 0, 0, 0},
        {64, 0.92857143, 6.29642857, 0.66857143, 0.02487364, 0.43605842, 0.01298206},
        {65, 1, 6.3, 0.72, 0.026787, 0.36, 0.0133935},
        {78, 2, 6.35, 1.62, 0.094062, 0.81, 0.047031},
        {91, 3, 6.56666667, 4.032, 0.225, 2.016, 0.1125},
        {104, 4, 6.78333333, 6.444, 0.42794691, 3.222, 0.21397346},
        {110, 4.46153846, 6.88333333, 7.55723077, 0.54738073, 4.5518076, 0.34954275},
        {114, 4.76923077, 6.44636555, 7.81001277, 0.58842469, 4.3168352, 0.33212809},
        {119, 4.75328947, 5.69565125, 7.14560556, 0.54979794, 3.57280278, 0.27489897},
        {125, 4.01315789, 4.78004898, 5.31099068, 0.40577093, 2.65549534, 0.20288546},
        {132, 3.14967105, 3.84570379, 3.57142602, 0.28839236, 1.78571301, 0.14419618},
        {137, 2.53289474, 3.2548448, 2.56022117, 0.23191866, 1.28011058, 0.11595933},
        {141, 2.03947368, 2.72843038, 2.00684211, 0.1867397, 1.00342105, 0.09336985},
        {145, 1.54605263, 1.39027803, 1.52131579, 0.14156074, 0.76065789, 0.07078037},
        {147, 1.29934211, 0.6542515, 1.27855263, 0.11897126, 0.63927632, 0.05948563},
        {170, 0, 0.25, 0, 0, 0, 0}
    };
    for (const auto& S : Samples)
    {
        while (D.Tick < S.Time)
        {
            D.Input.Move.X = D.Tick < 100 ? 1. : 0.;
            D.Input.bFireHeld = D.Tick >= 50 && D.Tick < 104;
            D.Step();
        }
        S.Compare(*this,D);
    }
    FDriver Air;
    Air.Input.bJumpPressed = Air.Input.bFireHeld = true;
    Air.Input.Move.X = 1.;
    const FState Jump[] = {
        {1, 0, 10.25, 0, 0, 0, 0},
        {15, 1, 10.3, 0.6, 0.026787, 0.3, 0.0133935},
        {54, 4, 10.78333333, 5.37, 0.42794691, 2.685, 0.21397346},
        {80, 6, 11, 9.39, 0.98770212, 4.695, 0.49385106},
        {93, 7, 16.2663734, 9.81343168, 1.13394635, 4.90671584, 0.56697317},
        {107, 8, 13.55411847, 7.66398875, 1.10788078, 3.83199437, 0.55394039}
    };
    for (const auto& S : Jump)
    {
        Air.Until(S.Time);
        S.Compare(*this,Air);
        if (!TestEqual(TEXT("air or landing shot"),Air.Shots.Num(),1)) return false;
        TestTrue(TEXT("origin on the firing tick"),Air.Shots[0].Origin.Equals(Air.Aim->EyeLocation()));
        if (S.Time == 1) TestTrue(TEXT("air cone"),Air.Shots[0].Direction.Equals({.992993125,-.054894416,-.104648249},.000001));
    }
    FDriver Low;
    Low.Input.bCrouch = true;
    Low.Input.Move.X = 1.;
    Low.Until(41);
    Low.Input.bFireHeld = true;
    const FState Crouch[] = {
        {42, 0, 1.0125, 0, 0, 0, 0},
        {56, 1, 1.055, 0.34, 0.0151793, 0.17, 0.00758965},
        {95, 4, 1.46583333, 3.043, 0.24250325, 1.5215, 0.12125163},
        {148, 8, 1.65, 6.51439044, 0.94169867, 3.25719522, 0.47084933},
        {161, 9, 1.65, 6.38217165, 1.13770965, 3.19108583, 0.56885482}
    };
    for (const auto& S : Crouch)
    {
        Low.Until(S.Time);
        S.Compare(*this,Low);
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FArcFocusDuringBurst, "ArcAim.Vandal.FocusDuringBurst",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FArcFocusDuringBurst::RunTest(const FString&)
{
    using namespace ArcAimTests;
    FDriver D;
    D.Input.bFireHeld = true;
    const FState Samples[] = {
        {1, 0, 0.25, 0, 0, 0, 0},
        {15, 1, 0.3, 0.4, 0.017858, 0.2, 0.008929},
        {28, 2, 0.35, 0.9, 0.062708, 0.45, 0.031354},
        {41, 3, 0.56666667, 2.24, 0.15, 1.12, 0.075},
        {54, 4, 0.77083333, 3.17337585, 0.25289318, 1.58668792, 0.12644659},
        {69, 5, 1.02, 3.444, 0.32046942, 1.722, 0.16023471},
        {83, 6, 1.02, 4.382, 0.46092765, 2.191, 0.23046383},
        {98, 7, 1.02, 5.32, 0.61472834, 2.66, 0.30736417},
        {112, 8, 1, 7.52028896, 1.08710802, 3.76014448, 0.54355401},
        {125, 9, 1, 7.50843724, 1.33848194, 3.75421862, 0.66924097},
        {139, 10, 1, 7.96844124, 1.56090834, 3.98422062, 0.78045417},
        {152, 11, 1, 8.01969429, 1.76608152, 4.00984715, 0.88304076}
    };
    for (const auto& S : Samples)
    {
        while (D.Tick < S.Time)
        {
            D.Input.bFocusPressed = D.Tick==49 || D.Tick==109;
            D.Step();
        }
        if (!TestEqual(TEXT("no reset of pending shot deadline"),D.Shots.Num(),1)) return false;
        S.Compare(*this,D);
        const auto View = D.Aim->BuildView(D.Base);
        if (S.Time == 98)
        {
            Near(*this,98,TEXT("focused lens"),View.WorldFOV,82.4);
            Near(*this,98,TEXT("focused residual"),D.Aim->SightOffset().Y,2.66);
            TestTrue(TEXT("sight follows recoil"),View.ReticleUV.Y < .46);
        }
    }
    FDriver Angled;
    Angled.Base = FRotator(-29.,63.,0.);
    Angled.Input.bFireHeld = true;
    Angled.Until(107);
    if (!TestEqual(TEXT("angled ninth shot"),Angled.Shots.Num(),1)) return false;
    const auto& Pulse = Angled.Shots[0];
    TestTrue(TEXT("spread is tangent to the recoil ray"),
        Pulse.Direction.Equals({.406985406,.83606142,-.367918716},.000001));
    TestTrue(TEXT("offset conversion keeps the physical ray"),
        (Angled.Base+FRotator(Pulse.Offset.Y,Pulse.Offset.X,0.)).Vector().Equals(Pulse.Direction,.000001));
    TestTrue(TEXT("no feedback injected into input"),Angled.Base.Equals(FRotator(-29.,63.,0.)));
    return true;
}
#endif
