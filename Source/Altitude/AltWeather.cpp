#include "AltWeather.h"
#include "AltDrone.h"
#include "AltFx.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/PointLight.h"
#include "Engine/SkyLight.h"
#include "Components/VolumetricCloudComponent.h"
#include "Engine/StaticMesh.h"
#include "HAL/IConsoleManager.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "NiagaraComponent.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

const FAltWeatherLook& AltLook(EAltWeather W, bool bFirstWorld)
{
	// Second world. The haze fades slowly with height, so it gives depth and can no longer settle into a flat sheet that looks like water.
	static const FAltWeatherLook L2[] = {
		{ TEXT("Clear"), -22, 68, 88000, FLinearColor(1, 0.93f, 0.83f), 0.0016f, 0.010f, 60000, 0.64f, 0.017f, 6, 0.35f, 0, 0, 11.2f, 15.2f, 0.75f, FLinearColor::Black },
		{ TEXT("Fog"), -32, 100, 42000, FLinearColor(0.95f, 0.97f, 1), 0.026f, 0.030f, 1500, 0.85f, 0.030f, 3, 0.2f, 2, 0, 10.5f, 15.0f, 0.3f, FLinearColor(2600, 2750, 2900) },
		{ TEXT("Snowstorm"), -28, 150, 26000, FLinearColor(0.90f, 0.95f, 1), 0.034f, 0.02f, 500, 0.95f, 0.035f, 17, 0.7f, 14, 1, 10, 14.5f, 0.3f, FLinearColor(1900, 2050, 2250) },
		{ TEXT("Dusk"), -4.5f, 62, 60000, FLinearColor(1, 0.90f, 0.78f), 0.0045f, 0.012f, 30000, 0.60f, 0.030f, 9, 0.45f, 6, 0, 7.5f, 13.5f, 0.1f, FLinearColor::Black },
		{ TEXT("Night"), -34, 205, 16, FLinearColor(0.62f, 0.76f, 1), 0.0022f, 0.010f, 40000, 0.52f, 0.020f, 5, 0.3f, 6, 0, 2.4f, 6.5f, -0.45f, FLinearColor::Black } };
	if (!bFirstWorld) return L2[FMath::Clamp(int32(W), 0, 4)];
	static const FAltWeatherLook L[] = {
		{ TEXT("Clear"), -24, 128, 95000, FLinearColor(1, 0.965f, 0.91f), 0.010f, 0.09f, 8000, 0.05f, 0.05f, 6, 0.35f, 0, 0, 11.5f, 15.5f, 0.45f, FLinearColor::Black },
		{ TEXT("Fog"), -32, 100, 42000, FLinearColor(0.95f, 0.97f, 1), 0.026f, 0.045f, 1500, 0.15f, 0.05f, 3, 0.2f, 2, 0, 10.5f, 15.0f, 0.3f, FLinearColor(2600, 2750, 2900) },
		{ TEXT("Snowstorm"), -28, 150, 26000, FLinearColor(0.90f, 0.95f, 1), 0.034f, 0.02f, 500, 0.2f, 0.05f, 17, 0.7f, 14, 1, 10, 14.5f, 0.3f, FLinearColor(1900, 2050, 2250) },
		{ TEXT("Dusk"), -4.5f, 62, 60000, FLinearColor(1, 0.90f, 0.78f), 0.013f, 0.07f, 5000, 0.05f, 0.05f, 9, 0.45f, 6, 0, 7.5f, 13.5f, 0.1f, FLinearColor::Black },
		{ TEXT("Night"), -34, 205, 16, FLinearColor(0.62f, 0.76f, 1), 0.006f, 0.07f, 8000, 0.05f, 0.05f, 5, 0.3f, 6, 0, 2.6f, 7.0f, -0.9f, FLinearColor::Black } };
	return L[FMath::Clamp(int32(W), 0, 4)];
}
AAltWeather::AAltWeather()
{
	PrimaryActorTick.bCanEverTick = true; RootComponent = CreateDefaultSubobject<USceneComponent>("Root"); Stars = CreateDefaultSubobject<UStaticMeshComponent>("Stars"); Stars->SetupAttachment(RootComponent); Stars->SetUsingAbsoluteLocation(true); Stars->SetUsingAbsoluteRotation(true); Stars->SetMobility(EComponentMobility::Movable); Stars->SetCollisionEnabled(ECollisionEnabled::NoCollision); Stars->SetCastShadow(false); Stars->bAffectDistanceFieldLighting = false; Stars->SetVisibility(false); Stars->SetWorldScale3D(FVector(110000)); Stars->TranslucencySortPriority = -100;
}

