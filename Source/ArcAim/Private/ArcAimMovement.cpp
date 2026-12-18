#include "ArcAimMovement.h"
#include "ArcAimComponent.h"
#include "ArcAimCurves.h"
#include "Engine/World.h"

namespace ArcAim
{
    static FVector2D ReduceExcess(FVector2D Velocity, double Limit, double Dt)
    {
        const double End = Velocity.Size();
        if (End > Limit && End > 0.) Velocity *= FMath::Max(Limit,End-1300.*Dt)/End;
        return Velocity;
    }

    static FVector2D Ground(FVector2D Velocity, FVector2D Wish, double Dt, bool bWalk, bool bCrouch,
        double Amount, double Speed, const FArcAimProfile& Profile)
    {
        const double Ratio = Speed/675.;
        const double Limit = Speed*(bCrouch ? Profile.CrouchSpeedScale : bWalk ? Profile.WalkScale : 1.);
        const double Scale = bCrouch ? .5 : FMath::Lerp(bWalk ? .55 : 1.,.5,FMath::Clamp(Amount,0.,1.));
        const double Friction = 4.75*(bCrouch ? 1.55 : bWalk ? .9 : 1.);
        const double Floor = 900.*Ratio*(bCrouch ? 1.55 : bWalk ? 1.45 : 1.);
        const double Brake = Wish.IsNearlyZero() ? 3000.*Ratio*(bWalk && !bCrouch ? .55 : 1.) : 0.;
        const double Start = Velocity.Size();
        const double Drag = FMath::Max(Friction*Start,Floor)+Brake;
        Velocity = Velocity.GetSafeNormal()*FMath::Max(0.,Start-Dt*Drag) + Wish*(3675.*Ratio*Scale*Dt);
        return ReduceExcess(Velocity,Limit,Dt);
    }

    static FVector2D Air(FVector2D Velocity, FVector2D Wish, FVector2D Local, const FArcAimProfile& Profile)
    {
        constexpr double Dt = UArcAimComponent::TickSeconds;
        const double Speed = Velocity.Size();
        if (!Wish.IsNearlyZero())
        {
            const FVector2D Heading = Velocity.GetSafeNormal();
            const double Cos = FMath::Clamp(FVector2D::DotProduct(Heading,Wish),-1.,1.);
            const double Control = FMath::Clamp(Profile.AirControl*(Speed < 25. ? 2. : 1.),0.,1.);
            double Push = 4.*3675.*(Profile.MoveSpeed/675.)*Control*Dt;
            if (Cos <= -.8660254037844386) Push *= .5; // 150 degrees
            if (FMath::Abs(Local.X) > .15 && FMath::Abs(Local.Y) > .15 &&
                Speed > Profile.AirSpeedLimit && Cos > 0. && Cos <= .7071067811865475)
            {
                // A 45-90 degree diagonal steers perpendicular to retained momentum.
                Wish = (Wish-Heading*Cos).GetSafeNormal();
            }
            const double Room = Profile.AirSpeedLimit - FVector2D::DotProduct(Velocity,Wish);
            Velocity += Wish*FMath::Clamp(Room,0.,Push);
        }
        return ReduceExcess(Velocity,Profile.MoveSpeed*1.1,Dt);
    }

    static double LandScale(double T)
    {
        if (T < .03) return 1.;
        if (T < .1) return Hermite(T,.03,.1,1.,.5,-1.6143227,0.);
        return T < .5 ? .5 : Hermite(T,.5,1.,.5,1.,0.,2.1377);
    }

    static double TagDuration(EArcTag Tag)
    {
        return Tag == EArcTag::Heavy ? .75 : Tag == EArcTag::Distant ? .5 : .35;
    }

    static double TagScale(EArcTag Tag, double Age)
    {
        const double T = Age/TagDuration(Tag);
        switch (Tag)
        {
            case EArcTag::Heavy: return Hermite(T,0.,1.,.275,1.,0.,1.439593);
            case EArcTag::Distant: return Hermite(T,0.,1.,.7,1.,.05695083,.772504);
            case EArcTag::ThroughCover: return Hermite(T,0.,1.,.75,1.,0.,.63453996);
            default: return 1.;
        }
    }
}

