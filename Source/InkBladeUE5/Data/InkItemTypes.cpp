#include "Data/InkItemTypes.h"

float FInkCharacterAttributes::GetBonusMaxHP() const
{
	return static_cast<float>(FMath::Max(0, Vitality)) * 12.0f;
}

float FInkCharacterAttributes::GetBonusMaxPosture() const
{
	return static_cast<float>(FMath::Max(0, Vitality)) * 4.0f
		+ static_cast<float>(FMath::Max(0, Strength)) * 2.0f;
}

float FInkCharacterAttributes::GetHeavyDamageMultiplier() const
{
	return 1.0f + static_cast<float>(FMath::Max(0, Strength)) * 0.03f;
}

float FInkCharacterAttributes::GetLightAndCritMultiplier() const
{
	return 1.0f + static_cast<float>(FMath::Max(0, Agility)) * 0.025f;
}

float FInkCharacterAttributes::GetQiAndSkillMultiplier() const
{
	return 1.0f + static_cast<float>(FMath::Max(0, Spirit)) * 0.035f;
}

float FInkCharacterAttributes::GetGourdHealMultiplier() const
{
	return 1.0f
		+ static_cast<float>(FMath::Max(0, Spirit)) * 0.02f
		+ static_cast<float>(FMath::Max(0, Vitality)) * 0.01f;
}

float UInkWeaponDataAsset::GetRealmTierMultiplier() const
{
	return UInkItemStatLibrary::GetRealmTierMultiplier(RealmTier);
}

float UInkWeaponDataAsset::GetEffectiveAttack() const
{
	return BaseAttack * GetRealmTierMultiplier();
}

FPrimaryAssetId UInkWeaponDataAsset::GetPrimaryAssetId() const
{
	return FPrimaryAssetId(FPrimaryAssetType(TEXT("InkWeapon")), GetFName());
}

float UInkMartialArtDataAsset::GetRealmTierMultiplier() const
{
	return UInkItemStatLibrary::GetRealmTierMultiplier(RealmTier);
}

FPrimaryAssetId UInkMartialArtDataAsset::GetPrimaryAssetId() const
{
	return FPrimaryAssetId(FPrimaryAssetType(TEXT("InkMartialArt")), GetFName());
}

float UInkItemStatLibrary::GetRealmTierMultiplier(EInkRealmTier RealmTier)
{
	switch (RealmTier)
	{
	case EInkRealmTier::MortalIron:
		return 1.00f;
	case EInkRealmTier::EarthSteel:
		return 1.75f;
	case EInkRealmTier::SkySpirit:
		return 2.80f;
	case EInkRealmTier::SaintDivine:
		return 4.40f;
	case EInkRealmTier::HeavenlySovereign:
		return 6.80f;
	default:
		return 1.00f;
	}
}

float UInkItemStatLibrary::GetBonusMaxHP(const FInkCharacterAttributes& Attributes)
{
	return Attributes.GetBonusMaxHP();
}

float UInkItemStatLibrary::GetBonusMaxPosture(const FInkCharacterAttributes& Attributes)
{
	return Attributes.GetBonusMaxPosture();
}

float UInkItemStatLibrary::GetHeavyDamageMultiplier(const FInkCharacterAttributes& Attributes)
{
	return Attributes.GetHeavyDamageMultiplier();
}

float UInkItemStatLibrary::GetLightAndCritMultiplier(const FInkCharacterAttributes& Attributes)
{
	return Attributes.GetLightAndCritMultiplier();
}

float UInkItemStatLibrary::GetQiAndSkillMultiplier(const FInkCharacterAttributes& Attributes)
{
	return Attributes.GetQiAndSkillMultiplier();
}

float UInkItemStatLibrary::GetGourdHealMultiplier(const FInkCharacterAttributes& Attributes)
{
	return Attributes.GetGourdHealMultiplier();
}
