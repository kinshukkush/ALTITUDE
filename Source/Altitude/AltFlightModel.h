#pragma once
#include "CoreMinimal.h"

// Delta-wing flight physics in SI units, with no engine objects, so it can be tested on its own.
// Vectors use Unreal's axes (X forward, Y right, Z up). Rates: P roll right, Q nose up, R nose right.

struct FAltAirframe
{
	double Mass = 40, WingArea = 3.2, Span = 2.57, Chord = 1.6;
	double Ix = 8, Iy = 22, Iz = 28;
	double StaticThrust = 260, ThrustZeroSpeed = 95; // newtons, m/s
	double CL0 = 0.04, CLa = 2.6, StallAngle = 0.42, StallSharpness = 40;
	double CD0 = 0.022, InducedK = 0.193, CYb = -0.5;
	double Clb = -0.06, Clp = -0.35, Clda = 0.12;
	double Cm0 = 0.008, Cma = -0.30, Cmq = -1.8, Cmde = 0.32;
	double Cnb = 0.09, Cnr = -0.30, Cndr = 0.05;
};

struct FAltControls
{
	double Roll = 0, Pitch = 0, Yaw = 0, Throttle = 0.5; // -1..1, throttle 0..1
	bool bAssisted = true;
};

// What damage has taken away: 0 is intact, 1 is destroyed.
struct FAltDamage
{
	double LeftWing = 0, RightWing = 0, Motor = 0;
	double Total() const { return FMath::Clamp((LeftWing + RightWing + Motor) / 1.5, 0.0, 1.0); }
};

// Four ducted rotors that can only push along the body's up axis: to move, the whole drone has to lean.
struct FAltRotorFrame
{
	double Mass = 34, ThrustToWeight = 2.6;             // at sea level
	double DragArea = 0.30;                             // m2
	double MaxTilt = 0.60, Forward = 21, Side = 15, Climb = 9, Sink = 7, YawRate = 3.0; // rad, m/s, rad/s
};
struct FAltRotorControls { double Forward = 0, Right = 0, Up = 0, YawTo = 0; bool bAssisted = true; }; // -1..1 and a heading in radians

struct ALTITUDE_API FAltFlightState
{
	FVector Pos = FVector::ZeroVector, Vel = FVector(35, 0, 0); // metres, m/s, world
	FQuat Rot = FQuat::Identity;
	double P = 0, Q = 0, R = 0;                  // rad/s
	double Elevator = 0, Aileron = 0, Rudder = 0; // actual surface positions, -1..1
	double PitchTrim = 0;
	// read-outs
	double Airspeed = 0, Alpha = 0, Beta = 0, LoadFactor = 1, Density = 1.225, Thrust = 0;
	bool bStalled = false;

	void Step(double Dt, const FAltAirframe& A, const FAltControls& C, const FAltDamage& D, const FVector& Wind, double AltitudeM, double PowerAvailable);
	// One step of the rotor drone. Assisted holds position when the sticks are let go; manual only holds height. Returns the share of full thrust in use.
	double StepRotor(double Dt, const FAltRotorFrame& A, const FAltRotorControls& C, const FAltDamage& D, const FVector& Wind, double AltitudeM, double PowerAvailable);
	double Bank() const;       // radians, right wing down is positive
	double ClimbAngle() const; // radians
};

namespace AltAir
{
	// International Standard Atmosphere, lower layer.
	ALTITUDE_API double Density(double AltitudeM);
	ALTITUDE_API double TemperatureC(double AltitudeM);
	ALTITUDE_API double LiftCoefficient(const FAltAirframe& A, double Alpha);
	ALTITUDE_API double StallSpeed(const FAltAirframe& A, double Rho);
}
