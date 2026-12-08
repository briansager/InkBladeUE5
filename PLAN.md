# InkBlade: UE5 Edition (`InkBladeUE5`) — 6-Milestone Vertical-Slice Roadmap

- **Engine:** Unreal Engine 5.8.4
- **Toolchain:** Visual Studio Community 2026 Insiders (`MSVC v14.50`, Windows 11 SDK)
- **Architecture:** C++ core gameplay systems + DataAssets + Blueprint presentation/animation hooks

---

## Milestone 1: C++ Foundation, Combat Core, Character & Soft-Lock Camera
**Status:** `[ ] In Progress`
- Clean up placeholder Blueprint-to-C++ bootstrap class (`InkBootstrap`) and configure `InkBladeUE5.Build.cs` (`EnhancedInput`, `Niagara`, `PublicIncludePaths`).
- Add `.gitattributes` for Git LFS tracking of UE binary assets and create `PLAN.md`.
- Implement Murim progression enums, `FInkCharacterAttributes`, `UInkWeaponDataAsset`, and `UInkMartialArtDataAsset` (`Source/InkBladeUE5/Data/InkItemTypes.*`).
- Implement `UInkPostureComponent` (HP, Posture, Sha-Chi, `0.20s` deflect window, guard mitigation, guard-break stagger, and automatic posture recovery).
- Implement `UInkCombatComponent` (4-hit light combo with input buffering, hold-heavy `>= 0.24s`, independent 4-stage `[X]` kick chain, `[R]` Secret Manual ultimate, `[Space]` grounded dodge roll with i-frames, and `AnimNotify` hooks).
- Implement `AInkPlayerCharacter` (third-person camera, Enhanced Input bindings, dynamic robe/accent material customization) and `UInkSoftLockComponent` (`[Tab]` 18m smart soft-lock targeting).
- Verify clean compilation via UnrealBuildTool (`InkBladeUE5Editor Win64 Development`, 0 errors).

## Milestone 2: Animation Blueprints, AnimNotifies, Hitboxes & Combat Feel
**Status:** `[ ] Planned`
- Author `UAnimNotifyState` / `UAnimNotify` classes for combo windows, dodge i-frames, weapon trace hitboxes, and deflect/hitstop sparks.
- Wire `BP_InkPlayerCharacter`, `IMC_InkBlade`, `ABP_InkPlayer`, and initial weapon/kick/roll montages.
- Integrate hitstop, directional camera shake, and Niagara ink-slash / steel-clash VFX.

## Milestone 3: Enemy AI, Duelist StateTree & Boss Posture Encounters
**Status:** `[ ] Planned`
- Implement `AInkEnemyCharacter` sharing `UInkPostureComponent` and `UInkCombatComponent`.
- Build `GameplayStateTree` AI behaviors: spacing, feints, parryable combos, unblockable crimson-flash techniques, and posture-break riposte vulnerability.
- Create a vertical-slice mini-boss encounter with multi-phase martial arts patterns.

## Milestone 4: Inventory, Equipment, Cultivation Realm & Gourd Progression
**Status:** `[ ] Planned`
- Implement `UInkInventoryComponent` and equipment slots (Weapons across all 10 `EInkWeaponClass` archetypes, Armor, Pills, Secret Manuals).
- Support live weapon swapping, socket attachment (`PrimaryGripSocket` / `SecondaryGripSocket`), and attribute/realm scaling (`EInkRealmTier` I–V).
- Implement Medicinal Gourd charges, Shrine rest refills, and Faction reputation hooks (`EInkFaction`).

## Milestone 5: Ink-Wash Stylized Visuals, HUD & Audio Polish
**Status:** `[ ] Planned`
- Implement UMG/CommonUI combat HUD: HP, Posture gauge, Sha-Chi bar, Gourd charges, Boss Posture/HP bar, and target soft-lock reticle.
- Add cel/ink-wash post-process material pass, dynamic robe/accent customization UI, and weapon trail ribbons.
- Integrate martial arts foley, steel deflect chimes, and dynamic combat music layers.

## Milestone 6: Vertical-Slice Arena, Save/Load & Packaging Verification
**Status:** `[ ] Planned`
- Assemble playable Bamboo Courtyard / Mountain Sect vertical-slice level with enemy encounters, shrine checkpoint, and boss duel.
- Implement `USaveGame` serialization for character customization, attributes, equipped gear, and unlocked Secret Manuals.
- Run full PIE soak test, performance profiling, and packaged Win64 Development build verification.
