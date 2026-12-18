#include "ArcAimComponent.h"
#include "ArcAimCurves.h"

namespace ArcAim
{
    static double Rise(double X)
    {
        if (X <= 1.) return .4*X;
        if (X <= 2.) return .4 + .5*(X-1.);
        if (X <= 7.) return .9 + 1.34*(X-2.);
        constexpr FKeyPoint Points[] = {
            {7.,7.6,.967771}, {8.773702,7.455394,.138619}, {10.48918,8.083668,.019691},
            {12.802314,7.534721,.018103}, {14.871182,8.162995,.049517}, {17.608381,7.772705,.040253},
            {19.819836,8.362191,.034535}, {22.202414,7.93136,.089791}
        };
        return Sample(Points,X);
    }

    static double Side(double X)
    {
        constexpr FKeyPoint Points[] = {
            {0.,0.,.009512}, {3.,.15,.113663}, {12.352562,2.,.149601}, {14.953112,1.9382,.016825},
            {17.167585,2.081012,0.}, {19.308876,1.9382,.008243}, {21.808086,2.119264,-.003875},
            {24.053804,1.919812,0.}
        };
        return Sample(Points,X);
    }

    static double Bloom(double X)
    {
        // Normalize the base curve so profile endpoints can be overridden independently for ADS.
        if (X <= 1.) return (Hermite(X,0.,1.,.25,.3,0.,.181966)-.25)/.75;
        if (X <= 2.) return (Hermite(X,1.,2.,.3,.35,-.000834,.181869)-.25)/.75;
        return FMath::Min(1., (.1+(X-2.)*.65/3.)/.75);
    }

    static double EaseOut(double T) { return 1.-FMath::Square(1.-T); }

    static double Approach(double Current, double Desired, double Decay, double Add, double Gain)
    {
        return Current > Desired ? FMath::Max(Desired, Current-(Decay*Current+Add)*UArcAimComponent::TickSeconds)
                                 : FMath::Min(Desired, Current+Gain*UArcAimComponent::TickSeconds);
    }
}

void UArcAimComponent::UpdateAccuracy(const FArcAimFrame& Frame)
{
    const double Speed = FMath::Max(0.f,Frame.GroundSpeed);
    const double Run = FMath::Max(1.f,Profile.MoveSpeed);
    const bool bRunning = Speed > Run*Profile.WalkScale + 1.;
    Stance = Frame.bAirborne ? EArcStance::Air : Frame.bCrouched ? EArcStance::Crouch :
             bRunning ? EArcStance::Run : EArcStance::Walk;

    // After a sustained run the walk state is delayed for 40 ms, even on a sharp reversal.
    if (Stance == EArcStance::Run) LastRun = Ticks;
    if (Stance == EArcStance::Walk && LastRun >= 0 && RunStart >= 0 &&
        (Ticks-LastRun)*TickSeconds <= .04 && (LastRun-RunStart)*TickSeconds > .04)
        Stance = EArcStance::Run;
    if (Stance != EArcStance::Run) RunStart = Ticks;

    const double Ratio = Speed/Run;
    double Wanted = 0.;
    switch (Stance)
    {
        case EArcStance::Air: Wanted = Profile.AirError; break;
        case EArcStance::Crouch:
        {
            const double CrouchedSpeed = Ratio/FMath::Max(.001f,Profile.CrouchSpeedScale);
            const double Ramp = CrouchedSpeed < .29 ?
                ArcAim::Hermite(CrouchedSpeed,0.,.29,0.,0.,0.,-.0027382998)/.8 :
                FMath::Min(1.,(CrouchedSpeed-.29)*100.);
            Wanted = Profile.CrouchedError*Ramp;
            break;
        }
        case EArcStance::Run: Wanted = Profile.RunningError; break;
        case EArcStance::Walk:
            if (Speed >= float(Run)*Profile.AccurateSpeedFraction)
                Wanted = Ratio >= Profile.RunThreshold ? 5. : Profile.WalkingError;
            break;
    }
    if (Motion.Tag != EArcTag::None && (Stance == EArcStance::Walk || Stance == EArcStance::Run)
        && TagSpeed >= .25 && Ratio >= .15) Wanted = 5.;

    const double Decay = ArcAim::Hermite(Current.Level,1.25,2.5,100.,3.,-206.34274,0.);
    Error = ArcAim::Approach(Error,Wanted,Decay,4.,1.e6);
    const bool bLanding = LandingTick >= 0 && (Ticks-LandingTick)*TickSeconds < Profile.LandingSeconds;
    MoveError = float(Error) + (bLanding ? Profile.AirError*Profile.LandingError : 0.f);
}

double UArcAimComponent::Sweep() const
{
    const double Left = TurnLeft / FMath::Max(.001f, Profile.SwitchSeconds);
    return Direction * (1.-2.*Left*Left);
}

float UArcAimComponent::Stability() const { return float(Current.Level); }

FVector2D UArcAimComponent::AimOffset() const
{
    return Current.Kick * FVector2D(Sweep()*Profile.HorizontalScale*YawScale,Profile.VerticalScale*PitchScale);
}

FVector2D UArcAimComponent::CameraPop() const
{
    if (ShotAge >= Interval) return FVector2D::ZeroVector;
    const double T = ShotAge/Interval;
    const double Lift = T < .01 ? 15.*T : ArcAim::Hermite(T,.01,1.,.15,0.,-.059356,-.2993582);
    const double Side = FMath::Clamp(Target.Kick.X*YawScale*Sweep(),-2.,2.);
    const double Up = FMath::Clamp(Target.Kick.Y*PitchScale,5.,7.);
    return FVector2D(Side*Profile.HorizontalScale, Up*Profile.VerticalScale)*Lift;
}

