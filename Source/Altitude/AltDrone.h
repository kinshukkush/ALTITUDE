#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "AltFlightModel.h"
#include "AltSystems.h"
#include "AltDrone.generated.h"

class UCameraComponent;
class UStaticMeshComponent;

UENUM(BlueprintType)
enum class EAltCamera : uint8 { Chase, Nose, Cinematic };
enum class EAltCraft : uint8 { Wing, Gun };

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FAltCrashed, float, ImpactSpeed);
DECLARE_MULTICAST_DELEGATE(FAltReplayHit);

UCLASS()
class ALTITUDE_API AAltDrone : public APawn
{
	GENERATED_BODY()
public:
	AAltDrone();
	virtual void BeginPlay() override;
	virtual void Tick(float Dt) override;

	void ResetFlight(const FTransform& Start, float Speed = 38);
	FVector FarFrom(const FVector& Focus) const;

	FAltFlightState State;
	FAltAirframe Airframe;
	FAltControls Controls;
	FAltDamage Damage;
	FAltBattery Battery;
	FAltSignal Signal;
	FAltSkim Skim;
	FVector Wind = FVector::ZeroVector;     // m/s at the drone, after gusts and terrain
	FVector BaseWind = FVector(3, 5, 0);    // m/s, set by the weather
	double Gusts = 0.35, ExtraColdC = 0;
	FVector HomeM = FVector::ZeroVector;    // antenna and landing point
	double ClearanceM = 999, CrashSpeed = 0;
	bool bTerrainAhead = false;
	void Push(const FVector& DeltaV, const FVector& Spin); // shockwaves, m/s and rad/s
	double PowerAvailable = 1;          // set by the battery

	UPROPERTY(EditAnywhere, Category = "Altitude") float SeaLevelOffsetM = 3200; // real height of world Z = 0
	UPROPERTY(BlueprintAssignable) FAltCrashed OnCrashed;
	FAltReplayHit OnReplayHit; // the replay has reached the moment of the crash
	UPROPERTY(BlueprintReadOnly, Category = "Altitude") bool bCrashed = false;
	UPROPERTY(BlueprintReadOnly, Category = "Altitude") EAltCamera CameraMode = EAltCamera::Chase;
	bool bScripted = false; // a test is flying
	bool bHeld = false;     // frozen behind a menu
	bool bReplay = false, bReplayed = false, bReplayHit = false;
	bool bGoingHome = false; // the link is lost and the autopilot is flying back
	FVector HitAt = FVector::ZeroVector, HitNormal = FVector::UpVector; // metres, where the crash happened
	FTransform HitPose; void HideModel(bool bHide); UStaticMesh* PartMesh(FName N) const; void Jolt(double Amount) { Shake = FMath::Max(Shake, Amount); }
	double ScrapeFactor = 1;
	void StartReplay();
	void Steer(const FVector& ToM, double Throttle); // autopilot: used by return-home and the tests

	double AltitudeM() const { return SeaLevelOffsetM + State.Pos.Z; }
	void NextCamera();

	// The second aircraft: four ducted rotors, two guns, eight rockets. It hovers, so it can go where the wing cannot.
	EAltCraft Craft = EAltCraft::Wing; FAltRotorFrame Rotors; FAltRotorControls Lever; void SetCraft(EAltCraft C, bool bMoving);
	double AimYaw = 0, AimPitch = 0; FVector AimAtM = FVector::ZeroVector; // where the pilot is looking, radians and metres
	bool bTrigger = false, bLaunch = false, bNightVision = false, bTorch = false, bZoom = false, bAimHeld = false; bool Gun() const { return Craft == EAltCraft::Gun; }
	void Barrel(int32 Side, FVector& AtM, FVector& Dir) const; void TubeEnd(int32 Tube, FVector& AtM, FVector& Dir) const; void Kick(int32 Side) { Recoil[Side & 1] = 1; }
	void Hurt(double Amount, const FVector& From); void SetNightVision(bool bOn); void AimAt(const FVector& PointM);
	void Rim(const FVector& ToLight, float Power, const FLinearColor& Tint); // a thin edge light from the moon or a low sun; 0 turns it off
	bool bMouseFly = false; double MouseYaw = 0, MousePitch = 0; FVector2D MouseStick = FVector2D::ZeroVector; // the wing under mouse or trackpad: where the pilot points, radians
	bool bTight = false;   // the autopilot is following a fixed path through a narrow place, so it must not climb away from walls
	bool bIndoors = false; // set by the game: inside the ruins a relay at the door carries the radio, and there is no wind
	bool bNightSky = false; // set by the weather: how strong the lamps have to be

private:
	void ReadInput(float Dt);
	void Simulate(float Dt);
	void HitRock(const FHitResult& Hit); void StayOut(float Dt); // the gun drone never ends up inside or behind solid rock
	void UpdateSurfaces(float Dt);
	void UpdateCamera(float Dt);
	void SenseAir(float Dt);
	void SenseRadio(float Dt);
	void SenseRock(float Dt);
	void Replay(float Dt);
	void ReadGun(class APlayerController* PC, float Dt); void PoseGun(float Dt); void GunCamera(float Dt, FVector& To, FQuat& Look, double& Fov); void SteerGun(const FVector& ToM, double Throttle); void Crash(double Into, const FVector& AtM, const FVector& N, double Jolt); void ShowCraft(); bool bHidden = false;
	UPROPERTY() TMap<FName, TObjectPtr<UStaticMeshComponent>> GunParts; UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Pods; UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> Edge; UPROPERTY() TObjectPtr<class USpotLightComponent> Torch; UPROPERTY() TObjectPtr<class USpotLightComponent> Infrared; UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> Tube;
	FRotator GunPose[2] = { FRotator::ZeroRotator, FRotator::ZeroRotator }; double Recoil[2] = { 0, 0 }, Spool = 0, ZoomIn = 0;
	struct FFrame { FVector P; FQuat Q; float E, A, T; }; TArray<FFrame> Tape; double PlanAt = 0, PlanHeading = 0, PlanClimb = 0; double RecordClock = 0, PlayAt = 0; FVector ReplayEye = FVector::ZeroVector, ReplaySide = FVector::ZeroVector, ReplaySeen = FVector::ZeroVector; bool bEyeHeld = false;

	UPROPERTY() TObjectPtr<USceneComponent> Body;
	UPROPERTY() TObjectPtr<USceneComponent> Model;
	UPROPERTY() TMap<FName, TObjectPtr<UStaticMeshComponent>> Parts;
	UPROPERTY() TObjectPtr<UCameraComponent> Camera;

	double Leftover = 0, PropAngle = 0, Shake = 0; FVector SafeM = FVector::ZeroVector; float Wedged = 0;
	FVector CamPos = FVector::ZeroVector, CamVel = FVector::ZeroVector, CinePos = FVector::ZeroVector;
	FQuat CamRot = FQuat::Identity;
	bool bCamReady = false;
	double Ridge = 0, Lee = 0, RadioClock = 0, RockBetweenM = 0;
	int32 Probe = 0; double ProbeM[8] = { 999, 999, 999, 999, 999, 999, 999, 999 };
};
