#include "ArcAimComponent.h"

#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerInput.h"
#include "InputCoreTypes.h"
#include "Modules/ModuleManager.h"

IMPLEMENT_MODULE(FDefaultModuleImpl, ArcAim)

FArcAimProfile UArcAimComponent::VandalStyle() { return FArcAimProfile(); }

void UArcAimComponent::BeginPlay()
{
    Super::BeginPlay();
    ResetAim();
}

void UArcAimComponent::ResetAim(int32 Seed)
{
    SeedState = uint32(Seed);
    Ammo = FMath::Max(Profile.Capacity, 1);
    Spare = FMath::Max(Profile.Reserve, 0);
    Ticks = ReloadUntil = ReloadDisplayTick = 0;
    Remainder = NextFire = 0.;
    Focus = ReloadLeft = WorldBlend = ZoomStart = ModelStart = SightBlend = 0.f;
    ZoomPhase = 1.f;
    bZoom = bRequestedFocus = bBufferedFocus = false;
    bPendingReload = bHeld = bPendingFire = bReleaseBeforePress = bTriggerDown = false;
    PendingCounts = PressCounts = FVector2D::ZeroVector;
    Start = Target = Current = {};
    ShotAge = 100.;
    Interval = Recovery = Bank = TurnLeft = 0.;
    Direction = PitchScale = YawScale = 1.;
    Spread = Profile.BaseSpread;
    Chain = 0;
    StridePhase = 0.f;
    BodySway = FVector2D::ZeroVector;
    Lean = KickNoise = FVector::ZeroVector;
    LeanRotation = KickRotation = FRotator::ZeroRotator;
    KickHeld = ModelInterval = ModelKernel = ModelRecovery = 0.;
    ModelStartLevel = ModelTargetLevel = ModelBank = 0.;
    bFiring = false;
    Fast = Slow = FFollow{};
    ResetMovement(Motion.Feet);
    Tally.Reset();
    Tracers.Clear();
    RecentShots.Reset();
}

FArcPlayerInput UArcAimComponent::ReadInput(APlayerController* Controller)
{
    FArcPlayerInput Input;
    if (!Controller || !Controller->PlayerInput) return Input;
    const auto Held = [Controller](FKey Key){ return Controller->IsInputKeyDown(Key); };
    const auto Pressed = [Controller](FKey Key){ return Controller->WasInputKeyJustPressed(Key); };
    Input.Move = FVector2D(Held(EKeys::W)-Held(EKeys::S), Held(EKeys::D)-Held(EKeys::A));
    Input.MouseCounts = FVector2D(Controller->PlayerInput->GetRawKeyValue(EKeys::MouseX),
                                  Controller->PlayerInput->GetRawKeyValue(EKeys::MouseY));
    Input.bWalk = Held(EKeys::LeftShift) || Held(EKeys::RightShift);
    Input.bCrouch = Held(EKeys::LeftControl) || Held(EKeys::RightControl);
    Input.bJumpPressed = Pressed(EKeys::SpaceBar);
    Input.bFireHeld = Held(EKeys::LeftMouseButton);
    Input.bFirePressed = Pressed(EKeys::LeftMouseButton);
    Input.bFocusHeld = Held(EKeys::RightMouseButton);
    Input.bFocusPressed = Pressed(EKeys::RightMouseButton);
    Input.bReloadPressed = Pressed(EKeys::R);
    return Input;
}

int32 UArcAimComponent::ConsumeTicks(float Seconds, int32 Limit)
{
    // Preserve the fractional tick even when a render stall exceeds the catch-up budget.
    const double Total = Remainder + Seconds / TickSeconds;
    const double Whole = FMath::FloorToDouble(Total + 1.e-7);
    Remainder = FMath::Max(0., Total - Whole);
    Tracers.Advance(Seconds);
    return int32(FMath::Min(Whole, double(Limit)));
}

void UArcAimComponent::ReleaseFocus()
{
    bRequestedFocus = bBufferedFocus = false;
    SetZoom(false);
}

void UArcAimComponent::SetZoom(bool bActive)
{
    if (bActive == bZoom) return;
    ZoomStart = WorldBlend;
    ModelStart = Focus;
    ZoomPhase = 0.f;
    bZoom = bActive;
}

