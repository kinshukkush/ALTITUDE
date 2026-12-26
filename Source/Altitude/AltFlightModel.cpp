#include "AltFlightModel.h"

static constexpr double G0 = 9.80665;

double AltAir::TemperatureC(double H) { return 15.0 - 0.0065 * FMath::Clamp(H, 0.0, 11000.0); }
double AltAir::Density(double H) { return 1.225 * FMath::Pow((TemperatureC(H) + 273.15) / 288.15, 4.2559); }

// Share of the wing that has let go: 0 attached, 1 fully stalled (Beard and McLain's blending function).
static double Separation(const FAltAirframe& A, double Alpha)
{
	const double N = FMath::Exp(FMath::Min(-A.StallSharpness * (Alpha - A.StallAngle), 60.0)), M = FMath::Exp(FMath::Min(A.StallSharpness * (Alpha + A.StallAngle), 60.0));
	return (1 + N + M) / ((1 + N) * (1 + M));
}

double AltAir::LiftCoefficient(const FAltAirframe& A, double Alpha)
{
	const double S = Separation(A, Alpha), Sn = FMath::Sin(Alpha);
	return (1 - S) * (A.CL0 + A.CLa * Alpha) + S * 2 * FMath::Sign(Alpha) * Sn * Sn * FMath::Cos(Alpha);
}

double AltAir::StallSpeed(const FAltAirframe& A, double Rho)
{
	double Best = 0;
	for (double X = 0; X < 0.8; X += 0.005) Best = FMath::Max(Best, LiftCoefficient(A, X));
	return FMath::Sqrt(2 * A.Mass * G0 / (Rho * A.WingArea * Best));
}

double FAltFlightState::Bank() const
{
	const FVector Rt = Rot.GetRightVector(), Up = Rot.GetUpVector();
	return FMath::Atan2(-Rt.Z, Up.Z);
}

double FAltFlightState::ClimbAngle() const { return Vel.SizeSquared() < 1 ? 0 : FMath::Asin(FMath::Clamp(Vel.Z / Vel.Size(), -1.0, 1.0)); }

