#include "Foley/GASPFoleyEffectsSet.h"

#include "NiagaraSystem.h"
#include "Materials/MaterialInterface.h"
#include "Sound/SoundBase.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(GASPFoleyEffectsSet)

TArray<FSoftObjectPath> FGASPFootstepEffectsSettings::GetAssetPaths() const
{
	TArray<FSoftObjectPath> AssetPaths;
	for (const auto& AssetPath : {
		     SoundSettings.Sound.ToSoftObjectPath(), DecalSettings.DecalMaterial.ToSoftObjectPath(),
		     ParticleSettings.ParticleSystem.ToSoftObjectPath()
	     })
	{
		if (!AssetPath.IsNull())
		{
			AssetPaths.Add(AssetPath);
		}
	}
	return AssetPaths;
}

const FGASPFootstepEffectsSettings* UGASPFoleyEffectsSet::GetSettingsFromSurface(const EPhysicalSurface Surface) const
{
	const auto* Settings = FoleySettings.Find(Surface);
	return Settings ? Settings : FoleySettings.Find(SurfaceType_Default);
}

TArray<FSoftObjectPath> UGASPFoleyEffectsSet::GetAssetPaths() const
{
	TArray<FSoftObjectPath> AssetPaths;
	for (const auto& [Surface, Settings] : FoleySettings)
	{
		AssetPaths.Append(Settings.GetAssetPaths());
	}
	return AssetPaths;
}