void UArcAimComponent::StepRecoil()
{
    ShotAge += TickSeconds;
    TurnLeft = FMath::Max(0., TurnLeft-TickSeconds);
    if (ShotAge >= Profile.ResetSeconds) Bank = 0.;

    if (ShotAge < Interval)
    {
        const double T = ShotAge/Interval;
        Current.Kick = FMath::Lerp(Start.Kick, Target.Kick, T);
        Current.Level = FMath::Lerp(Start.Level, Target.Level, T);
        Current.Bloom = FMath::Lerp(Start.Bloom, Target.Bloom, T);
        Current.Chance = FMath::Lerp(Start.Chance, Target.Chance, ArcAim::EaseOut(T));
    }
    else if (ShotAge < Interval + Recovery)
    {
        const double Left = 1. - (ShotAge-Interval)/Recovery;
        Current.Kick = Target.Kick*Left;
        Current.Level = Target.Level*Left;
        Current.Bloom = Target.Bloom*Left;
        Current.Chance = Target.Chance*Left*Left;
    }
    else
    {
        Current = {};
        Direction = 1.;
        TurnLeft = 0.;
        Chain = 0;
    }

    const bool bRun = Stance == EArcStance::Run;
    const bool bAir = Stance == EArcStance::Air;
    const bool bCrouch = Stance == EArcStance::Crouch;
    const double FocusScale = bZoom ? Profile.FocusKickScale : 1.;
    const double Still = bCrouch ? Profile.CrouchScale : 1.;
    PitchScale = ArcAim::Approach(PitchScale,(bRun ? 1.8 : bAir ? 1.5 : Still)*FocusScale,2.,1.,12.);
    YawScale = ArcAim::Approach(YawScale,(bRun || bAir ? 1.5 : Still)*FocusScale,2.,1.,12.);
    const double Base = bZoom ? Profile.FocusSpread : Profile.BaseSpread;
    const double Max = bZoom ? Profile.FocusMaxSpread : Profile.MaxSpread;
    Spread = float(FMath::Max(0., MoveError + FMath::Lerp(Base, Max, Current.Bloom)*Still));
}

double UArcAimComponent::RandomUnit() { return ArcAim::Next(SeedState); }

FArcAimPulse UArcAimComponent::Fire(FRotator Base, double Kernel)
{
    FArcAimPulse Pulse;
    Pulse.Tick = Ticks;
    Pulse.Sequence = ++Chain;
    Pulse.Origin = Motion.Eye();
    Pulse.Spread = Spread;
    Pulse.MovementError = MoveError;
    Pulse.bFocused = bZoom;
    Pulse.Stability = Stability();
    Pulse.Recoil = AimOffset();

    // Taps during recovery bank a quadratic penalty until the independent gun clock expires.
    if (ShotAge < Profile.ResetSeconds && ShotAge > Interval && Recovery > 0.)
        Bank += FMath::Square(FMath::Min(1., (ShotAge-Interval)/Recovery))/6.;
    Start = Target = Current;
    Target.Level += 1. + Bank;
    Target.Kick = FVector2D(ArcAim::Side(Target.Level), ArcAim::Rise(Target.Level));
    Target.Bloom = ArcAim::Bloom(Target.Level);
    const bool bMoving = Stance == EArcStance::Run || Stance == EArcStance::Air;
    // Even the protected rounds consume the switch draw. Active direction changes do not.
    if (TurnLeft <= 0.)
    {
        if (RandomUnit() <= Current.Chance)
        {
            Direction = -Direction;
            TurnLeft = FMath::Max(.001f,Profile.SwitchSeconds);
            Start.Chance = Target.Chance = Current.Chance = 0.;
        }
        else if (Current.Level >= Profile.ProtectedCount)
            Target.Chance += Profile.SwitchChance * (Stance == EArcStance::Crouch ? .67 : bMoving ? 1.5 : 1.);
    }

    if (Spread > 0.f)
    {
        const double Angle = RandomUnit()*2.*UE_DOUBLE_PI;
        const double Radius = FMath::DegreesToRadians(Spread*FMath::Pow(RandomUnit(),bMoving ? .52 : .75));
        Pulse.Cone = FVector2D(FMath::Cos(Angle),FMath::Sin(Angle))*FMath::Tan(Radius);
    }
    Pulse.Direction = Pulse.DirectionFor(Base);
    const FRotator Offset = (Pulse.Direction.Rotation()-Base).GetNormalized();
    Pulse.Offset = FVector2D(Offset.Yaw,Offset.Pitch);

    Interval = Kernel;
    StartModelKick();
    Recovery = FMath::Lerp(.025,double(Profile.ResetSeconds),FMath::Min(1.,Target.Level/6.));
    ShotAge = 0.;
    // Cosmetic jitter uses its own tick seed. Changing it cannot change any shot.
    uint32 Cosmetic = (uint32(Ticks)*2654435761u) ^ 1597463007u;
    const double ErrorScale = FMath::Min(.5,Spread/15.);
    KickNoise.X = .2*ArcAim::Next(Cosmetic);
    KickNoise.Y = .2*ArcAim::Next(Cosmetic);
    KickNoise.Z = ArcAim::Next(Cosmetic);
    KickRotation.Roll = .5*ArcAim::Next(Cosmetic);
    KickRotation.Pitch = ArcAim::Next(Cosmetic)*Pulse.Recoil.Y*.24*ErrorScale;
    KickRotation.Yaw = ArcAim::Next(Cosmetic)*Pulse.Recoil.X*2.4*ErrorScale;
    return Pulse;
}
