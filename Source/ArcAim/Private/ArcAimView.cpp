#include "ArcAimComponent.h"
#include "ArcAimCurves.h"

#include "Camera/CameraComponent.h"
#include "Components/SceneComponent.h"

FVector2D UArcAimComponent::CountScale(FVector2D Counts, bool bFocus) const
{
    const float Scale = bFocus ? Profile.FocusSensitivity / FMath::Max(1.f, Profile.Zoom) : 1.f;
    if (bInvertY) Counts.Y = -Counts.Y;
    return Counts * (Profile.DegreesPerCount * Sensitivity * Scale);
}

FVector2D UArcAimComponent::LookDelta(FVector2D Counts) const
{
    return CountScale(Counts,bZoom);
}

// Analytic damped spring under a constant angular velocity during this sample.
// A turn of the same duration has the same response at different render rates.
void UArcAimComponent::FFollow::Step(FVector2D Delta, float Dt, float Stiffness, float Damping)
{
    if (Dt <= 0.f || Dt > .25f)
    {
        Error = Velocity = FVector2D::ZeroVector;
        return;
    }
    const double Decay = Damping * FMath::Sqrt(Stiffness);
    const double Frequency = FMath::Sqrt(Stiffness - Decay * Decay);
    const double Attenuation = FMath::Exp(-Decay * Dt);
    const double C = FMath::Cos(Frequency * Dt);
    const double S = FMath::Sin(Frequency * Dt) / Frequency;
    const FVector2D Rate = Delta / Dt;
    const FVector2D Rest = Rate * (2. * Decay / Stiffness);
    const FVector2D X = Error - Rest;
    const FVector2D V = Rate - Velocity;
    Error = Rest + (X * C + (X * Decay + V) * S) * Attenuation;
    Velocity = Rate - (V * C - (X * Stiffness + V * Decay) * S) * Attenuation;
}

// The player simulation samples instantaneous target changes at 128 Hz. Integrate the
// two camera-relative springs with RK4, using the error directly to avoid angle wrapping.
void UArcAimComponent::FFollow::Tick(FVector2D Impulse, double Stiffness, double Damping)
{
    Error += Impulse;
    if (Error.IsZero() && Velocity.IsZero()) return;
    constexpr double Dt = UArcAimComponent::TickSeconds;
    const double Drag = 2.*Damping*FMath::Sqrt(Stiffness);
    const auto Acceleration = [=](FVector2D E, FVector2D V) { return E*Stiffness-V*Drag; };
    const FVector2D V1 = Velocity, A1 = Acceleration(Error,V1);
    const FVector2D V2 = V1+A1*(Dt*.5), A2 = Acceleration(Error-V1*(Dt*.5),V2);
    const FVector2D V3 = V1+A2*(Dt*.5), A3 = Acceleration(Error-V2*(Dt*.5),V3);
    const FVector2D V4 = V1+A3*Dt, A4 = Acceleration(Error-V3*Dt,V4);
    Error -= (V1+2.*V2+2.*V3+V4)*(Dt/6.);
    Velocity += (A1+2.*A2+2.*A3+A4)*(Dt/6.);
    if (Error.SizeSquared() <= 1.e-6 && Velocity.SizeSquared() <= 1.e-4)
        Error = Velocity = FVector2D::ZeroVector;
}

FRotator UArcAimComponent::Turn(FRotator Base, FVector2D Counts, bool bFocus) const
{
    const FVector2D Change = CountScale(Counts,bFocus);
    const double Limit = FMath::Clamp(double(Profile.PitchLimit),1.,89.99);
    return FRotator(FMath::Clamp(Base.Pitch+Change.Y,-Limit,Limit),FRotator::NormalizeAxis(Base.Yaw+Change.X),0.);
}

FRotator UArcAimComponent::ApplyLook(FRotator BaseAim, FVector2D MouseCounts, float Seconds, bool bFocus)
{
    const auto Next = Turn(BaseAim,MouseCounts,bFocus && ReloadLeft <= 0.f);
    const auto Delta = (Next-BaseAim).GetNormalized();
    const FVector2D Travel = FVector2D(Delta.Yaw,Delta.Pitch)*Profile.ModelLag;
    Fast.Step(Travel,Seconds,600.f,.75f);
    Slow.Step(Travel,Seconds,220.f,.68f);
    return Next;
}

FVector2D UArcAimComponent::ModelSway() const
{
    const FVector2D Lag = Fast.Error * .70 + Slow.Error * .30;
    // Soft limiting keeps the first person mesh in view after a fast flick.
    return Lag * ((1. - Focus) / FMath::Sqrt(1. + Lag.SizeSquared() / 36.));
}

