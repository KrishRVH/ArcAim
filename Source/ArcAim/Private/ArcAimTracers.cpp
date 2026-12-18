#include "ArcAimShots.h"
#include "ArcAimComponent.h"
#include "Camera/CameraComponent.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "GlobalRenderResources.h"

bool UArcAimComponent::PlaceTracer(FArcTracer& T, FVector Muzzle) const
{
    const FVector BeamAxis = (T.AimPoint-Muzzle).GetSafeNormal();
    T.From = Muzzle+BeamAxis*FArcTracerPool::ForwardOffset;
    T.To = T.bOpen ? T.From+BeamAxis*FArcTracerPool::BeamLength : T.AimPoint;
    const double Length = FVector::DotProduct(T.To-T.From,BeamAxis);
    const UWorld* World = GetWorld();
    const bool Blocked = MuzzleBlocked.IsBound() ? MuzzleBlocked.Execute(Muzzle,T.From) :
        World && World->LineTraceTestByChannel(Muzzle,T.From,ECC_Visibility,
            FCollisionQueryParams(SCENE_QUERY_STAT(ArcAimMuzzle),true,GetOwner()));
    T.Duration = T.Life = Blocked || Length <= 0. ? 0.f :
        float(FMath::Min(double(FArcTracerPool::Span),Length/FArcTracerPool::Speed));
    return T.Life > 0.f;
}

FArcTracer& FArcTracerPool::Launch(const FVector& From, const FVector& To, float Stability, int64 Tick, float Delay)
{
    FArcTracer& T = Items[Next];
    Next = (Next+1)%Size;
    T = {};
    T.From = From;
    T.To = To;
    T.Delay = Delay;
    T.Life = T.Duration = FMath::Min(Span,float(FVector::Distance(From,To)/Speed));
    constexpr float Cycle[] = {1.f,.1f,.02f,.02f};
    T.Intensity = Cycle[FMath::Max(0,FMath::FloorToInt(Stability))%4];
    uint32 Hash = (uint32(Tick)*64u*2654435761u) ^ 2135587861u;
    Hash = (Hash ^ (Hash >> 15))*2246822507u;
    Hash = (Hash ^ (Hash >> 13))*3266489909u;
    Hash ^= Hash >> 16;
    T.Alpha = float(.8+.2*Hash/4294967296.);
    return T;
}

void FArcTracerPool::Advance(float Seconds)
{
    if (!(Seconds > 0.f)) return;
    for (auto& T : Items)
    {
        // Birth is on the first rendered frame after the delay, even at low frame rates.
        if (T.Delay > 0.f) T.Delay = FMath::Max(0.f,T.Delay-Seconds);
        else T.Life = FMath::Max(0.f,T.Life-Seconds);
    }
}

void FArcTracerPool::Clear()
{
    for (auto& T : Items) T = {};
    Next = 0;
}

int32 FArcTracerPool::Live() const
{
    int32 Count = 0;
    for (const auto& T : Items) Count += T.Life > 0.f;
    return Count;
}

bool FArcTracerPool::Segment(const FArcTracer& T, float& Tail, float& Head, float& Heat)
{
    if (T.Life <= 0.f || T.Duration <= 0.f || T.Delay > 0.f) return false;
    Tail = FMath::Clamp(1.f-T.Life/T.Duration,0.f,1.f);
    Head = 1.f;
    Heat = 1.f - (T.Duration-T.Life)/.6f;
    return Tail < Head;
}

FVector FArcTracerPool::ProjectMuzzle(const UCameraComponent* Camera, const USceneComponent* Muzzle)
{
    if (!Muzzle) return Camera ? Camera->GetComponentLocation() : FVector::ZeroVector;
    if (!Camera) return Muzzle->GetComponentLocation();
    const FTransform View = Camera->GetComponentTransform();
    const FVector Local = View.InverseTransformPositionNoScale(Muzzle->GetComponentLocation());
    const double Scale = Camera->bEnableFirstPersonScale ? Camera->FirstPersonScale : 1.;
    const double Lens = Camera->bEnableFirstPersonFieldOfView ?
        FMath::Tan(FMath::DegreesToRadians(Camera->FieldOfView*.5)) /
        FMath::Tan(FMath::DegreesToRadians(FMath::Max(1.f,Camera->FirstPersonFieldOfView)*.5)) : 1.;
    const double Depth = FMath::Max(4.,Local.X*Scale);
    const double Radial = Depth*Lens/FMath::Max(1.,Local.X);
    return View.TransformPositionNoScale(FVector(Depth,Local.Y*Radial,Local.Z*Radial));
}

