#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "AltRuins.generated.h"
class UStaticMesh; class UMaterialInterface; class UInstancedStaticMeshComponent; class AAltDebris; class AAltArms;

// Many copies of one mesh in the ruins. Hp above zero means it can be shot to pieces.
USTRUCT()
struct FAltRuinSet
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, Category = "Altitude") TObjectPtr<UStaticMesh> Mesh;
	UPROPERTY(EditAnywhere, Category = "Altitude") TArray<TObjectPtr<UMaterialInterface>> Look;
	UPROPERTY(EditAnywhere, Category = "Altitude") TArray<FTransform> At;
	UPROPERTY(EditAnywhere, Category = "Altitude") float Hp = 0;
	UPROPERTY(EditAnywhere, Category = "Altitude") bool bSolid = true;
	UPROPERTY(EditAnywhere, Category = "Altitude") bool bShadow = true;
};

// The Dark Ruins inside the Massif: the temple front, the corridor and the cave. Filled by Tools/Unreal/map_ruins.py from the owner's Fab sample.
UCLASS()
class ALTITUDE_API AAltRuins : public AActor
{
	GENERATED_BODY()
public:
	AAltRuins();
	UPROPERTY(EditAnywhere, Category = "Altitude") TArray<FAltRuinSet> Sets;
	UPROPERTY(EditAnywhere, Category = "Altitude") FBox Rooms = FBox(ForceInit); // the inside, in this actor's own space
	UFUNCTION(BlueprintCallable, Category = "Altitude") void AddSet(UStaticMesh* Mesh, const TArray<UMaterialInterface*>& Look, const TArray<FTransform>& At, float Hp, bool bSolid, bool bShadow);
	UFUNCTION(BlueprintCallable, Category = "Altitude") void SetRooms(const FVector& Lo, const FVector& Hi) { Rooms = FBox(Lo, Hi); }
	void Bind(AAltDebris* D, AAltArms* A) { Debris = D; Arms = A; }
	void Rebuild();                                                                                   // whole again, for a new flight
	bool Hit(const UPrimitiveComponent* C, int32 Item, double Damage, const FVector& AtM, const FVector& Dir); // a bullet; true if the thing can break
	int32 Blast(const FVector& AtM, double RadiusM);                                                  // an explosion; returns how many things broke
	double Deep(const FVector& AtM) const;                                                            // metres in from the door along the rooms, below zero outside
	void Daylight(bool bOn);                                                                          // a bright patch in the doorway while the real sun is off
	bool Within(const FVector& AtM) const;                                                            // is this point in the rooms?
	TArray<FVector> Path(const FVector& FromM, const FVector& ToM, const AActor* Skip, double RadiusM = 1.55) const; // a clear way through the rooms, metres; empty if there is none
	int32 Broken = 0, Breakable = 0;
	float Tough(const UPrimitiveComponent* C) const;                                                  // how much damage a thing takes; 0 if it cannot break
protected:
	virtual void BeginPlay() override;
private:
	UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> Drawn; UPROPERTY() TObjectPtr<class UStaticMeshComponent> Door; UPROPERTY() TObjectPtr<AAltDebris> Debris; UPROPERTY() TObjectPtr<AAltArms> Arms; UPROPERTY() TArray<TObjectPtr<UStaticMesh>> Rubble;
	TArray<TArray<float>> Left; // damage each breakable copy can still take
	void Break(int32 S, int32 I, const FVector& VelMs);
};
