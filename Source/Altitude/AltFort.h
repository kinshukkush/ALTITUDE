#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "AltFort.generated.h"
class UInstancedStaticMeshComponent; class UStaticMesh; class AAltDebris; class AAltArms;

// What each part of the fort is made of.
enum class EAltPart : uint8 { BlockA, BlockB, BlockC, BlockD, Beam, Crate, Drum, Core, Brazier, Count };

// The rule for what stays up, apart from the actor so it can be tested. A part needs a path to the ground. Resting on something costs nothing,
// leaning out sideways costs one, hanging from something costs more; past the limit it falls.
struct ALTITUDE_API FAltStack
{
	struct FPart { FVector At = FVector::ZeroVector, Half = FVector(0.5); bool bGround = false, bThere = true; TArray<int32> Near; };
	TArray<FPart> Parts;
	void Join(double Gap = 0.09);                // find which parts touch
	TArray<int32> Loose(double Limit = 3.1) const; // parts that nothing holds any more
};

// A stone fort built block by block on the real ground. Every block, beam, crate and drum can be shot away, and what it held up comes down.
UCLASS()
class ALTITUDE_API AAltFort : public AActor
{
	GENERATED_BODY()
public:
	AAltFort(); virtual void BeginPlay() override; virtual void Tick(float Dt) override;
	void Bind(AAltDebris* D, AAltArms* A) { Debris = D; Arms = A; }
	void Rebuild();                                                                        // whole again, for a new flight
	bool Hit(const UPrimitiveComponent* C, int32 Item, double Damage, const FVector& AtM, const FVector& Dir); // a bullet; true if it was one of ours
	int32 Blast(const FVector& AtM, double RadiusM);                                       // an explosion; returns how many parts it moved
	void Burn(const FVector& AtM, double RadiusM, double Damage);                          // fire eats timber and cooks fuel
	bool Timber(const UPrimitiveComponent* C) const;
	TArray<FVector> Cores() const;                                                         // the ones still standing, metres
	FVector CentreM() const { return GetActorLocation() / 100; }
	UPROPERTY(EditAnywhere, Category = "Altitude") int32 Plan = 0; // 0 the stone fort, 1 the targets inside the Dark Ruins
	int32 CoresAtStart = 0, Fallen = 0, Broken = 0; int32 Standing() const;
	double RadiusM = 34; void Wind(const FVector& Ms);                       // turns the flags
private:
	struct FBit { EAltPart Kind; FTransform T; double Hp = 1; int32 Inst = 0; float FallAt = -1; FVector Kick = FVector::ZeroVector; float Fuse = -1; };
	TArray<FBit> Bits; FAltStack Stack; TArray<TArray<int32>> Of; bool bCheck = false; float LastRubble = -10;
	UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> Sets; UPROPERTY() TObjectPtr<AAltDebris> Debris; UPROPERTY() TObjectPtr<AAltArms> Arms;
	struct FFlag { int32 On = -1; FVector2D XY = FVector2D::ZeroVector; }; TArray<FFlag> Flown; UPROPERTY() TArray<TObjectPtr<class UStaticMeshComponent>> Flags; UPROPERTY() TArray<TObjectPtr<class UStaticMeshComponent>> Poles; UPROPERTY() TArray<TObjectPtr<class UMaterialInstanceDynamic>> Cloth;
	UPROPERTY() TArray<TObjectPtr<UStaticMesh>> Extra; // rubble, planks, burst drums
	FRandomStream Rng; TMap<FIntPoint, float> GroundAt; float Low = 0;
	double Ground(double X, double Y); // local metres in, local height out
	struct FHole { double At, Half, Bottom, Top; };
	void Put(EAltPart K, const FVector& At, double Yaw, const FVector& Scale = FVector(1), bool bGround = false, double Pitch = 0);
	void Wall(const FVector2D& A, const FVector2D& B, double Height, const TArray<FHole>& Holes, double Ruin, bool bTeeth);
	void Column(double X, double Y, double Height); void Layout(); void LayoutRuins(); double Above = 40; int32 Tries = 0; void Release(int32 I, const FVector& VelMs); void Shatter(int32 I, const FVector& VelMs); void Blow(int32 I);
};