FVector2D UArcAimComponent::GroundVelocity(FVector2D Velocity, FVector2D Wish,
    float Seconds, bool bWalk, bool bCrouch, float CrouchAmount) const
{
    if (!(Seconds > 0.f) || !FMath::IsFinite(Seconds)) return Velocity;
    const double Speed = FMath::Max(1.f,MaxMoveSpeed());
    Wish = Wish.GetSafeNormal();
    for (double Remaining = FMath::Min(Seconds, .25f); Remaining > 1.e-8; Remaining -= TickSeconds)
        Velocity = ArcAim::Ground(Velocity,Wish,FMath::Min(TickSeconds,Remaining),bWalk,bCrouch,CrouchAmount,Speed,Profile);
    return Velocity;
}

void UArcAimComponent::ResetMovement(FVector Feet, bool bGrounded)
{
    Motion = {};
    Motion.Feet = Feet;
    Motion.EyeHeight = Profile.StandEye;
    Motion.bGrounded = bGrounded;
    LaunchZ = Apex = Feet.Z;
    LandingIntensity = TagAge = TagSpeed = Error = 0.;
    LandingTick = LastRun = RunStart = -1;
    bPendingJump = bTagDrag = false;
    bWasAirborne = !bGrounded;
    Stance = bGrounded ? EArcStance::Walk : EArcStance::Air;
    MoveError = 0.f;
}

void UArcAimComponent::ApplyTag(EArcTag Type)
{
    if (Type == EArcTag::None)
    {
        Motion.Tag = Type;
        Motion.TagScale = 1.;
        TagSpeed = TagAge = 0.;
        bTagDrag = false;
        return;
    }
    if (Motion.Tag != EArcTag::None && TagAge >= ArcAim::TagDuration(Motion.Tag)) ApplyTag(EArcTag::None);
    if (Motion.Tag != EArcTag::None && ArcAim::TagScale(Motion.Tag,TagAge) <= ArcAim::TagScale(Type,0.)) return;
    if (Motion.Tag == EArcTag::None)
    {
        const double Ratio = !Motion.bGrounded ? 1.1 : Stance == EArcStance::Crouch ? Profile.CrouchSpeedScale : 1.;
        TagSpeed = Motion.Velocity.Size2D()/FMath::Max(1.,Profile.MoveSpeed*Ratio);
    }
    Motion.Tag = Type;
    TagAge = 0.;
    Motion.TagScale = ArcAim::TagScale(Type,0.);
    bTagDrag = false;
}

