#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "InkItemTypes.generated.h"

class UAnimMontage;
class UStaticMesh;
class UTexture2D;

/** Murim cultivation & equipment quality tiers with damage/scaling multipliers. */
UENUM(BlueprintType)
enum class EInkRealmTier : uint8
{
	MortalIron        UMETA(DisplayName = "Mortal Iron (Tier I - 1.00x)"),
	EarthSteel        UMETA(DisplayName = "Earth Steel (Tier II - 1.75x)"),
	SkySpirit         UMETA(DisplayName = "Sky Spirit (Tier III - 2.80x)"),
	SaintDivine       UMETA(DisplayName = "Saint Divine (Tier IV - 4.40x)"),
	HeavenlySovereign UMETA(DisplayName = "Heavenly Sovereign (Tier V - 6.80x)")
};

/** Supported Murim weapon archetypes. */
UENUM(BlueprintType)
enum class EInkWeaponClass : uint8
{
	Barehanded     UMETA(DisplayName = "Barehanded"),
	Jian           UMETA(DisplayName = "Jian (Straight Sword)"),
	Dao            UMETA(DisplayName = "Dao (Saber)"),
	Odachi         UMETA(DisplayName = "Odachi"),
	Greatsword     UMETA(DisplayName = "Greatsword"),
	Spear          UMETA(DisplayName = "Spear"),
	Staff          UMETA(DisplayName = "Staff"),
	TwinBlades     UMETA(DisplayName = "Twin Blades"),
	IronFan        UMETA(DisplayName = "Iron Fan"),
	BladedUmbrella UMETA(DisplayName = "Bladed Umbrella")
};

/** Major Murim Jianghu factions. */
UENUM(BlueprintType)
enum class EInkFaction : uint8
{
	None               UMETA(DisplayName = "Unaffiliated"),
	OrthodoxAlliance   UMETA(DisplayName = "Orthodox Alliance"),
	UnorthodoxAlliance UMETA(DisplayName = "Unorthodox Alliance"),
	HeavenlyDemonCult  UMETA(DisplayName = "Heavenly Demon Cult")
};

/** Core Murim regressor character attributes with derived combat/vitality bonuses. */
USTRUCT(BlueprintType)
struct INKBLADEUE5_API FInkCharacterAttributes
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attributes", meta = (ClampMin = "0"))
	int32 Vitality = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attributes", meta = (ClampMin = "0"))
	int32 Strength = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attributes", meta = (ClampMin = "0"))
	int32 Agility = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attributes", meta = (ClampMin = "0"))
	int32 Spirit = 0;

	float GetBonusMaxHP() const;
	float GetBonusMaxPosture() const;
	float GetHeavyDamageMultiplier() const;
	float GetLightAndCritMultiplier() const;
	float GetQiAndSkillMultiplier() const;
	float GetGourdHealMultiplier() const;
};

/** DataAsset defining a Murim weapon, its stats, montages, mesh, and grip sockets. */
UCLASS(BlueprintType)
class INKBLADEUE5_API UInkWeaponDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Identity")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Identity")
	FText ShortSummary;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Identity", meta = (MultiLine = "true"))
	FText FullDescription;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Identity")
	TSoftObjectPtr<UTexture2D> Icon;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Classification")
	EInkWeaponClass WeaponClass = EInkWeaponClass::Jian;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Classification")
	EInkRealmTier RealmTier = EInkRealmTier::MortalIron;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat", meta = (ClampMin = "0.0"))
	float BaseAttack = 28.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat", meta = (ClampMin = "0.0"))
	float PostureDamage = 18.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat", meta = (ClampMin = "0.1", ClampMax = "3.0"))
	float AttackSpeed = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float CritChance = 0.10f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation")
	TArray<TObjectPtr<UAnimMontage>> LightComboMontages;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation")
	TObjectPtr<UAnimMontage> HeavyAttackMontage;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visuals")
	TObjectPtr<UStaticMesh> WeaponMesh;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visuals")
	FName PrimaryGripSocket = FName(TEXT("hand_rSocket"));

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visuals")
	FName SecondaryGripSocket = NAME_None;

	UFUNCTION(BlueprintPure, Category = "InkBlade|Weapon")
	float GetRealmTierMultiplier() const;

	UFUNCTION(BlueprintPure, Category = "InkBlade|Weapon")
	float GetEffectiveAttack() const;

	virtual FPrimaryAssetId GetPrimaryAssetId() const override;
};

/** DataAsset defining an equippable Secret Manual martial art ultimate. */
UCLASS(BlueprintType)
class INKBLADEUE5_API UInkMartialArtDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Identity")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Identity")
	FText ShortSummary;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Identity", meta = (MultiLine = "true"))
	FText FullDescription;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Identity")
	TSoftObjectPtr<UTexture2D> Icon;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Classification")
	EInkRealmTier RealmTier = EInkRealmTier::MortalIron;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat", meta = (ClampMin = "0.0"))
	float ShaChiCost = 35.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat", meta = (ClampMin = "0.0"))
	float CooldownSeconds = 8.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat", meta = (ClampMin = "0.1"))
	float DamageMultiplier = 2.4f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation")
	TObjectPtr<UAnimMontage> UltimateMontage;

	UFUNCTION(BlueprintPure, Category = "InkBlade|MartialArt")
	float GetRealmTierMultiplier() const;

	virtual FPrimaryAssetId GetPrimaryAssetId() const override;
};

/** Blueprint helpers for realm tier multipliers and attribute derived stats. */
UCLASS()
class INKBLADEUE5_API UInkItemStatLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "InkBlade|Stats")
	static float GetRealmTierMultiplier(EInkRealmTier RealmTier);

	UFUNCTION(BlueprintPure, Category = "InkBlade|Stats")
	static float GetBonusMaxHP(const FInkCharacterAttributes& Attributes);

	UFUNCTION(BlueprintPure, Category = "InkBlade|Stats")
	static float GetBonusMaxPosture(const FInkCharacterAttributes& Attributes);

	UFUNCTION(BlueprintPure, Category = "InkBlade|Stats")
	static float GetHeavyDamageMultiplier(const FInkCharacterAttributes& Attributes);

	UFUNCTION(BlueprintPure, Category = "InkBlade|Stats")
	static float GetLightAndCritMultiplier(const FInkCharacterAttributes& Attributes);

	UFUNCTION(BlueprintPure, Category = "InkBlade|Stats")
	static float GetQiAndSkillMultiplier(const FInkCharacterAttributes& Attributes);

	UFUNCTION(BlueprintPure, Category = "InkBlade|Stats")
	static float GetGourdHealMultiplier(const FInkCharacterAttributes& Attributes);
};
