#include "PCH.h"
#include "ParticleSolvers.h"

#include <cmath>

namespace Wrum
{
    void SolveXPBD(ParticleSystem& s, u32 iterations)
    {
        ParticlePosition* positions = s.PredictedPositions;

        // Gauss-Seidel projection. Accumulate multipliers only within this step.
        for (u32 k = 0; k < iterations; ++k)
        {
            for (u32 i = 0; i < s.DistanceCount; ++i)
            {
                DistanceConstraint& c = s.Distances[i];
                ParticlePosition& a = positions[c.A];
                ParticlePosition& b = positions[c.B];
                float x = a.P.x - b.P.x;
                float y = a.P.y - b.P.y;
                float z = a.P.z - b.P.z;
                float length = std::sqrt(x*x + y*y + z*z);
                if (k == 0)
                    c.Lambda = 0.0f;
                if (length < 1e-8f)
                {
                    // Coincident endpoints have no unique gradient.
                    x = 1.0f;
                    y = z = length = 0.0f;
                }
                const float dl = (c.RestLength - length - c.Alpha * c.Lambda) * c.InvDenominator;
                c.Lambda += dl;
                const float scale = length > 0.0f ? dl / length : dl;
                const float wa = a.InvMass * scale;
                const float wb = b.InvMass * scale;
                a.P.x += wa * x;
                a.P.y += wa * y;
                a.P.z += wa * z;
                b.P.x -= wb * x;
                b.P.y -= wb * y;
                b.P.z -= wb * z;
            }
        }
    }
}