static float ArcFrameFOV(float Degrees, float Aspect)
{
    const float Frame = FMath::Clamp(Aspect * 9.f/16.f,.1f,1.f);
    const float Half = FMath::DegreesToRadians(FMath::Clamp(Degrees, 1.f, 160.f) * .5f);
    return 2.f * FMath::RadiansToDegrees(FMath::Atan(FMath::Tan(Half) * Frame));
}

float UArcAimComponent::HorizontalFOV(float Aspect) const
{
    // The reference scales the horizontal angle itself before projecting to the viewport.
    return ArcFrameFOV(FMath::Lerp(Profile.HorizontalFOV,Profile.HorizontalFOV/FMath::Max(1.f,Profile.Zoom),WorldBlend),Aspect);
}

float UArcAimComponent::ModelFOV(float Aspect) const
{
    return ArcFrameFOV(FMath::Lerp(Profile.ModelFOV,Profile.FocusModelFOV,Focus),Aspect);
}

FVector2D UArcAimComponent::ViewOffset() const
{
    return AimOffset()*FMath::Lerp(Profile.ViewFollow,Profile.FocusViewFollow,Focus) + CameraPop();
}

FVector2D UArcAimComponent::SightOffset() const
{
    return (AimOffset() + CameraPop()*Profile.FocusSightFollow - ViewOffset())*SightBlend;
}

FRotator UArcAimComponent::CameraRotation(FRotator BaseAim) const
{
    BaseAim = Turn(BaseAim,PendingCounts,bZoom);
    const FVector2D Feedback = ViewOffset();
    return FRotator(FMath::Clamp(BaseAim.Pitch+Feedback.Y,-89.99,89.99),BaseAim.Yaw+Feedback.X,0.);
}

void UArcAimComponent::StepBody(const FArcAimFrame& Frame, float Seconds)
{
    const double Forward = Frame.ForwardSpeed*.005;
    const double Right = Frame.StrafeSpeed*.005;
    const double Lower = bZoom ? 0. : ArcAim::Hermite(Frame.GroundSpeed/675.,.2,1.,0.,1.,0.,1.495556);
    Lean = FVector(-5.*Lower,-.6*Right,-.1*Forward-1.25*Lower);
    LeanRotation = FRotator(-.1*Forward+.5*Lower,0.,Right*(Right >= 0. ? 1.6 : 2.));
    // A mesh-independent step in place of the trainer's authored arm animation.
    const float Stride = Frame.bAirborne ? 0.f : Frame.GroundSpeed/FMath::Max(1.f,Profile.MoveSpeed);
    StridePhase = FMath::Fmod(StridePhase+Seconds*Frame.GroundSpeed*.028f,2.f*PI);
    const FVector2D Body(.38*FMath::Sin(StridePhase)*Stride,
        .24*FMath::Cos(2.f*StridePhase)*Stride - Frame.VerticalSpeed*.0012 - (Frame.bCrouched ? .2 : 0.));
    BodySway = FMath::Lerp(BodySway,Body,1.-FMath::Exp(-19.*Seconds));
}

void UArcAimComponent::StartModelKick()
{
    // The view model tracks a shadow stability value. Its kernel is rounded once per shot,
    // whereas the shot scheduler carries fractional deadlines across a burst.
    const double Up = ModelKernel > 0. ? FMath::Min(1.,ShotAge/ModelKernel) : 1.;
    const double Down = ModelRecovery > 0. ? FMath::Clamp((ShotAge-ModelKernel)/ModelRecovery,0.,1.) : 0.;
    if (ShotAge >= Profile.ResetSeconds) ModelBank = 0.;
    else ModelBank += Down*Down/6.;
    ModelStartLevel = FMath::Lerp(ModelStartLevel,ModelTargetLevel,Up)*(1.-Down);
    ModelTargetLevel = ModelStartLevel+1.+ModelBank;
    ModelInterval = 1./FMath::Max(.1f,bZoom ? Profile.FocusRate : Profile.Rate);
    ModelKernel = FMath::RoundToDouble(ModelInterval/TickSeconds)*TickSeconds;
    ModelRecovery = FMath::Lerp(.025,double(Profile.ResetSeconds),FMath::Min(1.,ModelTargetLevel/6.));
}

