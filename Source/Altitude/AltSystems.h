#pragma once
#include "CoreMinimal.h"

// Battery, radio link and near-miss scoring. Plain structs, so the tests can run them without a level.

struct ALTITUDE_API FAltBattery
{
	double CapacityWh = 210, UsedWh = 0;
	double PowerW = 0;
	void Step(double Dt, double Throttle, double ClimbRate, double AirTempC, double WindSpeed);
	static double ColdFactor(double AirTempC); // share of the rated capacity left in the cold
	double Left(double AirTempC) const { return FMath::Clamp(1 - UsedWh / (CapacityWh * ColdFactor(AirTempC)), 0.0, 1.0); }
	double PowerAvailable(double AirTempC) const { const double L = Left(AirTempC); return L <= 0 ? 0 : FMath::Clamp(0.55 + L * 4.5, 0.0, 1.0); }
};

enum class EAltLink : uint8 { Good, Noisy, Lost };

struct ALTITUDE_API FAltSignal
{
	double RangeM = 6500, Strength = 1, LostFor = 0;
	EAltLink Link = EAltLink::Good;
	static double Target(double DistanceM, double RangeM, double RockM); // rock between the drone and the antenna, metres
	void Step(double Dt, double DistanceM, double RockM);
};

struct ALTITUDE_API FAltSkim
{
	double Score = 0, Combo = 1, Quiet = 0, Pending = 0;
	void Step(double Dt, double ClearanceM, double Speed);
	void Break() { Pending = 0; Combo = 1; Quiet = 0; }
};
