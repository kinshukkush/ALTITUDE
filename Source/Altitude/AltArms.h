#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "AltArms.generated.h"
class AAltDrone; class AAltDirector; class AAltFort; class AAltAudio; class UStaticMeshComponent; class UInstancedStaticMeshComponent; class UPointLightComponent; class UNiagaraComponent;

// Flight of a bullet and of a rocket, in metres and seconds, with no engine objects so it can be tested.
namespace AltShot
{
	constexpr double Muzzle = 840, BulletDrag = 0.00085;                         // m/s and 1/m
	constexpr double RocketBurn = 1.0, RocketPush = 190, RocketDrag = 0.0011;   // s, m/s2, 1/m
	ALTITUDE_API void Bullet(FVector& P, FVector& V, double Dt, const FVector& Wind);
	// The rocket pushes along its nose, and the nose turns slowly toward the point it was aimed at.
	ALTITUDE_API void Rocket(FVector& P, FVector& V, FVector& Nose, double Age, double Dt, const FVector& AimM, const FVector& Wind);
}
// The gun drone's magazine: belts, barrel heat and rocket tubes.
struct ALTITUDE_API FAltMagazine
{
	int32 Rounds = 1200, Rockets = 8; double Heat = 0, Reload = 0, NextRound = 0, NextRocket = 0; bool bHot = false; int32 Side = 0, Tube = 0;
	static constexpr double RoundGap = 60.0 / 1300, RocketGap = 0.32, ReloadTime = 3.0;
	void Step(double Dt);
	bool Fire();   // one round, if the gun can
	bool Launch(); // one rocket, if a tube is full
};

// Everything that is fired, everything that burns, and what an explosion does to the world around it.
UCLASS()
class ALTITUDE_API AAltArms : public AActor
{
	GENERATED_BODY()
public:
	AAltArms(); virtual void BeginPlay() override; virtual void Tick(float Dt) override;
	void Bind(AAltDrone* D, AAltDirector* R, AAltAudio* A);
	void Begin();                                                  // clear the air and refill, for a new flight
	void Blast(const FVector& AtM, const FVector& Normal, double RadiusM, AActor* Struck);
	void Ignite(const FVector& AtM, double SizeM, float Seconds, USceneComponent* On = nullptr);
	void SoundAt(const TCHAR* Name, const FVector& AtM, double Volume, double Pitch = 1);
	int32 Fires() const { return Burning.Num(); }
	FAltMagazine Mag; int32 Shots = 0, Hits = 0, Launched = 0, Blasts = 0; float LastHit = -10;
	UPROPERTY() TArray<TObjectPtr<AAltFort>> Forts; UPROPERTY() TArray<TObjectPtr<class AAltRuins>> Ruins; AAltFort* Raid() const { return Forts.Num() ? Forts.Last().Get() : nullptr; } /* the fort of the raid: the ruins if they are there */ bool bNight = false;
private:
	struct FRound { FVector P, V; float Age; bool bTracer; }; TArray<FRound> Air;
	struct FRocket { FVector P, V, Nose, Aim; float Age = 0; TObjectPtr<UStaticMeshComponent> Mesh; TObjectPtr<UNiagaraComponent> Trail; TObjectPtr<UPointLightComponent> Light; }; TArray<FRocket> Flying;
	struct FFire { FVector At; double Size = 1; float Die = 0; TObjectPtr<UNiagaraComponent> Fx; TWeakObjectPtr<USceneComponent> On; bool bOut = false; }; TArray<FFire> Burning;
	struct FFlash { TObjectPtr<UPointLightComponent> L; float Born = 0, Life = 0.5f; double Peak = 0; }; TArray<FFlash> Flashes;
	UPROPERTY() TArray<TObjectPtr<UObject>> Keep; UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> FireLights;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Tracers; UPROPERTY() TObjectPtr<UPointLightComponent> MuzzleLight; UPROPERTY() TObjectPtr<class UAudioComponent> FireSound;
	UPROPERTY() TObjectPtr<AAltDrone> Drone; UPROPERTY() TObjectPtr<AAltDirector> Director; UPROPERTY() TObjectPtr<AAltAudio> Audio; UPROPERTY() TObjectPtr<class USoundAttenuation> Near;
	FVector ShadeAt[2] = { FVector(1e6), FVector(1e6) }; float BurnClock = 0; TMap<TWeakObjectPtr<AActor>, double> Cracked; TArray<TWeakObjectPtr<class UDecalComponent>> Marks;
	void Shoot(float Dt); void FlyRounds(float Dt); void FlyRockets(float Dt); void TendFires(float Dt); void Strike(const FHitResult& H, const FVector& V); void Mark(const TCHAR* Mat, const FHitResult& H, double Size, float Life);
	UPointLightComponent* Lamp(const FLinearColor& C, double Radius); void Drop(FRocket& R);
};