namespace ArcAim
{
    // Evaluate an original radial falloff on a projected ribbon, without a material or texture asset.
    // Canvas lines discard opacity. Additive triangles retain the per-round intensity and depth taper.
    static FLinearColor Light(double U, double V, double Opacity, float Heat)
    {
        const double Gradient = FMath::Pow(FMath::Max(0.,FMath::Cos(V*UE_DOUBLE_PI*.5)),3.6);
        const double Gain = FMath::Pow(10.*U,.8);
        const double Energy = Gradient*FMath::Min(1.,Gain*Gradient*Opacity);
        const auto Channel = [Energy,Heat](double Hot)
        {
            return float(1.-FMath::Exp(-Energy*FMath::Lerp(1.,Hot,double(Heat))));
        };
        return FLinearColor(Channel(15.),Channel(3.),Channel(.3),1.f);
    }

    struct FBeamPoint
    {
        FVector2D Position;
        FLinearColor Color;
    };

    static void Triangle(TArray<FCanvasUVTri>& Out, const FBeamPoint& A, const FBeamPoint& B, const FBeamPoint& C)
    {
        auto& Tri = Out.AddDefaulted_GetRef();
        Tri.V0_Pos = A.Position;
        Tri.V1_Pos = B.Position;
        Tri.V2_Pos = C.Position;
        Tri.V0_UV = Tri.V1_UV = Tri.V2_UV = FVector2D::ZeroVector;
        Tri.V0_Color = A.Color;
        Tri.V1_Color = B.Color;
        Tri.V2_Color = C.Color;
    }
}

void FArcTracerPool::Draw(UCanvas* Canvas) const
{
    if (!Canvas || !Canvas->SceneView || !GWhiteTexture || !Live()) return;
    // Project a 4 cm wide strip facing the camera. Most of the screen length lies near the muzzle.
    constexpr double Along[] = {0.,.0025,.01,.025,.05,.1,.24,.5,1.};
    constexpr double Across[] = {-1.,-.75,-.5,-.25,0.,.25,.5,.75,1.};
    FCanvasTriangleItem Item(FVector2D::ZeroVector,FVector2D::ZeroVector,FVector2D::ZeroVector,GWhiteTexture);
    Item.BlendMode = SE_BLEND_Additive;
    Item.TriangleList.Reset(2*(UE_ARRAY_COUNT(Along)-1)*(UE_ARRAY_COUNT(Across)-1));
    for (const auto& T : Items)
    {
        float Tail, Head, Heat;
        if (!Segment(T,Tail,Head,Heat)) continue;
        const FVector Start = FMath::Lerp(T.From,T.To,Tail);
        const FVector A = Canvas->Project(Start), B = Canvas->Project(T.To);
        if (A.Z <= 0. || B.Z <= 0.) continue;
        FVector Origin, Ray;
        Canvas->Deproject(FVector2D(A),Origin,Ray);
        const FVector Width = FVector::CrossProduct(T.To-Start,Ray).GetSafeNormal()*HalfWidth;
        if (Width.IsNearlyZero()) continue;
        ArcAim::FBeamPoint Rows[2][UE_ARRAY_COUNT(Across)];
        for (int32 I = 0; I < UE_ARRAY_COUNT(Along); ++I)
        {
            const FVector Center = FMath::Lerp(Start,T.To,Along[I]);
            const FVector2D Min(Canvas->Project(Center-Width)), Max(Canvas->Project(Center+Width));
            auto& Row = Rows[I%2];
            auto& Prev = Rows[1-I%2];
            for (int32 J = 0; J < UE_ARRAY_COUNT(Across); ++J)
            {
                Row[J] = { FMath::Lerp(Min,Max,.5+.5*Across[J]), ArcAim::Light(Along[I],Across[J],T.Alpha*T.Intensity,Heat) };
                if (I && J)
                {
                    ArcAim::Triangle(Item.TriangleList,Prev[J-1],Prev[J],Row[J]);
                    ArcAim::Triangle(Item.TriangleList,Prev[J-1],Row[J],Row[J-1]);
                }
            }
        }
    }
    if (!Item.TriangleList.IsEmpty()) Canvas->DrawItem(Item);
}

void UArcAimComponent::DrawTracers(UCanvas* Canvas, UCameraComponent* Camera, USceneComponent* Muzzle)
{
    if (!bTracers || !Canvas) return;
    for (auto& T : Tracers.Items)
    {
        if (!T.bNeedsMuzzle || T.Delay > 0.f) continue;
        // Birth is one simulation tick after firing. Sample the visible model once, then leave
        // the beam fixed in world space when the player turns or moves.
        T.bNeedsMuzzle = false;
        if (Camera && Muzzle && T.Life == T.Duration) PlaceTracer(T,FArcTracerPool::ProjectMuzzle(Camera,Muzzle));
    }
    Tracers.Draw(Canvas);
}