void UArcAimComponent::StepMovement(const FArcPlayerInput& Input, double Yaw, FArcAimFrame& Frame)
{
    constexpr double Dt = TickSeconds;
    if (Motion.Tag != EArcTag::None && TagAge >= ArcAim::TagDuration(Motion.Tag)) ApplyTag(EArcTag::None);
    Motion.TagScale = ArcAim::TagScale(Motion.Tag,TagAge);
    const double Change = Dt/FMath::Max(.01f,Profile.CrouchSeconds);
    Motion.CrouchAmount = FMath::Clamp(Motion.CrouchAmount + (Input.bCrouch ? Change : -Change),0.,1.);
    Motion.EyeHeight = FMath::Lerp(double(Profile.StandEye),double(Profile.CrouchEye),Motion.CrouchAmount);

    const double TimeUp = FMath::Max(.01,Profile.JumpSeconds*.5);
    const double Launch = 2.*FMath::Max(0.f,Profile.JumpHeight)/TimeUp;
    const auto LeaveFloor = [this]()
    {
        LaunchZ = Apex = Motion.Feet.Z;
        LandingIntensity = 0.;
        bTagDrag = Motion.Tag != EArcTag::None;
        Motion.bGrounded = false;
    };
    if (bPendingJump && Motion.bGrounded)
    {
        LeaveFloor();
        Motion.Velocity.Z = Launch*(1.-.025*Motion.CrouchAmount);
    }
    bPendingJump = false;
    const bool bAir = !Motion.bGrounded;
    const double InitialZ = Motion.Velocity.Z;
    if (bAir) Motion.Velocity.Z -= Launch/TimeUp*Dt;
    const FRotator Heading(0.,Yaw,0.);
    const FVector2D Local = Input.Move.GetSafeNormal();
    const FVector2D Wish(Heading.RotateVector(FVector(Local,0.)));
    FVector2D Planar(Motion.Velocity);
    if (bAir)
    {
        if (bTagDrag) Planar *= 1.-(Motion.Tag == EArcTag::ThroughCover ? .15 : .85)*Dt;
        Planar = ArcAim::Air(Planar,Wish,Local,Profile);
    }
    else
    {
        const double Limit = MaxMoveSpeed()*Motion.LandingScale*Motion.TagScale;
        Planar = ArcAim::Ground(Planar,Wish,Dt,Input.bWalk != bDefaultToWalk,Input.bCrouch,Motion.CrouchAmount,Limit,Profile);
    }
    Motion.Velocity.X = Planar.X;
    Motion.Velocity.Y = Planar.Y;
    const FVector Delta(Planar*Dt,.5*(InitialZ+Motion.Velocity.Z)*Dt);
    if (SurfaceProbe.IsBound() || !GetWorld()) ResolveSurface(Delta);
    else ResolveWorld(Delta);

    if (bAir && Motion.bGrounded)
    {
        const double Fall = FMath::Max(0.,Apex-Motion.Feet.Z);
        const double Ascended = Apex-LaunchZ;
        LandingTick = Ticks;
        LandingIntensity = Fall <= 5. ? 0. : FMath::Min(1.,Fall/100.)*(Ascended>0. ? FMath::Min(1.,Fall/Ascended) : 1.);
        bTagDrag = false;
    }
    else if (!bAir && !Motion.bGrounded) LeaveFloor();
    else if (!Motion.bGrounded) Apex = FMath::Max(Apex,Motion.Feet.Z);
    if (Motion.bGrounded)
    {
        Motion.Velocity.Z = 0.;
        if (Motion.Tag != EArcTag::None) TagAge += Dt;
    }
    const double Age = (Ticks-LandingTick)*Dt;
    Motion.LandingScale = LandingIntensity > 0. && Age < Profile.LandSlowSeconds ?
        FMath::Lerp(1.,ArcAim::LandScale(Age/Profile.LandSlowSeconds),LandingIntensity) : 1.;
    const FVector Actual = Heading.UnrotateVector(Motion.Velocity);
    Frame.GroundSpeed = float(Actual.Size2D());
    Frame.StrafeSpeed = float(Actual.Y);
    Frame.ForwardSpeed = float(Actual.X);
    Frame.VerticalSpeed = float(Actual.Z);
    Frame.bCrouched = Input.bCrouch && Motion.CrouchAmount >= 1.;
    Frame.bAirborne = !Motion.bGrounded;
}

void UArcAimComponent::ResolveSurface(FVector Delta)
{
    const auto Sample = [this](const FVector& At)
    {
        return SurfaceProbe.IsBound() ? SurfaceProbe.Execute(At) : FArcSurface{};
    };
    const double Height = 2.*Profile.HalfHeight;
    const double Step = Motion.bGrounded ? Profile.StepHeight : 0.;
    FVector& Feet = Motion.Feet;
    // Solve axes separately so a blocked component slides along an arena wall.
    for (int Axis : {0,1})
    {
        if (Delta[Axis] == 0.) continue;
        FVector Next = Feet;
        Next[Axis] += Delta[Axis];
        const FArcSurface Surface = Sample(Next);
        if (Surface.bBlocked || Surface.Floor > Feet.Z + Step ||
            Surface.Ceiling < FMath::Max(Feet.Z,Surface.Floor) + Height)
        {
            Motion.Velocity[Axis] = 0.;
            continue;
        }
        Feet[Axis] = Next[Axis];
    }
    const FArcSurface Surface = Sample(Feet);
    Feet.Z += Delta.Z;
    if (Feet.Z + Height > Surface.Ceiling)
    {
        Feet.Z = Surface.Ceiling-Height;
        Motion.Velocity.Z = FMath::Min(0.,Motion.Velocity.Z);
    }
    Motion.bGrounded = Delta.Z <= 0. && Feet.Z <= Surface.Floor+Step;
    if (Motion.bGrounded) Feet.Z = Surface.Floor;
}

