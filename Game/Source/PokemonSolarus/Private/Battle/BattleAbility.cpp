#include "Battle/BattleAbility.h"

#include "Battle/BattleFieldSideConditions.h"
#include "Battle/BattleTypeChart.h"

namespace BattleAbilityPrivate
{
	template <typename IdType>
	IdType MakeNamedId(const TCHAR* Name)
	{
		IdType Result;
		const bool bCreated = IdType::TryCreate(FName(Name), Result);
		check(bCreated);
		return Result;
	}

	const TCHAR* GetKindName(const EBattleAbilityKind Kind)
	{
		switch (Kind)
		{
		case EBattleAbilityKind::Blaze: return TEXT("Blaze");
		case EBattleAbilityKind::Overgrow: return TEXT("Overgrow");
		case EBattleAbilityKind::Intimidate: return TEXT("Intimidate");
		case EBattleAbilityKind::Levitate: return TEXT("Levitate");
		case EBattleAbilityKind::Drizzle: return TEXT("Drizzle");
		case EBattleAbilityKind::SpeedBoost: return TEXT("SpeedBoost");
		case EBattleAbilityKind::MagicGuard: return TEXT("MagicGuard");
		case EBattleAbilityKind::MoldBreaker: return TEXT("MoldBreaker");
		case EBattleAbilityKind::Torrent: return TEXT("Torrent");
		case EBattleAbilityKind::Swarm: return TEXT("Swarm");
		case EBattleAbilityKind::Adaptability: return TEXT("Adaptability");
		case EBattleAbilityKind::TintedLens: return TEXT("TintedLens");
		case EBattleAbilityKind::Technician: return TEXT("Technician");
		case EBattleAbilityKind::Guts: return TEXT("Guts");
		case EBattleAbilityKind::ThickFat: return TEXT("ThickFat");
		case EBattleAbilityKind::Filter: return TEXT("Filter");
		case EBattleAbilityKind::Reckless: return TEXT("Reckless");
		case EBattleAbilityKind::RockHead: return TEXT("RockHead");
		case EBattleAbilityKind::Chlorophyll: return TEXT("Chlorophyll");
		case EBattleAbilityKind::ShieldDust: return TEXT("ShieldDust");
		case EBattleAbilityKind::RunAway: return TEXT("RunAway");
		case EBattleAbilityKind::CompoundEyes: return TEXT("CompoundEyes");
		case EBattleAbilityKind::Sniper: return TEXT("Sniper");
		case EBattleAbilityKind::KeenEye: return TEXT("KeenEye");
		case EBattleAbilityKind::TangledFeet: return TEXT("TangledFeet");
		case EBattleAbilityKind::Static: return TEXT("Static");
		case EBattleAbilityKind::LightningRod: return TEXT("LightningRod");
		case EBattleAbilityKind::SandVeil: return TEXT("SandVeil");
		case EBattleAbilityKind::PoisonPoint: return TEXT("PoisonPoint");
		case EBattleAbilityKind::FlashFire: return TEXT("FlashFire");
		case EBattleAbilityKind::Competitive: return TEXT("Competitive");
		case EBattleAbilityKind::InnerFocus: return TEXT("InnerFocus");
		case EBattleAbilityKind::EffectSpore: return TEXT("EffectSpore");
		case EBattleAbilityKind::ArenaTrap: return TEXT("ArenaTrap");
		case EBattleAbilityKind::Limber: return TEXT("Limber");
		case EBattleAbilityKind::SwiftSwim: return TEXT("SwiftSwim");
		case EBattleAbilityKind::VitalSpirit: return TEXT("VitalSpirit");
		case EBattleAbilityKind::AngerPoint: return TEXT("AngerPoint");
		case EBattleAbilityKind::BattleArmor: return TEXT("BattleArmor");
		case EBattleAbilityKind::ShellArmor: return TEXT("ShellArmor");
		case EBattleAbilityKind::Sturdy: return TEXT("Sturdy");
		case EBattleAbilityKind::WaterAbsorb: return TEXT("WaterAbsorb");
		case EBattleAbilityKind::VoltAbsorb: return TEXT("VoltAbsorb");
		case EBattleAbilityKind::DrySkin: return TEXT("DrySkin");
		case EBattleAbilityKind::Damp: return TEXT("Damp");
		case EBattleAbilityKind::Multiscale: return TEXT("Multiscale");
		case EBattleAbilityKind::MarvelScale: return TEXT("MarvelScale");
		case EBattleAbilityKind::Immunity: return TEXT("Immunity");
		case EBattleAbilityKind::Insomnia: return TEXT("Insomnia");
		case EBattleAbilityKind::WaterVeil: return TEXT("WaterVeil");
		case EBattleAbilityKind::OwnTempo: return TEXT("OwnTempo");
		case EBattleAbilityKind::Oblivious: return TEXT("Oblivious");
		case EBattleAbilityKind::LeafGuard: return TEXT("LeafGuard");
		case EBattleAbilityKind::ClearBody: return TEXT("ClearBody");
		case EBattleAbilityKind::HyperCutter: return TEXT("HyperCutter");
		case EBattleAbilityKind::BigPecks: return TEXT("BigPecks");
		case EBattleAbilityKind::Overcoat: return TEXT("Overcoat");
		case EBattleAbilityKind::Hustle: return TEXT("Hustle");
		case EBattleAbilityKind::SheerForce: return TEXT("SheerForce");
		case EBattleAbilityKind::SolarPower: return TEXT("SolarPower");
		case EBattleAbilityKind::SandForce: return TEXT("SandForce");
		case EBattleAbilityKind::Analytic: return TEXT("Analytic");
		case EBattleAbilityKind::SkillLink: return TEXT("SkillLink");
		case EBattleAbilityKind::SereneGrace: return TEXT("SereneGrace");
		case EBattleAbilityKind::NoGuard: return TEXT("NoGuard");
		case EBattleAbilityKind::Scrappy: return TEXT("Scrappy");
		case EBattleAbilityKind::Unaware: return TEXT("Unaware");
		case EBattleAbilityKind::Infiltrator: return TEXT("Infiltrator");
		case EBattleAbilityKind::WonderSkin: return TEXT("WonderSkin");
		case EBattleAbilityKind::FlameBody: return TEXT("FlameBody");
		case EBattleAbilityKind::PoisonTouch: return TEXT("PoisonTouch");
		case EBattleAbilityKind::CursedBody: return TEXT("CursedBody");
		case EBattleAbilityKind::Aftermath: return TEXT("Aftermath");
		case EBattleAbilityKind::LiquidOoze: return TEXT("LiquidOoze");
		case EBattleAbilityKind::Stench: return TEXT("Stench");
		case EBattleAbilityKind::Synchronize: return TEXT("Synchronize");
		case EBattleAbilityKind::Defiant: return TEXT("Defiant");
		case EBattleAbilityKind::Justified: return TEXT("Justified");
		case EBattleAbilityKind::Rattled: return TEXT("Rattled");
		case EBattleAbilityKind::WeakArmor: return TEXT("WeakArmor");
		case EBattleAbilityKind::Steadfast: return TEXT("Steadfast");
		case EBattleAbilityKind::Moxie: return TEXT("Moxie");
		case EBattleAbilityKind::Download: return TEXT("Download");
		case EBattleAbilityKind::QuickFeet: return TEXT("QuickFeet");
		case EBattleAbilityKind::SandRush: return TEXT("SandRush");
		case EBattleAbilityKind::NaturalCure: return TEXT("NaturalCure");
		case EBattleAbilityKind::Regenerator: return TEXT("Regenerator");
		case EBattleAbilityKind::ShedSkin: return TEXT("ShedSkin");
		case EBattleAbilityKind::Hydration: return TEXT("Hydration");
		case EBattleAbilityKind::RainDish: return TEXT("RainDish");
		case EBattleAbilityKind::EarlyBird: return TEXT("EarlyBird");
		case EBattleAbilityKind::Drought: return TEXT("Drought");
		case EBattleAbilityKind::CloudNine: return TEXT("CloudNine");
		case EBattleAbilityKind::MagnetPull: return TEXT("MagnetPull");
		case EBattleAbilityKind::Pressure: return TEXT("Pressure");
		case EBattleAbilityKind::StickyHold: return TEXT("StickyHold");
		case EBattleAbilityKind::Unburden: return TEXT("Unburden");
		case EBattleAbilityKind::Harvest: return TEXT("Harvest");
		case EBattleAbilityKind::Unnerve: return TEXT("Unnerve");
		case EBattleAbilityKind::Pickup: return TEXT("Pickup");
		case EBattleAbilityKind::Frisk: return TEXT("Frisk");
		case EBattleAbilityKind::Forewarn: return TEXT("Forewarn");
		case EBattleAbilityKind::Anticipation: return TEXT("Anticipation");
		case EBattleAbilityKind::FriendGuard: return TEXT("FriendGuard");
		case EBattleAbilityKind::Healer: return TEXT("Healer");
		case EBattleAbilityKind::Soundproof: return TEXT("Soundproof");
		case EBattleAbilityKind::IronFist: return TEXT("IronFist");
		case EBattleAbilityKind::IceBody: return TEXT("IceBody");
		case EBattleAbilityKind::SnowCloak: return TEXT("SnowCloak");
		case EBattleAbilityKind::Trace: return TEXT("Trace");
		case EBattleAbilityKind::Imposter: return TEXT("Imposter");
		default: return TEXT("Invalid");
		}
	}

	FBattleAbilityItemHookDefinition MakeHookDefinition(
		const FAbilityId& AbilityId,
		const EBattleAbilityKind Kind,
		const TCHAR* HookName,
		const EBattleAbilityItemHookPoint HookPoint,
		const EBattleAbilityItemEffectKind EffectKind,
		const EBattleTriggerPhase Phase,
		const EBattleAbilityItemRevealPolicy RevealPolicy,
		const bool bBreakable,
		const int32 Order = 0,
		const int32 Suborder = 0,
		const bool bRepeatable = false)
	{
		const TCHAR* KindName = GetKindName(Kind);
		FBattleAbilityItemHookDefinition Definition;
		Definition.HookId = MakeNamedId<FDefinitionId>(
			*FString::Printf(TEXT("Hook.Ability.%s.%s"), KindName, HookName));
		Definition.HookPoint = HookPoint;
		Definition.EffectKind = EffectKind;
		Definition.TriggerRule.Phase = Phase;
		Definition.TriggerRule.EffectId = MakeNamedId<FBattleTriggerEffectId>(
			*FString::Printf(TEXT("HookEffect.Ability.%s.%s"), KindName, HookName));
		Definition.TriggerRule.PayloadId = AbilityId.GetDefinitionId();
		Definition.TriggerRule.Order = Order;
		Definition.TriggerRule.Suborder = Suborder;
		Definition.TriggerRule.bRepeatable = bRepeatable;
		Definition.RevealPolicy = RevealPolicy;
		Definition.bBreakable = bBreakable;
		return Definition;
	}