void UArcAimComponent::UpdateLens(float Seconds)
{
    const float Duration = bZoom ? Profile.ZoomSeconds : Profile.UnzoomSeconds;
    ZoomPhase = FMath::Min(1.f, ZoomPhase + Seconds/FMath::Max(.001f, Duration));
    const float Hold = bZoom ? FMath::Clamp(Profile.ZoomInHoldFraction,0.f,.99f) : 0.f;
    const float Travel = FMath::Clamp((ZoomPhase-Hold)/(1.f-Hold),0.f,1.f);
    Focus = FMath::Lerp(ModelStart,bZoom ? 1.f : 0.f,ZoomPhase);
    WorldBlend = FMath::Lerp(ZoomStart,bZoom ? 1.f : 0.f,Travel);
    // The projected sight follows its own constant-speed animation, including reversals.
    SightBlend = FMath::Clamp(SightBlend + (bZoom ? Seconds : -Seconds) /
        FMath::Max(.001f, Duration + .000251f), 0.f, 1.f);
}

float UArcAimComponent::MaxMoveSpeed() const
{
    return Profile.MoveSpeed * (bZoom ? Profile.FocusMoveScale : 1.f);
}

void UArcAimComponent::BeginReload()
{
    if (ReloadUntil || Ammo >= Profile.Capacity || (Spare <= 0 && !Profile.bTrainingReserve)) return;
    const int32 Duration = FMath::Max(1, FMath::CeilToInt(Profile.ReloadSeconds / TickSeconds));
    ReloadUntil = Ticks + Duration;
    ReloadDisplayTick = Ticks + FMath::Clamp(FMath::CeilToInt(Profile.ReloadDisplaySeconds / TickSeconds), 0, Duration);
    ReloadLeft = float((ReloadUntil - Ticks) * TickSeconds);
    ReleaseFocus();
}

int32 UArcAimComponent::ReloadRounds() const
{
    const int32 Missing = FMath::Max(0,Profile.Capacity-Ammo);
    return Profile.bTrainingReserve ? Missing : FMath::Min(Missing,Spare);
}

void UArcAimComponent::GetAmmoReadout(int32& Magazine, int32& Reserve) const
{
    const int32 Count = ReloadUntil && Ticks >= ReloadDisplayTick ? ReloadRounds() : 0;
    Magazine = Ammo + Count;
    Reserve = Profile.bTrainingReserve ? Spare : Spare - Count;
}

void UArcAimComponent::UpdateReload()
{
    if (!ReloadUntil) return;
    ReloadLeft = float((ReloadUntil - Ticks) * TickSeconds);
    if (Ticks < ReloadUntil) return;
    const int32 Count = ReloadRounds();
    Ammo += Count;
    if (!Profile.bTrainingReserve) Spare -= Count;
    ReloadUntil = ReloadDisplayTick = 0;
    ReloadLeft = 0.f;
    if (bBufferedFocus) bRequestedFocus = true;
    bBufferedFocus = false;
}

FRotator UArcAimComponent::AdvancePlayer(float Seconds, FRotator BaseAim,
    const FArcPlayerInput& Input, TArray<FArcAimPulse>& Pulses)
{
    Pulses.Reset();
    if (!(Seconds > 0.f) || !FMath::IsFinite(Seconds)) return BaseAim;
    if (FocusMode == EArcFocusMode::Hold)
    {
        bRequestedFocus = Input.bFocusHeld;
        bBufferedFocus = false;
    }
    else if (Input.bFocusPressed)
    {
        if (!ReloadUntil) bRequestedFocus = !bRequestedFocus;
        else if (ReloadLeft <= .25f) bBufferedFocus = true;
    }
    bPendingJump |= Input.bJumpPressed;
    bPendingReload |= Input.bReloadPressed;
    PendingCounts += Input.MouseCounts;
    if (!bPendingFire && (Input.bFirePressed || (Input.bFireHeld && !bTriggerDown)))
    {
        // Preserve the angle at the click when several mouse samples arrive before the next tick.
        PressCounts = PendingCounts;
        bPendingFire = true;
        bReleaseBeforePress = bHeld;
    }
    bTriggerDown = Input.bFireHeld;

    int32 TapTicks = 0;
    const int32 Steps = ConsumeTicks(Seconds, 8);
    for (int32 Index = 0; Index < Steps; ++Index)
    {
        if (FocusMode == EArcFocusMode::Hold) bRequestedFocus = Input.bFocusHeld;
        SetZoom(bRequestedFocus && !ReloadUntil);
        const FVector2D Raw = bPendingFire ? PressCounts : PendingCounts;
        const FVector2D Counts(FMath::FloorToDouble(Raw.X+.5),-FMath::FloorToDouble(-Raw.Y+.5));
        PendingCounts -= Counts;
        if (bPendingFire) PressCounts -= Counts;
        const FRotator Old = BaseAim;
        BaseAim = Turn(BaseAim,Counts,bZoom);
        const auto Delta = (BaseAim-Old).GetNormalized();
        const FVector2D Travel = FVector2D(Delta.Yaw,Delta.Pitch)*Profile.ModelLag;
        Fast.Tick(Travel,600.,.75);
        Slow.Tick(Travel,220.,.68);

        FArcAimFrame Frame;
        if (bReleaseBeforePress)
        {
            bReleaseBeforePress = false;
        }
        else
        {
            // A short press can span up to seven catch-up ticks, never the next render frame.
            if (bPendingFire && !Input.bFireHeld) TapTicks = 7;
            Frame.bTrigger = Input.bFireHeld || bPendingFire || TapTicks > 0;
            bPendingFire = false;
            if (TapTicks > 0) --TapTicks;
        }
        SimulateTick(BaseAim,Frame,&Input,Pulses);
    }
    return BaseAim;
}

