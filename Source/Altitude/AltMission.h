#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "AltMission.generated.h"
class AAltDrone; class AAltDirector; class UStaticMeshComponent; class UInstancedStaticMeshComponent; class UPointLightComponent;

UENUM() enum class EAltMission : uint8 { FreeFlight, RingRun, ScanRuin, SensorPod, Rescue, Collapse, NightRaid, Count };
enum class EAltGoal : uint8 { Gate, Scan, Drop, Beacon, Home, Destroy };
struct FAltGoal { EAltGoal Kind; FVector AtM; FVector Dir; double RadiusM; FString Text; };
struct FAltMissionInfo { FName Id; const TCHAR* Name; const TCHAR* Brief; double Danger; };
ALTITUDE_API const FAltMissionInfo& AltMissionInfo(EAltMission M);

namespace AltGoal
{
	// Did the path from A to B pass through the gate?
	ALTITUDE_API bool Crossed(const FVector& A, const FVector& B, const FVector& Gate, const FVector& Dir, double Radius);
	// Where a pod released now would land, ignoring drag: the bomb-sight in the HUD uses the same sum.
	ALTITUDE_API FVector FallTo(const FVector& Pos, const FVector& Vel, double GroundZ);
}

// One mission: an ordered list of goals placed on the real rock, with markers the pilot can see.
UCLASS()
class ALTITUDE_API AAltMission : public AActor
{
	GENERATED_BODY()
public:
	AAltMission();
	void Begin(EAltMission M, AAltDrone* D, AAltDirector* Dir, const FVector& HomeM);
	virtual void Tick(float Dt) override;
	void ReleasePod(); const class AAltFort* Target() const { return Fort; }
	const FAltGoal* Goal() const { return Goals.IsValidIndex(Step) ? &Goals[Step] : nullptr; }
	EAltMission Kind = EAltMission::FreeFlight;
	TArray<FAltGoal> Goals; int32 Step = 0; double Time = 0, Progress = 0; int32 Bonus = 0;
	bool bDone = false, bPodAway = false; FString Failed;
private:
	FVector Ground(double X, double Y, double Up = 0, FName Tag = NAME_None) const;
	void Show(); void Next(const FString& Said); void Pod(float Dt);
	UPROPERTY() TObjectPtr<AAltDrone> Drone; UPROPERTY() TObjectPtr<AAltDirector> Director;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Lamps; UPROPERTY() TObjectPtr<UStaticMeshComponent> Thing; UPROPERTY() TObjectPtr<UStaticMeshComponent> PodMesh; UPROPERTY() TObjectPtr<UPointLightComponent> Flash;
	FVector Last = FVector::ZeroVector, PodPos = FVector::ZeroVector, PodVel = FVector::ZeroVector; double NextStrike = 0, Quiet = 0; UPROPERTY() TObjectPtr<class AAltFort> Fort; bool bCollapsed = false;
};