	bool IsKnownPhase(const EBattleTriggerPhase Phase)
	{
		return static_cast<uint8>(Phase) <= static_cast<uint8>(EBattleTriggerPhase::Expiry);
	}

	bool AreSameHook(
		const FBattleAbilityItemHookDefinition& Left,
		const FBattleAbilityItemHookDefinition& Right)
	{
		return Left.HookId == Right.HookId
			&& Left.HookPoint == Right.HookPoint
			&& Left.EffectKind == Right.EffectKind
			&& Left.TriggerRule.Phase == Right.TriggerRule.Phase
			&& Left.TriggerRule.EffectId == Right.TriggerRule.EffectId
			&& Left.TriggerRule.PayloadId == Right.TriggerRule.PayloadId
			&& Left.TriggerRule.Order == Right.TriggerRule.Order
			&& Left.TriggerRule.Priority == Right.TriggerRule.Priority
			&& Left.TriggerRule.Suborder == Right.TriggerRule.Suborder
			&& Left.TriggerRule.bRepeatable == Right.TriggerRule.bRepeatable
			&& Left.TriggerRule.bDecrementDurationBeforeEffect
				== Right.TriggerRule.bDecrementDurationBeforeEffect
			&& Left.RevealPolicy == Right.RevealPolicy
			&& Left.bBreakable == Right.bBreakable;
	}
}

FAbilityId FBattleAbilityRules::GetBlazeId()
{
	return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.Blaze"));
}

FAbilityId FBattleAbilityRules::GetOvergrowId()
{
	return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.Overgrow"));
}

FAbilityId FBattleAbilityRules::GetIntimidateId()
{
	return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.Intimidate"));
}

FAbilityId FBattleAbilityRules::GetLevitateId()
{
	return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.Levitate"));
}

FAbilityId FBattleAbilityRules::GetDrizzleId()
{
	return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.Drizzle"));
}

FAbilityId FBattleAbilityRules::GetSpeedBoostId()
{
	return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.SpeedBoost"));
}

FAbilityId FBattleAbilityRules::GetMagicGuardId()
{
	return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.MagicGuard"));
}

FAbilityId FBattleAbilityRules::GetMoldBreakerId()
{
	return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.MoldBreaker"));
}

FAbilityId FBattleAbilityRules::GetTorrentId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.Torrent")); }
FAbilityId FBattleAbilityRules::GetSwarmId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.Swarm")); }
FAbilityId FBattleAbilityRules::GetAdaptabilityId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.Adaptability")); }
FAbilityId FBattleAbilityRules::GetTintedLensId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.TintedLens")); }
FAbilityId FBattleAbilityRules::GetTechnicianId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.Technician")); }
FAbilityId FBattleAbilityRules::GetGutsId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.Guts")); }
FAbilityId FBattleAbilityRules::GetThickFatId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.ThickFat")); }
FAbilityId FBattleAbilityRules::GetFilterId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.Filter")); }
FAbilityId FBattleAbilityRules::GetRecklessId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.Reckless")); }
FAbilityId FBattleAbilityRules::GetRockHeadId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.RockHead")); }
FAbilityId FBattleAbilityRules::GetChlorophyllId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.Chlorophyll")); }
FAbilityId FBattleAbilityRules::GetShieldDustId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.ShieldDust")); }
FAbilityId FBattleAbilityRules::GetRunAwayId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.RunAway")); }
FAbilityId FBattleAbilityRules::GetCompoundEyesId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.CompoundEyes")); }
FAbilityId FBattleAbilityRules::GetSniperId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.Sniper")); }
FAbilityId FBattleAbilityRules::GetKeenEyeId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.KeenEye")); }
FAbilityId FBattleAbilityRules::GetTangledFeetId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.TangledFeet")); }
FAbilityId FBattleAbilityRules::GetStaticId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.Static")); }
FAbilityId FBattleAbilityRules::GetLightningRodId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.LightningRod")); }
FAbilityId FBattleAbilityRules::GetSandVeilId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.SandVeil")); }
FAbilityId FBattleAbilityRules::GetPoisonPointId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.PoisonPoint")); }
FAbilityId FBattleAbilityRules::GetFlashFireId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.FlashFire")); }
FAbilityId FBattleAbilityRules::GetCompetitiveId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.Competitive")); }
FAbilityId FBattleAbilityRules::GetInnerFocusId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.InnerFocus")); }
FAbilityId FBattleAbilityRules::GetEffectSporeId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.EffectSpore")); }
FAbilityId FBattleAbilityRules::GetArenaTrapId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.ArenaTrap")); }
FAbilityId FBattleAbilityRules::GetLimberId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.Limber")); }
FAbilityId FBattleAbilityRules::GetSwiftSwimId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.SwiftSwim")); }
FAbilityId FBattleAbilityRules::GetVitalSpiritId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.VitalSpirit")); }
FAbilityId FBattleAbilityRules::GetAngerPointId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.AngerPoint")); }
FAbilityId FBattleAbilityRules::GetBattleArmorId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.BattleArmor")); }
FAbilityId FBattleAbilityRules::GetShellArmorId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.ShellArmor")); }
FAbilityId FBattleAbilityRules::GetSturdyId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.Sturdy")); }
FAbilityId FBattleAbilityRules::GetWaterAbsorbId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.WaterAbsorb")); }
FAbilityId FBattleAbilityRules::GetVoltAbsorbId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.VoltAbsorb")); }
FAbilityId FBattleAbilityRules::GetDrySkinId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.DrySkin")); }
FAbilityId FBattleAbilityRules::GetDampId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.Damp")); }
FAbilityId FBattleAbilityRules::GetMultiscaleId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.Multiscale")); }
FAbilityId FBattleAbilityRules::GetMarvelScaleId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.MarvelScale")); }
FAbilityId FBattleAbilityRules::GetImmunityId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.Immunity")); }
FAbilityId FBattleAbilityRules::GetInsomniaId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.Insomnia")); }
FAbilityId FBattleAbilityRules::GetWaterVeilId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.WaterVeil")); }
FAbilityId FBattleAbilityRules::GetOwnTempoId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.OwnTempo")); }
FAbilityId FBattleAbilityRules::GetObliviousId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.Oblivious")); }
FAbilityId FBattleAbilityRules::GetLeafGuardId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.LeafGuard")); }
FAbilityId FBattleAbilityRules::GetClearBodyId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.ClearBody")); }
FAbilityId FBattleAbilityRules::GetHyperCutterId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.HyperCutter")); }
FAbilityId FBattleAbilityRules::GetBigPecksId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.BigPecks")); }
FAbilityId FBattleAbilityRules::GetOvercoatId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.Overcoat")); }
FAbilityId FBattleAbilityRules::GetHustleId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.Hustle")); }
FAbilityId FBattleAbilityRules::GetSheerForceId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.SheerForce")); }
FAbilityId FBattleAbilityRules::GetSolarPowerId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.SolarPower")); }
FAbilityId FBattleAbilityRules::GetSandForceId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.SandForce")); }
FAbilityId FBattleAbilityRules::GetAnalyticId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.Analytic")); }
FAbilityId FBattleAbilityRules::GetSkillLinkId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.SkillLink")); }
FAbilityId FBattleAbilityRules::GetSereneGraceId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.SereneGrace")); }
FAbilityId FBattleAbilityRules::GetNoGuardId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.NoGuard")); }
FAbilityId FBattleAbilityRules::GetScrappyId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.Scrappy")); }
FAbilityId FBattleAbilityRules::GetUnawareId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.Unaware")); }
FAbilityId FBattleAbilityRules::GetInfiltratorId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.Infiltrator")); }
FAbilityId FBattleAbilityRules::GetWonderSkinId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.WonderSkin")); }
FAbilityId FBattleAbilityRules::GetFlameBodyId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.FlameBody")); }
FAbilityId FBattleAbilityRules::GetPoisonTouchId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.PoisonTouch")); }
FAbilityId FBattleAbilityRules::GetCursedBodyId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.CursedBody")); }
FAbilityId FBattleAbilityRules::GetAftermathId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.Aftermath")); }
FAbilityId FBattleAbilityRules::GetLiquidOozeId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.LiquidOoze")); }
FAbilityId FBattleAbilityRules::GetStenchId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.Stench")); }
FAbilityId FBattleAbilityRules::GetSynchronizeId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.Synchronize")); }
FAbilityId FBattleAbilityRules::GetDefiantId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.Defiant")); }
FAbilityId FBattleAbilityRules::GetJustifiedId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.Justified")); }
FAbilityId FBattleAbilityRules::GetRattledId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.Rattled")); }
FAbilityId FBattleAbilityRules::GetWeakArmorId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.WeakArmor")); }
FAbilityId FBattleAbilityRules::GetSteadfastId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.Steadfast")); }
FAbilityId FBattleAbilityRules::GetMoxieId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.Moxie")); }
FAbilityId FBattleAbilityRules::GetDownloadId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.Download")); }
FAbilityId FBattleAbilityRules::GetQuickFeetId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.QuickFeet")); }
FAbilityId FBattleAbilityRules::GetSandRushId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.SandRush")); }
FAbilityId FBattleAbilityRules::GetNaturalCureId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.NaturalCure")); }
FAbilityId FBattleAbilityRules::GetRegeneratorId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.Regenerator")); }
FAbilityId FBattleAbilityRules::GetShedSkinId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.ShedSkin")); }
FAbilityId FBattleAbilityRules::GetHydrationId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.Hydration")); }
FAbilityId FBattleAbilityRules::GetRainDishId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.RainDish")); }
FAbilityId FBattleAbilityRules::GetEarlyBirdId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.EarlyBird")); }
FAbilityId FBattleAbilityRules::GetDroughtId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.Drought")); }
FAbilityId FBattleAbilityRules::GetCloudNineId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.CloudNine")); }
FAbilityId FBattleAbilityRules::GetMagnetPullId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.MagnetPull")); }
FAbilityId FBattleAbilityRules::GetPressureId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.Pressure")); }
FAbilityId FBattleAbilityRules::GetStickyHoldId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.StickyHold")); }
FAbilityId FBattleAbilityRules::GetUnburdenId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.Unburden")); }
FAbilityId FBattleAbilityRules::GetHarvestId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.Harvest")); }
FAbilityId FBattleAbilityRules::GetUnnerveId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.Unnerve")); }
FAbilityId FBattleAbilityRules::GetPickupId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.Pickup")); }
FAbilityId FBattleAbilityRules::GetFriskId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.Frisk")); }
FAbilityId FBattleAbilityRules::GetForewarnId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.Forewarn")); }
FAbilityId FBattleAbilityRules::GetAnticipationId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.Anticipation")); }
FAbilityId FBattleAbilityRules::GetFriendGuardId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.FriendGuard")); }
FAbilityId FBattleAbilityRules::GetHealerId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.Healer")); }
FAbilityId FBattleAbilityRules::GetSoundproofId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.Soundproof")); }
FAbilityId FBattleAbilityRules::GetIronFistId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.IronFist")); }
FAbilityId FBattleAbilityRules::GetIceBodyId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.IceBody")); }
FAbilityId FBattleAbilityRules::GetSnowCloakId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.SnowCloak")); }
FAbilityId FBattleAbilityRules::GetTraceId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.Trace")); }
FAbilityId FBattleAbilityRules::GetImposterId() { return BattleAbilityPrivate::MakeNamedId<FAbilityId>(TEXT("Ability.Imposter")); }

