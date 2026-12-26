#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "AltScatter.generated.h"

// Cliffs and boulders are a class of thing of their own. The drone, bullets and wreckage hit them; large falling rock only hits the mountain under them,
// because one moon's worth of rubble against thousands of finely detailed cliffs once stopped the game for 1.5 seconds.
constexpr ECollisionChannel ALT_CLIFF = ECC_GameTraceChannel1;

// Many copies of one mesh drawn as a single object: trees, hanging chunks, roots. Filled by Tools/Unreal/map_world2.py.
UCLASS()
class ALTITUDE_API AAltScatter : public AActor
{
	GENERATED_BODY()
public:
	AAltScatter();
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Altitude") TObjectPtr<class UInstancedStaticMeshComponent> Set;
	UFUNCTION(BlueprintCallable, Category = "Altitude") void Fill(class UStaticMesh* Mesh, const TArray<FTransform>& At, bool bSolid, bool bPlant);
	UFUNCTION(BlueprintCallable, Category = "Altitude") void Extra(const TArray<float>& PerThing, float SeenM); // numbers each thing carries into its material, the same count for all. Rocks: snow line in metres, then the red, green and blue of their island. SeenM is how far away they are still drawn, 0 is always
	void Fell(const FVector& AtM, double RadiusM, class AAltDebris* Debris, class AAltArms* Arms); void Regrow(); // trees near a blast go down, and stand again on the next flight
private:
	TArray<FTransform> Felled;
protected:
	virtual void BeginPlay() override;
};