void AAltWeather::Set(EAltWeather W, AAltDrone* D)
{
	Now = W; Drone = D; const bool bFirst = GetWorld()->GetMapName().EndsWith(TEXT("L_Archipelago")); FAltWeatherLook L = AltLook(W, bFirst); auto Try = [](const TCHAR* K, float& V) { FParse::Value(FCommandLine::Get(), K, V); }; Try(TEXT("AltHaze="), L.Haze); Try(TEXT("AltFall="), L.HazeFall); Try(TEXT("AltFar="), L.HazeStart); Try(TEXT("AltBias="), L.Bias); Try(TEXT("AltSun="), L.SunPitch); Try(TEXT("AltYaw="), L.SunYaw); float Cov = L.Cloud, Dense = L.CloudDense, Scale = 0; FParse::Value(FCommandLine::Get(), TEXT("AltCover="), Cov); FParse::Value(FCommandLine::Get(), TEXT("AltDense="), Dense); FParse::Value(FCommandLine::Get(), TEXT("AltScale="), Scale);
	// the sky fills the shadows, the sun shapes the rock: the balance between them is what makes the light read as sunlight
	const bool bNight = W == EAltWeather::Night, bSun = W == EAltWeather::Clear || W == EAltWeather::Dusk; float Sky = W == EAltWeather::Clear ? 1.25f : W == EAltWeather::Dusk ? 1.35f : bNight ? 1.5f : 1.9f, Bounce = W == EAltWeather::Clear ? 0.022f : 0.035f, Rays = 0.09f, Air = bNight ? 0.5f : 0.16f, Punch = bSun ? 1.10f : 1.04f; Try(TEXT("AltSky="), Sky); Try(TEXT("AltBounce="), Bounce); Try(TEXT("AltRays="), Rays); Try(TEXT("AltAir="), Air); Try(TEXT("AltPunch="), Punch); if (bFirst) { Sky = 1.9f; Bounce = 0.035f; Rays = Air = 0; Punch = 1; }
	for (TActorIterator<ASkyLight> It(GetWorld()); It; ++It) It->GetLightComponent()->SetIntensity(Sky); SkyNow = Sky; BounceNow = L.SunLux * Bounce; Deep_ = 0; bSunOff = false;
	for (TActorIterator<ADirectionalLight> It(GetWorld()); It; ++It) {
		if (It->ActorHasTag("Bounce")) { It->GetLightComponent()->SetIntensity(L.SunLux * Bounce); continue; } // sunlight thrown back up by the clouds
	 It->SetActorRotation(FRotator(L.SunPitch, L.SunYaw, 0)); UDirectionalLightComponent* C = Cast<UDirectionalLightComponent>(It->GetLightComponent()); C->SetIntensity(L.SunLux); C->SetVisibility(true); C->bCastCloudShadows = false; C->ContactShadowLength = bFirst ? 0 : 0.035f; C->SetEnableLightShaftBloom(Rays > 0 && bSun); C->SetLightShaftOverrideDirection(FVector::ZeroVector); C->BloomScale = Rays; C->BloomThreshold = 0; C->BloomMaxBrightness = 60; C->BloomTint = FColor(255, 226, 184); C->SetVolumetricScatteringIntensity(bNight ? 0.35f : 1.0f); C->MarkRenderStateDirty(); C->SetLightColor(L.SunTint); }
	// lamps in the tunnel: they must hold their own against daylight outside, and not dazzle at night
	for (TActorIterator<APointLight> It(GetWorld()); It; ++It) if (It->ActorHasTag("CaveLamp")) It->GetLightComponent()->SetIntensity(FMath::Max(900.0f, L.SunLux * 9.0f));
	for (TActorIterator<AExponentialHeightFog> It(GetWorld()); It; ++It) { UExponentialHeightFogComponent* C = It->GetComponent(); C->SetFogDensity(L.Haze); C->SetFogHeightFalloff(L.HazeFall); C->SetStartDistance(L.HazeStart); C->SetFogInscatteringColor(L.Murk); C->SetSkyAtmosphereAmbientContributionColorScale(L.Murk.R > 0 ? FLinearColor(0.12f, 0.11f, 0.10f) : bFirst ? FLinearColor::White : FLinearColor(1.7f, 1.65f, 1.6f)); C->SetFogMaxOpacity(L.Murk.R > 0 ? 1 : 0.92f); C->SetVolumetricFog(Air > 0); C->SetVolumetricFogDistance(bNight ? 16000 : 22000); C->SetVolumetricFogExtinctionScale(Air); C->SetVolumetricFogScatteringDistribution(0.55f); }
	for (TActorIterator<AActor> It(GetWorld()); It; ++It) if (UVolumetricCloudComponent* C = It->FindComponentByClass<UVolumetricCloudComponent>()) { if (!Clouds && C->GetMaterial()) { Clouds = UMaterialInstanceDynamic::Create(C->GetMaterial(), this); C->SetMaterial(Clouds); } float Reach = 0.8f, Fine = 1.6f, Self = 1.6f; Try(TEXT("AltReach="), Reach); Try(TEXT("AltFine="), Fine); Try(TEXT("AltSelf="), Self); if (!bFirst) { C->SetShadowTracingDistance(Reach); C->SetShadowViewSampleCountScale(Self); C->SetViewSampleCountScale(Fine); } if (Clouds) { float Glow = 0.016f; Try(TEXT("AltGlow="), Glow); Clouds->SetVectorParameterValue("Glow", L.SunTint * float(L.SunLux * Glow * FMath::Sqrt(FMath::Sin(FMath::DegreesToRadians(-L.SunPitch))))); Clouds->SetScalarParameterValue("Cover", Cov); Clouds->SetScalarParameterValue("Thick", Dense); Clouds->SetScalarParameterValue("Cloud_GlobalCoverage", Cov); Clouds->SetScalarParameterValue("Cloud_GlobalDensity", Dense); if (Scale > 0) Clouds->SetScalarParameterValue("Layout_CloudGlobalScale", Scale); } }
	for (TActorIterator<APostProcessVolume> It(GetWorld()); It; ++It) { if (It->ActorHasTag("Ruins")) continue; if (It->ActorHasTag("Cave")) { It->Settings.AutoExposureMinBrightness = L.ExposureLow - 4.5f; It->Settings.AutoExposureMaxBrightness = L.ExposureHigh - 3.0f; continue; } It->Settings.AutoExposureMinBrightness = L.ExposureLow; It->Settings.AutoExposureMaxBrightness = L.ExposureHigh; It->Settings.AutoExposureBias = L.Bias; if (bFirst) continue;
		// a grade like film: slightly cool shadows, warm highlights, deeper mid contrast
		FPostProcessSettings& S = It->Settings; S.bOverride_ColorContrast = S.bOverride_ColorSaturation = S.bOverride_ColorGainShadows = S.bOverride_ColorGainHighlights = S.bOverride_LocalExposureShadowContrastScale = S.bOverride_LocalExposureHighlightContrastScale = S.bOverride_BloomIntensity = S.bOverride_BloomThreshold = S.bOverride_WhiteTemp = true;
		S.ColorContrast = FVector4(1, 1, 1, Punch); S.ColorSaturation = FVector4(1, 1, 1, bNight ? 0.80f : 1.06f); S.ColorGainShadows = bNight ? FVector4(0.80, 0.93, 1.12, 1) : FVector4(0.95, 0.99, 1.06, 1); S.ColorGainHighlights = bNight ? FVector4(1, 1, 1, 1) : FVector4(1.04, 1.0, 0.95, 1); S.LocalExposureShadowContrastScale = bNight ? 0.85f : 0.80f; S.LocalExposureHighlightContrastScale = 0.75f; S.BloomIntensity = bNight ? 0.85f : 0.60f; S.BloomThreshold = 1.0f; S.WhiteTemp = bNight ? 6900 : 6500; }
	if (D) { const double A = FMath::DegreesToRadians(35 + 40.0 * int32(W)); D->BaseWind = FVector(FMath::Cos(A), FMath::Sin(A), 0) * L.WindMs; D->Gusts = L.Gust; D->ExtraColdC = L.ColdC; D->Rim(-FRotator(L.SunPitch, L.SunYaw, 0).Vector(), bFirst ? 0 : bNight ? 0.55f : W == EAltWeather::Dusk ? 0.35f : 0, bNight ? FLinearColor(0.42f, 0.66f, 1) : FLinearColor(1, 0.62f, 0.34f)); }
	// stars come out as the sun goes, and the camera's working range is moved down to moonlight
	if (!StarLight) { Stars->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"))); if (UMaterialInterface* M = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Fort/M_Stars.M_Stars"))) { StarLight = UMaterialInstanceDynamic::Create(M, this); Stars->SetMaterial(0, StarLight); } }
	Stars->SetVisibility(StarLight && (W == EAltWeather::Night || W == EAltWeather::Dusk)); if (StarLight) StarLight->SetScalarParameterValue("Power", W == EAltWeather::Night ? 1.6f : 0.10f);
	if (IConsoleVariable* V = IConsoleManager::Get().FindConsoleVariable(TEXT("r.EyeAdaptation.CachedLightingPreExposure"))) V->Set(W == EAltWeather::Night ? 3.0f : 14.0f, ECVF_SetByCode); if (D) D->bNightSky = W == EAltWeather::Night;
	if (SnowFx) { SnowFx->DestroyComponent(); SnowFx = nullptr; } if (L.Snow > 0) SnowFx = AltFx::Attach(TEXT("NS_Snow"), RootComponent, 40);
}
void AAltWeather::Shelter(float Deep, bool bNoSun)
{
	// deep in the rock no sunlight arrives, yet its shadows would still be drawn for every surface in view: that took a quarter of each frame
	if (bNoSun != bSunOff) { bSunOff = bNoSun; for (TActorIterator<ADirectionalLight> It(GetWorld()); It; ++It) if (!It->ActorHasTag("Bounce")) It->GetLightComponent()->SetVisibility(!bNoSun); }
	if (FMath::Abs(Deep - Deep_) < 0.004f && !(Deep == 0 && Deep_ != 0) && !(Deep == 1 && Deep_ != 1)) return; Deep_ = Deep; const float K = FMath::Square(1 - Deep);
	for (TActorIterator<ASkyLight> It(GetWorld()); It; ++It) It->GetLightComponent()->SetIntensity(SkyNow * FMath::Max(K, 0.02f)); for (TActorIterator<ADirectionalLight> It(GetWorld()); It; ++It) if (It->ActorHasTag("Bounce")) It->GetLightComponent()->SetIntensity(BounceNow * K);
}
void AAltWeather::Tick(float Dt)
{
	Super::Tick(Dt); if (Stars->IsVisible()) if (APlayerController* PC = GetWorld()->GetFirstPlayerController()) if (PC->PlayerCameraManager) Stars->SetWorldLocation(PC->PlayerCameraManager->GetCameraLocation()); if (!SnowFx) return;
	if (APlayerController* PC = GetWorld()->GetFirstPlayerController()) if (PC->PlayerCameraManager) SetActorLocation(PC->PlayerCameraManager->GetCameraLocation() + (Drone ? Drone->State.Vel * 35 : FVector::ZeroVector));
	if (Drone) SnowFx->SetVariableVec3(TEXT("User.Wind"), Drone->BaseWind * 100);
}
