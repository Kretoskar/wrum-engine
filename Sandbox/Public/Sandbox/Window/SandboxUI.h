#pragma once

#include "WrumCore/Physics/ParticleSystem.h"
#include "WrumCore/Window/UI.h"

namespace Sandbox
{
    class SandboxUI : public Wrum::UI
    {
    public:
        enum class RagdollAction { None, Drop, Toss, Reset };

        bool ShowRagdoll = true;
        RagdollAction Action = RagdollAction::None;
        Wrum::ParticleSolver Solver = Wrum::ParticleSolver::XPBD;
        bool ResetCloth = false;

    protected:
        void CreateLoggerWidget();
        void CreateStatsWidget();
        virtual void CreateWidgets() override;
    };
}