TArray<FAbilityId> FBattleAbilityRules::GetCanonicalIds()
{
	return {
		GetBlazeId(),
		GetOvergrowId(),
		GetIntimidateId(),
		GetLevitateId(),
		GetDrizzleId(),
		GetSpeedBoostId(),
		GetMagicGuardId(),
		GetMoldBreakerId(),
		GetTorrentId(), GetSwarmId(), GetAdaptabilityId(), GetTintedLensId(),
		GetTechnicianId(), GetGutsId(), GetThickFatId(), GetFilterId(),
		GetRecklessId(), GetRockHeadId(), GetChlorophyllId(), GetShieldDustId(),
		GetRunAwayId(), GetCompoundEyesId(), GetSniperId(), GetKeenEyeId(),
		GetTangledFeetId(), GetStaticId(), GetLightningRodId(), GetSandVeilId(),
		GetPoisonPointId(), GetFlashFireId(), GetCompetitiveId(), GetInnerFocusId(),
		GetEffectSporeId(), GetArenaTrapId(), GetLimberId(), GetSwiftSwimId(),
		GetVitalSpiritId(), GetAngerPointId(), GetBattleArmorId(), GetShellArmorId(),
		GetSturdyId(), GetWaterAbsorbId(), GetVoltAbsorbId(), GetDrySkinId(),
		GetDampId(), GetMultiscaleId(), GetMarvelScaleId(),
		GetImmunityId(), GetInsomniaId(), GetWaterVeilId(), GetOwnTempoId(), GetObliviousId(),
		GetLeafGuardId(), GetClearBodyId(), GetHyperCutterId(), GetBigPecksId(), GetOvercoatId(),
		GetHustleId(), GetSheerForceId(), GetSolarPowerId(), GetSandForceId(), GetAnalyticId(), GetSkillLinkId(),
		GetSereneGraceId(), GetNoGuardId(), GetScrappyId(), GetUnawareId(), GetInfiltratorId(), GetWonderSkinId(),
		GetFlameBodyId(), GetPoisonTouchId(), GetCursedBodyId(), GetAftermathId(), GetLiquidOozeId(),
		GetStenchId(), GetSynchronizeId(),
		GetDefiantId(), GetJustifiedId(), GetRattledId(), GetWeakArmorId(), GetSteadfastId(),
		GetMoxieId(), GetDownloadId(), GetQuickFeetId(), GetSandRushId(),
		GetNaturalCureId(), GetRegeneratorId(), GetShedSkinId(), GetHydrationId(), GetRainDishId(),
		GetEarlyBirdId(), GetDroughtId(), GetCloudNineId(), GetMagnetPullId(), GetPressureId(),
		GetStickyHoldId(), GetUnburdenId(), GetHarvestId(), GetUnnerveId(), GetPickupId(),
		GetFriskId(), GetForewarnId(), GetAnticipationId(), GetFriendGuardId(), GetHealerId(),
		GetSoundproofId(), GetIronFistId(), GetIceBodyId(), GetSnowCloakId(), GetTraceId(),
		GetImposterId()
	};
}

