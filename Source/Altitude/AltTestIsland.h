#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "AltTestIsland.generated.h"
class UProceduralMeshComponent;

// Plain grey floating island for flight tests. The real mountains replace it from step 3.
UCLASS()
class ALTITUDE_API AAltTestIsland : public AActor
{
	GENERATED_BODY()
public:
	AAltTestIsland();
	virtual void OnConstruction(const FTransform& T) override;
	virtual void BeginPlay() override;
	UPROPERTY(EditAnywhere, Category = "Altitude") float RadiusM = 450;
	UPROPERTY(EditAnywhere, Category = "Altitude") float PeakM = 160;
	UPROPERTY(EditAnywhere, Category = "Altitude") float DepthM = 380;
	UPROPERTY(EditAnywhere, Category = "Altitude") int32 Seed = 1;
private:
	void Rebuild();
	UPROPERTY() TObjectPtr<UProceduralMeshComponent> Mesh;
};
