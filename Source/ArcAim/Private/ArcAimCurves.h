#pragma once

#include "CoreMinimal.h"

namespace ArcAim
{
    // Slopes are in value per unit of time, including for non-uniform keys.
    inline double Hermite(double X, double A, double B, double From, double To, double Leave, double Arrive)
    {
        const double Width = B-A;
        const double T = FMath::Clamp((X-A)/Width, 0., 1.);
        return FMath::CubicInterp(From, Leave*Width, To, Arrive*Width, T);
    }

    struct FKeyPoint { double Time, Value, Slope; };
    template <size_t N>
    double Sample(const FKeyPoint (&Keys)[N], double X)
    {
        for (size_t Index = 1; Index < N; ++Index)
        {
            const auto& A = Keys[Index-1];
            const auto& B = Keys[Index];
            if (X <= B.Time) return Hermite(X,A.Time,B.Time,A.Value,B.Value,A.Slope,B.Slope);
        }
        return Keys[N-1].Value;
    }

    inline double Next(uint32& State)
    {
        // Mulberry32. All arithmetic wraps at 32 bits, including the two products.
        uint32 Value = State += 0x6d2b79f5u;
        Value = (Value ^ (Value >> 15)) * (Value | 1u);
        Value ^= Value + (Value ^ (Value >> 7)) * (Value | 61u);
        return double(Value ^ (Value >> 14)) / 4294967296.;
    }
}