EBattleAbilityKind FBattleAbilityRules::GetKind(const FAbilityId& AbilityId)
{
	if (!AbilityId.IsValid()) return EBattleAbilityKind::None;
	if (AbilityId == GetBlazeId()) return EBattleAbilityKind::Blaze;
	if (AbilityId == GetOvergrowId()) return EBattleAbilityKind::Overgrow;
	if (AbilityId == GetIntimidateId()) return EBattleAbilityKind::Intimidate;
	if (AbilityId == GetLevitateId()) return EBattleAbilityKind::Levitate;
	if (AbilityId == GetDrizzleId()) return EBattleAbilityKind::Drizzle;
	if (AbilityId == GetSpeedBoostId()) return EBattleAbilityKind::SpeedBoost;
	if (AbilityId == GetMagicGuardId()) return EBattleAbilityKind::MagicGuard;
	if (AbilityId == GetMoldBreakerId()) return EBattleAbilityKind::MoldBreaker;
	if (AbilityId == GetTorrentId()) return EBattleAbilityKind::Torrent;
	if (AbilityId == GetSwarmId()) return EBattleAbilityKind::Swarm;
	if (AbilityId == GetAdaptabilityId()) return EBattleAbilityKind::Adaptability;
	if (AbilityId == GetTintedLensId()) return EBattleAbilityKind::TintedLens;
	if (AbilityId == GetTechnicianId()) return EBattleAbilityKind::Technician;
	if (AbilityId == GetGutsId()) return EBattleAbilityKind::Guts;
	if (AbilityId == GetThickFatId()) return EBattleAbilityKind::ThickFat;
	if (AbilityId == GetFilterId()) return EBattleAbilityKind::Filter;
	if (AbilityId == GetRecklessId()) return EBattleAbilityKind::Reckless;
	if (AbilityId == GetRockHeadId()) return EBattleAbilityKind::RockHead;
	if (AbilityId == GetChlorophyllId()) return EBattleAbilityKind::Chlorophyll;
	if (AbilityId == GetShieldDustId()) return EBattleAbilityKind::ShieldDust;
	if (AbilityId == GetRunAwayId()) return EBattleAbilityKind::RunAway;
	if (AbilityId == GetCompoundEyesId()) return EBattleAbilityKind::CompoundEyes;
	if (AbilityId == GetSniperId()) return EBattleAbilityKind::Sniper;
	if (AbilityId == GetKeenEyeId()) return EBattleAbilityKind::KeenEye;
	if (AbilityId == GetTangledFeetId()) return EBattleAbilityKind::TangledFeet;
	if (AbilityId == GetStaticId()) return EBattleAbilityKind::Static;
	if (AbilityId == GetLightningRodId()) return EBattleAbilityKind::LightningRod;
	if (AbilityId == GetSandVeilId()) return EBattleAbilityKind::SandVeil;
	if (AbilityId == GetPoisonPointId()) return EBattleAbilityKind::PoisonPoint;
	if (AbilityId == GetFlashFireId()) return EBattleAbilityKind::FlashFire;
	if (AbilityId == GetCompetitiveId()) return EBattleAbilityKind::Competitive;
	if (AbilityId == GetInnerFocusId()) return EBattleAbilityKind::InnerFocus;
	if (AbilityId == GetEffectSporeId()) return EBattleAbilityKind::EffectSpore;
	if (AbilityId == GetArenaTrapId()) return EBattleAbilityKind::ArenaTrap;
	if (AbilityId == GetLimberId()) return EBattleAbilityKind::Limber;
	if (AbilityId == GetSwiftSwimId()) return EBattleAbilityKind::SwiftSwim;
	if (AbilityId == GetVitalSpiritId()) return EBattleAbilityKind::VitalSpirit;
	if (AbilityId == GetAngerPointId()) return EBattleAbilityKind::AngerPoint;
	if (AbilityId == GetBattleArmorId()) return EBattleAbilityKind::BattleArmor;
	if (AbilityId == GetShellArmorId()) return EBattleAbilityKind::ShellArmor;
	if (AbilityId == GetSturdyId()) return EBattleAbilityKind::Sturdy;
	if (AbilityId == GetWaterAbsorbId()) return EBattleAbilityKind::WaterAbsorb;
	if (AbilityId == GetVoltAbsorbId()) return EBattleAbilityKind::VoltAbsorb;
	if (AbilityId == GetDrySkinId()) return EBattleAbilityKind::DrySkin;
	if (AbilityId == GetDampId()) return EBattleAbilityKind::Damp;
	if (AbilityId == GetMultiscaleId()) return EBattleAbilityKind::Multiscale;
	if (AbilityId == GetMarvelScaleId()) return EBattleAbilityKind::MarvelScale;
	if (AbilityId == GetImmunityId()) return EBattleAbilityKind::Immunity;
	if (AbilityId == GetInsomniaId()) return EBattleAbilityKind::Insomnia;
	if (AbilityId == GetWaterVeilId()) return EBattleAbilityKind::WaterVeil;
	if (AbilityId == GetOwnTempoId()) return EBattleAbilityKind::OwnTempo;
	if (AbilityId == GetObliviousId()) return EBattleAbilityKind::Oblivious;
	if (AbilityId == GetLeafGuardId()) return EBattleAbilityKind::LeafGuard;
	if (AbilityId == GetClearBodyId()) return EBattleAbilityKind::ClearBody;
	if (AbilityId == GetHyperCutterId()) return EBattleAbilityKind::HyperCutter;
	if (AbilityId == GetBigPecksId()) return EBattleAbilityKind::BigPecks;
	if (AbilityId == GetOvercoatId()) return EBattleAbilityKind::Overcoat;
	if (AbilityId == GetHustleId()) return EBattleAbilityKind::Hustle;
	if (AbilityId == GetSheerForceId()) return EBattleAbilityKind::SheerForce;
	if (AbilityId == GetSolarPowerId()) return EBattleAbilityKind::SolarPower;
	if (AbilityId == GetSandForceId()) return EBattleAbilityKind::SandForce;
	if (AbilityId == GetAnalyticId()) return EBattleAbilityKind::Analytic;
	if (AbilityId == GetSkillLinkId()) return EBattleAbilityKind::SkillLink;
	if (AbilityId == GetSereneGraceId()) return EBattleAbilityKind::SereneGrace;
	if (AbilityId == GetNoGuardId()) return EBattleAbilityKind::NoGuard;
	if (AbilityId == GetScrappyId()) return EBattleAbilityKind::Scrappy;
	if (AbilityId == GetUnawareId()) return EBattleAbilityKind::Unaware;
	if (AbilityId == GetInfiltratorId()) return EBattleAbilityKind::Infiltrator;
	if (AbilityId == GetWonderSkinId()) return EBattleAbilityKind::WonderSkin;
	if (AbilityId == GetFlameBodyId()) return EBattleAbilityKind::FlameBody;
	if (AbilityId == GetPoisonTouchId()) return EBattleAbilityKind::PoisonTouch;
	if (AbilityId == GetCursedBodyId()) return EBattleAbilityKind::CursedBody;
	if (AbilityId == GetAftermathId()) return EBattleAbilityKind::Aftermath;
	if (AbilityId == GetLiquidOozeId()) return EBattleAbilityKind::LiquidOoze;
	if (AbilityId == GetStenchId()) return EBattleAbilityKind::Stench;
	if (AbilityId == GetSynchronizeId()) return EBattleAbilityKind::Synchronize;
	if (AbilityId == GetDefiantId()) return EBattleAbilityKind::Defiant;
	if (AbilityId == GetJustifiedId()) return EBattleAbilityKind::Justified;
	if (AbilityId == GetRattledId()) return EBattleAbilityKind::Rattled;
	if (AbilityId == GetWeakArmorId()) return EBattleAbilityKind::WeakArmor;
	if (AbilityId == GetSteadfastId()) return EBattleAbilityKind::Steadfast;
	if (AbilityId == GetMoxieId()) return EBattleAbilityKind::Moxie;
	if (AbilityId == GetDownloadId()) return EBattleAbilityKind::Download;
	if (AbilityId == GetQuickFeetId()) return EBattleAbilityKind::QuickFeet;
	if (AbilityId == GetSandRushId()) return EBattleAbilityKind::SandRush;
	if (AbilityId == GetNaturalCureId()) return EBattleAbilityKind::NaturalCure;
	if (AbilityId == GetRegeneratorId()) return EBattleAbilityKind::Regenerator;
	if (AbilityId == GetShedSkinId()) return EBattleAbilityKind::ShedSkin;
	if (AbilityId == GetHydrationId()) return EBattleAbilityKind::Hydration;
	if (AbilityId == GetRainDishId()) return EBattleAbilityKind::RainDish;
	if (AbilityId == GetEarlyBirdId()) return EBattleAbilityKind::EarlyBird;
	if (AbilityId == GetDroughtId()) return EBattleAbilityKind::Drought;
	if (AbilityId == GetCloudNineId()) return EBattleAbilityKind::CloudNine;
	if (AbilityId == GetMagnetPullId()) return EBattleAbilityKind::MagnetPull;
	if (AbilityId == GetPressureId()) return EBattleAbilityKind::Pressure;
	if (AbilityId == GetStickyHoldId()) return EBattleAbilityKind::StickyHold;
	if (AbilityId == GetUnburdenId()) return EBattleAbilityKind::Unburden;
	if (AbilityId == GetHarvestId()) return EBattleAbilityKind::Harvest;
	if (AbilityId == GetUnnerveId()) return EBattleAbilityKind::Unnerve;
	if (AbilityId == GetPickupId()) return EBattleAbilityKind::Pickup;
	if (AbilityId == GetFriskId()) return EBattleAbilityKind::Frisk;
	if (AbilityId == GetForewarnId()) return EBattleAbilityKind::Forewarn;
	if (AbilityId == GetAnticipationId()) return EBattleAbilityKind::Anticipation;
	if (AbilityId == GetFriendGuardId()) return EBattleAbilityKind::FriendGuard;
	if (AbilityId == GetHealerId()) return EBattleAbilityKind::Healer;
	if (AbilityId == GetSoundproofId()) return EBattleAbilityKind::Soundproof;
	if (AbilityId == GetIronFistId()) return EBattleAbilityKind::IronFist;
	if (AbilityId == GetIceBodyId()) return EBattleAbilityKind::IceBody;
	if (AbilityId == GetSnowCloakId()) return EBattleAbilityKind::SnowCloak;
	if (AbilityId == GetTraceId()) return EBattleAbilityKind::Trace;
	if (AbilityId == GetImposterId()) return EBattleAbilityKind::Imposter;
	return EBattleAbilityKind::Invalid;
}

bool FBattleAbilityRules::IsCanonical(const FAbilityId& AbilityId)
{
	const EBattleAbilityKind Kind = GetKind(AbilityId);
	return Kind != EBattleAbilityKind::None && Kind != EBattleAbilityKind::Invalid;
}