void UArcAimComponent::ResolveWorld(FVector Delta)
{
    const UWorld* World = GetWorld();
    const double Radius = FMath::Max(1.f,Profile.Radius);
    const double Half = FMath::Max(Radius,double(Profile.HalfHeight));
    constexpr double Skin = .1;
    const FCollisionShape Shape = FCollisionShape::MakeCapsule(float(Radius-Skin),float(Half-Skin));
    const FCollisionQueryParams Params(SCENE_QUERY_STAT(ArcAimMove),false,GetOwner());
    const FVector Up(0.,0.,1.);
    const double Step = Motion.bGrounded ? FMath::Max(0.f,Profile.StepHeight) : 0.;
    const auto SweepCapsule = [&](FVector From, FVector Travel, FHitResult& Hit)
    {
        return World->SweepSingleByChannel(Hit, From, From+Travel, FQuat::Identity,ECC_Pawn,Shape,Params);
    };
    const auto Walkable = [](const FHitResult& Hit)
    {
        return Hit.IsValidBlockingHit() && Hit.ImpactNormal.Z >= FMath::Cos(FMath::DegreesToRadians(44.765));
    };
    const auto StopInto = [this](FVector Normal)
    {
        Normal = Normal.GetSafeNormal2D();
        Motion.Velocity -= Normal*FMath::Min(0.,FVector::DotProduct(Motion.Velocity,Normal));
    };

    // Chaos can report an initial overlap on the next (vertical) sweep if a lateral
    // sweep ends exactly tangent to a wall. Keep a skin between independent sweeps.
    const auto SafeTime = [Skin](const FVector& Travel, const FHitResult& Hit)
    {
        const double Into = -FVector::DotProduct(Travel,Hit.Normal);
        return FMath::Max(0.,double(Hit.Time)-Skin/FMath::Max(Skin,Into));
    };
    FVector Center = Motion.Feet + Up*Half;
    const FVector Planar(Delta.X,Delta.Y,0.);
    FHitResult Wall;
    if (!Planar.IsNearlyZero() && SweepCapsule(Center,Planar,Wall))
    {
        // Choose the raised path only if it clears the obstruction and has walkable support.
        FHitResult Above, Forward, Below;
        const FVector Rise = Up*Step;
        if (Step > 0. && !SweepCapsule(Center,Rise,Above) &&
            !SweepCapsule(Center+Rise,Planar,Forward) &&
            SweepCapsule(Center+Rise+Planar,-Rise-Up,Below) && Walkable(Below) &&
            Below.ImpactPoint.Z <= Motion.Feet.Z+Step+Skin)
        {
            Center = Below.Location + Up*Skin;
        }
        else
        {
            const double Time = SafeTime(Planar,Wall);
            Center += Planar*Time;
            const FVector Normal = Wall.Normal.GetSafeNormal2D();
            StopInto(Normal);
            const FVector Slide = FVector::VectorPlaneProject(Planar,Normal)*(1.-Time);
            FHitResult Corner;
            if (!Slide.IsNearlyZero() && SweepCapsule(Center,Slide,Corner))
            {
                Center += Slide*SafeTime(Slide,Corner);
                StopInto(Corner.Normal);
            }
            else Center += Slide;
        }
    }
    else Center += Planar;

    Motion.bGrounded = false;
    FHitResult Vertical;
    if (Delta.Z > 0.)
    {
        if (SweepCapsule(Center,Up*Delta.Z,Vertical))
        {
            Center.Z += Delta.Z*SafeTime(Up*Delta.Z,Vertical);
            Motion.Velocity.Z = 0.;
        }
        else Center.Z += Delta.Z;
    }
    else
    {
        const FVector Probe = Up*(Delta.Z-Step-1.);
        if (!SweepCapsule(Center,Probe,Vertical))
        {
            Center.Z += Delta.Z;
        }
        else if (Walkable(Vertical))
        {
            Center = Vertical.Location+Up*Skin;
            Motion.bGrounded = true;
        }
        else
        {
            // The extra probe distance only finds support. Move at most the real fall distance,
            // then project the remainder down a steep face and stop at any second obstruction.
            const double Fall = -Delta.Z;
            const double Travel = FMath::Min(Fall,-Probe.Z*SafeTime(Probe,Vertical));
            Center.Z -= Travel;
            if (Vertical.bStartPenetrating) Center += Vertical.Normal*(Vertical.PenetrationDepth+Skin);
            const FVector Slide = FVector::VectorPlaneProject(Up*(Travel-Fall),Vertical.Normal);
            FHitResult Other;
            if (!Slide.IsNearlyZero() && SweepCapsule(Center,Slide,Other))
            {
                Center += Slide*SafeTime(Slide,Other);
                Motion.bGrounded = Walkable(Other);
            }
            else Center += Slide;
        }
    }
    Motion.Feet = Center-Up*Half;
}