void FAltFlightState::Step(double Dt, const FAltAirframe& A, const FAltControls& C, const FAltDamage& D, const FVector& Wind, double AltitudeM, double PowerAvailable)
{
	Density = AltAir::Density(AltitudeM);
	const FVector Air = Rot.UnrotateVector(Vel - Wind);
	Airspeed = FMath::Max(Air.Size(), 0.5);
	Alpha = FMath::Atan2(-Air.Z, Air.X);
	Beta = FMath::Asin(FMath::Clamp(Air.Y / Airspeed, -1.0, 1.0));
	const double Sep = Separation(A, Alpha), Qbar = 0.5 * Density * Airspeed * Airspeed, QS = Qbar * A.WingArea;
	bStalled = Sep > 0.5 && Airspeed > 3;

	// Pilot or autopilot to surface demand. Gains fall as air pressure rises, so the feel stays even with speed.
	const double Sched = FMath::Clamp(700.0 / FMath::Max(Qbar, 60.0), 0.35, 3.0);
	double De, Da, Dr;
	if (C.bAssisted)
	{
		const double B = Bank(), Speed = FMath::Max(Airspeed, 12.0);
		const double PCmd = FMath::Clamp(3.2 * (C.Roll * 1.15 - B), -2.6, 2.6);
		const double TurnQ = G0 / Speed * FMath::Tan(FMath::Clamp(B, -1.2, 1.2)) * FMath::Sin(B);
		double QCmd = 1.8 * (C.Pitch * 0.62 - ClimbAngle()) * FMath::Max(FMath::Cos(B), 0.2) + TurnQ;
		QCmd = FMath::Min(QCmd, 4.0 * (0.33 - Alpha)); // stall protection
		QCmd = FMath::Max(QCmd, 4.0 * (-0.18 - Alpha));
		Da = Sched * 0.45 * (PCmd - P);
		PitchTrim = FMath::Clamp(PitchTrim + Sched * 1.2 * (QCmd - Q) * Dt, -0.7, 0.7);
		De = PitchTrim + Sched * 0.9 * (QCmd - Q);
		Dr = C.Yaw * 0.8 + 1.5 * Beta - 0.2 * R;
	}
	else
	{
		PitchTrim = FMath::FInterpTo(PitchTrim, 0.12, Dt, 0.5);
		De = PitchTrim + C.Pitch * 0.75 - 0.10 * Q; Da = C.Roll * 0.8 - 0.05 * P; Dr = C.Yaw;
	}
	auto Servo = [Dt](double& X, double To) { X += FMath::Clamp(FMath::Clamp(To, -1.0, 1.0) - X, -8 * Dt, 8 * Dt); };
	Servo(Elevator, De); Servo(Aileron, Da); Servo(Rudder, Dr);

	// Forces in body axes. Each wing loses lift and gains drag with its own damage.
	const double LossL = D.LeftWing * 0.45, LossR = D.RightWing * 0.45, Lost = (LossL + LossR) * 0.5;
	const double CL = AltAir::LiftCoefficient(A, Alpha) * (1 - Lost), Sn = FMath::Sin(Alpha), Cs = FMath::Cos(Alpha);
	const double CD = (1 - Sep) * (A.CD0 + A.InducedK * CL * CL) + Sep * (0.1 + 1.8 * Sn * Sn) + 0.06 * (D.LeftWing + D.RightWing) + 0.4 * Beta * Beta;
	const double RhoRatio = Density / 1.225;
	Thrust = A.StaticThrust * FMath::Clamp(C.Throttle, 0.0, 1.0) * PowerAvailable * (1 - 0.8 * D.Motor) * FMath::Pow(RhoRatio, 0.8) * FMath::Max(0.0, 1 - FMath::Max(Air.X, 0.0) / A.ThrustZeroSpeed);
	FVector F = Air / Airspeed * (-CD * QS) + FVector(Sn, 0, Cs) * (CL * QS) + FVector(Thrust, A.CYb * Beta * QS, 0);
	LoadFactor = F.Z / (A.Mass * G0);
	Vel += (Rot.RotateVector(F) / A.Mass - FVector(0, 0, G0)) * Dt;

	// Moments. Controls go soft in the stall and one wing drops.
	const double Ph = P * A.Span / (2 * Airspeed), Qh = Q * A.Chord / (2 * Airspeed), Rh = R * A.Span / (2 * Airspeed), Hold = 1 - 0.65 * Sep;
	const double Drop = Sep * 0.02 * FMath::Sin(Pos.X * 0.05 + Pos.Y * 0.07) * FMath::Sign(Alpha);
	const double Ml = QS * A.Span * (A.Clb * Beta + A.Clp * Ph + A.Clda * Aileron * Hold * (1 - Lost) + (LossL - LossR) * -0.12 * CL + Drop);
	const double Mm = QS * A.Chord * (A.Cm0 + A.Cma * FMath::Sin(Alpha) + A.Cmq * Qh + A.Cmde * Elevator * Hold * (1 - Lost));
	const double Mn = QS * A.Span * (A.Cnb * Beta + A.Cnr * Rh + A.Cndr * Rudder * Hold + (D.RightWing - D.LeftWing) * 0.006);
	const double Pd = (Ml + (A.Iy - A.Iz) * Q * R) / A.Ix, Qd = (Mm + (A.Iz - A.Ix) * P * R) / A.Iy, Rd = (Mn + (A.Ix - A.Iy) * P * Q) / A.Iz;
	P = FMath::Clamp(P + Pd * Dt, -12.0, 12.0); Q = FMath::Clamp(Q + Qd * Dt, -8.0, 8.0); R = FMath::Clamp(R + Rd * Dt, -8.0, 8.0);
	Rot = (Rot * FRotator(FMath::RadiansToDegrees(Q * Dt), FMath::RadiansToDegrees(R * Dt), FMath::RadiansToDegrees(P * Dt)).Quaternion()).GetNormalized();
	Pos += Vel * Dt;
}