bool FBattleAbilityRules::TryBuildHookDefinitions(
	const FAbilityId& AbilityId,
	TArray<FBattleAbilityItemHookDefinition>& OutDefinitions)
{
	OutDefinitions.Reset();
	const EBattleAbilityKind Kind = GetKind(AbilityId);
	using EHook = EBattleAbilityItemHookPoint;
	using EEffect = EBattleAbilityItemEffectKind;
	using EReveal = EBattleAbilityItemRevealPolicy;

	auto Add = [&OutDefinitions, &AbilityId, Kind](
		const TCHAR* HookName,
		const EHook HookPoint,
		const EEffect EffectKind,
		const EBattleTriggerPhase Phase,
		const EReveal RevealPolicy,
		const bool bBreakable = false,
		const int32 Order = 0,
		const int32 Suborder = 0,
		const bool bRepeatable = false)
	{
		OutDefinitions.Add(BattleAbilityPrivate::MakeHookDefinition(
			AbilityId,
			Kind,
			HookName,
			HookPoint,
			EffectKind,
			Phase,
			RevealPolicy,
			bBreakable,
			Order,
			Suborder,
			bRepeatable));
	};

	switch (Kind)
	{
	case EBattleAbilityKind::Blaze:
		Add(TEXT("OffensiveStat"), EHook::OffensiveStat, EEffect::Modify,
			EBattleTriggerPhase::BeforeDamage, EReveal::OnAppliedEffect,
			false, 0, 0, true);
		break;
	case EBattleAbilityKind::Overgrow:
		Add(TEXT("OffensiveStat"), EHook::OffensiveStat, EEffect::Modify,
			EBattleTriggerPhase::BeforeDamage, EReveal::OnAppliedEffect,
			false, 0, 0, true);
		break;
	case EBattleAbilityKind::Intimidate:
		Add(TEXT("SwitchIn"), EHook::SwitchIn, EEffect::Modify,
			EBattleTriggerPhase::SwitchIn, EReveal::OnPublicAttempt);
		break;
	case EBattleAbilityKind::Levitate:
		Add(TEXT("GroundedSwitchIn"), EHook::SwitchIn, EEffect::Prevent,
			EBattleTriggerPhase::SwitchIn, EReveal::OnAppliedEffect,
			true, 0, 0, true);
		Add(TEXT("TypeImmunity"), EHook::TypeImmunity, EEffect::Prevent,
			EBattleTriggerPhase::BeforeHit, EReveal::OnAppliedEffect,
			true, 0, 0, true);
		Add(TEXT("GroundedEndTurn"), EHook::EndTurn, EEffect::Prevent,
			EBattleTriggerPhase::EndTurn, EReveal::OnAppliedEffect,
			true, 0, 0, true);
		break;
	case EBattleAbilityKind::Drizzle:
		Add(TEXT("CreateRain"), EHook::FieldCreation, EEffect::CreateField,
			EBattleTriggerPhase::SwitchIn, EReveal::OnAppliedEffect);
		break;
	case EBattleAbilityKind::SpeedBoost:
		Add(TEXT("EndTurn"), EHook::EndTurn, EEffect::Modify,
			EBattleTriggerPhase::EndTurn, EReveal::OnAppliedEffect,
			false, GetSpeedBoostResidualOrder(), GetSpeedBoostResidualSuborder());
		break;
	case EBattleAbilityKind::MagicGuard:
		Add(TEXT("SwitchInDamage"), EHook::FinalDamage, EEffect::Prevent,
			EBattleTriggerPhase::SwitchIn, EReveal::OnAppliedEffect,
			false, 0, 0, true);
		Add(TEXT("BeforeActionDamage"), EHook::FinalDamage, EEffect::Prevent,
			EBattleTriggerPhase::BeforeAction, EReveal::OnAppliedEffect,
			false, 0, 0, true);
		Add(TEXT("AfterDamage"), EHook::AfterDamage, EEffect::Prevent,
			EBattleTriggerPhase::AfterDamage, EReveal::OnAppliedEffect,
			false, 0, 0, true);
		Add(TEXT("EndTurnDamage"), EHook::FinalDamage, EEffect::Prevent,
			EBattleTriggerPhase::EndTurn, EReveal::OnAppliedEffect,
			false, 0, 0, true);
		break;
	case EBattleAbilityKind::MoldBreaker:
		Add(TEXT("EntryReveal"), EHook::SwitchIn, EEffect::Reveal,
			EBattleTriggerPhase::SwitchIn, EReveal::OnAppliedEffect);
		Add(TEXT("IgnoreBreakableDefenderHook"), EHook::EffectApplication,
			EEffect::Ignore, EBattleTriggerPhase::BeforeHit,
			EReveal::OnAppliedEffect, false, 0, 0, true);
		break;
	case EBattleAbilityKind::Torrent:
	case EBattleAbilityKind::Swarm:
	case EBattleAbilityKind::Guts:
		Add(TEXT("OffensiveStat"), EHook::OffensiveStat, EEffect::Modify,
			EBattleTriggerPhase::BeforeDamage, EReveal::OnAppliedEffect,
			false, 0, 0, true);
		break;
	case EBattleAbilityKind::Adaptability:
		Add(TEXT("STAB"), EHook::FinalDamage, EEffect::Modify,
			EBattleTriggerPhase::BeforeDamage, EReveal::OnAppliedEffect,
			false, 0, 0, true);
		break;
	case EBattleAbilityKind::TintedLens:
		Add(TEXT("ResistedDamage"), EHook::FinalDamage, EEffect::Modify,
			EBattleTriggerPhase::BeforeDamage, EReveal::OnAppliedEffect,
			false, 0, 0, true);
		break;
	case EBattleAbilityKind::Technician:
	case EBattleAbilityKind::Reckless:
		Add(TEXT("BasePower"), EHook::Power, EEffect::Modify,
			EBattleTriggerPhase::BeforeDamage, EReveal::OnAppliedEffect,
			false, 0, 0, true);
		break;
	case EBattleAbilityKind::ThickFat:
		Add(TEXT("IncomingOffensiveStat"), EHook::OffensiveStat, EEffect::Modify,
			EBattleTriggerPhase::BeforeDamage, EReveal::OnAppliedEffect,
			true, 0, 0, true);
		break;
	case EBattleAbilityKind::Filter:
		Add(TEXT("SuperEffectiveDamage"), EHook::FinalDamage, EEffect::Modify,
			EBattleTriggerPhase::BeforeDamage, EReveal::OnAppliedEffect,
			true, 0, 0, true);
		break;
	case EBattleAbilityKind::RockHead:
		Add(TEXT("RecoilPrevention"), EHook::EffectApplication, EEffect::Prevent,
			EBattleTriggerPhase::AfterDamage, EReveal::OnAppliedEffect,
			false, 0, 0, true);
		break;
	case EBattleAbilityKind::Chlorophyll:
		Add(TEXT("SunSpeed"), EHook::Speed, EEffect::Modify,
			EBattleTriggerPhase::ActionOrderCalculation, EReveal::Never,
			false, 0, 0, true);
		break;
	case EBattleAbilityKind::ShieldDust:
		Add(TEXT("SecondaryFilter"), EHook::EffectApplication, EEffect::Prevent,
			EBattleTriggerPhase::AfterHit, EReveal::Never, true, 0, 0, true);
		break;
	case EBattleAbilityKind::RunAway:
		Add(TEXT("Escape"), EHook::EffectApplication, EEffect::Modify,
			EBattleTriggerPhase::BeforeAction, EReveal::Never);
		break;
	case EBattleAbilityKind::CompoundEyes:
		Add(TEXT("Accuracy"), EHook::Accuracy, EEffect::Modify,
			EBattleTriggerPhase::BeforeAccuracy, EReveal::Never, false, 0, 0, true);
		break;
	case EBattleAbilityKind::Sniper:
		Add(TEXT("CriticalDamage"), EHook::FinalDamage, EEffect::Modify,
			EBattleTriggerPhase::BeforeDamage, EReveal::OnAppliedEffect,
			false, 0, 0, true);
		break;
	case EBattleAbilityKind::KeenEye:
		Add(TEXT("AccuracyDrop"), EHook::EffectApplication, EEffect::Prevent,
			EBattleTriggerPhase::AfterHit, EReveal::OnAppliedEffect, true, 0, 0, true);
		Add(TEXT("IgnoreEvasion"), EHook::Accuracy, EEffect::Modify,
			EBattleTriggerPhase::BeforeAccuracy, EReveal::Never, false, 0, 0, true);
		break;
	case EBattleAbilityKind::TangledFeet:
	case EBattleAbilityKind::SandVeil:
	case EBattleAbilityKind::SnowCloak:
		Add(TEXT("Accuracy"), EHook::Accuracy, EEffect::Modify,
			EBattleTriggerPhase::BeforeAccuracy, EReveal::Never, true, 0, 0, true);
		if (Kind == EBattleAbilityKind::SnowCloak)
		{
			Add(TEXT("HailResidual"), EHook::EndTurn, EEffect::Prevent,
				EBattleTriggerPhase::EndTurn, EReveal::OnAppliedEffect,
				false, 0, 0, true);
		}
		if (Kind == EBattleAbilityKind::SandVeil)
		{
			Add(TEXT("SandstormResidual"), EHook::EndTurn, EEffect::Prevent,
				EBattleTriggerPhase::EndTurn, EReveal::OnAppliedEffect,
				false, 0, 0, true);
		}
		break;
	case EBattleAbilityKind::Static:
		Add(TEXT("ContactStatus"), EHook::AfterDamage, EEffect::Modify,
			EBattleTriggerPhase::AfterDamage, EReveal::OnAppliedEffect,
			false, 0, 0, true);
		break;
	case EBattleAbilityKind::LightningRod:
		Add(TEXT("ElectricImmunity"), EHook::TypeImmunity, EEffect::Prevent,
			EBattleTriggerPhase::BeforeHit, EReveal::OnAppliedEffect,
			true, 0, 0, true);
		break;
	case EBattleAbilityKind::PoisonPoint:
		Add(TEXT("ContactPoison"), EHook::AfterDamage, EEffect::Modify,
			EBattleTriggerPhase::AfterDamage, EReveal::OnAppliedEffect,
			false, 0, 0, true);
		break;
	case EBattleAbilityKind::FlashFire:
		Add(TEXT("FireImmunity"), EHook::TypeImmunity, EEffect::Prevent,
			EBattleTriggerPhase::BeforeHit, EReveal::OnAppliedEffect,
			true, 0, 0, true);
		Add(TEXT("ChargedFireStat"), EHook::OffensiveStat, EEffect::Modify,
			EBattleTriggerPhase::BeforeDamage, EReveal::OnAppliedEffect,
			false, 5, 0, true);
		break;
	case EBattleAbilityKind::Competitive:
	case EBattleAbilityKind::Defiant:
		Add(TEXT("AppliedStageDrop"), EHook::EffectApplication, EEffect::Modify,
			EBattleTriggerPhase::AfterHit, EReveal::OnAppliedEffect,
			false, 0, 0, true);
		Add(TEXT("EntryStageDrop"), EHook::SwitchIn, EEffect::Modify,
			EBattleTriggerPhase::SwitchIn, EReveal::OnAppliedEffect,
			false, 0, 0, true);
		break;
	case EBattleAbilityKind::InnerFocus:
		Add(TEXT("PreventFlinch"), EHook::EffectApplication, EEffect::Prevent,
			EBattleTriggerPhase::AfterHit, EReveal::OnAppliedEffect,
			true, 0, 0, true);
		break;
	case EBattleAbilityKind::EffectSpore:
		Add(TEXT("ContactSpore"), EHook::AfterDamage, EEffect::Modify,
			EBattleTriggerPhase::AfterDamage, EReveal::OnAppliedEffect,
			false, 0, 0, true);
		break;
	case EBattleAbilityKind::ArenaTrap:
	case EBattleAbilityKind::MagnetPull:
		Add(TEXT("SwitchEligibility"), EHook::SelectionEligibility, EEffect::Prevent,
			EBattleTriggerPhase::SelectionEligibility, EReveal::Never,
			false, 0, 0, true);
		Add(TEXT("RunEligibility"), EHook::ActionEligibility, EEffect::Prevent,
			EBattleTriggerPhase::BeforeAction, EReveal::Never,
			false, 0, 0, true);
		break;
	case EBattleAbilityKind::Limber:
	case EBattleAbilityKind::VitalSpirit:
	case EBattleAbilityKind::Immunity:
	case EBattleAbilityKind::Insomnia:
	case EBattleAbilityKind::WaterVeil:
		Add(TEXT("PreventStatus"), EHook::StatusApplication, EEffect::Prevent,
			EBattleTriggerPhase::AfterHit, EReveal::OnAppliedEffect,
			true, 0, 0, true);
		Add(TEXT("EntryStatusCure"), EHook::EffectApplication, EEffect::Modify,
			EBattleTriggerPhase::SwitchIn, EReveal::OnAppliedEffect,
			false, 0, 0, true);
		Add(TEXT("ActionStatusCure"), EHook::EffectApplication, EEffect::Modify,
			EBattleTriggerPhase::BeforeAction, EReveal::OnAppliedEffect,
			false, 0, 0, true);
		Add(TEXT("ImmediateStatusCure"), EHook::EffectApplication, EEffect::Modify,
			EBattleTriggerPhase::AfterHit, EReveal::OnAppliedEffect,
			false, 0, 0, true);
		break;
	case EBattleAbilityKind::SwiftSwim:
		Add(TEXT("RainSpeed"), EHook::Speed, EEffect::Modify,
			EBattleTriggerPhase::ActionOrderCalculation, EReveal::Never,
			false, 0, 0, true);
		break;
	case EBattleAbilityKind::AngerPoint:
		Add(TEXT("CriticalHitAttack"), EHook::AfterDamage, EEffect::Modify,
			EBattleTriggerPhase::AfterDamage, EReveal::OnAppliedEffect,
			false, 0, 0, true);
		break;
	case EBattleAbilityKind::BattleArmor:
	case EBattleAbilityKind::ShellArmor:
		Add(TEXT("CriticalImmunity"), EHook::EffectApplication, EEffect::Prevent,
			EBattleTriggerPhase::BeforeHit, EReveal::Never, true, 0, 0, true);
		break;
	case EBattleAbilityKind::Sturdy:
		Add(TEXT("OneHitKnockoutImmunity"), EHook::TypeImmunity, EEffect::Prevent,
			EBattleTriggerPhase::BeforeHit, EReveal::OnAppliedEffect, true, 0, 0, true);
		Add(TEXT("FaintPrevention"), EHook::FaintPrevention, EEffect::Prevent,
			EBattleTriggerPhase::BeforeDamage, EReveal::OnAppliedEffect, true, 0, 0, true);
		break;
	case EBattleAbilityKind::WaterAbsorb:
	case EBattleAbilityKind::VoltAbsorb:
		Add(TEXT("AbsorbType"), EHook::TypeImmunity, EEffect::Prevent,
			EBattleTriggerPhase::BeforeHit, EReveal::OnAppliedEffect, true, 0, 0, true);
		break;
	case EBattleAbilityKind::DrySkin:
		Add(TEXT("AbsorbType"), EHook::TypeImmunity, EEffect::Prevent,
			EBattleTriggerPhase::BeforeHit, EReveal::OnAppliedEffect, true, 0, 0, true);
		Add(TEXT("FirePower"), EHook::Power, EEffect::Modify,
			EBattleTriggerPhase::BeforeDamage, EReveal::OnAppliedEffect, true, 0, 0, true);
		Add(TEXT("WeatherResidual"), EHook::EndTurn, EEffect::Modify,
			EBattleTriggerPhase::EndTurn, EReveal::OnAppliedEffect, false,
			GetDrySkinResidualOrder(), GetDrySkinResidualSuborder());
		break;
	case EBattleAbilityKind::Damp:
		Add(TEXT("PreventSelfFaintingMove"), EHook::ActionEligibility, EEffect::Prevent,
			EBattleTriggerPhase::BeforeHit, EReveal::OnAppliedEffect, true, 0, 0, true);
		break;
	case EBattleAbilityKind::Multiscale:
		Add(TEXT("FullHPDamage"), EHook::FinalDamage, EEffect::Modify,
			EBattleTriggerPhase::BeforeDamage, EReveal::OnAppliedEffect, true, 0, 0, true);
		break;
	case EBattleAbilityKind::MarvelScale:
		Add(TEXT("StatusDefense"), EHook::DefensiveStat, EEffect::Modify,
			EBattleTriggerPhase::BeforeDamage, EReveal::OnAppliedEffect, true, 0, 0, true);
		break;
	case EBattleAbilityKind::LeafGuard:
		Add(TEXT("PreventStatus"), EHook::StatusApplication, EEffect::Prevent,
			EBattleTriggerPhase::AfterHit, EReveal::OnAppliedEffect, true, 0, 0, true);
		break;
	case EBattleAbilityKind::OwnTempo:
	case EBattleAbilityKind::Oblivious:
		Add(TEXT("PreventVolatile"), EHook::EffectApplication, EEffect::Prevent,
			EBattleTriggerPhase::AfterHit, EReveal::OnAppliedEffect, true, 0, 0, true);
		break;
	case EBattleAbilityKind::ClearBody:
	case EBattleAbilityKind::HyperCutter:
	case EBattleAbilityKind::BigPecks:
		Add(TEXT("StatDrop"), EHook::EffectApplication, EEffect::Prevent,
			EBattleTriggerPhase::AfterHit, EReveal::OnAppliedEffect, true, 0, 0, true);
		break;
	case EBattleAbilityKind::Overcoat:
		Add(TEXT("PowderImmunity"), EHook::TypeImmunity, EEffect::Prevent,
			EBattleTriggerPhase::BeforeHit, EReveal::OnAppliedEffect, true, 0, 0, true);
		Add(TEXT("WeatherResidual"), EHook::EndTurn, EEffect::Prevent,
			EBattleTriggerPhase::EndTurn, EReveal::OnAppliedEffect, false, 0, 0, true);
		break;
	case EBattleAbilityKind::Soundproof:
		Add(TEXT("SoundImmunity"), EHook::TypeImmunity, EEffect::Prevent,
			EBattleTriggerPhase::BeforeHit, EReveal::OnAppliedEffect, true, 0, 0, true);
		break;
	case EBattleAbilityKind::IronFist:
		Add(TEXT("BasePower"), EHook::Power, EEffect::Modify,
			EBattleTriggerPhase::BeforeDamage, EReveal::OnAppliedEffect, false, 0, 0, true);
		break;
	case EBattleAbilityKind::Hustle:
		Add(TEXT("OffensiveStat"), EHook::OffensiveStat, EEffect::Modify,
			EBattleTriggerPhase::BeforeDamage, EReveal::OnAppliedEffect, false, 0, 0, true);
		Add(TEXT("Accuracy"), EHook::Accuracy, EEffect::Modify,
			EBattleTriggerPhase::BeforeAccuracy, EReveal::Never, false, 0, 0, true);
		break;
	case EBattleAbilityKind::SheerForce:
		Add(TEXT("BasePower"), EHook::Power, EEffect::Modify,
			EBattleTriggerPhase::BeforeDamage, EReveal::OnAppliedEffect, false, 0, 0, true);
		Add(TEXT("RemoveSecondaries"), EHook::EffectApplication, EEffect::Prevent,
			EBattleTriggerPhase::BeforeHit, EReveal::Never, false, 0, 0, true);
		break;
	case EBattleAbilityKind::SolarPower:
		Add(TEXT("OffensiveStat"), EHook::OffensiveStat, EEffect::Modify,
			EBattleTriggerPhase::BeforeDamage, EReveal::OnAppliedEffect, false, 0, 0, true);
		// Same weather-ability residual step as Dry Skin.
		Add(TEXT("WeatherResidual"), EHook::EndTurn, EEffect::Modify,
			EBattleTriggerPhase::EndTurn, EReveal::OnAppliedEffect, false,
			GetDrySkinResidualOrder(), GetDrySkinResidualSuborder());
		break;
	case EBattleAbilityKind::SandForce:
		Add(TEXT("BasePower"), EHook::Power, EEffect::Modify,
			EBattleTriggerPhase::BeforeDamage, EReveal::OnAppliedEffect, false, 0, 0, true);
		Add(TEXT("SandstormResidual"), EHook::EndTurn, EEffect::Prevent,
			EBattleTriggerPhase::EndTurn, EReveal::OnAppliedEffect, false, 0, 0, true);
		break;
	case EBattleAbilityKind::Analytic:
		Add(TEXT("BasePower"), EHook::Power, EEffect::Modify,
			EBattleTriggerPhase::BeforeDamage, EReveal::OnAppliedEffect, false, 0, 0, true);
		break;
	case EBattleAbilityKind::SkillLink:
		Add(TEXT("MaximumHits"), EHook::EffectApplication, EEffect::Modify,
			EBattleTriggerPhase::BeforeHit, EReveal::Never, false, 0, 0, true);
		break;
	case EBattleAbilityKind::SereneGrace:
		Add(TEXT("SecondaryChance"), EHook::EffectApplication, EEffect::Modify,
			EBattleTriggerPhase::AfterHit, EReveal::Never, false, 0, 0, true);
		break;
	case EBattleAbilityKind::NoGuard:
		Add(TEXT("Accuracy"), EHook::Accuracy, EEffect::Modify,
			EBattleTriggerPhase::BeforeAccuracy, EReveal::Never, false, 0, 0, true);
		break;
	case EBattleAbilityKind::Scrappy:
		Add(TEXT("GhostImmunity"), EHook::TypeImmunity, EEffect::Ignore,
			EBattleTriggerPhase::BeforeHit, EReveal::Never, false, 0, 0, true);
		break;
	case EBattleAbilityKind::Unaware:
		Add(TEXT("IgnoreTargetStages"), EHook::DefensiveStat, EEffect::Ignore,
			EBattleTriggerPhase::BeforeDamage, EReveal::Never, false, 0, 0, true);
		Add(TEXT("IgnoreAttackerStages"), EHook::OffensiveStat, EEffect::Ignore,
			EBattleTriggerPhase::BeforeDamage, EReveal::Never, true, 0, 0, true);
		break;
	case EBattleAbilityKind::Infiltrator:
		Add(TEXT("BypassProtection"), EHook::TargetReachability, EEffect::Ignore,
			EBattleTriggerPhase::BeforeHit, EReveal::Never, false, 0, 0, true);
		break;
	case EBattleAbilityKind::WonderSkin:
		Add(TEXT("Accuracy"), EHook::Accuracy, EEffect::Modify,
			EBattleTriggerPhase::BeforeAccuracy, EReveal::Never, true, 0, 0, true);
		break;
	case EBattleAbilityKind::FlameBody:
		Add(TEXT("ContactBurn"), EHook::AfterDamage, EEffect::Modify,
			EBattleTriggerPhase::AfterDamage, EReveal::OnAppliedEffect, false, 0, 0, true);
		break;
	case EBattleAbilityKind::PoisonTouch:
		Add(TEXT("ContactPoison"), EHook::AfterDamage, EEffect::Modify,
			EBattleTriggerPhase::AfterDamage, EReveal::OnAppliedEffect, false, 0, 0, true);
		break;
	case EBattleAbilityKind::CursedBody:
		Add(TEXT("DisableAttackingMove"), EHook::AfterDamage, EEffect::Modify,
			EBattleTriggerPhase::AfterDamage, EReveal::OnAppliedEffect, false, 0, 0, true);
		break;
	case EBattleAbilityKind::Aftermath:
		Add(TEXT("KnockoutDamage"), EHook::AfterDamage, EEffect::Modify,
			EBattleTriggerPhase::AfterDamage, EReveal::OnAppliedEffect, false, 0, 0, true);
		break;
	case EBattleAbilityKind::LiquidOoze:
		Add(TEXT("ReverseDrain"), EHook::AfterDamage, EEffect::Modify,
			EBattleTriggerPhase::AfterDamage, EReveal::OnAppliedEffect, false, 0, 0, true);
		Add(TEXT("ReverseLeechSeed"), EHook::EndTurn, EEffect::Modify,
			EBattleTriggerPhase::EndTurn, EReveal::OnAppliedEffect, false, 0, 0, true);
		break;
	case EBattleAbilityKind::Stench:
		Add(TEXT("AddFlinch"), EHook::EffectApplication, EEffect::Modify,
			EBattleTriggerPhase::AfterHit, EReveal::Never, false, 0, 0, true);
		break;
	case EBattleAbilityKind::Synchronize:
		Add(TEXT("PassStatus"), EHook::StatusApplication, EEffect::Modify,
			EBattleTriggerPhase::AfterHit, EReveal::OnAppliedEffect, false, 0, 0, true);
		break;
	case EBattleAbilityKind::Justified:
	case EBattleAbilityKind::Rattled:
	case EBattleAbilityKind::WeakArmor:
		Add(TEXT("HitStatChange"), EHook::AfterDamage, EEffect::Modify,
			EBattleTriggerPhase::AfterDamage, EReveal::OnAppliedEffect, false, 0, 0, true);
		break;
	case EBattleAbilityKind::Steadfast:
		Add(TEXT("FlinchSpeed"), EHook::EffectApplication, EEffect::Modify,
			EBattleTriggerPhase::BeforeAction, EReveal::OnAppliedEffect, false, 0, 0, true);
		break;
	case EBattleAbilityKind::Moxie:
		Add(TEXT("KnockoutAttack"), EHook::AfterDamage, EEffect::Modify,
			EBattleTriggerPhase::AfterDamage, EReveal::OnAppliedEffect, false, 0, 0, true);
		break;
	case EBattleAbilityKind::Trace:
	case EBattleAbilityKind::Imposter:
		Add(TEXT("EntryCopy"), EHook::SwitchIn, EEffect::Modify,
			EBattleTriggerPhase::SwitchIn, EReveal::OnAppliedEffect);
		break;
	case EBattleAbilityKind::Download:
		Add(TEXT("EntryBoost"), EHook::SwitchIn, EEffect::Modify,
			EBattleTriggerPhase::SwitchIn, EReveal::OnAppliedEffect);
		break;
	case EBattleAbilityKind::QuickFeet:
		Add(TEXT("StatusSpeed"), EHook::Speed, EEffect::Modify,
			EBattleTriggerPhase::ActionOrderCalculation, EReveal::Never, false, 0, 0, true);
		break;
	case EBattleAbilityKind::SandRush:
		Add(TEXT("SandstormSpeed"), EHook::Speed, EEffect::Modify,
			EBattleTriggerPhase::ActionOrderCalculation, EReveal::Never, false, 0, 0, true);
		Add(TEXT("SandstormResidual"), EHook::EndTurn, EEffect::Prevent,
			EBattleTriggerPhase::EndTurn, EReveal::OnAppliedEffect, false, 0, 0, true);
		break;
	case EBattleAbilityKind::NaturalCure:
		Add(TEXT("SwitchOutCure"), EHook::SwitchOut, EEffect::Modify,
			EBattleTriggerPhase::SwitchOut, EReveal::Never);
		break;
	case EBattleAbilityKind::Regenerator:
		Add(TEXT("SwitchOutHeal"), EHook::SwitchOut, EEffect::Modify,
			EBattleTriggerPhase::SwitchOut, EReveal::Never);
		break;
	case EBattleAbilityKind::ShedSkin:
	case EBattleAbilityKind::Hydration:
	case EBattleAbilityKind::Healer:
		Add(TEXT("EndTurnStatusCure"), EHook::EndTurn, EEffect::Modify,
			EBattleTriggerPhase::EndTurn, EReveal::OnAppliedEffect, false,
			GetStatusCureResidualOrder(), GetStatusCureResidualSuborder());
		break;
	case EBattleAbilityKind::RainDish:
		Add(TEXT("WeatherResidual"), EHook::EndTurn, EEffect::Modify,
			EBattleTriggerPhase::EndTurn, EReveal::OnAppliedEffect, false,
			GetDrySkinResidualOrder(), GetDrySkinResidualSuborder());
		break;
	case EBattleAbilityKind::IceBody:
		Add(TEXT("WeatherResidual"), EHook::EndTurn, EEffect::Modify,
			EBattleTriggerPhase::EndTurn, EReveal::OnAppliedEffect, false,
			GetDrySkinResidualOrder(), GetDrySkinResidualSuborder());
		break;
	case EBattleAbilityKind::EarlyBird:
		Add(TEXT("SleepTurns"), EHook::ActionEligibility, EEffect::Modify,
			EBattleTriggerPhase::BeforeAction, EReveal::Never, false, 0, 0, true);
		break;
	case EBattleAbilityKind::Drought:
		Add(TEXT("CreateSun"), EHook::FieldCreation, EEffect::CreateField,
			EBattleTriggerPhase::SwitchIn, EReveal::OnAppliedEffect);
		break;
	case EBattleAbilityKind::CloudNine:
	case EBattleAbilityKind::Pressure:
	case EBattleAbilityKind::Unnerve:
	case EBattleAbilityKind::Frisk:
	case EBattleAbilityKind::Forewarn:
	case EBattleAbilityKind::Anticipation:
		Add(TEXT("EntryReveal"), EHook::SwitchIn, EEffect::Reveal,
			EBattleTriggerPhase::SwitchIn, EReveal::OnAppliedEffect);
		break;
	case EBattleAbilityKind::StickyHold:
		Add(TEXT("KeepItem"), EHook::EffectApplication, EEffect::Prevent,
			EBattleTriggerPhase::AfterHit, EReveal::OnAppliedEffect, true, 0, 0, true);
		break;
	case EBattleAbilityKind::Unburden:
		Add(TEXT("ItemLossSpeed"), EHook::Speed, EEffect::Modify,
			EBattleTriggerPhase::ActionOrderCalculation, EReveal::Never, false, 0, 0, true);
		break;
	case EBattleAbilityKind::Harvest:
	case EBattleAbilityKind::Pickup:
		Add(TEXT("EndTurnItemRecovery"), EHook::EndTurn, EEffect::Modify,
			EBattleTriggerPhase::EndTurn, EReveal::OnAppliedEffect, false,
			GetItemRecoveryResidualOrder(), GetItemRecoveryResidualSuborder());
		break;
	case EBattleAbilityKind::FriendGuard:
		Add(TEXT("AllyDamage"), EHook::FinalDamage, EEffect::Modify,
			EBattleTriggerPhase::BeforeDamage, EReveal::OnAppliedEffect, true, 0, 0, true);
		break;
	default:
		return false;
	}

	for (const FBattleAbilityItemHookDefinition& Definition : OutDefinitions)
	{
		if (!FBattleAbilityItemHookContracts::IsDefinitionValid(Definition))
		{
			OutDefinitions.Reset();
			return false;
		}
	}
	return true;
}

