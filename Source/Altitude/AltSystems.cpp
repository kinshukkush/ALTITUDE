#include "AltSystems.h"

double FAltBattery::ColdFactor(double T) { return FMath::Clamp(1 - 0.009 * FMath::Max(0.0, 20 - T), 0.5, 1.0); }

void FAltBattery::Step(double Dt, double Throttle, double ClimbRate, double AirTempC, double WindSpeed)
{
	// avionics + motor + extra current when climbing or being shaken by wind
	PowerW = 60 + 2300 * FMath::Pow(FMath::Clamp(Throttle, 0.0, 1.0), 1.7) + 22 * FMath::Max(0.0, ClimbRate) + 8 * WindSpeed;
	UsedWh += PowerW * Dt / 3600;
}

double FAltSignal::Target(double D, double Range, double Rock)
{
	const double Free = 1 - FMath::Pow(FMath::Clamp(D / Range, 0.0, 1.0), 1.8);
	return FMath::Clamp(Free * FMath::Exp(-Rock / 700), 0.0, 1.0);
}

void FAltSignal::Step(double Dt, double D, double Rock)
{
	const double To = Target(D, RangeM, Rock);
	Strength = FMath::FInterpTo(Strength, To, Dt, To < Strength ? 1.2 : 2.5);
	LostFor = Strength < 0.10 ? LostFor + Dt : 0;
	if (LostFor > 1.5) Link = EAltLink::Lost;
	else if (Link == EAltLink::Lost) { if (Strength > 0.28) Link = EAltLink::Noisy; } // hold on to "lost" until the link is solid again
	else Link = Strength < 0.45 ? EAltLink::Noisy : EAltLink::Good;
}

void FAltSkim::Step(double Dt, double Clear, double Speed)
{
	if (Clear < 14 && Speed > 24)
	{
		Quiet = 0; Pending += Dt * Combo * (14 - Clear) * Speed * 0.12;
		Combo = FMath::Min(Combo + Dt * 0.35, 8.0);
		return;
	}
	Quiet += Dt;
	if (Pending > 0 && Quiet > 1.2) { Score += Pending; Pending = 0; }
	if (Quiet > 4) Combo = 1;
}