double FAltFlightState::StepRotor(double Dt, const FAltRotorFrame& A, const FAltRotorControls& C, const FAltDamage& D, const FVector& Wind, double AltitudeM, double PowerAvailable)
{
	Density = AltAir::Density(AltitudeM); const FVector Air = Vel - Wind; Airspeed = Air.Size(); Alpha = Beta = 0; bStalled = false;
	const double Hurt = (D.LeftWing + D.RightWing) * 0.5, Most = A.Mass * G0 * A.ThrustToWeight * FMath::Pow(Density / 1.225, 0.8) * PowerAvailable * (1 - 0.45 * Hurt) * (1 - 0.8 * D.Motor);
	const FVector Nose = Rot.GetForwardVector(); const double Yaw = FMath::Atan2(Nose.Y, Nose.X); const FVector Fwd(FMath::Cos(Yaw), FMath::Sin(Yaw), 0), Rt(-Fwd.Y, Fwd.X, 0), Drag = Air * Airspeed * (-0.5 * Density * A.DragArea);
	// what acceleration the pilot is asking for
	FVector Want; const double Vz = C.Up > 0 ? C.Up * A.Climb : C.Up * A.Sink;
	if (C.bAssisted) { const FVector Goal = Fwd * C.Forward * (C.Forward > 0 ? A.Forward : A.Side) + Rt * C.Right * A.Side; Want = ((Goal - FVector(Vel.X, Vel.Y, 0)) * 1.9).GetClampedToMaxSize(10.5) - FVector(Drag.X, Drag.Y, 0) / A.Mass; }
	else Want = (Fwd * C.Forward + Rt * C.Right) * G0 * FMath::Tan(A.MaxTilt * 0.85);
	Want.Z = FMath::Clamp((Vz - Vel.Z) * 3.2, -7.0, 9.0) + G0 - Drag.Z / A.Mass;
	const double Flat = FVector2D(Want.X, Want.Y).Size(), Cap = Want.Z * FMath::Tan(A.MaxTilt); if (Flat > Cap && Flat > 0) { Want.X *= Cap / Flat; Want.Y *= Cap / Flat; }
	// thrust along the body's own up axis, with the time the rotors need to spin up
	const FVector Up = Rot.GetUpVector(), Aim = Want.GetSafeNormal(); const double To = FMath::Clamp(FMath::Max(0.0, FVector::DotProduct(Want, Up)) * A.Mass, 0.0, Most); Thrust += (To - Thrust) * FMath::Min(1.0, Dt / 0.055);
	LoadFactor = Thrust / (A.Mass * G0); Vel += (Up * Thrust / A.Mass - FVector(0, 0, G0) + Drag / A.Mass) * Dt;
	// Lean toward the wanted direction and turn to the heading. A hurt rotor drags its corner down. P rolls right, Q lifts the nose.
	const FVector Lean = Rot.UnrotateVector(Aim); const double Turn = FMath::FindDeltaAngleRadians(Yaw, C.YawTo), Limp = (D.RightWing - D.LeftWing) * 6, Grip = Most > 1 ? 1 : 0;
	const double Pc = FMath::Clamp(Lean.Y * 9.0, -4.5, 4.5), Qc = FMath::Clamp(-Lean.X * 9.0, -4.5, 4.5), Rc = FMath::Clamp(Turn * 5.0, -A.YawRate, A.YawRate);
	P += FMath::Clamp((Pc - P) * 22 * Grip + Limp, -70.0, 70.0) * Dt; Q += FMath::Clamp((Qc - Q) * 22 * Grip, -70.0, 70.0) * Dt; R += FMath::Clamp((Rc - R) * 12 * Grip, -30.0, 30.0) * Dt; Elevator = Q * 0.1; Aileron = P * 0.1; Rudder = 0;
	Rot = (Rot * FRotator(FMath::RadiansToDegrees(Q * Dt), FMath::RadiansToDegrees(R * Dt), FMath::RadiansToDegrees(P * Dt)).Quaternion()).GetNormalized(); Pos += Vel * Dt;
	return Most > 1 ? Thrust / Most : 0;
}