bool FBattleAbilityRules::TryGetHookDefinition(
	const FAbilityId& AbilityId,
	const FDefinitionId& HookId,
	FBattleAbilityItemHookDefinition& OutDefinition)
{
	OutDefinition = FBattleAbilityItemHookDefinition();
	if (!HookId.IsValid())
	{
		return false;
	}
	TArray<FBattleAbilityItemHookDefinition> Definitions;
	if (!TryBuildHookDefinitions(AbilityId, Definitions))
	{
		return false;
	}
	const FBattleAbilityItemHookDefinition* Match = Definitions.FindByPredicate(
		[&HookId](const FBattleAbilityItemHookDefinition& Definition)
		{
			return Definition.HookId == HookId;
		});
	if (Match == nullptr)
	{
		return false;
	}
	OutDefinition = *Match;
	return true;
}

bool FBattleAbilityRules::TryGetHookDefinitionsForPhase(
	const FAbilityId& AbilityId,
	const EBattleTriggerPhase Phase,
	TArray<FBattleAbilityItemHookDefinition>& OutDefinitions)
{
	OutDefinitions.Reset();
	if (!BattleAbilityPrivate::IsKnownPhase(Phase))
	{
		return false;
	}
	TArray<FBattleAbilityItemHookDefinition> AllDefinitions;
	if (!TryBuildHookDefinitions(AbilityId, AllDefinitions))
	{
		return false;
	}
	for (const FBattleAbilityItemHookDefinition& Definition : AllDefinitions)
	{
		if (Definition.TriggerRule.Phase == Phase)
		{
			OutDefinitions.Add(Definition);
		}
	}
	return !OutDefinitions.IsEmpty();
}

