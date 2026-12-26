#include "AltTestIsland.h"
#include "KismetProceduralMeshLibrary.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"

AAltTestIsland::AAltTestIsland()
{
	Mesh = CreateDefaultSubobject<UProceduralMeshComponent>("Mesh"); RootComponent = Mesh;
	Mesh->bUseComplexAsSimpleCollision = true; Mesh->SetCollisionProfileName("BlockAll");
}
void AAltTestIsland::OnConstruction(const FTransform& T) { Super::OnConstruction(T); Rebuild(); }
void AAltTestIsland::BeginPlay() { Super::BeginPlay(); if (!Mesh->GetNumSections()) Rebuild(); }

void AAltTestIsland::Rebuild()
{
	constexpr int32 Rings = 70, Around = 160;
	TArray<FVector> V, N; TArray<int32> I; TArray<FVector2D> UV; TArray<FProcMeshTangent> Tan;
	const FVector2D Off(Seed * 37.7, Seed * 91.3);
	auto Fbm = [&](double X, double Y) { double S = 0, A = 1, F = 1; for (int32 O = 0; O < 5; ++O, A *= 0.5, F *= 2.03) S += A * FMath::PerlinNoise2D(FVector2D(X, Y) * F + Off); return S; };
	for (int32 Side = 0; Side < 2; ++Side)
	{
		const int32 Base = V.Num();
		for (int32 R = 0; R <= Rings; ++R) for (int32 K = 0; K <= Around; ++K)
		{
			const double A = 2 * PI * (K % Around) / Around, T = double(R) / Rings, Edge = RadiusM * (1 + 0.22 * Fbm(FMath::Cos(A) * 1.3, FMath::Sin(A) * 1.3)), X = FMath::Cos(A) * Edge * T, Y = FMath::Sin(A) * Edge * T;
			const double Rim = FMath::SmoothStep(0.0, 0.3, 1 - T), Rough = Fbm(X / 130, Y / 130);
			const double Z = Side == 0 ? Rim * (PeakM * FMath::Pow(1 - T, 1.6) + 45 * Rough) : -Rim * 20 - DepthM * FMath::Pow(1 - T, 1.3) * (1 + 0.35 * Rough) - Rim * 30 * FMath::Abs(Rough);
			V.Add(FVector(X, Y, Z) * 100); UV.Add(FVector2D(X, Y) / 20);
		}
		for (int32 R = 0; R < Rings; ++R) for (int32 K = 0; K < Around; ++K)
		{
			const int32 P = Base + R * (Around + 1) + K, Q = P + Around + 1;
			if (Side == 0) I.Append({ P, P + 1, Q, P + 1, Q + 1, Q }); else I.Append({ P, Q, P + 1, P + 1, Q, Q + 1 });
		}
	}
	UKismetProceduralMeshLibrary::CalculateTangentsForMesh(V, I, UV, N, Tan);
	Mesh->ClearAllMeshSections(); Mesh->CreateMeshSection_LinearColor(0, V, I, N, UV, {}, Tan, true);
	Mesh->SetMaterial(0, LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")));
}