void UArcAimComponent::AdvanceAim(float Seconds, const FArcAimFrame& Frame, TArray<FArcAimPulse>& Pulses)
{
    Pulses.Reset();
    if (!(Seconds > 0.f) || !FMath::IsFinite(Seconds)) return;
    bPendingReload |= Frame.bReload;
    bPendingFire |= Frame.bTrigger && !bHeld;
    // Manual feeds also support offline sampling of whole magazines and reloads.
    const int32 Steps = ConsumeTicks(Seconds, 4096);
    for (int32 Index = 0; Index < Steps; ++Index) SimulateTick(FRotator::ZeroRotator, Frame, nullptr, Pulses);
}

void UArcAimComponent::SimulateTick(FRotator Base, FArcAimFrame Frame, const FArcPlayerInput* Input,
    TArray<FArcAimPulse>& Pulses)
{
    if (bPendingReload) BeginReload();
    bPendingReload = false;
    ++Ticks;
    UpdateReload();
    if (!Input)
    {
        bRequestedFocus = Frame.bFocus;
        SetZoom(bRequestedFocus && !ReloadUntil);
    }
    UpdateLens(TickSeconds);
    if (Input) StepMovement(*Input, Base.Yaw, Frame);
    if (bWasAirborne && !Frame.bAirborne) LandingTick = Ticks;
    bWasAirborne = Frame.bAirborne;

    // Movement error sees the previous stability index. The shot sees the updated recoil.
    UpdateAccuracy(Frame);
    StepRecoil();
    const bool bTrigger = Frame.bTrigger || (!Input && bPendingFire);
    const bool bWanted = bTrigger && (Profile.bAutomatic || !bHeld);
    if (!Input) bPendingFire = false;
    bHeld = bTrigger;
    bool bFired = false;
    if (bWanted && Ticks + 1.e-7 >= NextFire)
    {
        const double Rate = FMath::Clamp(double(bZoom ? Profile.FocusRate : Profile.Rate), .1, 100.);
        // Carry the sub-tick part of each deadline while held. Start a new clock after a pause.
        NextFire = (NextFire > Ticks - 1. + 1.e-7 ? NextFire : double(Ticks)) + 1. / (TickSeconds*Rate);
        if (Ammo > 0 && !ReloadUntil)
        {
            const double Kernel = FMath::Max(1., FMath::CeilToDouble(NextFire - 1.e-6) - Ticks);
            Pulses.Add(Fire(Base, Kernel * TickSeconds));
            bFired = true;
            if (--Ammo == 0 && Profile.bAutoReload) BeginReload();
        }
    }
    if (bFired && !bFiring) KickHeld = 0.;
    else if (bFiring) KickHeld += TickSeconds;
    bFiring = (bFiring || bFired) && bTrigger && !ReloadUntil && ShotAge <= ModelInterval + 2.*TickSeconds;
    StepBody(Frame, TickSeconds);
}