bool FBattleAbilityRules::TryCreateTypedEffectRequest(
	const FBattleTriggerEffectRequest& TriggerRequest,
	FBattleAbilityItemEffectRequest& OutRequest,
	EBattleAbilityItemHookError& OutError)
{
	OutRequest = FBattleAbilityItemEffectRequest();
	if (!TriggerRequest.SourceDefinition.IsValid()
		|| TriggerRequest.SourceDefinition.Kind
			!= EBattleTriggerSourceDefinitionKind::Ability)
	{
		OutError = EBattleAbilityItemHookError::InvalidSourceDefinition;
		return false;
	}

	TArray<FBattleAbilityItemHookDefinition> Definitions;
	if (!TryBuildHookDefinitions(
			TriggerRequest.SourceDefinition.AbilityId,
			Definitions))
	{
		OutError = EBattleAbilityItemHookError::InvalidDefinition;
		return false;
	}
	const FBattleAbilityItemHookDefinition* Match = Definitions.FindByPredicate(
		[&TriggerRequest](const FBattleAbilityItemHookDefinition& Definition)
		{
			return Definition.TriggerRule.Phase == TriggerRequest.Phase
				&& Definition.TriggerRule.EffectId == TriggerRequest.EffectId
				&& Definition.TriggerRule.PayloadId == TriggerRequest.PayloadId;
		});
	if (Match == nullptr)
	{
		OutError = EBattleAbilityItemHookError::MismatchedTriggerRequest;
		return false;
	}
	return FBattleAbilityItemHookContracts::TryCreateTypedEffectRequest(
		*Match,
		TriggerRequest,
		OutRequest,
		OutError);
}

