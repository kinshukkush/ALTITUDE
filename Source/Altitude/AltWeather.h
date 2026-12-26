#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "AltWeather.generated.h"
class AAltDrone;
UENUM() enum class EAltWeather : uint8 { Clear, Fog, Snowstorm, Dusk, Night, Count };
struct FAltWeatherLook { const TCHAR* Name; float SunPitch, SunYaw, SunLux; FLinearColor SunTint; float Haze, HazeFall, HazeStart, Cloud, CloudDense; float WindMs, Gust, ColdC, Snow, ExposureLow, ExposureHigh, Bias; FLinearColor Murk; };
ALTITUDE_API const FAltWeatherLook& AltLook(EAltWeather W, bool bFirstWorld = false);

UCLASS()
class ALTITUDE_API AAltWeather : public AActor
{
	GENERATED_BODY()
public:
	AAltWeather(); virtual void Tick(float Dt) override;
	void Set(EAltWeather W, AAltDrone* D);
	void Shelter(float Deep, bool bNoSun); // 0 outside, 1 deep in the rock: skylight and the glow of the clouds cannot reach in there
	EAltWeather Now = EAltWeather::Clear; bool Dark() const { return Now == EAltWeather::Night; }
private:
	float SkyNow = 1, BounceNow = 1, Deep_ = 0; bool bSunOff = false;
	UPROPERTY() TObjectPtr<class UNiagaraComponent> SnowFx; UPROPERTY() TObjectPtr<AAltDrone> Drone; UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> Clouds; UPROPERTY() TObjectPtr<class UStaticMeshComponent> Stars; UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> StarLight;
};