float UArcAimComponent::ModelKickBack() const
{
    const double Phase = FMath::Min(1.,ShotAge/FMath::Max(.001,ModelInterval+ModelRecovery));
    const double Ads = Phase < .05 ? 20.*Phase : Phase < .06 ? 1. :
        ArcAim::Hermite(Phase,.06,1.,1.,0.,-2.7234092,-.09716769);
    const double Held = KickHeld <= .705184 ?
        ArcAim::Hermite(KickHeld,0.,.705184,0.,.812879,.093179,1.952854) :
        ArcAim::Hermite(KickHeld,.705184,1.,.812879,1.,1.952853,0.);
    const double Hip = bFiring ? FMath::Min(1.,Held*4.+.2) : 1.-Phase*Phase;
    return float(Profile.ModelKick*FMath::Lerp(-4.*Hip,-5.*Ads,double(SightBlend)));
}

FArcAimView UArcAimComponent::BuildView(FRotator BaseAim, float Aspect) const
{
    FArcAimView View;
    if (!FMath::IsFinite(Aspect) || Aspect < .1f) Aspect = 16.f/9.f;
    View.Rotation = CameraRotation(BaseAim);
    BaseAim = Turn(BaseAim,PendingCounts,bZoom);
    View.PrimaryLag = Fast.Error;
    View.SecondaryLag = Slow.Error;
    View.WorldFOV = HorizontalFOV(Aspect);
    View.ModelFOV = ModelFOV(Aspect);
    const double WorldTan = FMath::Tan(FMath::DegreesToRadians(View.WorldFOV*.5));
    const double ModelTan = FMath::Tan(FMath::DegreesToRadians(View.ModelFOV*.5));

    // The camera follows only part of the recoil. Project the remaining rotation in camera space,
    // including the roll introduced by composing aim and local kick while looking up or down.
    const FVector2D Kick = AimOffset();
    const FVector2D Pop = CameraPop()*Profile.FocusSightFollow;
    const FRotator Aim = (BaseAim.Quaternion()*FRotator(Kick.Y,Kick.X,0.).Quaternion()).Rotator();
    const FRotator Delta = (Aim + FRotator(Pop.Y,Pop.X,0.) - View.Rotation).GetNormalized();
    const FVector Sight = View.Rotation.UnrotateVector((View.Rotation + Delta*SightBlend).Vector());
    if (Sight.X > 1.e-6)
        View.ReticleUV += FVector2D(Sight.Y,-Sight.Z*Aspect)*(.5/(WorldTan*Sight.X));
    const FRotator SightPose = (View.Rotation.Quaternion().Inverse()*
        (View.Rotation + Delta*ModelTan).Quaternion()).Rotator();

    const double Blend = FMath::SmoothStep(0.,1.,double(Focus));
    const FVector2D Lag = ModelSway();
    const double MotionWeight = (1.-Blend)*Profile.StepMotion;
    const float Reload = ReloadLeft > 0.f ? FMath::Sin(PI*ReloadLeft/FMath::Max(.001f,Profile.ReloadSeconds)) : 0.f;
    const double Phase = FMath::Min(1.,ShotAge/FMath::Max(.001,ModelInterval+ModelRecovery));
    const double KickWeight = Profile.ModelKick*(1.-Blend)*(bFiring ? 1. : 1.-Phase*Phase);

    View.ModelPosition = FMath::Lerp(Profile.HipPosition,Profile.FocusPosition,Blend);
    View.ModelPosition += (Lean+FVector(0.,BodySway.X,BodySway.Y))*MotionWeight;
    View.ModelPosition += FVector(ModelKickBack(),-.11*Lag.X,-.085*Lag.Y-Reload*16.);
    View.ModelRotation = FMath::Lerp(Profile.HipRotation,Profile.FocusRotation,Blend);
    View.ModelRotation += LeanRotation*MotionWeight + SightPose*SightBlend;
    View.ModelRotation += FRotator(.28*Kick.Y,.6*Kick.X,0.)*KickWeight;
    View.ModelRotation += FRotator(-12.*Reload-.16*Lag.Y,-.20*Lag.X,22.*Reload-.21*Lag.X);
    if (bFiring)
    {
        View.ModelPosition += KickNoise*KickWeight;
        View.ModelRotation += KickRotation*KickWeight;
    }
    return View;
}

void UArcAimComponent::PresentView(const FArcAimView& View, UCameraComponent* Camera, USceneComponent* Model)
{
    if (Camera)
    {
        Camera->bOverrideAspectRatioAxisConstraint = true;
        Camera->AspectRatioAxisConstraint = AspectRatio_MaintainXFOV;
        Camera->SetWorldRotation(View.Rotation);
        Camera->SetFieldOfView(View.WorldFOV);
        Camera->SetEnableFirstPersonFieldOfView(true);
        Camera->SetFirstPersonFieldOfView(View.ModelFOV);
    }
    if (Model) Model->SetRelativeLocationAndRotation(View.ModelPosition,View.ModelRotation);
}