bool FBattleAbilityRules::TryBuildHookRegistrationFacts(
	const FBattleAbilityRegistrationFacts& Facts,
	TArray<FBattleAbilityItemHookRegistrationFacts>& OutHookFacts,
	EBattleAbilityItemHookError& OutError)
{
	OutHookFacts.Reset();
	TArray<FBattleAbilityItemHookDefinition> Definitions;
	if (!TryBuildHookDefinitions(Facts.AbilityId, Definitions))
	{
		OutError = EBattleAbilityItemHookError::InvalidDefinition;
		return false;
	}

	FBattleTriggerSourceDefinition SourceDefinition;
	if (!FBattleTriggerSourceDefinition::TryCreateAbility(
			Facts.AbilityId,
			SourceDefinition))
	{
		OutError = EBattleAbilityItemHookError::InvalidSourceDefinition;
		return false;
	}

	for (const FBattleAbilityItemHookDefinition& Definition : Definitions)
	{
		FBattleAbilityItemHookRegistrationFacts HookFacts;
		HookFacts.Definition = Definition;
		HookFacts.SourceDefinition = SourceDefinition;
		HookFacts.Owner = Facts.Owner;
		HookFacts.Source = Facts.Source;
		HookFacts.Targets = Facts.Targets;
		HookFacts.DurationOwner = Facts.Owner;
		HookFacts.Layers = 1;
		HookFacts.Visibility = FBattleTriggerVisibility::CreatePublic();
		HookFacts.CleanupPolicy = EBattleTriggerCleanupPolicy::OnSwitch
			| EBattleTriggerCleanupPolicy::OnFaint
			| EBattleTriggerCleanupPolicy::OnCapture
			| EBattleTriggerCleanupPolicy::OnBattleEnd
			| EBattleTriggerCleanupPolicy::OnRemoval;
		HookFacts.bSuppressed = Facts.bSuppressed;

		FBattleTriggerRegistrationSpec IgnoredRegistration;
		if (!FBattleAbilityItemHookContracts::TryBuildTriggerRegistration(
				HookFacts,
				IgnoredRegistration,
				OutError))
		{
			OutHookFacts.Reset();
			return false;
		}
		OutHookFacts.Add(MoveTemp(HookFacts));
	}
	OutError = EBattleAbilityItemHookError::None;
	return true;
}

bool FBattleAbilityRules::TryRegisterHooks(
	FBattleTriggerFramework& Framework,
	const FBattleAbilityRegistrationFacts& Facts,
	EBattleAbilityItemHookError& OutError)
{
	TArray<FBattleAbilityItemHookRegistrationFacts> HookFacts;
	if (!TryBuildHookRegistrationFacts(Facts, HookFacts, OutError))
	{
		return false;
	}

	FBattleTriggerFramework Staged = Framework;
	for (const FBattleAbilityItemHookRegistrationFacts& Hook : HookFacts)
	{
		FBattleTriggerRegistrationId IgnoredRegistrationId;
		if (!FBattleAbilityItemHookContracts::TryRegisterHook(
				Staged,
				Hook,
				IgnoredRegistrationId,
				OutError))
		{
			return false;
		}
	}
	Framework = MoveTemp(Staged);
	OutError = EBattleAbilityItemHookError::None;
	return true;
}

bool FBattleAbilityRules::TryEvaluateOffensiveStatModifier(
	const FBattleAbilityOffensiveStatFacts& Facts,
	FBattleAbilityOffensiveStatResult& OutResult)
{
	OutResult = FBattleAbilityOffensiveStatResult();
	const EBattleAbilityKind Kind = GetKind(Facts.AbilityId);
	const bool bValidMoveType = Facts.bBuiltInStruggle
		? Facts.bTypelessDamage && Facts.MoveType == EPokemonType::Invalid
		: !Facts.bTypelessDamage && FBattleTypeChart::IsKnownType(Facts.MoveType);
	if ((Kind != EBattleAbilityKind::Blaze && Kind != EBattleAbilityKind::Overgrow
			&& Kind != EBattleAbilityKind::Torrent && Kind != EBattleAbilityKind::Swarm)
		|| !bValidMoveType
		|| Facts.BaseMaximumHP <= 0
		|| Facts.CurrentHP < 0
		|| Facts.CurrentHP > Facts.BaseMaximumHP)
	{
		return false;
	}

	OutResult.bValid = true;
	OutResult.ModifierQ12 = GetNeutralModifierQ12();
	if (Facts.bSuppressed)
	{
		OutResult.Outcome = EBattleAbilityItemActivationOutcome::Suppressed;
		return true;
	}
	const EPokemonType RequiredType = Kind == EBattleAbilityKind::Blaze
		? EPokemonType::Fire
		: Kind == EBattleAbilityKind::Overgrow
			? EPokemonType::Grass
			: Kind == EBattleAbilityKind::Torrent
				? EPokemonType::Water
				: EPokemonType::Bug;
	const bool bAtOrBelowThreshold = Facts.CurrentHP > 0
		&& static_cast<int64>(Facts.CurrentHP) * 3
			<= static_cast<int64>(Facts.BaseMaximumHP);
	if (Facts.MoveType != RequiredType || !bAtOrBelowThreshold)
	{
		OutResult.Outcome = EBattleAbilityItemActivationOutcome::Ineligible;
		return true;
	}

	OutResult.bApplies = true;
	OutResult.ModifierQ12 = GetLowHPBoostModifierQ12();
	OutResult.Outcome = EBattleAbilityItemActivationOutcome::Applied;
	return true;
}

bool FBattleAbilityRules::TryEvaluateIntimidateTarget(
	const FBattleIntimidateTargetFacts& Facts,
	FBattleIntimidateTargetResult& OutResult)
{
	OutResult = FBattleIntimidateTargetResult();
	if (Facts.CurrentAttackStage < -6 || Facts.CurrentAttackStage > 6)
	{
		return false;
	}
	OutResult.bValid = true;
	if (!Facts.bAdjacentOpponent || !Facts.bTargetAbleToBattle)
	{
		OutResult.Outcome = EBattleAbilityItemActivationOutcome::Ineligible;
		return true;
	}
	if (Facts.bSuppressed)
	{
		OutResult.Outcome = EBattleAbilityItemActivationOutcome::Suppressed;
		return true;
	}
	if (Facts.bSubstituteActive
		|| Facts.bStatStageDropPrevented
		|| Facts.CurrentAttackStage == -6)
	{
		OutResult.Outcome = EBattleAbilityItemActivationOutcome::AttemptedButPrevented;
		return true;
	}
	OutResult.AttackStageDelta = -1;
	OutResult.Outcome = EBattleAbilityItemActivationOutcome::Applied;
	return true;
}

bool FBattleAbilityRules::IsLevitateAirborne(
	const FAbilityId& AbilityId,
	const bool bSuppressed,
	const bool bIgnoredForMove)
{
	return AbilityId == GetLevitateId() && !bSuppressed && !bIgnoredForMove;
}

bool FBattleAbilityRules::ShouldLevitatePreventMove(
	const FAbilityId& AbilityId,
	const EPokemonType MoveType,
	const bool bSuppressed,
	const bool bIgnoredForMove)
{
	return MoveType == EPokemonType::Ground
		&& IsLevitateAirborne(AbilityId, bSuppressed, bIgnoredForMove);
}

bool FBattleAbilityRules::TryEvaluateWeatherEntry(
	const FAbilityId& AbilityId,
	const FConditionId& ExistingWeatherId,
	const bool bSuppressed,
	FBattleWeatherEntryResult& OutResult)
{
	OutResult = FBattleWeatherEntryResult();
	if (AbilityId != GetDrizzleId() && AbilityId != GetDroughtId())
	{
		return false;
	}

	OutResult.bValid = true;
	OutResult.WeatherId = AbilityId == GetDroughtId()
		? FBattleFieldSideConditionRules::GetSunId()
		: FBattleFieldSideConditionRules::GetRainId();
	OutResult.DurationTurns = GetWeatherEntryDurationTurns();
	if (bSuppressed)
	{
		OutResult.Outcome = EBattleAbilityItemActivationOutcome::Suppressed;
		return true;
	}
	if (ExistingWeatherId == OutResult.WeatherId)
	{
		OutResult.Outcome = EBattleAbilityItemActivationOutcome::Ineligible;
		return true;
	}
	OutResult.bReplacesExistingWeather = ExistingWeatherId.IsValid();
	OutResult.Outcome = EBattleAbilityItemActivationOutcome::Applied;
	return true;
}

bool FBattleAbilityRules::ShouldApplySpeedBoost(
	const FAbilityId& AbilityId,
	const uint32 ActiveTurns,
	const int32 CurrentSpeedStage,
	const bool bSuppressed)
{
	return AbilityId == GetSpeedBoostId()
		&& !bSuppressed
		&& ActiveTurns >= 1
		&& CurrentSpeedStage >= -6
		&& CurrentSpeedStage < 6;
}

bool FBattleAbilityRules::ShouldMagicGuardPreventDamage(
	const FAbilityId& AbilityId,
	const EBattleHPChangeSourceKind SourceKind,
	const bool bSuppressed)
{
	if (AbilityId != GetMagicGuardId() || bSuppressed)
	{
		return false;
	}
	switch (SourceKind)
	{
	case EBattleHPChangeSourceKind::Condition:
	case EBattleHPChangeSourceKind::Field:
	case EBattleHPChangeSourceKind::Volatile:
	case EBattleHPChangeSourceKind::Ability:
	case EBattleHPChangeSourceKind::Item:
	case EBattleHPChangeSourceKind::OtherIndirect:
		return true;
	case EBattleHPChangeSourceKind::Move:
	case EBattleHPChangeSourceKind::Cost:
	case EBattleHPChangeSourceKind::Invalid:
	default:
		return false;
	}
}

bool FBattleAbilityRules::ShouldMagicGuardPreventRecoil(
	const FAbilityId& AbilityId,
	const bool bBuiltInStruggle,
	const bool bSuppressed)
{
	return !bBuiltInStruggle
		&& ShouldMagicGuardPreventDamage(
			AbilityId, EBattleHPChangeSourceKind::OtherIndirect, bSuppressed);
}

bool FBattleAbilityRules::ShouldMoldBreakerIgnoreDefenderHookForMove(
	const FAbilityId& AttackerAbilityId,
	const bool bAttackerAbilitySuppressed,
	const FAbilityId& DefenderAbilityId,
	const FBattleAbilityItemHookDefinition& DefenderHook)
{
	if (AttackerAbilityId != GetMoldBreakerId()
		|| bAttackerAbilitySuppressed
		|| !DefenderHook.bBreakable)
	{
		return false;
	}

	TArray<FBattleAbilityItemHookDefinition> DefenderHooks;
	if (!TryBuildHookDefinitions(DefenderAbilityId, DefenderHooks))
	{
		return false;
	}
	return DefenderHooks.ContainsByPredicate(
		[&DefenderHook](const FBattleAbilityItemHookDefinition& CanonicalHook)
		{
			return CanonicalHook.bBreakable
				&& BattleAbilityPrivate::AreSameHook(CanonicalHook, DefenderHook);
		});
}
