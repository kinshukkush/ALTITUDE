#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "AltPlanet.generated.h"
class UStaticMeshComponent; class AAltDrone;
// "World2" on the new map, "World" on the first one, which is kept until the owner approves the new look.
FString AltWorldRoot(const UObject* Near); class UStaticMesh;

// Rules for a fair impact, kept apart from the actors so they can be tested.
namespace AltFair
{
	// Seconds the pilot needs to leave the danger zone from where they are, flying straight out.
	ALTITUDE_API double EscapeTime(double DistanceM, double DangerM, double SpeedMs);
	ALTITUDE_API double DangerRadius(double PlanetRadiusM);
	// Speed for a planet so that it lands no sooner than the pilot can leave, plus a reaction margin.
	ALTITUDE_API double ApproachTime(double DistanceM, double DangerM, double SpeedMs, double Difficulty);
}

// A moon-like body that drifts in, strikes rock and breaks up.
UCLASS()
class ALTITUDE_API AAltPlanet : public AActor
{
	GENERATED_BODY()
public:
	AAltPlanet();
	virtual void Tick(float Dt) override;
	void Launch(const FVector& FromM, const FVector& AtM, const FVector& Normal, double RadiusM, double Seconds, int32 Kind);
	double RadiusM = 50, TimeLeft = 0, Total = 0;
	FVector AimM = FVector::ZeroVector, AimNormal = FVector::UpVector, VelMs = FVector::ZeroVector;
	TWeakObjectPtr<AActor> Struck;
	FString Kind;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Mesh;
	UPROPERTY() TObjectPtr<class UNiagaraComponent> Trail;
private:
	FRotator Spin = FRotator::ZeroRotator;
};

// Owns loose rock: pieces of planets and mountains and thrown boulders, all simulated by Chaos.
UCLASS()
class ALTITUDE_API AAltDebris : public AActor
{
	GENERATED_BODY()
public:
	AAltDebris();
	virtual void Tick(float Dt) override;
	// Replace a whole body with its pre-broken pieces. Returns how many pieces were made.
	int32 Shatter(const FString& Set, const FTransform& Where, const FVector& VelMs, const FVector& PushFromM, double PushMs, const FString& Material, float Life);
	void Throw(const FVector& AtM, const FVector& Normal, double PlanetRadiusM, int32 Count, const FVector& KeepClearM, float Life);
	void Preload();
	UStaticMesh* Rock(int32 I) { static const TCHAR* K[] = { TEXT("SM_Rock_A"), TEXT("SM_Rock_B"), TEXT("SM_Rock_C") }; return MeshOf(K[I % 3]); }
	UStaticMeshComponent* Add(UStaticMesh* M, const FTransform& T, const FVector& VelMs, const FVector& SpinDeg, float Life, bool bSolid);
	void Remove(UStaticMeshComponent* C);
	void Chips(const FVector& At, const FVector& N, int32 Count, double Speed); // small stones, for a drone hitting rock
	int32 Live() const { return Bits.Num(); }
	static constexpr int32 MaxBits = 260;
private:
	struct FBit { TObjectPtr<UStaticMeshComponent> C; float Die = 0, Scale = 1; };
	TArray<FBit> Bits;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Keep;
	UPROPERTY() TMap<FString, TObjectPtr<UStaticMesh>> Cache;
	TMap<FString, TArray<TPair<FString, FVector>>> Sets;
	const TArray<TPair<FString, FVector>>& SetOf(const FString& Name);
	UStaticMesh* MeshOf(const FString& Name);
	bool bWarm = false;
};

// Decides where and when planets come in, warns the pilot, and carries out the impact.
UCLASS()
class ALTITUDE_API AAltDirector : public AActor
{
	GENERATED_BODY()
public:
	AAltDirector();
	virtual void BeginPlay() override;
	virtual void Tick(float Dt) override;
	void Begin(AAltDrone* D, double StartDifficulty, bool bRandomPlanets);
	void Clear();
	AAltPlanet* Send(const FVector& AtM, const FVector& Normal, AActor* Target, double RadiusM, double Seconds);
	void CollapsePeak(AActor* Mountain); bool BreakShard(AActor* Rock, const FVector& VelMs, const FVector& AtM); void BreakPlanet(AAltPlanet* P, const FVector& AtM); int32 ShotDown = 0;
	const AAltPlanet* Nearest(double* OutSeconds = nullptr) const;

	UPROPERTY() TArray<TObjectPtr<AAltPlanet>> Planets;
	UPROPERTY() TObjectPtr<AAltDebris> Debris;
	double Difficulty = 0; // 0 calm .. 1 storm of moons
	int32 Impacts = 0, Survived = 0;
	double Rumble = 0; // 0..1 for sound and camera
	FVector LastImpactM = FVector::ZeroVector; float LastImpactAt = -100; double LastImpactR = 0;
private:
	void Impact(AAltPlanet* P);
	bool PickTarget(FVector& AtM, FVector& Normal, AActor*& Rock) const;
	void Shock(float Dt);
	struct FWave { FVector AtM; double R, Strength, PlanetR; bool bHit; };
	TArray<FWave> Waves;
	UPROPERTY() TObjectPtr<AAltDrone> Drone;
	UPROPERTY() TArray<TObjectPtr<AActor>> Hidden;
	double Clock = 0, NextIn = 12; bool bRandom = false;
};
